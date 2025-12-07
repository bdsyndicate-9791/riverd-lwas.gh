#!/usr/bin/env php
<?php
// worker_upload_simple.php - Worker simple para probar subida de archivos

$socket_fd = $argv[1] ?? null;
if ($socket_fd === null) {
    exit(1);
}

$socket = fopen("php://fd/$socket_fd", "r+");
if (!$socket) {
    exit(1);
}

// Leer la solicitud completa
$request = '';
$header_end = false;
$body = '';

while (!feof($socket)) {
    $chunk = fread($socket, 8192);
    if ($chunk === false) {
        break;
    }
    $request .= $chunk;
    
    // Buscar el final de los headers
    if (!$header_end && strpos($request, "\r\n\r\n") !== false) {
        $header_end = true;
        list($headers_str, $body) = explode("\r\n\r\n", $request, 2);
        
        // Parsear headers
        $headers = [];
        $header_lines = explode("\r\n", $headers_str);
        $request_line = array_shift($header_lines);
        
        foreach ($header_lines as $line) {
            if (strpos($line, ':') !== false) {
                list($key, $value) = explode(':', $line, 2);
                $headers[trim($key)] = trim($value);
            }
        }
        
        // Verificar Content-Length para leer el resto del body si es necesario
        if (isset($headers['Content-Length'])) {
            $expected_length = (int)$headers['Content-Length'];
            $current_body_length = strlen($body);
            
            while ($current_body_length < $expected_length) {
                $remaining = $expected_length - $current_body_length;
                $to_read = min(8192, $remaining);
                $chunk = fread($socket, $to_read);
                if ($chunk === false) break;
                $body .= $chunk;
                $current_body_length = strlen($body);
            }
        }
        
        $request = $headers_str . "\r\n\r\n" . $body;
        break;
    }
    
    // Evitar bucles infinitos
    if (strlen($request) > 20 * 1024 * 1024) { // 20MB límite
        break;
    }
}

// Procesar la solicitud
$lines = explode("\r\n", $request);
$request_line = $lines[0];
preg_match('/^(\w+)\s+(.+)\s+HTTP\/\d\.\d$/', $request_line, $request_parts);
$method = $request_parts[1] ?? 'GET';
$uri = $request_parts[2] ?? '/';

// Separar headers y body
if (strpos($request, "\r\n\r\n") !== false) {
    list($headers_str, $body) = explode("\r\n\r\n", $request, 2);
    $header_lines = explode("\r\n", $headers_str);
    array_shift($header_lines); // remover la línea de solicitud
    
    $headers = [];
    foreach ($header_lines as $line) {
        if (strpos($line, ':') !== false) {
            list($key, $value) = explode(':', $line, 2);
            $headers[trim($key)] = trim($value);
        }
    }
} else {
    $headers = [];
    $body = $request;
}

// Determinar tipo de contenido de la respuesta
$content_type = 'text/plain';
$response_body = '';

if ($uri === '/upload' && $method === 'POST') {
    $content_type_header = $headers['Content-Type'] ?? $headers['content-type'] ?? '';
    
    if (strpos($content_type_header, 'multipart/form-data') !== false) {
        // Contar archivos en la solicitud multipart
        $boundary = '';
        if (preg_match('/boundary=(.+)$/', $content_type_header, $matches)) {
            $boundary = trim($matches[1], '"');
        }
        
        if ($boundary) {
            $parts = explode("--$boundary", $body);
            $file_count = 0;
            $total_size = 0;
            
            foreach ($parts as $part) {
                $part = trim($part);
                if (empty($part) || $part === '--') continue;
                
                if (strpos($part, "\r\n\r\n") !== false) {
                    list($part_headers, $part_content) = explode("\r\n\r\n", $part, 2);
                    $part_content = rtrim($part_content, "\r\n"); // Quitar CRLF final
                    
                    if (preg_match('/filename="([^"]+)"/i', $part_headers)) {
                        $file_count++;
                        $total_size += strlen($part_content);
                    }
                }
            }
            
            $response_body = "Upload procesado\n";
            $response_body .= "Archivos recibidos: $file_count\n";
            $response_body .= "Tamaño total: $total_size bytes\n";
            $response_body .= "Content-Type: $content_type_header\n";
            $response_body .= "Boundary: $boundary\n";
        } else {
            $response_body = "Upload recibido, pero no se encontró boundary\n";
            $response_body .= "Content-Type: $content_type_header\n";
        }
    } else {
        $response_body = "Upload recibido (no multipart)\n";
        $response_body .= "Method: $method\n";
        $response_body .= "URI: $uri\n";
        $response_body .= "Content-Type: $content_type_header\n";
        $response_body .= "Body length: " . strlen($body) . " bytes\n";
    }
} elseif ($uri === '/test') {
    $response_body = "Worker de prueba activo\n";
    $response_body .= "Method: $method\n";
    $response_body .= "URI: $uri\n";
    $response_body .= "Content-Length: " . ($headers['Content-Length'] ?? 'N/A') . "\n";
} else {
    $response_body = "Bienvenido al worker de prueba\n";
    $response_body .= "Method: $method\n";
    $response_body .= "URI: $uri\n";
    $response_body .= "Headers: " . count($headers) . "\n";
}

// Enviar respuesta HTTP
$http_response = "HTTP/1.1 200 OK\r\n";
$http_response .= "Content-Type: $content_type\r\n";
$http_response .= "Content-Length: " . strlen($response_body) . "\r\n";
$http_response .= "Connection: close\r\n";
$http_response .= "\r\n";
$http_response .= $response_body;

fwrite($socket, $http_response);
fclose($socket);
?>