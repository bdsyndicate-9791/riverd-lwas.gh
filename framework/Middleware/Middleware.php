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

abstract class Middleware
{
    /**
     * Método principal para procesar la solicitud
     * Debe ser implementado por clases hijas
     * 
     * @param HttpRequest $request
     * @param HttpResponse $response
     * @return bool|null Devuelve false para detener la ejecución, true o null para continuar
     */
    abstract public function handle(HttpRequest $request, HttpResponse $response);
    
    /**
     * Método para continuar con la siguiente capa
     * Este método se llama si no se interrumpe la ejecución
     */
    protected function next(HttpRequest $request, HttpResponse $response)
    {
        // En el contexto de phpwkd, no hay un "next" real como en otros frameworks
        // La implementación real dependerá de cómo se integre el middleware
        return true;
    }
}