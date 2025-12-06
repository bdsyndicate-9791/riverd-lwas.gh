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

abstract class Controller
{
    /**
     * Método para inicializar el controlador
     * Puede ser sobrescrito por clases hijas
     */
    public function init()
    {
        // Implementación por defecto vacía
    }
    
    /**
     * Acción para manejar solicitudes OPTIONS (método HTTP)
     */
    public function options(HttpRequest $request, HttpResponse $response)
    {
        $response->setHeader('Allow', $this->getAllowedMethods());
        $response->setStatusCode(200);
        $response->setBody('');
    }
    
    /**
     * Obtener métodos HTTP permitidos para este controlador
     */
    protected function getAllowedMethods()
    {
        $methods = ['OPTIONS'];
        $classMethods = get_class_methods($this);
        
        foreach ($classMethods as $method) {
            if (in_array(strtoupper($method), ['GET', 'POST', 'PUT', 'DELETE', 'PATCH', 'HEAD'])) {
                $methods[] = strtoupper($method);
            }
        }
        
        return implode(', ', $methods);
    }
    
    /**
     * Enviar respuesta JSON
     */
    protected function json(HttpResponse $response, $data, $statusCode = 200)
    {
        $response->json($data, $statusCode);
    }
    
    /**
     * Enviar respuesta de error
     */
    protected function error(HttpResponse $response, $message, $statusCode = 400)
    {
        $response->setStatusCode($statusCode);
        $response->json([
            'error' => true,
            'message' => $message,
            'code' => $statusCode
        ]);
    }
    
    /**
     * Enviar respuesta de éxito
     */
    protected function success(HttpResponse $response, $data = null, $message = 'Operación exitosa', $statusCode = 200)
    {
        $responseData = [
            'error' => false,
            'message' => $message
        ];
        
        if ($data !== null) {
            $responseData['data'] = $data;
        }
        
        $response->setStatusCode($statusCode);
        $response->json($responseData);
    }
}