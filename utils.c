#include "utils.h"

// Variables globales
app_server_t g_server;
volatile sig_atomic_t g_running = 1;
char g_worker_path[MAX_PATH_LENGTH] = "simple_php_worker.php";
int g_configured_port = DEFAULT_PORT;
int g_configured_num_workers = -1;  // -1 indica que no se ha configurado aún, se usará auto (núcleos del sistema)
char g_binary_path[MAX_PATH_LENGTH] = "/usr/bin/php";
char g_binary_flags[MAX_PATH_LENGTH] = "";
char g_config_file_path[MAX_PATH_LENGTH] = "server_config.ini";
char g_supported_http_versions[256] = "1.1";
int g_http_keep_alive = 1;
int g_max_requests_per_connection = 100;

// Variables globales para límites de archivos
size_t g_max_file_size = 10 * 1024 * 1024;  // 10MB por defecto
int g_max_files_per_request = 10;           // 10 archivos por defecto
char g_allowed_file_types[MAX_FILE_TYPES_LENGTH] = "";  // Todos los tipos permitidos por defecto
int g_validate_mime_types = 0;              // No validar tipos MIME por defecto

void signal_handler(int sig) {
    printf("Señal recibida, apagando servidor...\n");
    g_running = 0;
    (void)sig;  // Evitar warning de parámetro no usado
}

int setup_signal_handlers() {
    struct sigaction sa;
    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    int result = sigaction(SIGINT, &sa, NULL) ||
                 sigaction(SIGTERM, &sa, NULL);

    // Manejar SIGPIPE para evitar que el servidor se caiga cuando un worker cierra la conexión inesperadamente
    struct sigaction sa_pipe;
    sa_pipe.sa_handler = SIG_IGN;  // Ignorar SIGPIPE
    sigemptyset(&sa_pipe.sa_mask);
    sa_pipe.sa_flags = 0;
    result = result || sigaction(SIGPIPE, &sa_pipe, NULL);

    return result;
}

// Función para verificar que una ruta no contenga secuencias de traversal
int is_safe_path(const char* path) {
    if (strstr(path, "../") || strstr(path, "..\\") ||
        strstr(path, "/..") || strstr(path, "\\..") ||
        strstr(path, "/./") || strstr(path, "\\.\\")) {
        return 0;  // Insegura
    }
    return 1;  // Segura
}

// Función para obtener el número de núcleos del sistema
int get_system_cores() {
    int nprocs = sysconf(_SC_NPROCESSORS_ONLN);
    if (nprocs <= 0) {
        printf("Advertencia: No se pudo obtener el número de núcleos, usando 1\n");
        return 1;
    }
    return nprocs;
}