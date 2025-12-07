"""
Sistema de routing avanzado para PyBlack Framework
Autor: Benjamin Samchez Cardenas
"""
import re
import logging
from typing import Dict, Callable, List, Optional, Tuple
from request_response import Request, Response, HTTPMethod


class Route:
    """Clase para representar una ruta"""

    def __init__(self, path: str, methods: List[HTTPMethod], handler: Callable):
        self.path = path
        self.methods = methods
        self.handler = handler
        self.param_pattern = re.compile(r'\{(\w+)(?::([^}]+))?\}')

        # Convertir la ruta en un patrón regex
        # No usar re.escape en toda la ruta porque necesitamos mantener las llaves para parámetros
        regex_pattern = re.escape(path)
        self.param_names = []

        # Encontrar parámetros en la ruta original (antes de escapar) y reemplazarlos en el patrón escapado
        for match in self.param_pattern.finditer(path):
            param_name = match.group(1)
            param_type = match.group(2) or 'string'  # Por defecto es string

            # Reemplazar cada parámetro en el patrón escapado
            param_full = match.group(0)  # Por ejemplo: {user_id:int}
            escaped_param = re.escape(param_full)  # Por ejemplo: \{user_id:int\}

            # Definir patrón según tipo
            if param_type == 'int':
                param_regex = r'(\d+)'
            elif param_type == 'string':
                param_regex = r'([^/]+)'
            elif param_type == 'uuid':
                param_regex = r'[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}'
            else:
                # Por defecto usar string
                param_regex = r'([^/]+)'

            # Reemplazar la versión escapada del parámetro con la versión regex
            regex_pattern = regex_pattern.replace(escaped_param, param_regex)
            self.param_names.append(param_name)

        self.regex = re.compile(f'^{regex_pattern}$')
    
    def matches(self, path: str, method: HTTPMethod) -> Tuple[bool, Dict[str, str]]:
        """
        Verifica si esta ruta coincide con la solicitud
        Retorna (match, params)
        """
        if method not in self.methods:
            return False, {}
        
        match = self.regex.match(path)
        if not match:
            return False, {}
        
        # Extraer parámetros nombrados
        values = match.groups()
        params = {}
        for i, name in enumerate(self.param_names):
            if i < len(values):
                params[name] = values[i]
        
        return True, params


class Router:
    """Sistema de routing avanzado"""
    
    def __init__(self):
        self.routes: List[Route] = []
        self.middlewares: List[Callable] = []
    
    def add_route(self, path: str, handler: Callable, methods: List[HTTPMethod] = None):
        """Añade una ruta al router"""
        if methods is None:
            methods = [HTTPMethod.GET, HTTPMethod.POST, HTTPMethod.PUT, HTTPMethod.DELETE, HTTPMethod.PATCH]
        
        route = Route(path, methods, handler)
        self.routes.append(route)
    
    def get(self, path: str):
        """Decorador para rutas GET"""
        def decorator(handler):
            self.add_route(path, handler, [HTTPMethod.GET])
            return handler
        return decorator
    
    def post(self, path: str):
        """Decorador para rutas POST"""
        def decorator(handler):
            self.add_route(path, handler, [HTTPMethod.POST])
            return handler
        return decorator
    
    def put(self, path: str):
        """Decorador para rutas PUT"""
        def decorator(handler):
            self.add_route(path, handler, [HTTPMethod.PUT])
            return handler
        return decorator
    
    def delete(self, path: str):
        """Decorador para rutas DELETE"""
        def decorator(handler):
            self.add_route(path, handler, [HTTPMethod.DELETE])
            return handler
        return decorator
    
    def patch(self, path: str):
        """Decorador para rutas PATCH"""
        def decorator(handler):
            self.add_route(path, handler, [HTTPMethod.PATCH])
            return handler
        return decorator
    
    def add_middleware(self, middleware: Callable):
        """Añade un middleware"""
        self.middlewares.append(middleware)
    
    def find_handler(self, path: str, method: HTTPMethod) -> Tuple[Optional[Callable], Dict[str, str]]:
        """
        Busca el handler adecuado para una ruta y método
        Retorna (handler, route_params)
        """
        for route in self.routes:
            match, params = route.matches(path, method)
            if match:
                return route.handler, params
        
        return None, {}
    
    def handle_request(self, request: Request) -> Response:
        """Maneja una solicitud usando el router"""
        try:
            # Ejecutar middlewares
            for middleware in self.middlewares:
                result = middleware(request)
                if isinstance(result, Response):
                    return result

            # Buscar handler para la ruta
            try:
                method_enum = HTTPMethod(request.method.upper())
            except ValueError:
                # Método HTTP no válido
                return Response().text("Method Not Allowed", 405)

            handler, route_params = self.find_handler(request.path, method_enum)
            request.route_params = route_params

            if handler:
                # Ejecutar handler
                response = handler(request)
                if isinstance(response, Response):
                    return response
                elif isinstance(response, dict):
                    return Response().json(response)
                elif isinstance(response, str):
                    return Response().text(response)
                else:
                    return Response().text(str(response))
            else:
                # Ruta no encontrada
                return Response().text("Not Found", 404)

        except Exception as e:
            # Error en el manejo de la ruta
            logging.error(f"Error handling route: {e}")
            return Response().text(f"Internal Server Error: {str(e)}", 500)


# Instancia global del router para uso fácil
default_router = Router()


# Funciones de conveniencia que usan el router por defecto
def get(path: str):
    return default_router.get(path)

def post(path: str):
    return default_router.post(path)

def put(path: str):
    return default_router.put(path)

def delete(path: str):
    return default_router.delete(path)

def patch(path: str):
    return default_router.patch(path)

def add_middleware(middleware: Callable):
    default_router.add_middleware(middleware)