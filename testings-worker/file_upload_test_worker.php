<?php
// file_upload_test_worker.php
// Worker para probar que los archivos se pueden subir y procesar correctamente

$socket_fd = (int)$argv[1];
$socket = fopen("php://fd/$socket_fd", "r+");

// Leer la solicitud completa
$request = '';
$content_length = 0;
$headers_parsed = false;

while (!feof($socket)) {
    $chunk = fread($socket, 8192);
    if ($chunk === false || $chunk === '') {
        break;
    }
    $request .= $chunk;
    
    // Una vez que tengamos los headers, buscar Content-Length
    if (!$headers_parsed && strpos($request, "\r\n\r\n") !== false) {
        $headers_end = strpos($request, "\r\n\r\n");
        $headers = substr($request, 0, $headers_end);
        
        // Buscar Content-Length en los headers
        if (preg_match('/Content-Length:\s*(\d+)/i', $headers, $matches)) {
            $content_length = (int)$matches[1];
        }
        $headers_parsed = true;
    }
    
    // Si ya tenemos todos los headers y el cuerpo completo
    if ($headers_parsed) {
        $body_start = strpos($request, "\r\n\r\n") + 4;
        $current_body_length = strlen($request) - $body_start;
        
        if ($current_body_length >= $content_length) {
            break; // Tenemos todo
        }
    }
}

// Extraer la línea de solicitud y headers
$request_lines = explode("\r\n", $request);
$request_line = $request_lines[0];
list($method, $uri, $version) = explode(" ", $request_line);

// Extraer headers
$headers = [];
$body_start_idx = -1;
for ($i = 1; $i < count($request_lines); $i++) {
    if ($request_lines[$i] === '') {
        $body_start_idx = $i + 1;
        break;
    }
    $colon_pos = strpos($request_lines[$i], ':');
    if ($colon_pos !== false) {
        $header_name = strtolower(trim(substr($request_lines[$i], 0, $colon_pos)));
        $header_value = trim(substr($request_lines[$i], $colon_pos + 1));
        $headers[$header_name] = $header_value;
    }
}

// Extraer cuerpo si existe
$body = '';
if ($body_start_idx !== -1) {
    $body = implode("\r\n", array_slice($request_lines, $body_start_idx));
}

// Buscar información de archivos subidos (headers X-File-Upload-*)
$uploaded_files = [];
foreach ($headers as $name => $value) {
    if (preg_match('/^x-file-upload-(\d+)$/', $name, $matches)) {
        $file_info = json_decode($value, true);
        if ($file_info) {
            $uploaded_files[] = $file_info;
        }
    }
}

// Preparar respuesta
$result = [
    'status' => 'success',
    'method' => $method,
    'uri' => $uri,
    'headers_received' => count($headers),
    'uploaded_files_count' => count($uploaded_files),
    'uploaded_files' => $uploaded_files,
    'has_body' => !empty($body),
    'body_length' => strlen($body),
    'timestamp' => date('Y-m-d H:i:s'),
    'server_info' => [
        'software' => 'RiverD LWAS File Upload Test Worker',
        'php_version' => phpversion()
    ]
];

// Verificar si hay archivos temporales reales
foreach ($uploaded_files as $idx => $file) {
    if (isset($file['path']) && file_exists($file['path'])) {
        $result['uploaded_files'][$idx]['file_exists'] = true;
        $result['uploaded_files'][$idx]['file_size'] = filesize($file['path']);
        $result['uploaded_files'][$idx]['file_content_preview'] = substr(file_get_contents($file['path']), 0, 100);
    } else {
        $result['uploaded_files'][$idx]['file_exists'] = false;
    }
}

$response_body = json_encode($result, JSON_PRETTY_PRINT);

$response = "HTTP/1.1 200 OK\r\n";
$response .= "Content-Type: application/json\r\n";
$response .= "Content-Length: " . strlen($response_body) . "\r\n";
$response .= "Connection: close\r\n";
$response .= "\r\n";
$response .= $response_body;

fwrite($socket, $response);
fclose($socket);
?>