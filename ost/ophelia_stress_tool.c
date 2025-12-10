#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <sys/time.h>
#include <getopt.h>
#include <curl/curl.h>
#include <errno.h>
#include <sys/stat.h>

#define MAX_URLS 1000
#define MAX_URL_LENGTH 512
#define DEFAULT_THREADS 5
#define DEFAULT_REQUESTS 100
#define DEFAULT_DURATION 120
#define MAX_LOG_LINE 1024
#define TOOL_NAME "OPHELIA Stress Testing Tool (OST)"
#define TOOL_VERSION "3.2.1"
#define ORGANIZATION "OPHELIA Project"
#define LICENSE "GNU GPL v3.0"
#define AUTHOR1 "Benjamin Sanchez Cardenas"
#define AUTHOR2 "-------------------------"

// Estructura para los datos de cada hilo
typedef struct {
    char **urls;
    int url_count;
    int thread_id;
    int requests_per_thread;
    int duration_seconds;
    int success_count;
    int error_count;
    double total_time;
    volatile int active;
    char *log_dir; // Directorio para guardar logs
} thread_data_t;

// Buffer para las respuestas
struct curl_buffer {
    char *data;
    size_t size;
};

// Función para mostrar el splash screen tipo Borland
void show_splash_screen() {
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════════╗\n");
    printf("║                           %s                          ║\n", TOOL_NAME);
    printf("║                        Version %s                     ║\n", TOOL_VERSION);
    printf("╠══════════════════════════════════════════════════════════════╣\n");
    printf("║                                                              ║\n");
    printf("║  Developed by: %s          ║\n", ORGANIZATION);
    printf("║  Authors: %-49s ║\n", AUTHOR1);
    printf("║           %-49s ║\n", AUTHOR2);
    printf("║  License: %s                                      ║\n", LICENSE);
    printf("║                                                              ║\n");
    printf("║  High-performance stress testing for OPHELIA applications   ║\n");
    printf("║  Copyright (C) 2025 %s                         ║\n", ORGANIZATION);
    printf("║                                                              ║\n");
    printf("╚══════════════════════════════════════════════════════════════╝\n\n");
}

static size_t write_callback(void *contents, size_t size, size_t nmemb, struct curl_buffer *buffer) {
    size_t realsize = size * nmemb;
    char *ptr = realloc(buffer->data, buffer->size + realsize + 1);
    
    if (ptr == NULL) {
        fprintf(stderr, "No se pudo reasignar memoria\n");
        return 0;
    }
    
    buffer->data = ptr;
    memcpy(&(buffer->data[buffer->size]), contents, realsize);
    buffer->size += realsize;
    buffer->data[buffer->size] = 0;
    
    return realsize;
}

// Función para crear directorios
int create_directory(const char *path) {
    char tmp[256];
    char *p = NULL;
    size_t len;

    snprintf(tmp, sizeof(tmp), "%s", path);
    len = strlen(tmp);
    if (tmp[len - 1] == '/')
        tmp[len - 1] = 0;
    for (p = tmp + 1; *p; p++)
        if (*p == '/') {
            *p = 0;
            if (mkdir(tmp, S_IRWXU) != 0 && errno != EEXIST)
                return -1;
            *p = '/';
        }
    if (mkdir(tmp, S_IRWXU) != 0 && errno != EEXIST)
        return -1;
    
    return 0;
}

// Función para registrar respuesta exitosa
void log_success(const char *log_dir, int thread_id, const char *url, long response_code, double request_time) {
    char log_file[512];
    snprintf(log_file, sizeof(log_file), "%s/success.log", log_dir);
    
    FILE *fp = fopen(log_file, "a");
    if (fp) {
        time_t now = time(0);
        struct tm *timeinfo = localtime(&now);
        char time_str[100];
        strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", timeinfo);
        
        fprintf(fp, "[%s] THREAD_%d SUCCESS %ld %s TIME:%.4fs\n", 
                time_str, thread_id, response_code, url, request_time);
        fclose(fp);
    }
}

// Función para registrar error
void log_error(const char *log_dir, int thread_id, const char *url, const char *error_msg, long response_code) {
    char log_file[512];
    snprintf(log_file, sizeof(log_file), "%s/errors.log", log_dir);
    
    FILE *fp = fopen(log_file, "a");
    if (fp) {
        time_t now = time(0);
        struct tm *timeinfo = localtime(&now);
        char time_str[100];
        strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", timeinfo);
        
        fprintf(fp, "[%s] THREAD_%d ERROR %ld %s - %s\n", 
                time_str, thread_id, response_code, url, error_msg);
        fclose(fp);
    }
}

void print_help(char *program_name) {
    show_splash_screen();
    printf("\nUso: %s [OPCIONES]\n", program_name);
    printf("Herramienta de pruebas de estrés para OPHELIA\n\n");
    printf("Opciones:\n");
    printf("  -u, --urls FILE      Archivo con lista de URLs a probar (requerido)\n");
    printf("  -t, --threads NUM    Número de hilos concurrentes (por defecto: %d)\n", DEFAULT_THREADS);
    printf("  -r, --requests NUM   Número de solicitudes por hilo (por defecto: %d)\n", DEFAULT_REQUESTS);
    printf("  -d, --duration SEC   Duración máxima de la prueba en segundos (por defecto: %d)\n", DEFAULT_DURATION);
    printf("  -l, --log-dir DIR    Directorio para guardar archivos de logs (por defecto: ./logs)\n");
    printf("  -h, --help           Mostrar este mensaje de ayuda\n");
    printf("\nEjemplos:\n");
    printf("  %s -u urls_registradas.txt -t 10 -r 500\n", program_name);
    printf("  %s --urls urls_registradas.txt --threads 20 --duration 180 --log-dir ./test_logs\n", program_name);
}

void *perform_stress_test(void *arg) {
    thread_data_t *data = (thread_data_t *)arg;
    CURL *curl;
    struct curl_buffer read_buffer;
    struct curl_slist *headers = NULL;
    int request_count = 0;
    time_t start_time = time(NULL);
    int url_index = 0;
    
    // Inicializar libcurl
    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();
    
    if (!curl) {
        fprintf(stderr, "Error al inicializar curl en hilo %d\n", data->thread_id);
        return NULL;
    }
    
    // Configurar las opciones de curl
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    
    // Configurar headers comunes
    headers = curl_slist_append(headers, "User-Agent: OPHELIA-Stress-Test/1.0");
    headers = curl_slist_append(headers, "Accept: application/json, text/html, */*");
    headers = curl_slist_append(headers, "Connection: keep-alive");
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    
    printf("Hilo %d iniciando pruebas de estrés\n", data->thread_id);
    
    // Crear directorio de logs si no existe
    if (data->log_dir) {
        create_directory(data->log_dir);
    }
    
    // Realizar las solicitudes
    while (1) {
        // Verificar límite de duración
        if (data->duration_seconds > 0 && (time(NULL) - start_time) >= data->duration_seconds) {
            break;
        }
        
        // Verificar límite de solicitudes
        if (data->requests_per_thread > 0 && request_count >= data->requests_per_thread) {
            break;
        }
        
        // Seleccionar URL aleatoriamente de la lista
        url_index = rand() % data->url_count;
        const char *url = data->urls[url_index];
        
        curl_easy_setopt(curl, CURLOPT_URL, url);
        
        // Reiniciar buffer de lectura
        read_buffer.data = malloc(1);
        read_buffer.size = 0;
        
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &read_buffer);
        
        struct timeval start_req, end_req;
        gettimeofday(&start_req, NULL);
        
        CURLcode res = curl_easy_perform(curl);
        
        gettimeofday(&end_req, NULL);
        double request_time = (end_req.tv_sec - start_req.tv_sec) + 
                             (end_req.tv_usec - start_req.tv_usec) / 1000000.0;
        
        if (res != CURLE_OK) {
            char error_msg[256];
            snprintf(error_msg, sizeof(error_msg), "CURL_ERROR: %s", curl_easy_strerror(res));
            
            if (data->log_dir) {
                log_error(data->log_dir, data->thread_id, url, error_msg, 0);
            }
            
            data->error_count++;
        } else {
            long response_code;
            curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response_code);
            
            if (response_code >= 200 && response_code < 300) {
                data->success_count++;
                
                if (data->log_dir) {
                    log_success(data->log_dir, data->thread_id, url, response_code, request_time);
                }
            } else {
                char error_msg[256];
                snprintf(error_msg, sizeof(error_msg), "HTTP_ERROR: %ld", response_code);
                
                if (data->log_dir) {
                    log_error(data->log_dir, data->thread_id, url, error_msg, response_code);
                }
                
                data->error_count++;
            }
        }
        
        data->total_time += request_time;
        
        // Liberar buffer
        free(read_buffer.data);
        read_buffer.data = NULL;
        read_buffer.size = 0;
        
        request_count++;
        
        // Pequeña pausa para distribuir la carga
        usleep(10000); // 10ms
    }
    
    data->active = 0; // Marcar hilo como inactivo
    
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    curl_global_cleanup();
    
    printf("Hilo %d completado. Éxitos: %d, Errores: %d\n", 
           data->thread_id, data->success_count, data->error_count);
    
    return NULL;
}

int main(int argc, char *argv[]) {
    
    char urls_file[MAX_URL_LENGTH] = "";
    int num_threads = DEFAULT_THREADS;
    int requests_per_thread = DEFAULT_REQUESTS;
    int duration_seconds = DEFAULT_DURATION;
    char log_dir[MAX_URL_LENGTH] = "./logs";
    int opt;
    
    // Parsear argumentos de línea de comandos
    while (1) {
        static struct option long_options[] = {
            {"urls", required_argument, 0, 'u'},
            {"threads", required_argument, 0, 't'},
            {"requests", required_argument, 0, 'r'},
            {"duration", required_argument, 0, 'd'},
            {"log-dir", required_argument, 0, 'l'},
            {"help", no_argument, 0, 'h'},
            {0, 0, 0, 0}
        };
        
        int option_index = 0;
        opt = getopt_long(argc, argv, "u:t:r:d:l:h", long_options, &option_index);
        
        if (opt == -1) break;
        
        switch (opt) {
            case 'u':
                strncpy(urls_file, optarg, sizeof(urls_file) - 1);
                urls_file[sizeof(urls_file) - 1] = '\0';
                break;
            case 't':
                num_threads = atoi(optarg);
                if (num_threads <= 0) num_threads = DEFAULT_THREADS;
                if (num_threads > 50) num_threads = 50; // Límite razonable
                break;
            case 'r':
                requests_per_thread = atoi(optarg);
                if (requests_per_thread < 0) requests_per_thread = DEFAULT_REQUESTS;
                break;
            case 'd':
                duration_seconds = atoi(optarg);
                if (duration_seconds < 0) duration_seconds = DEFAULT_DURATION;
                break;
            case 'l':
                strncpy(log_dir, optarg, sizeof(log_dir) - 1);
                log_dir[sizeof(log_dir) - 1] = '\0';
                break;
            case 'h':
                print_help(argv[0]);
                return 0;
            default:
                print_help(argv[0]);
                return 1;
        }
    }
    
    if (strlen(urls_file) == 0) {
        printf("ERROR: Debe especificar un archivo con URLs usando -u o --urls\n\n");
        print_help(argv[0]);
        return 1;
    }
    
    // Leer URLs desde archivo
    FILE *fp = fopen(urls_file, "r");
    if (!fp) {
        perror("No se pudo abrir el archivo de URLs");
        return 1;
    }
    
    char **urls = malloc(MAX_URLS * sizeof(char*));
    int url_count = 0;
    char line[MAX_URL_LENGTH];
    
    while (fgets(line, sizeof(line), fp) && url_count < MAX_URLS) {
        // Eliminar salto de línea al final
        line[strcspn(line, "\r\n")] = 0;
        
        // Si la línea no está vacía, añadirla a la lista
        if (strlen(line) > 0) {
            urls[url_count] = malloc(strlen(line) + 1);
            strcpy(urls[url_count], line);
            url_count++;
        }
    }
    
    fclose(fp);
    
    if (url_count == 0) {
        printf("ERROR: No se encontraron URLs en el archivo %s\n", urls_file);
        return 1;
    }
    
    printf("\nCONFIGURACIÓN DE LA PRUEBA:\n");
    printf("- Archivo de URLs: %s\n", urls_file);
    printf("- URLs disponibles: %d\n", url_count);
    printf("- Hilos concurrentes: %d\n", num_threads);
    printf("- Solicitudes por hilo: %s\n", 
           requests_per_thread > 0 ? "ilimitado" : "ilimitado");
    printf("- Duración máxima: %s\n", 
           duration_seconds > 0 ? "ilimitado" : "ilimitado");
    printf("- Directorio de logs: %s\n", log_dir);
    printf("- Total de solicitudes: %s\n", 
           (requests_per_thread > 0 ? "ilimitado" : "ilimitado"));
    printf("- URLs aleatorias: SÍ\n\n");
    
    // Mostrar las primeras 5 URLs
    printf("PRIMERAS 5 URLS A PROBAR:\n");
    for (int i = 0; i < url_count && i < 5; i++) {
        printf("  %s\n", urls[i]);
    }
    if (url_count > 5) {
        printf("  ... y %d más\n", url_count - 5);
    }
    printf("\n");
    
    // Crear directorio de logs
    create_directory(log_dir);
    
    pthread_t *threads = malloc(num_threads * sizeof(pthread_t));
    thread_data_t *thread_data = malloc(num_threads * sizeof(thread_data_t));
    
    time_t start_time = time(NULL);
    
    // Inicializar datos de cada hilo
    for (int i = 0; i < num_threads; i++) {
        thread_data[i].urls = urls;
        thread_data[i].url_count = url_count;
        thread_data[i].thread_id = i + 1;
        thread_data[i].requests_per_thread = requests_per_thread;
        thread_data[i].duration_seconds = duration_seconds;
        thread_data[i].success_count = 0;
        thread_data[i].error_count = 0;
        thread_data[i].total_time = 0.0;
        thread_data[i].active = 1;
        thread_data[i].log_dir = log_dir;  // Pasar directorio de logs
        
        int rc = pthread_create(&threads[i], NULL, perform_stress_test, &thread_data[i]);
        if (rc) {
            fprintf(stderr, "Error al crear hilo %d; código de retorno: %d\n", i, rc);
            return 1;
        }
    }
    
    printf("Iniciando prueba de estrés...\n");
    
    // Mostrar estado periódicamente
    int interval = duration_seconds > 0 ? duration_seconds / 10 : 20; // Mostrar cada 20 segundos o 1/10 del tiempo
    if (interval < 5) interval = 5; // Mínimo 5 segundos
    
    while (1) {
        sleep(interval);
        
        // Verificar si todos los hilos han terminado
        int all_inactive = 1;
        for (int i = 0; i < num_threads; i++) {
            if (thread_data[i].active) {
                all_inactive = 0;
                break;
            }
        }
        
        if (all_inactive) break;
        
        // Mostrar estado actual
        int total_success = 0;
        int total_errors = 0;
        for (int i = 0; i < num_threads; i++) {
            total_success += thread_data[i].success_count;
            total_errors += thread_data[i].error_count;
        }
        
        printf("Estado actual (después de %ld segundos): %d éxitos, %d errores\n", 
               time(NULL) - start_time, total_success, total_errors);
    }
    
    // Esperar a que todos los hilos terminen
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }
    
    time_t end_time = time(NULL);
    double elapsed_time = difftime(end_time, start_time);
    
    // Calcular estadísticas finales
    int total_requests = 0;
    int total_success = 0;
    int total_errors = 0;
    double total_time = 0.0;
    
    for (int i = 0; i < num_threads; i++) {
        total_success += thread_data[i].success_count;
        total_errors += thread_data[i].error_count;
        total_time += thread_data[i].total_time;
        total_requests += thread_data[i].success_count + thread_data[i].error_count;
    }
    
    printf("\n-----------------------------------------\n");
    printf("    RESULTADOS FINALES DE LA PRUEBA\n");
    printf("-----------------------------------------\n");
    printf("Tiempo total de prueba: %.2f segundos\n", elapsed_time);
    printf("Solicitudes totales: %d\n", total_requests);
    printf("Solicitudes exitosas: %d\n", total_success);
    printf("Errores: %d\n", total_errors);
    if (total_requests > 0) {
        printf("Tasa de éxito: %.2f%%\n", (total_success * 100.0) / total_requests);
        printf("Tasa de error: %.2f%%\n", (total_errors * 100.0) / total_requests);
        printf("Solicitudes por segundo: %.2f\n", total_requests / elapsed_time);
    }
    if (total_success > 0) {
        printf("Tiempo promedio por solicitud exitosa: %.4fs\n", total_time / total_success);
    }
    
    printf("\nRegistros detallados en: %s/\n", log_dir);
    printf("- success.log: Solicitudes exitosas\n");
    printf("- errors.log: Solicitudes con errores\n");
    
    if (total_errors > 0) {
        printf("\n⚠ Advertencia: Se detectaron %d errores durante la prueba.\n", total_errors);
        printf("Revise el archivo %s/errors.log para detalles completos.\n", log_dir);
        printf("Esto podría indicar problemas de rendimiento o estabilidad.\n");
    } else {
        printf("\n✅ ¡Prueba de estrés completada exitosamente sin errores!\n");
    }
    
    printf("\nPrueba de estrés finalizada.\n");
    
    // Liberar memoria
    for (int i = 0; i < url_count; i++) {
        free(urls[i]);
    }
    free(urls);
    free(threads);
    free(thread_data);
    
    return 0;
}