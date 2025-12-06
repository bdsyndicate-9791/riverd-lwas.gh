<?php
/**
 * BlackCoffee - Framework PHP de Alto Rendimiento para phpwkd
 *
 * @package BlackCoffee
 * @author Benjamin Sanchez Cardenas
 * @license GPL-3.0
 * @version 1.0.0
 */

namespace BlackCoffee\Routing;

class Router
{
    private $routes = [];
    private $namedRoutes = [];
    private $routeParams = [];

    /**
     * Añadir una nueva ruta
     */
    public function addRoute($method, $path, $handler, $name = null)
    {
        // Validar método HTTP
        $method = strtoupper($method);
        if ($method !== '*' && !in_array($method, ['GET', 'POST', 'PUT', 'DELETE', 'PATCH', 'HEAD', 'OPTIONS'])) {
            throw new \InvalidArgumentException("Método HTTP no válido: $method");
        }

        // Normalizar la ruta eliminando barras dobles y espacios
        $path = $this->normalizePath($path);

        // Convertir parámetros de ruta a patrón
        $pattern = $this->convertPathToPattern($path);

        $route = [
            'method' => $method,
            'path' => $path,
            'pattern' => $pattern,
            'handler' => $handler
        ];

        $this->routes[] = $route;

        // Almacenar ruta con nombre si se proporciona
        if ($name) {
            // Validar nombre de ruta
            if (!preg_match('/^[a-zA-Z][a-zA-Z0-9_-]*$/', $name)) {
                throw new \InvalidArgumentException("Nombre de ruta no válido: $name");
            }
            $this->namedRoutes[$name] = $route;
        }

        return $this;
    }

    /**
     * Normalizar la ruta
     */
    private function normalizePath($path)
    {
        // Eliminar barras dobles y espacios
        $path = preg_replace('/\/+/', '/', $path);

        // Asegurarse de que empiece con /
        if (substr($path, 0, 1) !== '/') {
            $path = '/' . $path;
        }

        // Si está vacía, usar '/'
        if ($path === '') {
            $path = '/';
        }

        return $path;
    }

    /**
     * Convertir ruta con parámetros a patrón regex
     */
    private function convertPathToPattern($path)
    {
        // Preservar los parámetros {param} temporalmente
        $placeholder = '___PARAM_PLACEHOLDER___';
        $params = [];
        $counter = 0;

        // Extraer parámetros y reemplazarlos con placeholders
        $pattern = preg_replace_callback('/\{([^\/]+?)\}/', function($matches) use (&$params, &$counter, $placeholder) {
            $param = $matches[1];

            // Verificar si hay un patrón definido: {param:pattern}
            if (strpos($param, ':') !== false) {
                list($name, $constraint) = explode(':', $param, 2);

                // Validar nombre de parámetro
                if (!preg_match('/^[a-zA-Z][a-zA-Z0-9_]*$/', $name)) {
                    throw new \InvalidArgumentException("Nombre de parámetro no válido: $name");
                }

                $replacement = '(?P<' . $name . '>' . $constraint . ')';
            } else {
                // Validar nombre de parámetro
                if (!preg_match('/^[a-zA-Z][a-zA-Z0-9_]*$/', $param)) {
                    throw new \InvalidArgumentException("Nombre de parámetro no válido: $param");
                }

                // Parámetro sin restricción - cualquier cosa excepto /
                $name = $param;
                $replacement = '(?P<' . $name . '>[^\/]+)';
            }

            $placeholderWithCounter = $placeholder . $counter;
            $params[$placeholderWithCounter] = $replacement;
            $counter++;

            return $placeholderWithCounter;
        }, $path);

        // Escapar manualmente solo los caracteres que NO son parte de placeholders
        // y que tienen significado especial en regex, excepto '-' fuera de []
        // Los caracteres a escapar comúnmente son: . \ + * ? [ ^ ] $ ( ) { } = ! < > | : -
        // Pero '-' solo se escapa si está dentro de [] y puede formar un rango.
        // Para evitar problemas, escapamos caracteres comunes pero dejamos '-' intacto
        // en la ruta base, ya que no forma parte de clases de caracteres aquí.
        $pattern = $this->escapeRegexSpecialChars($pattern);

        // Restaurar los grupos de captura para los parámetros
        foreach ($params as $placeholderKey => $replacement) {
            $pattern = str_replace($placeholderKey, $replacement, $pattern);
        }

        // Agregar delimiters y anclajes (usando ~ para evitar conflicto con / en rutas)
        return '~^' . $pattern . '$~';
    }

    /**
     * Escapa caracteres especiales de regex en una cadena, excepto '-' fuera de contextos de rango.
     * @param string $string
     * @return string
     */
    private function escapeRegexSpecialChars($string)
    {
        // Esta función escapa caracteres especiales, pero maneja '-' de forma especial.
        // La idea es no escapar '-' fuera de contextos donde pueda ser un rango (e.g., [a-z]).
        // Para la mayoría de los casos de rutas, '-' es un carácter literal y no debe escaparse aquí.
        // La función preg_quote escapa '-', por lo que haremos la lógica manualmente.
        // Escapamos: . \ + * ? [ ^ ] $ ( ) { } = ! < > | :
        $specialChars = ['.', '\\', '+', '*', '?', '[', '^', ']', '$', '(', ')', '{', '}', '=', '!', '<', '>', '|', ':'];
        $escapedString = $string;
        foreach ($specialChars as $char) {
            $escapedString = str_replace($char, '\\' . $char, $escapedString);
        }
        // Importante: NO escapamos '-' aquí, ya que para rutas es un carácter literal común.
        // Ej: /users/my-user-id -> el '-' no debe escaparse si no está en una clase de caracteres.
        // En el contexto de la construcción de la regex para rutas sin [], '-' es literal.
        return $escapedString;
    }

    /**
     * Buscar handler para la ruta y método dados
     */
    public function match($method, $path)
    {
        // Limpiar parámetros anteriores para evitar fugas entre solicitudes
        $this->cleanRouteParams();

        // Normalizar la ruta
        $path = $this->normalizePath($path);

        foreach ($this->routes as $route) {
            // Comprobar método
            if ($route['method'] !== '*' && $route['method'] !== $method) {
                continue;
            }

            // Comprobar si la ruta coincide
            if (preg_match($route['pattern'], $path, $matches)) {
                // Extraer parámetros de ruta (solo los que no son índices numéricos)
                $params = [];
                foreach ($matches as $key => $value) {
                    if (!is_numeric($key) && $key !== 0) {
                        $params[$key] = $value;
                    }
                }

                $this->routeParams = $params;

                return $route['handler'];
            }
        }

        return null;
    }

    /**
     * Limpia los parámetros de ruta para evitar fugas entre solicitudes
     */
    public function cleanRouteParams()
    {
        $this->routeParams = [];
    }

    /**
     * Obtener los parámetros de ruta encontrados
     */
    public function getRouteParams()
    {
        return $this->routeParams;
    }

    /**
     * Generar URL para una ruta con nombre
     */
    public function generateUrl($name, $params = [])
    {
        if (!isset($this->namedRoutes[$name])) {
            throw new \Exception("Named route '$name' not found");
        }

        $route = $this->namedRoutes[$name];
        $path = $route['path'];

        // Validar y remplazar parámetros en la ruta
        foreach ($params as $param => $value) {
            // Verificar que el parámetro exista en la ruta
            if (!preg_match('/\{' . preg_quote($param) . '(?::[^}]*)?\}/', $path)) {
                throw new \InvalidArgumentException("Parámetro '$param' no existe en la ruta '$name'");
            }

            // Sanitizar el valor del parámetro
            $value = $this->sanitizeParamValue($value);

            $path = preg_replace('/\{' . preg_quote($param) . '(?::[^}]*)?\}/', $value, $path);
        }

        // Verificar que todos los parámetros requeridos hayan sido reemplazados
        if (preg_match('/\{([^\/]+?)\}/', $path)) {
            throw new \InvalidArgumentException("No se proporcionaron todos los parámetros requeridos para la ruta '$name'");
        }

        return $path;
    }

    /**
     * Sanitizar el valor de un parámetro para evitar inyección en URLs
     */
    private function sanitizeParamValue($value)
    {
        $value = (string) $value;
        // Eliminar caracteres potencialmente peligrosos
        return str_replace(['../', './', '%2e%2e%2f', '%2e%2e/', '.%2e/', '%3f', '%23', '%26', '%24', '%40'], '', $value);
    }

    /**
     * Obtener todas las rutas
     */
    public function getRoutes()
    {
        return $this->routes;
    }

    /**
     * Añadir grupo de rutas con prefijo
     */
    public function group($prefix, $callback)
    {
        $originalRoutesCount = count($this->routes);

        // Ejecutar el callback para registrar rutas
        $callback($this);

        // Obtener las nuevas rutas registradas
        $newRoutes = array_slice($this->routes, $originalRoutesCount);

        // Actualizar las rutas del grupo con el prefijo
        for ($i = $originalRoutesCount; $i < count($this->routes); $i++) {
            $this->routes[$i]['path'] = $prefix . $this->routes[$i]['path'];

            // Verificar que la ruta no exceda un tamaño razonable
            if (strlen($this->routes[$i]['path']) > 2048) {
                throw new \Exception("Ruta demasiado larga después de aplicar el prefijo: " . $this->routes[$i]['path']);
            }

            $this->routes[$i]['pattern'] = $this->convertPathToPattern($this->routes[$i]['path']);
        }

        return $this;
    }

    /**
     * Añadir grupo de rutas con prefijo y nombre
     */
    public function namedGroup($prefix, $namePrefix, $callback)
    {
        $originalRoutesCount = count($this->routes);
        $originalNamedRoutes = $this->namedRoutes;

        // Ejecutar el callback para registrar rutas
        $callback($this);

        // Obtener las nuevas rutas registradas
        $newRoutes = array_slice($this->routes, $originalRoutesCount);

        // Actualizar las rutas del grupo con el prefijo
        for ($i = $originalRoutesCount; $i < count($this->routes); $i++) {
            $this->routes[$i]['path'] = $prefix . $this->routes[$i]['path'];

            // Verificar que la ruta no exceda un tamaño razonable
            if (strlen($this->routes[$i]['path']) > 2048) {
                throw new \Exception("Ruta demasiado larga después de aplicar el prefijo: " . $this->routes[$i]['path']);
            }

            $this->routes[$i]['pattern'] = $this->convertPathToPattern($this->routes[$i]['path']);
        }

        // Actualizar los nombres de las rutas si existen
        $newNamedRoutes = array_diff_key($this->namedRoutes, $originalNamedRoutes);
        foreach ($newNamedRoutes as $oldName => $route) {
            $newName = $namePrefix . '.' . $oldName;
            $this->namedRoutes[$newName] = $route;
            unset($this->namedRoutes[$oldName]);
        }

        return $this;
    }
}