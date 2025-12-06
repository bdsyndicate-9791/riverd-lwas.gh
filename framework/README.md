# BlackCoffee - Framework PHP de Alto Rendimiento para phpwkd

BlackCoffee es un framework PHP de alto rendimiento diseñado para trabajar con el servidor maestro en C `phpwkd`. Permite crear aplicaciones web de alto rendimiento aprovechando workers PHP persistentes.

## Características

- **Enrutamiento flexible**: Soporta rutas con parámetros y restricciones
- **Middleware**: Sistema de middlewares para autenticación, logging, etc.
- **Controladores**: Estructura basada en controladores para organizar lógica de negocio
- **Gestión de solicitudes/responses**: API completa para manipular solicitudes HTTP y respuestas
- **Alto rendimiento**: Aprovecha workers persistentes del servidor C
- **Seguridad mejorada**: Validación y sanitización de entradas para prevenir inyección de cabeceras, XSS y otros ataques
- **Limpieza de estado**: Previene fugas de información entre solicitudes en workers persistentes

## Estructura del Framework

```
framework/
├── Core/
│   ├── Server.php        # Clase principal del servidor
│   └── Controller.php    # Clase base para controladores
├── Http/
│   ├── HttpRequest.php   # Clase para manejar solicitudes HTTP
│   └── HttpResponse.php  # Clase para manejar respuestas HTTP
├── Routing/
│   └── Router.php        # Sistema de enrutamiento
├── Middleware/
│   ├── Middleware.php    # Clase base para middlewares
│   └── AuthMiddleware.php # Ejemplo de middleware de autenticación
├── docs/
│   ├── Routing.md        # Documentación del módulo de enrutamiento
│   └── HttpRequest_HttpResponse.md # Documentación de solicitudes y respuestas
├── CHANGELOG.md          # Registro de cambios
└── PHPPWKF.php           # Archivo principal del framework
```

## Configuración del Servidor

El servidor se configura mediante el archivo `server_config.ini`:

```ini
[server]
port=8080

[workers]
php_binary_path=/usr/bin/php
php_worker_path=tu_aplicacion.php
```

## Ejemplo Básico

```php
<?php
require_once 'framework/PHPPWKF.php';
require_once 'framework/Core/Server.php';
// ... otros requires ...

use PHPPWKF\Core\Server;
use PHPPWKF\Http\HttpRequest;
use PHPPWKF\Http\HttpResponse;

$server = new Server();

// Ruta simple
$server->get('/', function(HttpRequest $request, HttpResponse $response) {
    $response->html('<h1>Hola Mundo</h1>');
});

// Ruta con parámetro
$server->get('/users/{id}', function(HttpRequest $request, HttpResponse $response) {
    $id = $request->getParam('id');
    $response->json(['id' => $id, 'name' => 'Usuario ' . $id]);
});

$server->listen();
?>
```

## Nuevas Funcionalidades

### Seguridad mejorada
- Validación y sanitización automática de entradas
- Prevención de inyección de cabeceras
- Sanitización de cookies y rutas
- Prevención de directory traversal
- Sanitización de URLs de redirección

### Limpieza de estado
- Métodos `cleanRequestState()` y `cleanResponseState()` para evitar fugas de información entre solicitudes
- Limpieza automática de parámetros de ruta en el enrutador
- Gestión adecuada de recursos entre solicitudes

### Mejoras en el enrutador
- Validación de métodos HTTP, nombres de rutas y parámetros
- Soporte para rutas nombradas con prefijos
- Nuevo método `namedGroup()` para agrupar rutas con prefijos de nombre

## Controladores

Para aplicaciones más complejas, puedes usar controladores:

```php
<?php
use PHPPWKF\Core\Controller;
use PHPPWKF\Http\HttpRequest;
use PHPPWKF\Http\HttpResponse;

class UserController extends Controller
{
    public function get(HttpRequest $request, HttpResponse $response)
    {
        // Lógica para obtener usuarios
        $this->json($response, $users);
    }
    
    public function show(HttpRequest $request, HttpResponse $response)
    {
        $id = $request->getParam('id');
        // Lógica para obtener un usuario específico
        $this->json($response, $user);
    }
}

// En tu aplicación principal
$server->get('/users', [UserController::class, 'get']);
$server->get('/users/{id}', [UserController::class, 'show']);
```

## Middlewares

Los middlewares permiten interceptar solicitudes antes de que lleguen a los controladores:

```php
<?php
use PHPPWKF\Middleware\Middleware;
use PHPPWKF\Http\HttpRequest;
use PHPPWKF\Http\HttpResponse;

class AuthMiddleware extends Middleware
{
    public function handle(HttpRequest $request, HttpResponse $response)
    {
        // Verificar autenticación
        if (!$this->isAuthenticated($request)) {
            $response->setStatusCode(401);
            $response->json(['error' => 'No autorizado']);
            return false; // Detener la ejecución
        }
        
        return true; // Continuar con la ejecución
    }
}

// Aplicar middleware global
$server->addMiddleware(new AuthMiddleware());

// O aplicar a rutas específicas
$server->addMiddleware(function (HttpRequest $request, HttpResponse $response) {
    if (strpos($request->getPath(), '/api/protected') === 0) {
        // Aplicar lógica específica
    }
    return true;
});
```

## Métodos HTTP Soportados

El framework soporta todos los métodos HTTP estándar:
- GET
- POST
- PUT
- DELETE
- PATCH
- Y cualquier método con el método `any()`

## Trabajar con Datos

### Parámetros de Query String
```php
$id = $request->getQuery('id', 'default_value');
```

### Datos POST
```php
$username = $request->getPost('username');
$data = $request->getPost(); // Todos los datos POST
```

### Parámetros de Ruta
```php
$userId = $request->getParam('id'); // De rutas tipo /users/{id}
```

### Headers
```php
$contentType = $request->getHeader('Content-Type');
```

## Respuestas

### JSON
```php
$response->json(['key' => 'value']);
```

### HTML
```php
$response->html('<h1>Contenido HTML</h1>');
```

### Redirecciones
```php
$response->redirect('/new-location', 302);
```

## Arrancar el Servidor

1. Compila el servidor C:
   ```bash
   gcc -o phpwkd phpwkd.c -lpthread
   ```

2. Crea tu archivo PHP usando el framework

3. Asegúrate de tener el archivo `server_config.ini` configurado

4. Inicia el servidor:
   ```bash
   ./phpwkd
   ```

El servidor escuchará en el puerto configurado y distribuirá las solicitudes entre los workers PHP disponibles.

## Buenas Prácticas

1. Organiza tu código en controladores por funcionalidad
2. Usa middlewares para lógica transversal como autenticación
3. Valida siempre los datos de entrada
4. Usa el sistema de logging para depurar errores
5. Considera el manejo de excepciones en tus controladores