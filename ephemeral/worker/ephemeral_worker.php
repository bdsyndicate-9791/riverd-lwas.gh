<?php
/**
 * Worker efímero para phpwkd
 * Despliega una página de ejemplo
 */

class EphemeralWorker
{
    private $socket;
    private $estado;

    public function __construct($socketFd)
    {
        $this->socket = fopen("php://fd/" . $socketFd, "r+");
        if (!$this->socket) {
            throw new Exception("No se pudo abrir el socket");
        }

        $this->estado = [
            'contador_peticiones' => 0,
            'inicio' => time(),
            'ultima_peticion' => null
        ];
    }

    public function run()
    {
//        while (true) {
            $request = $this->readRequest();
            if ($request === false) {
    //            break; // Conexión cerrada
            }

            $this->estado['contador_peticiones']++;
            $this->estado['ultima_peticion'] = time();

            $response = $this->processRequest($request);
            $this->sendResponse($response);
  //      }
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

        // Procesar diferentes rutas
        switch ($uri) {
            case '/':
            case '/index.html':
                return $this->buildIndexPage();
            
            case '/estado':
                return $this->buildEstadoPage();
            
            case '/stats':
                return $this->buildStatsPage();
                
            default:
                return $this->build404Page($uri);
        }
    }

    private function buildIndexPage()
    {
        $html = '<!DOCTYPE html>
<html lang="es">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Worker Efímero - PHPWKD</title>
    <style>
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }
        
        body {
            font-family: "Arial", sans-serif;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
            min-height: 100vh;
            display: flex;
            flex-direction: column;
            align-items: center;
            justify-content: center;
            padding: 20px;
        }
        
        .container {
            max-width: 800px;
            text-align: center;
            background: rgba(255, 255, 255, 0.1);
            backdrop-filter: blur(10px);
            border-radius: 20px;
            padding: 40px;
            box-shadow: 0 8px 32px rgba(0, 0, 0, 0.3);
        }
        
        h1 {
            font-size: 2.5em;
            margin-bottom: 20px;
            text-shadow: 2px 2px 4px rgba(0, 0, 0, 0.5);
        }
        
        .subtitle {
            font-size: 1.2em;
            margin-bottom: 30px;
            opacity: 0.9;
        }
        
        .stats {
            background: rgba(255, 255, 255, 0.15);
            border-radius: 10px;
            padding: 20px;
            margin: 20px 0;
            text-align: left;
        }
        
        .stats h3 {
            margin-bottom: 10px;
            color: #ffd700;
        }
        
        .stats p {
            margin: 5px 0;
        }
        
        .features {
            margin-top: 30px;
        }
        
        .feature {
            background: rgba(255, 255, 255, 0.1);
            border-radius: 10px;
            padding: 15px;
            margin: 10px 0;
            text-align: left;
        }
        
        .feature h4 {
            color: #98fb98;
            margin-bottom: 5px;
        }
        
        .routes {
            margin-top: 20px;
            text-align: left;
        }
        
        .routes a {
            color: #87ceeb;
            text-decoration: none;
            display: block;
            margin: 5px 0;
            padding: 8px;
            background: rgba(255, 255, 255, 0.1);
            border-radius: 5px;
        }
        
        .routes a:hover {
            background: rgba(255, 255, 255, 0.2);
        }
    </style>
</head>
<body>
    <div class="container">
        <h1>🚀 Worker Efímero PHPWKD</h1>
        <div class="subtitle">Servidor de aplicaciones PHP con workers persistentes</div>
        
        <div class="stats">
            <h3>📊 Estadísticas del Worker</h3>
            <p><strong>Peticiones procesadas:</strong> ' . $this->estado['contador_peticiones'] . '</p>
            <p><strong>Uptime:</strong> ' . (time() - $this->estado['inicio']) . ' segundos</p>
            <p><strong>Última petición:</strong> ' . ($this->estado['ultima_peticion'] ? date('Y-m-d H:i:s', $this->estado['ultima_peticion']) : 'Nunca') . '</p>
        </div>
        
        <div class="features">
            <div class="feature">
                <h4>🔄 Autorestart de Workers</h4>
                <p>El sistema detecta y recrea workers que mueren inesperadamente</p>
            </div>
            <div class="feature">
                <h4>⚡ Workers Persistentes</h4>
                <p>Los scripts PHP se mantienen en memoria para respuesta rápida</p>
            </div>
            <div class="feature">
                <h4>🔒 Seguridad</h4>
                <p>Validación de solicitudes y protección contra ataques</p>
            </div>
        </div>
        
        <div class="routes">
            <h3>🔗 Rutas Disponibles:</h3>
            <a href="/">/ - Página principal (esta página)</a>
            <a href="/estado">/estado - Información detallada del worker</a>
            <a href="/stats">/stats - Estadísticas técnicas</a>
        </div>
    </div>
</body>
</html>';

        return $this->buildHttpResponse($html, 200, 'text/html; charset=utf-8');
    }
    
    private function buildEstadoPage()
    {
        $data = [
            'worker_id' => getmypid(),
            'peticiones_totales' => $this->estado['contador_peticiones'],
            'uptime_segundos' => time() - $this->estado['inicio'],
            'timestamp_inicio' => date('c', $this->estado['inicio']),
            'ultimo_acceso' => $this->estado['ultima_peticion'] ? date('c', $this->estado['ultima_peticion']) : null,
            'memoria_usada' => memory_get_usage(true),
            'memoria_pico' => memory_get_peak_usage(true),
            'php_version' => phpversion(),
            'sistema' => php_uname(),
            'fecha_actual' => date('c')
        ];

        $json = json_encode($data, JSON_PRETTY_PRINT);

        $html = '<!DOCTYPE html>
<html lang="es">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Estado del Worker - PHPWKD</title>
    <style>
        body {
            font-family: "Courier New", monospace;
            background: #1a1a1a;
            color: #00ff00;
            padding: 20px;
            margin: 0;
        }
        pre {
            background: #000;
            padding: 20px;
            border-radius: 5px;
            overflow: auto;
            white-space: pre-wrap;
        }
        h1 {
            color: #00ff00;
            border-bottom: 2px solid #00ff00;
            padding-bottom: 10px;
        }
        .back-link {
            margin-top: 20px;
        }
        .back-link a {
            color: #00aaff;
            text-decoration: none;
        }
    </style>
</head>
<body>
    <h1>Estado del Worker</h1>
    <pre>' . htmlspecialchars($json) . '</pre>
    <div class="back-link">
        <a href="/">← Volver a la página principal</a>
    </div>
</body>
</html>';

        return $this->buildHttpResponse($html, 200, 'text/html; charset=utf-8');
    }
    
    private function buildStatsPage()
    {
        $stats = [
            'peticiones_totales' => $this->estado['contador_peticiones'],
            'uptime' => time() - $this->estado['inicio'],
            'fecha_inicio' => date('Y-m-d H:i:s', $this->estado['inicio']),
            'ultima_peticion' => $this->estado['ultima_peticion'] ? date('Y-m-d H:i:s', $this->estado['ultima_peticion']) : null,
            'php_version' => phpversion(),
            'zend_version' => zend_version(),
            'sapi_name' => php_sapi_name(),
            'opcache_enabled' => function_exists('opcache_get_status') ? opcache_get_status(false) !== false : false,
            'memory_usage' => memory_get_usage(true),
            'memory_peak' => memory_get_peak_usage(true),
            'max_execution_time' => ini_get('max_execution_time'),
            'memory_limit' => ini_get('memory_limit'),
            'loaded_extensions' => count(get_loaded_extensions())
        ];

        $content = json_encode($stats, JSON_PRETTY_PRINT);

        return $this->buildHttpResponse($content, 200, 'application/json');
    }
    
    private function build404Page($uri)
    {
        $html = '<!DOCTYPE html>
<html lang="es">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>404 - Página no encontrada</title>
    <style>
        body {
            font-family: Arial, sans-serif;
            display: flex;
            justify-content: center;
            align-items: center;
            height: 100vh;
            margin: 0;
            background: #f0f0f0;
        }
        .error-container {
            text-align: center;
            padding: 40px;
            background: white;
            border-radius: 10px;
            box-shadow: 0 4px 6px rgba(0,0,0,0.1);
        }
        h1 {
            color: #e74c3c;
            font-size: 3em;
            margin-bottom: 10px;
        }
        p {
            color: #7f8c8d;
            margin-bottom: 20px;
        }
        a {
            color: #3498db;
            text-decoration: none;
        }
    </style>
</head>
<body>
    <div class="error-container">
        <h1>404</h1>
        <p>La ruta <strong>' . htmlspecialchars($uri) . '</strong> no fue encontrada.</p>
        <p><a href="/">← Volver a la página principal</a></p>
    </div>
</body>
</html>';

        return $this->buildHttpResponse($html, 404, 'text/html; charset=utf-8');
    }

    private function buildHttpResponse($content, $statusCode = 200, $contentType = 'text/html')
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
        $response .= "X-Powered-By: PHPWKD-Ephemeral-Worker\r\n";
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

try {
    if ($argc < 2) {
        throw new Exception("Se requiere el file descriptor del socket");
    }

    $socketFd = (int)$argv[1];
    $worker = new EphemeralWorker($socketFd);
    $worker->run();
} catch (Exception $e) {
    error_log("Error en el worker efímero: " . $e->getMessage());
    exit(1);
}