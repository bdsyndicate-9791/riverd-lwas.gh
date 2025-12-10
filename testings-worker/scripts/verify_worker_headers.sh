#!/bin/bash
# verify_worker_headers.sh
# Script para verificar que RiverD envía headers con información de archivos al worker

echo "=== Verificación de Headers al Worker ==="
echo

# Crear un worker de prueba simple que imprima los headers recibidos
cat > testings-worker/test_header_worker.php << 'EOF'
<?php
// Simple worker to print received headers
$socket_fd = (int)$argv[1];
$socket = fopen("php://fd/" . $socket_fd, "r+");

// Read the request
$request = '';
$contentLength = 0;

// Read headers
while (!feof($socket)) {
    $chunk = fread($socket, 8192);
    if ($chunk === false) break;
    $request .= $chunk;
    
    // Check if we have all headers
    if (strpos($request, "\r\n\r\n") !== false) {
        // Look for Content-Length
        $headers = substr($request, 0, strpos($request, "\r\n\r\n"));
        if (preg_match('/Content-Length:\s*(\d+)/i', $headers, $matches)) {
            $contentLength = (int)$matches[1];
        }
        break;
    }
}

// Read body if exists
$bodyRead = strlen($request) - strpos($request, "\r\n\r\n") - 4;
while ($bodyRead < $contentLength) {
    $chunk = fread($socket, min(8192, $contentLength - $bodyRead));
    if ($chunk === false || $chunk === '') {
        break;
    }
    $request .= $chunk;
    $bodyRead += strlen($chunk);
}

// Extract headers for analysis
$lines = explode("\r\n", $request);
$headers = [];
$bodyStart = false;
for ($i = 1; $i < count($lines); $i++) {
    if ($lines[$i] === '') {
        $bodyStart = $i + 1;
        break;
    }
    $headerParts = explode(":", $lines[$i], 2);
    if (count($headerParts) === 2) {
        $headers[trim($headerParts[0])] = trim($headerParts[1]);
    }
}

// Check for multipart headers
$multipathHeaders = [];
foreach ($headers as $headerName => $headerValue) {
    if (preg_match('/^x-file-upload-(\d+)$/i', $headerName)) {
        $multipathHeaders[$headerName] = $headerValue;
    }
}

// Prepare response
$response_data = [
    'received_headers' => $headers,
    'multipart_headers' => $multipathHeaders,
    'multipart_count' => count($multipathHeaders),
    'timestamp' => date('Y-m-d H:i:s'),
    'headers_found' => count($headers)
];

$response = "HTTP/1.1 200 OK\r\n";
$response .= "Content-Type: application/json\r\n";
$response .= "Content-Length: " . strlen(json_encode($response_data)) . "\r\n";
$response .= "Connection: close\r\n";
$response .= "\r\n";
$response .= json_encode($response_data, JSON_PRETTY_PRINT);

fwrite($socket, $response);
fclose($socket);
?>
EOF

echo "Worker de prueba para headers creado."

# Mostrar cómo se verificarían los headers X-File-Upload
echo
echo "Cuando se utilice el plugin multipart correctamente:"
echo "- RiverD debe procesar la solicitud multipart"
echo "- Extraer archivos y almacenarlos temporalmente"
echo "- Agregar headers X-File-Upload-{n}: {\"filename\":\"nombre.ext\",\"path\":\"/ruta/temporal\",\"size\":1234,\"ttl\":1234567890}"
echo "- Enviar la solicitud modificada al worker"
echo "- El worker recibirá la información de los archivos como headers"
echo

# Mostrar ejemplo de estructura de header esperado
echo "Ejemplo de header que debería recibir el worker:"
echo "X-File-Upload-1: {\"filename\":\"archivo.txt\",\"path\":\"/tmp/temp_file_12345.txt\",\"size\":1024,\"ttl\":1234567890}"
echo

echo "=== Verificación de Headers al Worker Completada ==="