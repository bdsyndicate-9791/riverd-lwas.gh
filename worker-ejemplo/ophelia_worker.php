<?php
/**
 * Worker PHP para OPHELIA - Servidor de Aplicaciones PHP con Microkernel
 */


// Incluir el framework BlackCoffee (renombrado de PHPPWKF)
require_once __DIR__ . '/framework/PHPPWKF.php';  // Archivo principal del framework (renombrado en contenido a BlackCoffee)
require_once __DIR__ . '/framework/Core/Server.php';
require_once __DIR__ . '/framework/Http/HttpRequest.php';
require_once __DIR__ . '/framework/Http/HttpResponse.php';
require_once __DIR__ . '/framework/Routing/Router.php';
require_once __DIR__ . '/framework/Middleware/Middleware.php';

// Incluir componentes esenciales de OPHELIA
require_once __DIR__ . '/ophelia/Services/KernelService.php';
require_once __DIR__ . '/ophelia/Services/DeploymentService.php';
require_once __DIR__ . '/ophelia/Services/RoutingService.php';
require_once __DIR__ . '/ophelia/Services/CommunicationService.php';
require_once __DIR__ . '/ophelia/Services/SharedVarsService.php';
require_once __DIR__ . '/ophelia/Utils/PackageValidator.php';
require_once __DIR__ . '/ophelia/Core/Kernel.php';

// Incluir componentes del sistema de plugins
require_once __DIR__ . '/ophelia/PluginSystem/PluginManager.php';
require_once __DIR__ . '/ophelia/PluginSystem/PluginInterface.php';
require_once __DIR__ . '/ophelia/PluginSystem/LoggingService.php';

use BlackCoffee\Core\Server;
use App\Core\Kernel;

// Crear e inicializar el kernel de OPHELIA
$kernel = new Kernel();

// Inicializar el kernel
$kernel->boot();

// Cargar plugins
$pluginManager = $kernel->getService('plugin_manager');
if ($pluginManager) {
    $pluginManager->loadPlugins();
}

// Crear servidor BlackCoffee
$server = new Server();

// Configurar enrutamiento de paquetes tradicional
$routingService = $kernel->getService('routing');
if ($routingService) {
    $routingService->loadPackageRoutes($server);
}

// Registrar middleware para manejar rutas dinámicamente
$server->addMiddleware(function($request, $response) use ($kernel) {
    // Obtener el servicio de enrutamiento
    $routingService = $kernel->getService('routing');

    if ($routingService) {
        // Manejar la ruta dinámicamente
        $result = $routingService->handleDynamicRoute($request, $response);

        // Si el resultado es false, la ruta fue manejada y no se debe continuar
        // Si es true, la ruta no fue encontrada y se debe continuar con el sistema estándar
        if ($result === false) {
            return false; // Detener procesamiento adicional
        }
    }

    // Continuar con procesamiento adicional
    return true;
});

// Iniciar el servidor BlackCoffee
$server->listen();