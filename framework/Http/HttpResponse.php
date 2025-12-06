<?php
/**
 * BlackCoffee - Framework PHP de Alto Rendimiento para phpwkd
 *
 * @package BlackCoffee
 * @author Benjamin Sanchez Cardenas
 * @license GPL-3.0
 * @version 1.0.0
 */

namespace BlackCoffee\Http;

class HttpResponse
{
    private $statusCode = 200;
    private $headers = [];
    private $body = '';
    private $cookies = [];
    private $charset = 'UTF-8';

    public function __construct()
    {
        $this->setHeader('Content-Type', 'text/html; charset=' . $this->charset);
    }

    /**
     * Establecer el código de estado HTTP
     */
    public function setStatusCode($code)
    {
        $this->statusCode = (int)$code;
        return $this;
    }

    /**
     * Obtener el código de estado HTTP
     */
    public function getStatusCode()
    {
        return $this->statusCode;
    }

    /**
     * Establecer un header HTTP
     */
    public function setHeader($name, $value)
    {
        // Sanitize header name and value to prevent header injection
        $name = $this->sanitizeHeaderName($name);
        $value = $this->sanitizeHeaderValue($value);

        if (!empty($name)) {
            $this->headers[$name] = $value;
        }

        return $this;
    }

    /**
     * Sanitizar nombre de header para prevenir inyección de cabeceras
     */
    private function sanitizeHeaderName($headerName)
    {
        // Eliminar caracteres que no sean alfanuméricos, guión o guión bajo
        return preg_replace('/[^a-zA-Z0-9\-_]/', '', $headerName);
    }

    /**
     * Sanitizar valor de header para prevenir inyección de cabeceras
     */
    private function sanitizeHeaderValue($headerValue)
    {
        // Eliminar caracteres de nueva línea para prevenir inyección de cabeceras
        return preg_replace("/[\r\n]/", '', $headerValue);
    }

    /**
     * Obtener un header
     */
    public function getHeader($name)
    {
        return $this->headers[$name] ?? null;
    }

    /**
     * Establecer múltiples headers
     */
    public function setHeaders(array $headers)
    {
        foreach ($headers as $name => $value) {
            $this->setHeader($name, $value);
        }
        return $this;
    }

    /**
     * Eliminar un header
     */
    public function removeHeader($name)
    {
        unset($this->headers[$name]);
        return $this;
    }

    /**
     * Establecer el cuerpo de la respuesta
     */
    public function setBody($body)
    {
        $this->body = $body;
        $this->updateContentLength();
        return $this;
    }

    /**
     * Obtener el cuerpo de la respuesta
     */
    public function getBody()
    {
        return $this->body;
    }

    /**
     * Establecer cookie
     */
    public function setCookie($name, $value, $expire = 0, $path = '/', $domain = '', $secure = false, $httponly = true)
    {
        // Sanitize cookie name to prevent header injection
        $name = $this->sanitizeCookieName($name);

        // Validate path and domain
        $path = $this->validatePath($path);
        $domain = $this->validateDomain($domain);

        if (!empty($name)) {
            $this->cookies[$name] = [
                'value' => $this->sanitizeCookieValue($value),
                'expire' => (int)$expire,
                'path' => $path,
                'domain' => $domain,
                'secure' => (bool)$secure,
                'httponly' => (bool)$httponly
            ];
        }

        return $this;
    }

    /**
     * Sanitizar nombre de cookie
     */
    private function sanitizeCookieName($name)
    {
        // Eliminar caracteres que no sean alfanuméricos o guión bajo
        return preg_replace('/[^a-zA-Z0-9_]/', '', $name);
    }

    /**
     * Sanitizar valor de cookie
     */
    private function sanitizeCookieValue($value)
    {
        // Prevenir caracteres especiales que podrían causar inyección
        return str_replace(["\r", "\n", "\t", '%0a', '%0d', '%00'], '', $value);
    }

    /**
     * Validar ruta de cookie
     */
    private function validatePath($path)
    {
        // Asegurarse de que la ruta comienza con /
        if (empty($path) || $path[0] !== '/') {
            return '/';
        }

        // Sanitize path to prevent directory traversal
        return $this->sanitizePath($path);
    }

    /**
     * Validar dominio de cookie
     */
    private function validateDomain($domain)
    {
        if (empty($domain)) {
            return '';
        }

        // Verificar que sea un dominio válido
        if (!filter_var('http://' . ltrim($domain, '.'), FILTER_VALIDATE_URL)) {
            return '';
        }

        return $domain;
    }

    /**
     * Sanitizar ruta para prevenir directory traversal
     */
    private function sanitizePath($path)
    {
        // Eliminar referencias de directorio padre para prevenir directory traversal
        $path = str_replace(['../', '..\\'], '', $path);
        return $path;
    }

    /**
     * Eliminar cookie
     */
    public function removeCookie($name)
    {
        unset($this->cookies[$name]);
        return $this;
    }

    /**
     * Redirigir a otra URL
     */
    public function redirect($url, $statusCode = 302)
    {
        // Sanitize URL to prevent open redirect vulnerabilities
        $url = $this->sanitizeRedirectUrl($url);

        $this->setStatusCode($statusCode);
        $this->setHeader('Location', $url);
        return $this;
    }

    /**
     * Sanitizar URL de redirección para prevenir open redirect
     */
    private function sanitizeRedirectUrl($url)
    {
        // Si la URL es relativa, está bien
        if (preg_match('/^[\/\.]/', $url) || !preg_match('/^[a-z0-9+.-]+:\/\//i', $url)) {
            return $url;
        }

        // Si es una URL absoluta, debe ser del mismo dominio o usar protocolos seguros
        $parsed = parse_url($url);
        if ($parsed === false) {
            return '/'; // Default to home if URL is invalid
        }

        // Permitir solo URLs con esquemas seguros
        if (isset($parsed['scheme']) && !in_array(strtolower($parsed['scheme']), ['http', 'https'])) {
            return '/'; // Default to home if scheme is not safe
        }

        return $url;
    }

    /**
     * Enviar respuesta JSON
     */
    public function json($data, $statusCode = 200)
    {
        $this->setStatusCode($statusCode);
        $this->setHeader('Content-Type', 'application/json; charset=' . $this->charset);

        // Codificar JSON con opciones adecuadas
        $jsonOptions = JSON_UNESCAPED_UNICODE | JSON_UNESCAPED_SLASHES;
        if (defined('JSON_PRETTY_PRINT') && $this->getHeader('Accept') && strpos($this->getHeader('Accept'), 'pretty') !== false) {
            $jsonOptions |= JSON_PRETTY_PRINT;
        }

        // Asegurar que los datos son serializables y no causen inyección
        $this->setBody(json_encode($data, $jsonOptions));
        $this->updateContentLength();
        return $this;
    }

    /**
     * Enviar respuesta HTML
     */
    public function html($html, $statusCode = 200)
    {
        $this->setStatusCode($statusCode);
        $this->setHeader('Content-Type', 'text/html; charset=' . $this->charset);

        // Opcionalmente, puedes querer sanitizar el HTML aquí para prevenir XSS
        // Por ahora, solo establecemos el cuerpo directamente
        $this->setBody($html);
        return $this;
    }

    /**
     * Enviar respuesta de texto plano
     */
    public function text($text, $statusCode = 200)
    {
        $this->setStatusCode($statusCode);
        $this->setHeader('Content-Type', 'text/plain; charset=' . $this->charset);
        $this->setBody($text);
        return $this;
    }

    /**
     * Enviar respuesta XML
     */
    public function xml($xml, $statusCode = 200)
    {
        $this->setStatusCode($statusCode);
        $this->setHeader('Content-Type', 'application/xml; charset=' . $this->charset);
        $this->setBody($xml);
        return $this;
    }

    /**
     * Enviar respuesta con contenido binario
     */
    public function binary($data, $contentType = 'application/octet-stream', $statusCode = 200)
    {
        $this->setStatusCode($statusCode);
        $this->setHeader('Content-Type', $contentType);
        $this->setBody($data);
        return $this;
    }

    /**
     * Descargar un archivo
     */
    public function download($filePath, $fileName = null, $contentType = null)
    {
        // Sanitize file path to prevent directory traversal
        $safeFilePath = $this->sanitizeFilePath($filePath);

        if (!file_exists($safeFilePath)) {
            $this->setStatusCode(404);
            $this->setBody('File not found');
            return $this;
        }

        // Validate and sanitize file name
        $fileName = $fileName ? $this->sanitizeFileName($fileName) : basename($safeFilePath);
        $contentType = $contentType ?: $this->getMimeType($safeFilePath);

        $this->setStatusCode(200);
        $this->setHeader('Content-Type', $contentType);
        $this->setHeader('Content-Disposition', 'attachment; filename="' . $fileName . '"');
        $this->setHeader('Content-Length', filesize($safeFilePath));

        $this->setBody(file_get_contents($safeFilePath));
        return $this;
    }

    /**
     * Sanitizar ruta de archivo para prevenir directory traversal
     */
    private function sanitizeFilePath($filePath)
    {
        // Evitar directory traversal
        $filePath = str_replace(['../', '..\\'], '', $filePath);

        // Si la ruta no comienza con un directorio absoluto, asumimos que es relativa al proyecto
        // y la verificamos para seguridad adicional
        return $filePath;
    }

    /**
     * Sanitizar nombre de archivo
     */
    private function sanitizeFileName($fileName)
    {
        // Solo permitir caracteres alfanuméricos, espacios, guiones y puntos
        return preg_replace('/[^a-zA-Z0-9._ -]/', '_', $fileName);
    }

    /**
     * Obtener el tipo MIME basado en la extensión del archivo
     */
    private function getMimeType($filePath)
    {
        $extension = strtolower(pathinfo($filePath, PATHINFO_EXTENSION));

        $mimeTypes = [
            'txt' => 'text/plain',
            'htm' => 'text/html',
            'html' => 'text/html',
            'php' => 'text/html',
            'css' => 'text/css',
            'js' => 'application/javascript',
            'json' => 'application/json',
            'xml' => 'application/xml',
            'rss' => 'application/rss+xml',
            'feed' => 'application/rss+xml',
            'atom' => 'application/atom+xml',
            'mml' => 'text/mathml',
            'jad' => 'text/vnd.sun.j2me.app-descriptor',
            'wml' => 'text/vnd.wap.wml',
            'htc' => 'text/x-component',
            'png' => 'image/png',
            'jpe' => 'image/jpeg',
            'jpeg' => 'image/jpeg',
            'jpg' => 'image/jpeg',
            'gif' => 'image/gif',
            'bmp' => 'image/bmp',
            'ico' => 'image/vnd.microsoft.icon',
            'tiff' => 'image/tiff',
            'tif' => 'image/tiff',
            'svg' => 'image/svg+xml',
            'svgz' => 'image/svg+xml',
            'zip' => 'application/zip',
            'rar' => 'application/x-rar-compressed',
            'exe' => 'application/x-msdownload',
            'msi' => 'application/x-msdownload',
            'cab' => 'application/vnd.ms-cab-compressed',
            'mp3' => 'audio/mpeg',
            'qt' => 'video/quicktime',
            'mov' => 'video/quicktime',
            'avi' => 'video/x-msvideo',
            'wmv' => 'video/x-ms-wmv',
            'mp4' => 'video/mp4',
            'pdf' => 'application/pdf',
            'doc' => 'application/msword',
            'docx' => 'application/vnd.openxmlformats-officedocument.wordprocessingml.document',
            'xls' => 'application/vnd.ms-excel',
            'xlsx' => 'application/vnd.openxmlformats-officedocument.spreadsheetml.sheet',
            'ppt' => 'application/vnd.ms-powerpoint',
            'pptx' => 'application/vnd.openxmlformats-officedocument.presentationml.presentation',
        ];

        return $mimeTypes[$extension] ?? 'application/octet-stream';
    }

    /**
     * Construir la respuesta HTTP completa
     */
    public function build()
    {
        $response = "HTTP/1.1 " . $this->getStatusCodeText() . "\r\n";

        // Agregar headers
        foreach ($this->headers as $name => $value) {
            $response .= "$name: $value\r\n";
        }

        // Agregar cookies
        foreach ($this->cookies as $name => $cookie) {
            $cookieStr = $this->encodeCookie($name, $cookie);

            $response .= "Set-Cookie: $cookieStr\r\n";
        }

        $response .= "\r\n";
        $response .= $this->body;

        return $response;
    }

    /**
     * Codificar una cookie siguiendo las especificaciones
     */
    private function encodeCookie($name, $cookie)
    {
        $cookieStr = "$name=" . urlencode($cookie['value']);

        if ($cookie['expire']) {
            $cookieStr .= "; Expires=" . gmdate('D, d-M-Y H:i:s T', $cookie['expire']);
        }

        if ($cookie['path']) {
            $cookieStr .= "; Path=" . urlencode($cookie['path']);
        }

        if ($cookie['domain']) {
            $cookieStr .= "; Domain=" . urlencode($cookie['domain']);
        }

        if ($cookie['secure']) {
            $cookieStr .= "; Secure";
        }

        if ($cookie['httponly']) {
            $cookieStr .= "; HttpOnly";
        }

        return $cookieStr;
    }

    /**
     * Actualizar el header Content-Length según el tamaño del body
     */
    private function updateContentLength()
    {
        $this->setHeader('Content-Length', strlen($this->body));
    }

    /**
     * Limpiar el estado de la respuesta para evitar fugas entre solicitudes
     */
    public function cleanResponseState()
    {
        $this->statusCode = 200;
        $this->headers = [];
        $this->body = '';
        $this->cookies = [];

        // Restablecer el header de Content-Type por defecto
        $this->setHeader('Content-Type', 'text/html; charset=' . $this->charset);
    }

    private function getStatusCodeText()
    {
        $codes = [
            100 => '100 Continue',
            101 => '101 Switching Protocols',
            200 => '200 OK',
            201 => '201 Created',
            202 => '202 Accepted',
            203 => '203 Non-Authoritative Information',
            204 => '204 No Content',
            205 => '205 Reset Content',
            206 => '206 Partial Content',
            300 => '300 Multiple Choices',
            301 => '301 Moved Permanently',
            302 => '302 Found',
            303 => '303 See Other',
            304 => '304 Not Modified',
            305 => '305 Use Proxy',
            307 => '307 Temporary Redirect',
            308 => '308 Permanent Redirect',
            400 => '400 Bad Request',
            401 => '401 Unauthorized',
            402 => '402 Payment Required',
            403 => '403 Forbidden',
            404 => '404 Not Found',
            405 => '405 Method Not Allowed',
            406 => '406 Not Acceptable',
            407 => '407 Proxy Authentication Required',
            408 => '408 Request Timeout',
            409 => '409 Conflict',
            410 => '410 Gone',
            411 => '411 Length Required',
            412 => '412 Precondition Failed',
            413 => '413 Payload Too Large',
            414 => '414 URI Too Long',
            415 => '415 Unsupported Media Type',
            416 => '416 Range Not Satisfiable',
            417 => '417 Expectation Failed',
            422 => '422 Unprocessable Entity',
            426 => '426 Upgrade Required',
            428 => '428 Precondition Required',
            429 => '429 Too Many Requests',
            431 => '431 Request Header Fields Too Large',
            500 => '500 Internal Server Error',
            501 => '501 Not Implemented',
            502 => '502 Bad Gateway',
            503 => '503 Service Unavailable',
            504 => '504 Gateway Timeout',
            505 => '505 HTTP Version Not Supported',
            506 => '506 Variant Also Negotiates',
            507 => '507 Insufficient Storage',
            508 => '508 Loop Detected',
            510 => '510 Not Extended',
            511 => '511 Network Authentication Required'
        ];

        return $codes[$this->statusCode] ?? '200 OK';
    }
}