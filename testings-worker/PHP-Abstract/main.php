<?php
/**
 * Worker principal para RiverD LWAS - PHP Abstraction Layer
 * 
 * Este worker lee el archivo main.json para obtener el script PHP a ejecutar,
 * recrea las variables globales PHP ($_POST, $_GET, $_REQUEST, $_FILES, etc.)
 * y ejecuta el script destino con esas variables disponibles
 */

// Recibir el descriptor de socket del worker (desde RiverD via argumentos)
$socket_fd = $argv[1] ?? false;

if (!$socket_fd) {
    fwrite(STDERR, "Error: No se proporcionó descriptor de socket\n");
    exit(1);
}

// Abrir socket directamente desde el descriptor de archivo
$socket = fopen("php://fd/$socket_fd", "r+");

if (!$socket) {
    fwrite(STDERR, "Error: No se pudo abrir el socket\n");
    exit(1);
}

// Leer el archivo de configuración para obtener el script a ejecutar
$config_file = __DIR__ . '/main.json';
if (!file_exists($config_file)) {
    fwrite(STDERR, "Error: No se encontró el archivo de configuración: $config_file\n");
    fclose($socket);
    exit(1);
}

$config_content = file_get_contents($config_file);
if ($config_content === false) {
    fwrite(STDERR, "Error: No se pudo leer el archivo de configuración: $config_file\n");
    fclose($socket);
    exit(1);
}

$config = json_decode($config_content, true);
if (!$config || !isset($config['program'])) {
    fwrite(STDERR, "Error: Configuración inválida en $config_file\n");
    fclose($socket);
    exit(1);
}

$target_script = $config['program'];

// Verificar que el archivo de script exista
if (!file_exists($target_script)) {
    fwrite(STDERR, "Error: No se encontró el script destino: $target_script\n");
    fclose($socket);
    exit(1);
}

// Leer la solicitud completa desde el socket
$request_data = '';
$buffer_size = 8192;
$read_limit = 10 * 1024 * 1024; // 10MB máximo
$bytes_read = 0;

while ($bytes_read < $read_limit) {
    $chunk = fread($socket, $buffer_size);
    if ($chunk === false || strlen($chunk) === 0) {
        break;
    }

    $request_data .= $chunk;
    $bytes_read += strlen($chunk);

    // Si ya tenemos los headers (separados por \r\n\r\n), verificar si es suficiente
    if (strpos($request_data, "\r\n\r\n") !== false) {
        // Leer cualquier dato restante que pueda haber
        stream_set_blocking($socket, false);
        do {
            $remaining_chunk = fread($socket, $buffer_size);
            if ($remaining_chunk !== false && strlen($remaining_chunk) > 0) {
                $request_data .= $remaining_chunk;
                $bytes_read += strlen($remaining_chunk);
            }
        } while ($remaining_chunk !== false && strlen($remaining_chunk) > 0);
        stream_set_blocking($socket, true);
        break;
    }
}

// Separar headers del body
$parts = explode("\r\n\r\n", $request_data, 2);
$header_section = $parts[0];
$body_content = isset($parts[1]) ? $parts[1] : '';

// Parsear headers
$headers = [];
$header_lines = explode("\r\n", $header_section);
foreach ($header_lines as $line) {
    // Ignorar la primera línea de solicitud (ej. "POST /upload HTTP/1.1")
    if (strpos($line, ':') !== false) {
        $pos = strpos($line, ':');
        $key = trim(substr($line, 0, $pos));
        $value = trim(substr($line, $pos + 1));
        $headers[$key] = $value;
    }
}

// Inicializar variables globales
$_GET = [];
$_POST = [];
$_REQUEST = [];
$_FILES = [];

// Extraer method, URI, and HTTP version from first line
$first_line = explode("\r\n", $header_section)[0];
preg_match('/^(GET|POST|PUT|DELETE|PATCH|HEAD|OPTIONS)\s+(.*?)\s+HTTP\/[\d\.]+$/', $first_line, $matches);
$method = $matches[1] ?? 'GET';
$full_uri = $matches[2] ?? '';

// Parse query string from URI
$parsed_url = parse_url($full_uri);
$query_string = $parsed_url['query'] ?? '';

if ($query_string) {
    parse_str($query_string, $_GET);
}

// Procesar $_POST y $_FILES basado en Content-Type
$content_type = $headers['Content-Type'] ?? $headers['content-type'] ?? '';

if (stripos($content_type, 'application/x-www-form-urlencoded') !== false) {
    // Datos codificados como formulario
    parse_str($body_content, $_POST);
} elseif (stripos($content_type, 'multipart/form-data') !== false) {
    // Solicitud multipart/form-data
    // Procesar los headers X-File-Upload-* inyectados por el plugin multipart
    foreach ($headers as $header_name => $header_value) {
        if (preg_match('/^X-File-Upload-(\d+)$/', $header_name, $matches)) {
            $file_info = json_decode($header_value, true);
            if ($file_info) {
                $field_name = $file_info['field_name'] ?? 'file'; // Asumimos nombre de campo genérico
                
                // Crear estructura de $_FILES
                $_FILES[$field_name] = [
                    'name' => $file_info['filename'] ?? '',
                    'type' => $file_info['content_type'] ?? 'application/octet-stream',
                    'size' => $file_info['size'] ?? 0,
                    'tmp_name' => $file_info['path'] ?? '',
                    'error' => $file_info['exists'] ?? file_exists($file_info['path']) ? UPLOAD_ERR_OK : UPLOAD_ERR_CANT_WRITE
                ];
            }
        }
    }
} elseif (stripos($content_type, 'application/json') !== false) {
    // Datos JSON
    $json_data = json_decode($body_content, true);
    if ($json_data) {
        $_POST = $json_data;
    }
}

// Combinar $_GET y $_POST en $_REQUEST
$_REQUEST = array_merge($_GET, $_POST);

// Crear $_SERVER con información de la solicitud
$_SERVER = [
    'REQUEST_METHOD' => $method,
    'REQUEST_URI' => $full_uri,
    'QUERY_STRING' => $query_string,
    'CONTENT_TYPE' => $content_type,
    'CONTENT_LENGTH' => $headers['Content-Length'] ?? strlen($body_content),
    'HTTP_HOST' => $headers['Host'] ?? '',
    'HTTP_USER_AGENT' => $headers['User-Agent'] ?? $headers['User-agent'] ?? '',
    'HTTP_ACCEPT' => $headers['Accept'] ?? '*/*',
    'REMOTE_ADDR' => '127.0.0.1', // RiverD lo sabe pero no lo pasa directamente
    'SERVER_PROTOCOL' => 'HTTP/1.1',
    'SERVER_SOFTWARE' => 'RiverD LWAS',
    'GATEWAY_INTERFACE' => 'CGI/1.1'
];

// Agregar todos los headers HTTP como variables $_SERVER
foreach ($headers as $header_name => $header_value) {
    $server_key = 'HTTP_' . strtoupper(str_replace('-', '_', $header_name));
    $_SERVER[$server_key] = $header_value;
}

// Capturar la salida del script destino
ob_start(); // Iniciar buffer de salida para capturar el stdout
try {
    // Incluir el script destino con las variables globales ya definidas
    include($target_script);
} catch (Exception $e) {
    fwrite(STDERR, "Error ejecutando script {$target_script}: " . $e->getMessage() . "\n");
}
$output = ob_get_clean(); // Obtener la salida capturada

// Crear respuesta HTTP con la salida del script
$response = "HTTP/1.1 200 OK\r\n";
$response .= "Content-Type: text/html\r\n";
$response .= "Connection: close\r\n";
$response .= "Content-Length: " . strlen($output) . "\r\n";
$response .= "\r\n";
$response .= $output;

// Enviar respuesta al servidor a través del socket
fwrite($socket, $response);
fflush($socket);

// Cerrar socket
fclose($socket);
?>