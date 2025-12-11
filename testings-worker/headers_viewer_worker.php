<?php
// headers_viewer_worker.php
// Worker que solo muestra los headers recibidos, incluyendo información de archivos subidos

$socket_fd = (int)$argv[1];
$socket = fopen("php://fd/$socket_fd", "r+");

// Leer la solicitud completa
$request = '';
$contentLength = 0;

while (!feof($socket)) {
    $chunk = fread($socket, 8192);
    if ($chunk === false || $chunk === '') {
        break;
    }
    $request .= $chunk;
    
    // Buscar Content-Length en los headers
    if (strpos($request, "\r\n\r\n") !== false) {
        $headers_part = substr($request, 0, strpos($request, "\r\n\r\n"));
        if (preg_match('/Content-Length:\s*(\d+)/i', $headers_part, $matches)) {
            $contentLength = (int)$matches[1];
        }
        break;
    }
}

var_dump($request);
// Leer el cuerpo si existe
$bodyRead = strlen($request) - strpos($request, "\r\n\r\n") - 4;
while ($bodyRead < $contentLength && $contentLength > 0) {
    $chunk = fread($socket, min(8192, $contentLength - $bodyRead));
    if ($chunk === false || $chunk === '') break;
    $request .= $chunk;
    $bodyRead += strlen($chunk);
}

// Parsear los headers
$lines = explode("\r\n", $request);
$all_headers = [];
$body_start = false;

for ($i = 1; $i < count($lines); $i++) {
    if ($lines[$i] === '') {
        $body_start = $i + 1;
        break;
    }
    $header_parts = explode(":", $lines[$i], 2);
    if (count($header_parts) === 2) {
        $header_name = trim($header_parts[0]);
        $header_value = trim($header_parts[1]);
        $all_headers[$header_name] = $header_value;
    }
}

// Buscar headers de archivos subidos
$multipath_headers = [];
foreach ($all_headers as $header_name => $header_value) {
    if (preg_match('/^x-file-upload-\d+$/i', $header_name)) {
        $multipath_headers[$header_name] = $header_value;
    }
}

// Crear respuesta con información de headers
$response_data = [
    'message' => 'Headers recibidos por el worker',
    'all_headers_count' => count($all_headers),
    'multipart_headers_count' => count($multipath_headers),
    'all_headers' => $all_headers,
    'multipart_headers' => $multipath_headers,
    'timestamp' => date('Y-m-d H:i:s'),
    'processing_status' => 'headers_visualized'
];

$response_json = json_encode($response_data, JSON_PRETTY_PRINT);

$response = "HTTP/1.1 200 OK\r\n";
$response .= "Content-Type: application/json\r\n";
$response .= "Content-Length: " . strlen($response_json) . "\r\n";
$response .= "Connection: close\r\n";
$response .= "\r\n";
$response .= $response_json;

fwrite($socket, $response);
fclose($socket);
?>
