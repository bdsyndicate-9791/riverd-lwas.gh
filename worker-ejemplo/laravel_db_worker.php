<?php
/**
 * Worker PHP para integración de BlackCoffee y Laravel con persistencia en BD
 *
 * Este archivo sirve como punto de entrada para el servidor phpwkd
 * que integrará BlackCoffee con Laravel y acceso a base de datos.
 */

// Asegurarse de que el autoloader de Laravel esté disponible
require_once __DIR__.'/vendor/autoload.php';

// Incluir el framework BlackCoffee
require_once __DIR__ . '/../../framework/PHPPWKF.php';  // Archivo principal del framework (renombrado en contenido a BlackCoffee)
require_once __DIR__ . '/../../framework/Core/Server.php';
require_once __DIR__ . '/../../framework/Http/HttpRequest.php';
require_once __DIR__ . '/../../framework/Http/HttpResponse.php';
require_once __DIR__ . '/../../framework/Routing/Router.php';
require_once __DIR__ . '/../../framework/Middleware/Middleware.php';

use BlackCoffee\Core\Server;
use Illuminate\Http\Request;
use Illuminate\Support\Facades\Facade;
use Illuminate\Support\Facades\Session;

// Inicializar la aplicación de Laravel
$app = require_once __DIR__.'/bootstrap/app.php';

// Configurar la aplicación para conexión con base de datos
$app->make(Illuminate\Contracts\Console\Kernel::class)->bootstrap();

// Crear un servidor BlackCoffee
$server = new Server();

// Middleware para integración con Laravel y base de datos
$server->addMiddleware(function($request, $response) use ($app) {
    // Asegurar que la aplicación esté completamente inicializada
    if (!$app->hasBeenBootstrapped()) {
        $app->bootstrapWith([
            \Illuminate\Foundation\Bootstrap\LoadEnvironmentVariables::class,
            \Illuminate\Foundation\Bootstrap\LoadConfiguration::class,
            \Illuminate\Foundation\Bootstrap\HandleExceptions::class,
            \Illuminate\Foundation\Bootstrap\RegisterFacades::class,
            \Illuminate\Foundation\Bootstrap\SetRequestForConsole::class,
            \Illuminate\Foundation\Bootstrap\RegisterProviders::class,
            \Illuminate\Foundation\Bootstrap\BootProviders::class,
        ]);
    }

    // Probar conexión a la base de datos si es necesario
    try {
        $app['db']->connection()->getPdo();
    } catch (\Exception $e) {
        error_log("Error de conexión a la base de datos: " . $e->getMessage());
    }

    return true;
});

// Ruta que delega completamente a Laravel para todas las solicitudes
$server->any('/{catchall:.*}', function($request, $response) use ($app) {
    // Crear una solicitud de Laravel desde la solicitud de BlackCoffee
    $laravelRequest = Request::create(
        $request->getPath(),
        $request->getMethod(),
        $request->getPost(),
        $request->getCookies(),
        $request->getFiles(),
        array_merge($_SERVER ?? [], $request->getHeaders()),
        $request->getBody()
    );

    // Copiar headers a la solicitud de Laravel
    foreach ($request->getHeaders() as $key => $value) {
        $laravelRequest->headers->set($key, $value);
    }

    // Asegurarse de que la solicitud de Laravel está disponible en la aplicación
    $app->instance('request', $laravelRequest);

    try {
        // Limpiar el estado de sesiones entre solicitudes para evitar problemas de persistencia
        // en workers persistentes - ESTO ES CRÍTICO PARA EVITAR QUE UN USUARIO
        // LOGEADO COMPARTA SU SESIÓN CON OTROS USUARIOS
        if (class_exists('Illuminate\Support\Facades\Session')) {
            // Limpiar instancias resueltas para evitar fugas de estado
            $app->forgetInstance('session');
            $app->forgetInstance('session.store');
            $app->forgetInstance('session.manager');

            // Limpiar también cualquier singleton relacionado con la autenticación
            $app->forgetInstance('auth');
            $app->forgetInstance('auth.driver');
            $app->forgetInstance('auth.session');

            // Reiniciar los facades para evitar problemas de estado compartido
            Facade::clearResolvedInstances();
        }

        // Procesar la solicitud con Laravel
        $laravelResponse = $app->handle($laravelRequest);

        // Convertir la respuesta de Laravel a una respuesta de BlackCoffee
        $response->setStatusCode($laravelResponse->getStatusCode());

        // Copiar headers
        foreach ($laravelResponse->headers->all() as $name => $values) {
            $value = is_array($values) ? implode(', ', $values) : $values;
            $response->setHeader($name, $value);
        }

        $response->setBody($laravelResponse->getContent());

        // Limpiar el estado de la solicitud para evitar fugas de información entre solicitudes
        $app->forgetInstance('request');

    } catch (Exception $e) {
        error_log("Error en la aplicación Laravel: " . $e->getMessage());
        $response->setStatusCode(500);
        $response->json([
            'error' => $e->getMessage(),
            'framework' => 'Laravel',
            'server' => 'BlackCoffee (mediante phpwkd)',
            'database_status' => 'connection_failed'
        ]);
    } finally {
        // Importante: asegurarse de que los estados compartidos se limpien al finalizar la solicitud
        // para evitar fugas de información entre diferentes usuarios/solicitudes
        $app->forgetInstance('request');
        $app->forgetInstance('session');
        $app->forgetInstance('session.store');
        $app->forgetInstance('session.manager');
        $app->forgetInstance('auth');
        $app->forgetInstance('auth.driver');
        $app->forgetInstance('auth.session');
        Facade::clearResolvedInstances();
    }
});

// Iniciar el servidor BlackCoffee
$server->listen();