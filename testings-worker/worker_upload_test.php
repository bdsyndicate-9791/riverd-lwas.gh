#!/usr/bin/env php
<?php
// worker_upload_test.php - Worker para probar subida de archivos con RiverD

// Conectar al socket del worker (el primer argumento es el file descriptor)
$socket_fd = $argv[1] ?? null;
if ($socket_fd === null) {
    error_log("Error: No se proporcionó el file descriptor del socket");
    exit(1);
}

// Abrir el socket para leer y escribir
$socket = fopen("php://fd/$socket_fd", "r+");

if (!$socket) {
    error_log("Error: No se pudo abrir el socket con fd $socket_fd");
    exit(1);
}

// Leer la solicitud HTTP completa desde el socket
$input = '';
while (!feof($socket)) {
    $chunk = fread($socket, 8192);
    if ($chunk === false) {
        break;
    }
    $input .= $chunk;
    
    // Si ya tenemos los headers (indicado por \r\n\r\n), verificar si necesitamos más
    if (strpos($input, "\r\n\r\n") !== false) {
        // Para solicitudes POST con cuerpo, necesitamos asegurarnos de leerlo completamente
        $header_end_pos = strpos($input, "\r\n\r\n") + 4;
        $headers = substr($input, 0, $header_end_pos);
        
        // Extraer Content-Length para saber cuántos bytes del cuerpo leer
        if (preg_match('/Content-Length:\s*(\d+)/i', $headers, $matches)) {
            $content_length = (int)$matches[1];
            $body_length = strlen($input) - $header_end_pos;
            
            if ($body_length >= $content_length) {
                break; // Hemos leído toda la solicitud
            }
        } else {
            // Si no hay Content-Length, asumimos que es una solicitud simple
            break;
        }
    }
}

// Parsear la solicitud HTTP
$lines = explode("\r\n", $input);
$request_line = $lines[0];
preg_match('/^(\w+)\s+(.+)\s+HTTP\/\d\.\d$/', $request_line, $request_parts);
$method = $request_parts[1] ?? 'GET';
$uri = $request_parts[2] ?? '/';

// Separar headers del resto
$headers = [];
$body = '';
$headers_done = false;

for ($i = 1; $i < count($lines); $i++) {
    if ($lines[$i] === '') {
        $headers_done = true;
        continue;
    }
    
    if (!$headers_done) {
        if (strpos($lines[$i], ':') !== false) {
            list($key, $value) = explode(':', $lines[$i], 2);
            $headers[trim($key)] = trim($value);
        }
    } else {
        $body .= $lines[$i];
        if ($i < count($lines) - 1) {
            $body .= "\r\n";
        }
    }
}

// Procesar la solicitud según la URI
$response_body = '';
$content_type = 'text/plain';

if ($uri === '/upload' && $method === 'POST') {
    // Verificar si es una solicitud multipart
    $content_type_header = $headers['Content-Type'] ?? $headers['content-type'] ?? '';
    
    if (strpos($content_type_header, 'multipart/form-data') !== false) {
        // Parsear la solicitud multipart
        $boundary = '';
        if (preg_match('/boundary=(.+)$/', $content_type_header, $matches)) {
            $boundary = trim($matches[1], '"');
        }
        
        if ($boundary) {
            // Separar la solicitud por el boundary
            $parts = explode("--$boundary", $body);
            $uploaded_files = [];
            
            foreach ($parts as $part) {
                $part = trim($part);
                if (empty($part) || $part === '--') {
                    continue;
                }
                
                // Dividir headers del contenido
                $part_parts = explode("\r\n\r\n", $part, 2);
                if (count($part_parts) < 2) {
                    continue;
                }
                
                $part_headers = $part_parts[0];
                $part_content = $part_parts[1] ?? '';
                
                // Extraer el nombre del campo y nombre de archivo
                $field_name = '';
                $filename = '';
                
                if (preg_match('/Content-Disposition:.*name="([^"]+)' . (strpos($part_headers, 'filename=') ? '"; filename="([^"]+)' : '') . '"/s', $part_headers, $disp_matches)) {
                    $field_name = $disp_matches[1] ?? '';
                    $filename = $disp_matches[2] ?? '';
                }
                
                if ($filename) {
                    // Es un archivo subido
                    $file_info = [
                        'name' => $field_name,
                        'filename' => $filename,
                        'size' => strlen($part_content),
                        'content' => $part_content
                    ];
                    $uploaded_files[] = $file_info;
                }
            }
            
            // Preparar respuesta
            $response_body = "Upload procesado exitosamente\n";
            $response_body .= "Archivos recibidos: " . count($uploaded_files) . "\n\n";
            
            foreach ($uploaded_files as $i => $file) {
                $response_body .= "Archivo " . ($i + 1) . ":\n";
                $response_body .= "  Nombre de campo: " . $file['name'] . "\n";
                $response_body .= "  Nombre de archivo: " . $file['filename'] . "\n";
                $response_body .= "  Tamaño: " . $file['size'] . " bytes\n";
                $response_body .= "  Contenido (primeros 50 chars): " . substr($file['content'], 0, 50) . "...\n\n";
            }
        } else {
            $response_body = "Error: No se encontró boundary para multipart\n";
        }
    } else {
        $response_body = "Solicitud recibida en /upload (no multipart)\n";
        $response_body .= "Método: $method\n";
        $response_body .= "URI: $uri\n";
        $response_body .= "Content-Type: $content_type_header\n";
        $response_body .= "Body length: " . strlen($body) . " bytes\n";
    }
    
    $content_type = 'text/plain';
} elseif ($uri === '/status') {
    $response_body = "Worker de prueba activo\n";
    $response_body .= "Método: $method\n";
    $response_body .= "URI: $uri\n";
    $content_type = 'text/plain';
} else {
    // Página principal
    $response_body = "Worker de prueba para RiverD\n";
    $response_body .= "Método: $method\n";
    $response_body .= "URI: $uri\n";
    $response_body .= "Headers procesados: " . count($headers) . "\n";
    $content_type = 'text/plain';
}

// Preparar la respuesta HTTP
$http_response = "HTTP/1.1 200 OK\r\n";
$http_response .= "Content-Type: $content_type\r\n";
$http_response .= "Content-Length: " . strlen($response_body) . "\r\n";
$http_response .= "Connection: close\r\n";
$http_response .= "\r\n";
$http_response .= $response_body;

// Enviar la respuesta
fwrite($socket, $http_response);
fclose($socket);
?>