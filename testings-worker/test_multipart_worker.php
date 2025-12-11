<?php
// Worker multipart para riverd - Comunicación mediante socket
// Mostrar todos los headers recibidos

// Recibir el descriptor de socket del worker (paso del socket de riverd)
$socket_fd = $argv[1] ?? false;

if (!$socket_fd) {
    // Si no se proporciona descriptor de socket, es un error
    fwrite(STDERR, "Error: No se proporcionó descriptor de socket\n");
    exit(1);
}

// Crear recurso de socket a partir del descriptor de archivo
$socket = fopen("php://fd/$socket_fd", "r+");

if (!$socket) {
    fwrite(STDERR, "Error: No se pudo abrir el socket\n");
    exit(1);
}

// Leer la solicitud desde el socket
$request_data = '';
$buffer_size = 8192; // 8KB

// Leer hasta que no haya más datos o se alcance un límite razonable
$read_limit = 10 * 1024 * 1024; // 10MB límite
$bytes_read = 0;

while ($bytes_read < $read_limit) {
    $chunk = fread($socket, $buffer_size);
    if ($chunk === false || strlen($chunk) === 0) {
        break;
    }

    $request_data .= $chunk;
    $bytes_read += strlen($chunk);

    // Si ya leímos los headers (separados por \r\n\r\n), verificamos si es suficiente
    if (strpos($request_data, "\r\n\r\n") !== false) {
        break; // Asumimos que la solicitud se ha leído completamente
    }
}

// Parsear los headers de la solicitud
$headers = [];
$body = '';

// Separar headers del body
$parts = explode("\r\n\r\n", $request_data, 2);
if (count($parts) == 2) {
    $headerSection = $parts[0];
    $body = $parts[1];

    // Parsear los headers
    $headerLines = explode("\r\n", $headerSection);
    foreach ($headerLines as $line) {
        // Ignorar la primera línea de solicitud (ej. "POST /upload HTTP/1.1")
        if (strpos($line, ':') !== false) {
            $pos = strpos($line, ':');
            $key = trim(substr($line, 0, $pos));
            $value = trim(substr($line, $pos + 1));
            $headers[$key] = $value;
        }
    }
} else {
    // Si no hay separación de headers y body, todo es header (puede ser solo headers)
    $headerSection = $parts[0];
    $headerLines = explode("\r\n", $headerSection);
    foreach ($headerLines as $line) {
        // Ignorar la primera línea de solicitud
        if (strpos($line, ':') !== false) {
            $pos = strpos($line, ':');
            $key = trim(substr($line, 0, $pos));
            $value = trim(substr($line, $pos + 1));
            $headers[$key] = $value;
        }
    }
}

// Mostrar todos los headers recibidos
$allHeaders = [];
foreach ($headers as $headerName => $headerValue) {
    $allHeaders[$headerName] = $headerValue;
}

// Buscar información de archivos subidos en los headers
$uploadedFiles = [];
foreach ($headers as $headerName => $headerValue) {
    if (preg_match('/^X-File-Upload-(\d+)$/', $headerName, $matches)) {
        $fileNumber = $matches[1];
        $fileInfo = json_decode($headerValue, true);
        if ($fileInfo && is_array($fileInfo)) {
            $uploadedFiles['file_' . $fileNumber] = $fileInfo;

            // Verificar si el archivo existe
            if (isset($fileInfo['path'])) {
                $fileInfo['exists'] = file_exists($fileInfo['path']);
                $uploadedFiles['file_' . $fileNumber] = $fileInfo;
            }
        }
    }
}

// Crear respuesta HTTP
$response = "HTTP/1.1 200 OK\r\n";
$response .= "Content-Type: application/json\r\n";
$response .= "Connection: close\r\n";
$response .= "\r\n";

$response .= json_encode([
    'status' => 'success',
    'message' => 'Worker recibió solicitud multipart correctamente',
    'received_headers_count' => count($headers),
    'all_received_headers' => $allHeaders,  // Mostrar todos los headers recibidos
    'uploaded_files' => $uploadedFiles,
    'has_uploaded_files' => !empty($uploadedFiles),
    'body_length' => strlen($body),
    'total_request_size' => strlen($request_data)
], JSON_PRETTY_PRINT);

// Enviar la respuesta de vuelta al servidor a través del socket
fwrite($socket, $response);
fflush($socket);

// Cerrar el socket
fclose($socket);
?>