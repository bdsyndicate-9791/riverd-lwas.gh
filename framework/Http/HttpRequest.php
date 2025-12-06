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

class HttpRequest
{
    private $method;
    private $uri;
    private $path;
    private $query = [];
    private $headers = [];
    private $params = []; // Parámetros de ruta
    private $body = '';
    private $post = [];
    private $get = [];
    private $cookies = [];
    private $files = [];

    public function __construct($rawRequest)
    {
        $this->parseRawRequest($rawRequest);
    }

    private function parseRawRequest($rawRequest)
    {
        // Dividir la solicitud en líneas
        $lines = preg_split("/\r\n|\r|\n/", $rawRequest);

        if (empty($lines)) {
            throw new \Exception("Solicitud HTTP vacía o inválida");
        }

        $requestLine = $lines[0];

        // Extraer método, URI y protocolo
        $parts = explode(' ', $requestLine);
        $this->method = $this->validateMethod($parts[0] ?? 'GET');
        $this->uri = $this->sanitizeUri($parts[1] ?? '/');
        $this->path = parse_url($this->uri, PHP_URL_PATH) ?? '/';

        // Extraer query string
        $queryString = parse_url($this->uri, PHP_URL_QUERY) ?? '';
        if ($queryString) {
            // Sanitize query string to prevent code injection
            $queryString = $this->sanitizeQueryString($queryString);
            parse_str($queryString, $this->query);
            $this->get = $this->query;
        }

        // Parsear headers y body
        $bodyStart = false;
        $bodyLines = [];
        foreach ($lines as $line) {
            if ($bodyStart) {
                $bodyLines[] = $line;
                continue;
            }

            if ($line === '') {
                $bodyStart = true;
                continue;
            }

            if (strpos($line, ':') !== false) {
                list($header, $value) = explode(':', $line, 2);
                $header = trim($header);
                $value = trim($value);

                // Sanitize header name to prevent header injection
                $header = $this->sanitizeHeaderName($header);

                // Sanitize header value to prevent header injection
                $value = $this->sanitizeHeaderValue($value);

                if (!empty($header)) {
                    $this->headers[$header] = $value;
                }
            }
        }

        $this->body = implode("\r\n", $bodyLines);

        // Parsear cookies si existen
        if (isset($this->headers['Cookie'])) {
            $this->parseCookies($this->headers['Cookie']);
        }

        // Parsear datos según Content-Type
        $contentType = $this->headers['Content-Type'] ?? '';
        $this->parseBodyData($contentType, $this->body);
    }

    /**
     * Validar y normalizar método HTTP
     */
    private function validateMethod($method)
    {
        $method = strtoupper($method);
        $validMethods = ['GET', 'POST', 'PUT', 'DELETE', 'PATCH', 'HEAD', 'OPTIONS', 'TRACE', 'CONNECT'];

        if (!in_array($method, $validMethods)) {
            // Si el método no es válido, usamos GET por defecto
            return 'GET';
        }

        return $method;
    }

    /**
     * Sanitizar URI para prevenir inyección
     */
    private function sanitizeUri($uri)
    {
        // Eliminar caracteres potencialmente peligrosos
        $uri = str_replace(["\0", '%00', "\x00"], '', $uri);

        // Validar que la URI comience con / o contenga un esquema válido
        if (!preg_match('/^[a-zA-Z][a-z0-9+-.]*:\/\//', $uri) && !preg_match('/^\/.*/', $uri)) {
            $uri = '/' . ltrim($uri, '/');
        }

        return $uri;
    }

    /**
     * Sanitizar string de query para prevenir inyección
     */
    private function sanitizeQueryString($queryString)
    {
        // Eliminar caracteres potencialmente peligrosos
        return str_replace(["\0", '%00', "\x00"], '', $queryString);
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

    private function parseCookies($cookieHeader)
    {
        $cookies = explode(';', $cookieHeader);
        foreach ($cookies as $cookie) {
            $cookie = trim($cookie);
            if (strpos($cookie, '=') !== false) {
                list($name, $value) = explode('=', $cookie, 2);

                // Sanitize cookie name and value
                $name = $this->sanitizeHeaderName(trim($name));
                $value = trim($value);

                if (!empty($name)) {
                    $this->cookies[$name] = $this->sanitizeCookieValue(urldecode($value));
                }
            }
        }
    }

    /**
     * Sanitizar valor de cookie
     */
    private function sanitizeCookieValue($value)
    {
        // Eliminar caracteres potencialmente peligrosos
        return str_replace(["\0", '%00', "\x00", "\r", "\n"], '', $value);
    }

    private function parseBodyData($contentType, $body)
    {
        $contentType = strtolower($contentType);

        if (strpos($contentType, 'application/x-www-form-urlencoded') !== false) {
            parse_str($body, $this->post);
        } elseif (strpos($contentType, 'application/json') !== false) {
            $jsonData = json_decode($body, true);
            if (json_last_error() === JSON_ERROR_NONE) {
                $this->post = $jsonData;
            } else {
                // Si el JSON es inválido, almacenar como raw
                $this->post = ['_raw' => $body];
            }
        } elseif (strpos($contentType, 'multipart/form-data') !== false) {
            // Parsear form-data multipart (simplificado)
            $this->parseMultipartFormData($contentType, $body);
        } else {
            // Para otros tipos, almacenamos como body sin procesar
            $this->post = ['_raw' => $body];
        }
    }

    private function parseMultipartFormData($contentType, $body)
    {
        // Extraer boundary del Content-Type
        if (preg_match('/boundary=(.*?)(?:;|$)/', $contentType, $matches)) {
            $boundary = trim($matches[1], '"');

            // Dividir el body según el boundary
            $parts = explode("--$boundary", $body);

            foreach ($parts as $part) {
                if (trim($part) === '' || trim($part) === '--') {
                    continue;
                }

                // Separar headers de contenido
                $partLines = preg_split("/\r\n|\r|\n/", $part);
                $partHeaders = [];
                $contentStart = 0;

                // Encontrar donde terminan los headers
                for ($i = 0; $i < count($partLines); $i++) {
                    if ($partLines[$i] === '') {
                        $contentStart = $i + 1;
                        break;
                    }

                    if (strpos($partLines[$i], ':') !== false) {
                        list($header, $value) = explode(':', $partLines[$i], 2);
                        $header = trim($header);
                        $value = trim($value);

                        // Sanitize header name and value
                        $header = $this->sanitizeHeaderName($header);
                        $value = $this->sanitizeHeaderValue($value);

                        if (!empty($header)) {
                            $partHeaders[$header] = $value;
                        }
                    }
                }

                // Obtener el contenido
                $content = implode("\r\n", array_slice($partLines, $contentStart));
                $content = rtrim($content, "\r\n"); // Eliminar CRLF final

                // Extraer nombre del campo
                if (isset($partHeaders['Content-Disposition'])) {
                    if (preg_match('/name="([^"]+)"/', $partHeaders['Content-Disposition'], $nameMatches)) {
                        $fieldName = $nameMatches[1];

                        // Sanitize field name
                        $fieldName = $this->sanitizeHeaderName($fieldName);

                        // Verificar si es un archivo
                        if (preg_match('/filename="([^"]+)"/', $partHeaders['Content-Disposition'], $fileMatches)) {
                            $fileName = $fileMatches[1];
                            // Sanitize file name
                            $fileName = basename($fileName); // Prevents directory traversal

                            $this->files[$fieldName] = [
                                'name' => $fileName,
                                'content' => $content,
                                'size' => strlen($content),
                                'type' => $partHeaders['Content-Type'] ?? 'application/octet-stream'
                            ];
                        } else {
                            $this->post[$fieldName] = $content;
                        }
                    }
                }
            }
        }
    }

    /**
     * Limpiar los parámetros de la solicitud para evitar fugas de información entre solicitudes
     */
    public function cleanRequestState()
    {
        $this->method = null;
        $this->uri = null;
        $this->path = null;
        $this->query = [];
        $this->headers = [];
        $this->params = [];
        $this->body = '';
        $this->post = [];
        $this->get = [];
        $this->cookies = [];
        $this->files = [];
    }

    /**
     * Obtener el método HTTP de la solicitud
     */
    public function getMethod()
    {
        return $this->method;
    }

    /**
     * Obtener la URI completa
     */
    public function getUri()
    {
        return $this->uri;
    }

    /**
     * Obtener la ruta sin query string
     */
    public function getPath()
    {
        return $this->path;
    }

    /**
     * Obtener todos los headers
     */
    public function getHeaders()
    {
        return $this->headers;
    }

    /**
     * Obtener un header específico
     */
    public function getHeader($name, $default = null)
    {
        $name = strtolower($name);
        foreach ($this->headers as $key => $value) {
            if (strtolower($key) === $name) {
                return $value;
            }
        }
        return $default;
    }

    /**
     * Obtener el body de la solicitud
     */
    public function getBody()
    {
        return $this->body;
    }

    /**
     * Obtener parámetros de query string
     */
    public function getQuery($key = null, $default = null)
    {
        if ($key === null) {
            return $this->query;
        }
        return $this->query[$key] ?? $default;
    }

    /**
     * Obtener parámetros de datos POST
     */
    public function getPost($key = null, $default = null)
    {
        if ($key === null) {
            return $this->post;
        }
        return $this->post[$key] ?? $default;
    }

    /**
     * Obtener parámetros de ruta
     */
    public function getParam($key, $default = null)
    {
        return $this->params[$key] ?? $default;
    }

    /**
     * Establecer parámetros de ruta
     */
    public function setRouteParams($params)
    {
        $this->params = $params;
    }

    /**
     * Obtener todos los parámetros de ruta
     */
    public function getRouteParams()
    {
        return $this->params;
    }

    /**
     * Obtener cookies
     */
    public function getCookies($key = null, $default = null)
    {
        if ($key === null) {
            return $this->cookies;
        }
        return $this->cookies[$key] ?? $default;
    }

    /**
     * Obtener archivos subidos
     */
    public function getFiles($key = null)
    {
        if ($key === null) {
            return $this->files;
        }
        return $this->files[$key] ?? null;
    }

    /**
     * Comprobar si la solicitud es AJAX
     */
    public function isAjax()
    {
        return $this->getHeader('X-Requested-With') === 'XMLHttpRequest';
    }

    /**
     * Comprobar si la solicitud es JSON
     */
    public function isJson()
    {
        $contentType = $this->getHeader('Content-Type');
        return $contentType && strpos(strtolower($contentType), 'application/json') !== false;
    }

    /**
     * Obtener la IP del cliente
     *
     * Esta implementación busca la IP real del cliente considerando que
     * phpwkd puede estar detrás de proxies o balanceadores de carga
     *
     * @return string
     */
    public function getClientIp()
    {
        // 1. Primero intentar con X-Forwarded-For header
        $forwardedFor = $this->getHeader('X-Forwarded-For');
        if ($forwardedFor) {
            // El header X-Forwarded-For puede contener múltiples IPs separadas por coma
            // La primera IP es la original del cliente
            $ips = array_map('trim', explode(',', $forwardedFor));
            $clientIp = $ips[0] ?? null;

            if ($clientIp && $this->isValidIp($clientIp)) {
                return $clientIp;
            }
        }

        // 2. Intentar con X-Real-IP header (usado comúnmente por nginx)
        $realIp = $this->getHeader('X-Real-IP');
        if ($realIp && $this->isValidIp($realIp)) {
            return $realIp;
        }

        // 3. Intentar con CF-Connecting-IP header (Cloudflare)
        $cloudflareIp = $this->getHeader('CF-Connecting-IP');
        if ($cloudflareIp && $this->isValidIp($cloudflareIp)) {
            return $cloudflareIp;
        }

        // 4. Intentar con X-Original-Forwarded-For (otros proxies)
        $originalForwarded = $this->getHeader('X-Original-Forwarded-For');
        if ($originalForwarded && $this->isValidIp($originalForwarded)) {
            return $originalForwarded;
        }

        // 5. Si no hay headers especiales, devolver localhost como fallback
        // En el contexto de phpwkd, si no hay encabezados de proxy, lo más probable
        // es que sea una solicitud local o que el proxy no esté configurado para
        // enviar la IP real
        return '127.0.0.1';
    }

    /**
     * Validar si una cadena es una IP válida (IPv4 o IPv6)
     *
     * @param string $ip
     * @return bool
     */
    private function isValidIp($ip)
    {
        // Validar IPv4
        if (filter_var($ip, FILTER_VALIDATE_IP, FILTER_FLAG_IPV4)) {
            return true;
        }

        // Validar IPv6
        if (filter_var($ip, FILTER_VALIDATE_IP, FILTER_FLAG_IPV6)) {
            return true;
        }

        return false;
    }

    /**
     * Obtener el host
     */
    public function getHost()
    {
        return $this->getHeader('Host');
    }

    /**
     * Comprobar si la solicitud es segura (HTTPS)
     */
    public function isSecure()
    {
        return $this->getHeader('X-Forwarded-Proto') === 'https' ||
               $this->getHeader('X-Forwarded-Protocol') === 'https' ||
               $this->getHeader('X-Forwarded-Ssl') === 'on' ||
               $this->getHeader('X-Url-Scheme') === 'https';
    }

    /**
     * Obtener el esquema de la solicitud (http o https)
     */
    public function getScheme()
    {
        return $this->isSecure() ? 'https' : 'http';
    }

    /**
     * Obtener el puerto
     */
    public function getPort()
    {
        $host = $this->getHost();
        if (strpos($host, ':') !== false) {
            return (int)substr(strrchr($host, ':'), 1);
        }
        return $this->isSecure() ? 443 : 80;
    }
}