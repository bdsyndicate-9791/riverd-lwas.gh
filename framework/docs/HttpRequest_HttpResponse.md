# Documentación de HttpRequest y HttpResponse

## Descripción General

Esta documentación detalla las clases `HttpRequest` y `HttpResponse` del framework BlackCoffee, que son componentes fundamentales para el manejo de solicitudes HTTP y respuestas en el contexto de workers persistentes.

## HttpRequest

La clase `HttpRequest` se encarga de parsear y manejar las solicitudes HTTP entrantes. Permite acceder a los diferentes componentes de la solicitud como headers, parámetros, cuerpo, cookies, etc.

### Constructor

```php
public function __construct($rawRequest)
```

Crea un objeto HttpRequest a partir de una solicitud HTTP cruda. El parámetro `$rawRequest` debe contener la solicitud HTTP completa en formato de texto plano.

### Métodos Públicos

#### `cleanRequestState()`

Limpia todos los valores almacenados en la solicitud para evitar fugas de información entre solicitudes en workers persistentes.

```php
public function cleanRequestState()
```

#### `getMethod()`

Obtiene el método HTTP de la solicitud.

```php
public function getMethod(): string
```

#### `getUri()`

Obtiene la URI completa de la solicitud.

```php
public function getUri(): string
```

#### `getPath()`

Obtiene la ruta sin la cadena de consulta.

```php
public function getPath(): string
```

#### `getHeaders()`

Obtiene todos los headers de la solicitud.

```php
public function getHeaders(): array
```

#### `getHeader($name, $default = null)`

Obtiene un header específico de la solicitud.

```php
public function getHeader($name, $default = null): mixed
```

- `$name`: Nombre del header
- `$default`: Valor por defecto si el header no existe

#### `getBody()`

Obtiene el cuerpo de la solicitud.

```php
public function getBody(): string
```

#### `getQuery($key = null, $default = null)`

Obtiene parámetros de la cadena de consulta.

```php
public function getQuery($key = null, $default = null): mixed
```

- `$key`: Clave del parámetro (null para obtener todos)
- `$default`: Valor por defecto si la clave no existe

#### `getPost($key = null, $default = null)`

Obtiene parámetros del cuerpo de la solicitud.

```php
public function getPost($key = null, $default = null): mixed
```

- `$key`: Clave del parámetro (null para obtener todos)
- `$default`: Valor por defecto si la clave no existe

#### `getParam($key, $default = null)`

Obtiene parámetros de la ruta.

```php
public function getParam($key, $default = null): mixed
```

- `$key`: Clave del parámetro
- `$default`: Valor por defecto si la clave no existe

#### `setRouteParams($params)`

Establece parámetros de la ruta.

```php
public function setRouteParams($params): self
```

- `$params`: Array de parámetros

#### `getRouteParams()`

Obtiene todos los parámetros de la ruta.

```php
public function getRouteParams(): array
```

#### `getCookies($key = null, $default = null)`

Obtiene cookies de la solicitud.

```php
public function getCookies($key = null, $default = null): mixed
```

- `$key`: Clave de la cookie (null para obtener todas)
- `$default`: Valor por defecto si la clave no existe

#### `getFiles($key = null)`

Obtiene archivos subidos en la solicitud.

```php
public function getFiles($key = null): mixed
```

- `$key`: Clave del archivo (null para obtener todos)

#### `isAjax()`

Comprueba si la solicitud es AJAX.

```php
public function isAjax(): bool
```

#### `isJson()`

Comprueba si la solicitud es de tipo JSON.

```php
public function isJson(): bool
```

#### `getClientIp()`

Obtiene la IP del cliente, considerando posibles proxies o balanceadores de carga.

```php
public function getClientIp(): string
```

#### `getHost()`

Obtiene el host de la solicitud.

```php
public function getHost(): string
```

#### `isSecure()`

Comprueba si la solicitud es segura (HTTPS).

```php
public function isSecure(): bool
```

#### `getScheme()`

Obtiene el esquema de la solicitud (http o https).

```php
public function getScheme(): string
```

#### `getPort()`

Obtiene el puerto de la solicitud.

```php
public function getPort(): int
```

### Seguridad y Validaciones

La clase `HttpRequest` incluye múltiples capas de seguridad para proteger contra inyección de cabeceras, directory traversal y otros ataques comunes:

- Validación y sanitización de métodos HTTP
- Sanitización de URIs y cadenas de consulta
- Sanitización de nombres y valores de headers para prevenir inyección de cabeceras
- Sanitización de cookies
- Validación de parámetros multipart
- Prevención de directory traversal en uploads de archivos

## HttpResponse

La clase `HttpResponse` se encarga de crear y manejar respuestas HTTP. Permite controlar el código de estado, headers, cuerpo y cookies de la respuesta.

### Constructor

```php
public function __construct()
```

Crea un objeto HttpResponse con valores predeterminados, incluyendo un header `Content-Type: text/html; charset=UTF-8`.

### Métodos Públicos

#### `cleanResponseState()`

Limpia todos los valores almacenados en la respuesta para evitar fugas de información entre solicitudes en workers persistentes.

```php
public function cleanResponseState()
```

Restablece todos los valores a su estado inicial y establece el header `Content-Type` por defecto.

#### `setStatusCode($code)`

Establece el código de estado HTTP.

```php
public function setStatusCode($code): self
```

- `$code`: Código de estado HTTP (200, 404, 500, etc.)

#### `getStatusCode()`

Obtiene el código de estado actual.

```php
public function getStatusCode(): int
```

#### `setHeader($name, $value)`

Establece un header HTTP.

```php
public function setHeader($name, $value): self
```

- `$name`: Nombre del header
- `$value`: Valor del header

Este método sanitiza automáticamente el nombre y valor del header para prevenir inyección de cabeceras.

#### `getHeader($name)`

Obtiene el valor de un header específico.

```php
public function getHeader($name): mixed
```

- `$name`: Nombre del header

#### `setHeaders(array $headers)`

Establece múltiples headers de una vez.

```php
public function setHeaders(array $headers): self
```

- `$headers`: Array asociativo de headers

#### `removeHeader($name)`

Elimina un header específico.

```php
public function removeHeader($name): self
```

- `$name`: Nombre del header

#### `setBody($body)`

Establece el cuerpo de la respuesta.

```php
public function setBody($body): self
```

- `$body`: Cuerpo de la respuesta

#### `getBody()`

Obtiene el cuerpo de la respuesta.

```php
public function getBody(): string
```

#### `setCookie($name, $value, $expire = 0, $path = '/', $domain = '', $secure = false, $httponly = true)`

Establece una cookie.

```php
public function setCookie($name, $value, $expire = 0, $path = '/', $domain = '', $secure = false, $httponly = true): self
```

- `$name`: Nombre de la cookie
- `$value`: Valor de la cookie
- `$expire`: Timestamp UNIX para expiración
- `$path`: Ruta en la que se envía la cookie
- `$domain`: Dominio para el que es válida la cookie
- `$secure`: Si la cookie se envía solo con HTTPS
- `$httponly`: Si la cookie es accesible solo mediante HTTP

#### `removeCookie($name)`

Elimina una cookie específica.

```php
public function removeCookie($name): self
```

- `$name`: Nombre de la cookie

#### `redirect($url, $statusCode = 302)`

Crea una respuesta de redirección.

```php
public function redirect($url, $statusCode = 302): self
```

- `$url`: URL a la que redirigir
- `$statusCode`: Código de estado para la redirección (por defecto 302)

Este método sanitiza automáticamente la URL para prevenir open redirects.

#### `json($data, $statusCode = 200)`

Crea una respuesta JSON.

```php
public function json($data, $statusCode = 200): self
```

- `$data`: Datos a convertir a JSON
- `$statusCode`: Código de estado (por defecto 200)

#### `html($html, $statusCode = 200)`

Crea una respuesta HTML.

```php
public function html($html, $statusCode = 200): self
```

- `$html`: Contenido HTML
- `$statusCode`: Código de estado (por defecto 200)

#### `text($text, $statusCode = 200)`

Crea una respuesta de texto plano.

```php
public function text($text, $statusCode = 200): self
```

- `$text`: Contenido de texto
- `$statusCode`: Código de estado (por defecto 200)

#### `xml($xml, $statusCode = 200)`

Crea una respuesta XML.

```php
public function xml($xml, $statusCode = 200): self
```

- `$xml`: Contenido XML
- `$statusCode`: Código de estado (por defecto 200)

#### `binary($data, $contentType = 'application/octet-stream', $statusCode = 200)`

Crea una respuesta con contenido binario.

```php
public function binary($data, $contentType = 'application/octet-stream', $statusCode = 200): self
```

- `$data`: Contenido binario
- `$contentType`: Tipo MIME del contenido
- `$statusCode`: Código de estado (por defecto 200)

#### `download($filePath, $fileName = null, $contentType = null)`

Crea una respuesta para descargar un archivo.

```php
public function download($filePath, $fileName = null, $contentType = null): self
```

- `$filePath`: Ruta al archivo en el servidor
- `$fileName`: Nombre con el que se descargará el archivo (opcional)
- `$contentType`: Tipo MIME del archivo (opcional)

Este método incluye sanitización de rutas para prevenir directory traversal.

#### `build()`

Construye la respuesta HTTP completa como string.

```php
public function build(): string
```

Devuelve la respuesta HTTP formateada completamente, incluyendo código de estado, headers, cookies y cuerpo.

### Seguridad y Validaciones

La clase `HttpResponse` incluye múltiples capas de seguridad:

- Sanitización de headers para prevenir inyección de cabeceras
- Validación y sanitización de cookies (nombres, valores, rutas, dominios)
- Sanitización de URLs de redirección para prevenir open redirects
- Sanitización de rutas y nombres de archivos en la función `download`
- Codificación adecuada de cookies

### Consideraciones para Workers Persistentes

Ambas clases están especialmente diseñadas para ser utilizadas en entornos de workers persistentes, donde una única instancia puede manejar múltiples solicitudes consecutivas. Por esta razón:

- Ambas clases incluyen métodos (`cleanRequestState()` y `cleanResponseState()`) para limpiar el estado entre solicitudes.
- Se realiza una validación exhaustiva de entradas para prevenir la reutilización de datos entre solicitudes.
- Se implementan controles de seguridad para evitar la fuga de información entre solicitudes.

### Ejemplos de Uso

#### Ejemplo de uso de HttpRequest:

```php
// En un manejador de rutas
public function getUser(HttpRequest $request, HttpResponse $response) {
    $id = $request->getParam('id');
    $user = $this->userService->find($id);
    
    if ($user) {
        $response->json($user);
    } else {
        $response->setStatusCode(404);
        $response->json(['error' => 'User not found']);
    }
}
```

#### Ejemplo de uso de HttpResponse:

```php
// En un manejador de rutas
public function login(HttpRequest $request, HttpResponse $response) {
    $credentials = $request->getPost();
    $user = $this->authService->authenticate($credentials);
    
    if ($user) {
        $response->setCookie('auth_token', $user->getToken(), time() + 3600, '/', '', true, true);
        $response->json(['success' => true, 'user' => $user]);
    } else {
        $response->setStatusCode(401);
        $response->json(['error' => 'Invalid credentials']);
    }
}
```