#ifndef HTTP2_PLUGIN_H
#define HTTP2_PLUGIN_H

#include "plugin_interface.h"

// Constantes de HTTP/2
#define HTTP2_CONNECTION_PREFACE "PRI * HTTP/2.0\r\n\r\nSM\r\n\r\n"
#define HTTP2_CONNECTION_PREFACE_LEN 24

// Tipos de frames HTTP/2
typedef enum {
    HTTP2_FRAME_DATA = 0,
    HTTP2_FRAME_HEADERS = 1,
    HTTP2_FRAME_PRIORITY = 2,
    HTTP2_FRAME_RST_STREAM = 3,
    HTTP2_FRAME_SETTINGS = 4,
    HTTP2_FRAME_PUSH_PROMISE = 5,
    HTTP2_FRAME_PING = 6,
    HTTP2_FRAME_GOAWAY = 7,
    HTTP2_FRAME_WINDOW_UPDATE = 8,
    HTTP2_FRAME_CONTINUATION = 9
} http2_frame_type_t;

// Flags para frames HTTP/2
#define HTTP2_FLAG_END_STREAM    0x1
#define HTTP2_FLAG_ACK           0x1  // For SETTINGS frames
#define HTTP2_FLAG_END_HEADERS   0x4
#define HTTP2_FLAG_PADDED        0x8
#define HTTP2_FLAG_PRIORITY      0x20

// Estructura del header de frame HTTP/2
typedef struct {
    unsigned int length : 24;
    unsigned char type;
    unsigned char flags;
    unsigned int stream_id : 31;
} http2_frame_header_t;

// Estructura para frame SETTINGS
typedef struct {
    unsigned short identifier;
    unsigned int value;
} http2_settings_param_t;

// Estructura para frame HEADERS
typedef struct {
    int pad_length;
    unsigned int stream_dependency : 31;
    unsigned char exclusive : 1;
    unsigned short weight;
    size_t header_block_fragment_len;
    unsigned char* header_block_fragment;
} http2_headers_frame_t;

// Estructura para frame DATA
typedef struct {
    int pad_length;
    size_t data_len;
    unsigned char* data;
} http2_data_frame_t;

// Estructura para frame GOAWAY
typedef struct {
    unsigned int last_stream_id;
    unsigned int error_code;
    size_t additional_debug_data_len;
    unsigned char* additional_debug_data;
} http2_goaway_frame_t;

// Estructura para frame SETTINGS
typedef struct {
    size_t settings_params_count;
    http2_settings_param_t* settings_params;
} http2_settings_frame_t;

// Estructura para representar un stream HTTP/2
typedef struct {
    unsigned int stream_id;
    int state;  // IDLE, RESERVED_LOCAL, RESERVED_REMOTE, OPEN, HALF_CLOSED_LOCAL, HALF_CLOSED_REMOTE, CLOSED
    size_t window_size;
    void* request_data;
} http2_stream_t;

// Estructura para representar una conexión HTTP/2
typedef struct {
    int socket_fd;
    unsigned int last_stream_id;
    size_t max_concurrent_streams;
    size_t initial_window_size;
    size_t max_frame_size;
    http2_stream_t* streams;
    size_t stream_count;
    size_t stream_capacity;
} http2_connection_t;

// Interfaz específica del plugin de HTTP/2
typedef struct {
    // Funciones para parsear frames HTTP/2
    int (*parse_frame)(const char* data, size_t len, http2_frame_header_t* header);
    int (*parse_settings_frame)(const unsigned char* payload, size_t len, http2_settings_frame_t* settings);
    int (*parse_headers_frame)(const unsigned char* payload, size_t len, const http2_frame_header_t* header, http2_headers_frame_t* hframe);
    int (*parse_data_frame)(const unsigned char* payload, size_t len, const http2_frame_header_t* header, http2_data_frame_t* dframe);
    // Funciones para manejar conexiones HTTP/2
    int (*handle_connection)(int socket_fd);
    int (*initialize_connection)(int socket_fd, http2_connection_t** conn);
    int (*cleanup_connection)(http2_connection_t* conn);
    // Funciones para procesar frames específicos
    int (*handle_settings_frame)(http2_connection_t* conn, const http2_frame_header_t* header, http2_settings_frame_t* settings);
    int (*handle_headers_frame)(http2_connection_t* conn, const http2_frame_header_t* header, http2_headers_frame_t* hframe);
    int (*handle_data_frame)(http2_connection_t* conn, const http2_frame_header_t* header, http2_data_frame_t* dframe);
    int (*handle_ping_frame)(http2_connection_t* conn, const http2_frame_header_t* header);
    // Funciones para enviar frames HTTP/2
    int (*send_frame)(int socket_fd, http2_frame_type_t type, unsigned char flags, unsigned int stream_id, const unsigned char* payload, size_t payload_len);
    // Funciones para procesar requests HTTP/2
    int (*process_request)(const void* request, void** response);
} http2_plugin_interface_t;

// Declaración de la interfaz pública del plugin
extern plugin_interface_t http2_plugin;

// Funciones de inicialización del plugin
int http2_plugin_init(void* config);
int http2_plugin_process_request(void* request_data, void** response_data);
int http2_plugin_cleanup(void);
void* http2_plugin_get_interface(const char* interface_name);

// Funciones auxiliares públicas
int send_http2_settings_frame(int socket_fd);
int send_http2_settings_ack_frame(int socket_fd);
int send_http2_headers_frame(int socket_fd, unsigned int stream_id, const unsigned char* header_block, size_t header_len);
int send_http2_data_frame(int socket_fd, unsigned int stream_id, const unsigned char* data, size_t data_len);

// Función para registrar el plugin
int register_http2_plugin(server_interface_t* server_iface);

#endif