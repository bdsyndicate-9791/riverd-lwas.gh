# Módulo de Enrutamiento (Router) - BlackCoffee

## Descripción General

El módulo de enrutamiento es una parte fundamental del framework BlackCoffee, encargado de asociar rutas HTTP (método + URL) con manejadores específicos. El sistema de enrutamiento permite definir rutas estáticas y dinámicas con soporte para parámetros, restricciones y rutas nombradas.

## Clase Principal: Router

La clase `Router` es el componente central del sistema de enrutamiento. Se encarga de:
- Almacenar las rutas registradas
- Hacer coincidir solicitudes HTTP con rutas definidas
- Extraer parámetros de rutas dinámicas
- Generar URLs para rutas nombradas

## Características del Enrutamiento

### 1. Definición de Rutas

El enrutador soporta diversos métodos HTTP estándar:

- `GET`
- `POST`
- `PUT`
- `DELETE`
- `PATCH`
- `HEAD`
- `OPTIONS`
- `*` (cualquier método)

### 2. Tipos de Rutas

#### Rutas Estáticas
```php
$router->addRoute('GET', '/users', $handler);
```

#### Rutas con Parámetros
```php
$router->addRoute('GET', '/users/{id}', $handler);
$router->addRoute('GET', '/users/{id}/posts/{postId}', $handler);
```

#### Rutas con Restricciones
```php
$router->addRoute('GET', '/users/{id:\d+}', $handler);  // Solo números
$router->addRoute('GET', '/posts/{slug:[a-zA-Z0-9-]+}', $handler);  // Solo letras, números y guiones
```

### 3. Manejo de Parámetros de Ruta

Los parámetros de ruta se definen entre llaves `{parametro}` y se pueden extraer en el manejador:

```php
$router->addRoute('GET', '/users/{id}', function($request, $response) {
    $id = $request->getParam('id');
    // ...
});
```

## API del Enrutador

### `addRoute($method, $path, $handler, $name = null)`

Agrega una nueva ruta al enrutador.

- `$method` (string): Método HTTP ('GET', 'POST', etc.)
- `$path` (string): Patrón de ruta
- `$handler` (callable): Función o método que manejará la solicitud
- `$name` (string, opcional): Nombre opcional para la ruta

**Ejemplo:**
```php
$router->addRoute('GET', '/users/{id:\d+}', function($request, $response) {
    $id = $request->getParam('id');
    $response->json(['id' => $id]);
}, 'user.show');
```

**Validaciones:**
- El método HTTP debe ser uno de los métodos permitidos
- El nombre de ruta debe seguir el patrón `/^[a-zA-Z][a-zA-Z0-9_-]*$/`
- El nombre de parámetro debe seguir el patrón `/^[a-zA-Z][a-zA-Z0-9_]*$/`

### `match($method, $path)`

Busca un manejador para el método y ruta dados.

- `$method` (string): Método HTTP de la solicitud
- `$path` (string): Ruta de la solicitud

Devuelve:
- El handler si encuentra una coincidencia
- `null` si no encuentra coincidencia

**Importante:** Este método limpia automáticamente los parámetros de ruta anteriores para evitar fugas de información entre solicitudes.

### `getRouteParams()`

Obtiene los parámetros de ruta extraídos de la última coincidencia.

**Ejemplo:**
```php
$handler = $router->match('GET', '/users/123');
$params = $router->getRouteParams(); // ['id' => '123']
```

### `cleanRouteParams()`

Limpia los parámetros de ruta almacenados. Útil para evitar fugas de información entre solicitudes en entornos de workers persistentes.

### `generateUrl($name, $params = [])`

Genera una URL para una ruta nombrada sustituyendo los parámetros.

- `$name` (string): Nombre de la ruta
- `$params` (array): Array de parámetros para sustituir

**Ejemplo:**
```php
$router->addRoute('GET', '/users/{id}', $handler, 'user.show');

$url = $router->generateUrl('user.show', ['id' => 123]); 
// Devuelve '/users/123'
```

**Validaciones:**
- Verifica que la ruta nombrada exista
- Verifica que se hayan proporcionado todos los parámetros requeridos
- Sanitiza los valores de los parámetros para prevenir inyección en URLs

### `group($prefix, $callback)`

Agrega un grupo de rutas con un prefijo común.

- `$prefix` (string): Prefijo para todas las rutas del grupo
- `$callback` (callable): Función que registra las rutas

**Ejemplo:**
```php
$router->group('/api', function($router) {
    $router->addRoute('GET', '/users', $handler, 'users.index');
    $router->addRoute('POST', '/users', $handler, 'users.store');
});
// Resultado: /api/users (nombradas como 'users.index', 'users.store')
```

### `namedGroup($prefix, $namePrefix, $callback)`

Agrega un grupo de rutas con prefijo de URL y prefijo de nombre.

- `$prefix` (string): Prefijo para todas las rutas del grupo
- `$namePrefix` (string): Prefijo para todos los nombres de rutas del grupo
- `$callback` (callable): Función que registra las rutas

**Ejemplo:**
```php
$router->namedGroup('/api/v1', 'api.v1', function($router) {
    $router->addRoute('GET', '/users', $handler, 'users.index');
    $router->addRoute('GET', '/posts', $handler, 'posts.index');
});
// Resultado: 
// - Ruta '/api/v1/users' con nombre 'api.v1.users.index'
// - Ruta '/api/v1/posts' con nombre 'api.v1.posts.index'
```

## Integración con Servidor

El enrutador se integra directamente con el servidor principal:

```php
$server = new Server();

// El servidor proporciona métodos convenientes para rutas comunes
$server->get('/users', $handler);
$server->post('/users', $handler);
$server->put('/users/{id}', $handler);
$server->delete('/users/{id}', $handler);
```

Estos métodos son atajos que llaman internamente a `addRoute()` en el enrutador.

## Seguridad y Validaciones

### Validaciones de Ruta

- **Métodos HTTP**: Solo se permiten métodos HTTP estándar
- **Nombres de ruta**: Deben seguir el patrón alfanumérico con guiones y guiones bajos
- **Nombres de parámetros**: Deben seguir el patrón alfanumérico con guiones bajos
- **Tamaño máximo**: Las rutas no pueden exceder los 2048 caracteres

### Sanitización

- Los valores de parámetros en URLs se sanitizan para prevenir inyección
- Se eliminan caracteres potencialmente peligrosos como `../`, `./`, etc.

### Limpieza de Estado

- Los parámetros de ruta se limpian automáticamente entre solicitudes para evitar fugas de información en entornos de workers persistentes

## Patrones de Uso Comunes

### Rutas CRUD Básicas

```php
$router->get('/users', 'UserController@index');      // Listar usuarios
$router->post('/users', 'UserController@store');    // Crear usuario
$router->get('/users/{id}', 'UserController@show'); // Ver usuario
$router->put('/users/{id}', 'UserController@update'); // Actualizar usuario
$router->delete('/users/{id}', 'UserController@destroy'); // Eliminar usuario
```

### APIs Versionadas

```php
$router->namedGroup('/api/v1', 'api.v1', function($router) {
    $router->get('/users', 'UserController@index');
    $router->get('/posts', 'PostController@index');
});
```

### Rutas con Restricciones

```php
// Solo ID numéricos
$router->get('/users/{id:\d+}', 'UserController@show');

// Slug con letras, números y guiones
$router->get('/posts/{slug:[a-zA-Z0-9-]+}', 'PostController@show');
```

## Consideraciones para Workers Persistentes

El enrutador está diseñado específicamente para aprovechar el modelo de workers persistentes de PHPPWKF:

- La instancia del enrutador se crea una vez y se reutiliza para múltiples solicitudes
- El estado de parámetros se limpia automáticamente entre solicitudes
- Las rutas se definen una vez y se mantienen en memoria durante la vida del worker
- Se implementan controles de seguridad para prevenir fugas de información entre solicitudes