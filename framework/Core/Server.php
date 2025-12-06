<?php
/**
 * BlackCoffee - Framework PHP de Alto Rendimiento para phpwkd
 *
 * @package BlackCoffee
 * @author Benjamin Sanchez Cardenas
 * @license GPL-3.0
 * @version 1.0.0
 */

namespace BlackCoffee\Core;

use BlackCoffee\Http\HttpRequest;
use BlackCoffee\Http\HttpResponse;
use BlackCoffee\Routing\Router;

class Server
{
    private $socket;
    private $router;
    private $middlewares = [];
    private $settings = [];
    private $customRouteHandler = null;

    public function __construct(array $settings = [])
    {
        $this->settings = array_merge([
            'socket_fd' => $GLOBALS['argv'][1] ?? null,
            'max_request_size' => 8192,
            'default_charset' => 'UTF-8'
        ], $settings);

        $this->router = new Router();
    }

    /**
     * Establecer un manejador personalizado de rutas
     */
    public function setCustomRouteHandler(callable $handler)
    {
        $this->customRouteHandler = $handler;
    }
    
    /**
     * Añadir middleware global
     */
    public function addMiddleware(callable $middleware)
    {
        $this->middlewares[] = $middleware;
        return $this;
    }
    
    /**
     * Definir ruta GET
     */
    public function get($path, $handler)
    {
        $this->router->addRoute('GET', $path, $handler);
        return $this;
    }
    
    /**
     * Definir ruta POST
     */
    public function post($path, $handler)
    {
        $this->router->addRoute('POST', $path, $handler);
        return $this;
    }
    
    /**
     * Definir ruta PUT
     */
    public function put($path, $handler)
    {
        $this->router->addRoute('PUT', $path, $handler);
        return $this;
    }
    
    /**
     * Definir ruta DELETE
     */
    public function delete($path, $handler)
    {
        $this->router->addRoute('DELETE', $path, $handler);
        return $this;
    }
    
    /**
     * Definir ruta PATCH
     */
    public function patch($path, $handler)
    {
        $this->router->addRoute('PATCH', $path, $handler);
        return $this;
    }
    
    /**
     * Definir ruta para cualquier método
     */
    public function any($path, $handler)
    {
        $this->router->addRoute('*', $path, $handler);
        return $this;
    }
    
    /**
     * Iniciar el servidor
     */
    public function listen()
    {
        $socketFd = $this->settings['socket_fd'];
        
        if (!$socketFd) {
            throw new \Exception("Socket descriptor not provided");
        }
        
        $this->socket = fopen("php://fd/" . $socketFd, 'r+');
        
        if (!$this->socket) {
            throw new \Exception("Could not open socket");
        }
        
        // Establecer no bloqueante
        stream_set_blocking($this->socket, false);
        
        while (true) {
            $rawRequest = $this->readRequest();
            
            if (empty($rawRequest)) {
                // Pequeña pausa para no consumir CPU
                usleep(1000); // 1ms
                continue;
            }
            
            // Crear objetos de solicitud y respuesta
            $request = new HttpRequest($rawRequest);
            $response = new HttpResponse();
            
            // Ejecutar middlewares
            $continue = true;
            foreach ($this->middlewares as $middleware) {
                $result = $middleware($request, $response);
                if ($result === false) {
                    $continue = false;
                    break; // Detener ejecución si middleware retorna false
                }
            }

            if ($continue) {
                $shouldProcessStandardRouting = true;

                // Verificar si hay un manejador de rutas personalizado
                if ($this->customRouteHandler !== null) {
                    // Usar el manejador personalizado de rutas
                    $result = call_user_func($this->customRouteHandler, $request, $response);
                    // Si el manejador personalizado retorna false, se asume que la ruta fue manejada
                    // Si retorna true o cualquier otro valor, continuar con el enrutamiento estándar
                    if ($result === false) {
                        $shouldProcessStandardRouting = false; // La ruta fue manejada por el sistema personalizado
                    }
                }

                // Procesar enrutamiento estándar si es necesario
                if ($shouldProcessStandardRouting) {
                    $routeHandler = $this->router->match($request->getMethod(), $request->getPath());

                    if ($routeHandler) {
                        $routeParams = $this->router->getRouteParams();
                        $request->setRouteParams($routeParams);

                        // Ejecutar el handler con los objetos request y response
                        if (is_callable($routeHandler)) {
                            call_user_func($routeHandler, $request, $response);
                        } elseif (is_array($routeHandler) && count($routeHandler) === 2) {
                            // Soporte para [Controller::class, 'method']
                            $controllerClass = $routeHandler[0];
                            $method = $routeHandler[1];

                            // Instanciar el controlador (soporta inyección de dependencias si es un container)
                            if (is_string($controllerClass) && class_exists($controllerClass)) {
                                $controller = new $controllerClass();
                                $controller->$method($request, $response);
                            } else {
                                $response->setStatusCode(500);
                                $response->setBody('Invalid controller');
                            }
                        } else {
                            $response->setStatusCode(500);
                            $response->setBody('Invalid route handler');
                        }
                    } else {
                        $response->setStatusCode(404);
                        $response->setBody('<h1>404 - Ruta no encontrada' . ($this->customRouteHandler !== null ? ' | DEFAULT ROUTER MSG' : '') . '</h1>');
                    }
                }
            }

            // Enviar respuesta
            $this->sendResponse($response);
        }
    }
    
    /**
     * Leer solicitud completa del socket
     */
    private function readRequest()
    {
        $rawRequest = '';
        $chunk = '';
        
        // Verificar si hay datos disponibles para leer
        $read = [$this->socket];
        $write = [];
        $except = [];
        
        // Intentar leer con select para no bloquear
        if (stream_select($read, $write, $except, 0, 500000) > 0) {
            // Leer la solicitud HTTP completa
            $headersRead = false;
            $contentLength = 0;
            $currentLength = 0;
            
            while (!feof($this->socket)) {
                $chunk = fread($this->socket, $this->settings['max_request_size']);
                if ($chunk === false) break;
                
                $rawRequest .= $chunk;
                $currentLength += strlen($chunk);
                
                // Verificar si ya tenemos todos los headers
                if (!$headersRead && strpos($rawRequest, "\r\n\r\n") !== false) {
                    $headersRead = true;
                    
                    // Buscar Content-Length en los headers
                    if (preg_match('/Content-Length:\s*(\d+)/i', $rawRequest, $matches)) {
                        $contentLength = (int)$matches[1];
                    }
                }
                
                // Si ya leímos los headers y alcanzamos el Content-Length, o no hay Content-Length y ya tenemos headers
                if ($headersRead && ($contentLength === 0 || $currentLength >= $contentLength + strpos($rawRequest, "\r\n\r\n") + 4)) {
                    break;
                }
                
                // Protección contra solicitudes demasiado grandes
                if ($currentLength > $this->settings['max_request_size'] * 10) {
                    break; // Tamaño máximo excedido
                }
            }
        }
        
        return $rawRequest;
    }
    
    /**
     * Obtener el router
     */
    public function getRouter()
    {
        return $this->router;
    }

    /**
     * Enviar respuesta al socket
     */
    private function sendResponse(HttpResponse $response)
    {
        $data = $response->build();

        $length = strlen($data);
        $sent = 0;

        // Enviar en fragmentos si es necesario
        while ($sent < $length) {
            $result = fwrite($this->socket, substr($data, $sent));
            if ($result === false) {
                break;
            }
            $sent += $result;

            // Pequeña pausa cada ciertos bytes para no saturar
            if ($sent % 1024 === 0) {
                usleep(100); // 0.1ms
            }
        }

        // Limpiar buffer
        fflush($this->socket);
    }
}