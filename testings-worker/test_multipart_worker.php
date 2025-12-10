<?php
// test_multipart_worker.php
// Worker PHP especial para pruebas de módulo multipart

class TestMultipartWorker
{
    private $socket;
    private $socket_fd;

    public function __construct($socket_fd)
    {
        $this->socket_fd = $socket_fd;
        $this->socket = fopen("php://fd/" . $socket_fd, "r+");
        if (!$this->socket) {
            error_log("No se pudo abrir el socket con fd: $socket_fd");
            exit(1);
        }
    }

    public function run()
    {
        $request = $this->readRequest();
        if ($request === false) {
            return; // Conexión cerrada
        }

        $response = $this->processRequest($request);
        $this->sendResponse($response);
        
        // Cerrar el socket al finalizar
        fclose($this->socket);
    }

    private function readRequest()
    {
        $data = '';
        $contentLength = 0;

        // Leer la solicitud en bloques
        while (true) {
            $chunk = fread($this->socket, 8192);
            if ($chunk === false || $chunk === '') {
                break;
            }
            $data .= $chunk;

            // Verificar si ya recibimos todos los headers (fin con \r\n\r\n)
            if (strpos($data, "\r\n\r\n") !== false) {
                // Buscar Content-Length si es un POST
                $headers = substr($data, 0, strpos($data, "\r\n\r\n"));
                if (preg_match('/Content-Length:\s*(\d+)/i', $headers, $matches)) {
                    $contentLength = (int)$matches[1];
                }
                break;
            }
        }

        // Si hay cuerpo, leerlo también
        if ($contentLength > 0 && strpos($data, "\r\n\r\n") !== false) {
            $bodyRead = strlen($data) - strpos($data, "\r\n\r\n") - 4;
            while ($bodyRead < $contentLength) {
                $chunk = fread($this->socket, min(8192, $contentLength - $bodyRead));
                if ($chunk === false || $chunk === '') {
                    break;
                }
                $data .= $chunk;
                $bodyRead += strlen($chunk);
            }
        }

        return $data ?: false;
    }

    private function processRequest($request)
    {
        // Parsear la solicitud HTTP
        $lines = explode("\r\n", $request);
        $firstLine = $lines[0];
        $parts = explode(" ", $firstLine);

        $method = $parts[0] ?? 'GET';
        $uri = $parts[1] ?? '/';

        // Extraer headers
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

        $body = '';
        if ($bodyStart !== false) {
            $body = implode("\r\n", array_slice($lines, $bodyStart));
        }

        // Verificar si hay archivos temporales subidos via headers X-File-Upload-*
        $uploaded_files = [];
        $file_headers = [];
        foreach ($headers as $header_name => $header_value) {
            if (preg_match('/^x-file-upload-(\d+)$/i', $header_name, $matches)) {
                $file_info = json_decode($header_value, true);
                if ($file_info) {
                    $uploaded_files[] = $file_info;
                    $file_headers[$header_name] = $header_value;
                }
            }
        }

        // Validar cada archivo en directorio temporal
        $validation_results = [];
        foreach ($uploaded_files as $index => $file) {
            $validation_results[] = [
                'index' => $index,
                'filename' => $file['filename'] ?? 'unknown',
                'path' => $file['path'] ?? 'unknown',
                'size' => $file['size'] ?? 'unknown',
                'ttl' => $file['ttl'] ?? 'unknown',
                'exists' => isset($file['path']) && file_exists($file['path']),
                'size_on_disk' => isset($file['path']) && file_exists($file['path']) ? filesize($file['path']) : 0
            ];
        }

        // Crear respuesta detallada
        $response_data = [
            'status' => 'success',
            'message' => 'Solicitud multipart procesada correctamente',
            'method' => $method,
            'uri' => $uri,
            'timestamp' => date('Y-m-d H:i:s'),
            'headers_received' => count($headers),
            'multipart_headers_found' => count($file_headers),
            'files_info' => $uploaded_files,
            'validation_results' => $validation_results,
            'all_request_headers' => $headers,
            'server_info' => [
                'php_version' => phpversion(),
                'server_software' => 'RiverD LWAS Multipart Test Worker',
                'process_id' => getmypid()
            ]
        ];

        $response_body = json_encode($response_data, JSON_PRETTY_PRINT);
        
        return $this->buildHttpResponse($response_body, 200, 'application/json');
    }

    private function buildHttpResponse($content, $statusCode = 200, $contentType = 'application/json')
    {
        $statusText = [
            200 => 'OK',
            404 => 'Not Found',
            500 => 'Internal Server Error'
        ][$statusCode] ?? 'OK';

        $response = "HTTP/1.1 $statusCode $statusText\r\n";
        $response .= "Content-Type: $contentType\r\n";
        $response .= "Content-Length: " . strlen($content) . "\r\n";
        $response .= "Connection: close\r\n";
        $response .= "X-Worker-ID: " . getmypid() . "\r\n";
        $response .= "X-Powered-By: RiverD-LWAS-Multipart-Test-Worker\r\n";
        $response .= "\r\n";
        $response .= $content;

        return $response;
    }

    private function sendResponse($response)
    {
        $length = strlen($response);
        $sent = 0;

        while ($sent < $length) {
            $result = fwrite($this->socket, substr($response, $sent));
            if ($result === false || $result === 0) {
                break;
            }
            $sent += $result;
        }

        fflush($this->socket);
    }
}

// Verificar que se recibe el file descriptor como argumento
if ($argc < 2) {
    error_log("Error: Se requiere el file descriptor del socket como argumento");
    exit(1);
}

$socketFd = (int)$argv[1];
$worker = new TestMultipartWorker($socketFd);
$worker->run();
?>