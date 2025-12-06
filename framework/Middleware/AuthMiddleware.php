<?php
/**
 * BlackCoffee - Framework PHP de Alto Rendimiento para phpwkd
 *
 * @package BlackCoffee
 * @author Benjamin Sanchez Cardenas
 * @license GPL-3.0
 * @version 1.0.0
 */

namespace BlackCoffee\Middleware;

use BlackCoffee\Http\HttpRequest;
use BlackCoffee\Http\HttpResponse;

class AuthMiddleware extends Middleware
{
    private $validTokens = [];
    
    public function __construct(array $validTokens = [])
    {
        $this->validTokens = $validTokens;
    }
    
    public function handle(HttpRequest $request, HttpResponse $response)
    {
        // Obtener token de autorización de headers o query
        $authHeader = $request->getHeader('Authorization');
        $token = null;
        
        if ($authHeader && strpos($authHeader, 'Bearer ') === 0) {
            $token = substr($authHeader, 7);
        } elseif ($request->getQuery('token')) {
            $token = $request->getQuery('token');
        }
        
        // Verificar si el token es válido
        if (!$token || !in_array($token, $this->validTokens)) {
            $response->setStatusCode(401);
            $response->json([
                'error' => true,
                'message' => 'No autorizado',
                'code' => 401
            ]);
            return false; // Detener la ejecución
        }
        
        // Agregar información del usuario a la solicitud para que esté disponible en los controladores
        $request->setRouteParams(array_merge(
            $request->getRouteParams(),
            ['user_id' => $this->getUserByToken($token)]
        ));
        
        return true; // Continuar con la ejecución
    }
    
    private function getUserByToken($token)
    {
        // En una implementación real, esto buscaría en una base de datos o servicio de autenticación
        // Por simplicidad, devolvemos un ID basado en el token
        return crc32($token) % 10000; // Valor simulado
    }
}