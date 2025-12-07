"""
Sistema de middleware para PyBlack Framework
Autor: Benjamin Samchez Cardenas
"""
import time
import logging
from typing import Callable, List
from request_response import Request, Response


class Middleware:
    """Clase base para middlewares"""
    
    def __call__(self, request: Request) -> Response:
        """Método que se llama para procesar la solicitud"""
        pass


class LoggerMiddleware(Middleware):
    """Middleware para logging de solicitudes"""
    
    def __call__(self, request: Request) -> Response:
        start_time = time.time()
        
        # Continuar con la cadena de middlewares
        # (Este middleware no interrumpe la cadena, solo registra)
        print(f"[{time.strftime('%Y-%m-%d %H:%M:%S')}] {request.method} {request.path} - IP: {request.client_ip}")
        
        # Guardar el tiempo para posible uso posterior
        request.processing_start_time = start_time
        return None  # No interrumpir la cadena


class CorsMiddleware(Middleware):
    """Middleware para manejar CORS"""
    
    def __init__(self, allow_origin: str = "*", allow_methods: str = "GET,POST,PUT,DELETE,OPTIONS", 
                 allow_headers: str = "Content-Type,Authorization"):
        self.allow_origin = allow_origin
        self.allow_methods = allow_methods
        self.allow_headers = allow_headers
    
    def __call__(self, request: Request) -> Response:
        # Si es una solicitud OPTIONS (preflight), responder directamente
        if request.method == "OPTIONS":
            response = Response()
            response.headers["Access-Control-Allow-Origin"] = self.allow_origin
            response.headers["Access-Control-Allow-Methods"] = self.allow_methods
            response.headers["Access-Control-Allow-Headers"] = self.allow_headers
            return response
        
        # Añadir headers CORS a todas las respuestas
        request.cors_headers = {
            "Access-Control-Allow-Origin": self.allow_origin,
            "Access-Control-Allow-Methods": self.allow_methods,
            "Access-Control-Allow-Headers": self.allow_headers
        }
        
        return None  # No interrumpir la cadena


class TimingMiddleware(Middleware):
    """Middleware para medir tiempos de procesamiento"""
    
    def __call__(self, request: Request) -> Response:
        start_time = time.perf_counter()
        
        # No interrumpir la cadena, solo registrar tiempos
        request.timing_start = start_time
        return None


class MiddlewareManager:
    """Gestor de middlewares"""
    
    def __init__(self):
        self.middlewares: List[Middleware] = []
    
    def add_middleware(self, middleware: Middleware):
        """Añade un middleware a la cadena"""
        self.middlewares.append(middleware)
    
    def add_middleware_by_function(self, middleware_func: Callable):
        """Añade un middleware como función"""
        class FuncMiddleware:
            def __call__(self, request: Request):
                return middleware_func(request)
        
        self.middlewares.append(FuncMiddleware())
    
    def process_request(self, request: Request) -> Response:
        """Procesa una solicitud a través de la cadena de middlewares"""
        for middleware in self.middlewares:
            result = middleware(request)
            if result is not None and isinstance(result, Response):
                # Si un middleware devuelve una respuesta, detener la cadena
                return result
        
        # Si ningún middleware interrumpió, continuar con el procesamiento normal
        return None


# Middleware predefinidos
def logging_middleware(request: Request) -> Response:
    """Middleware de logging como función"""
    start_time = time.time()
    print(f"[LOG] {request.method} {request.path} - {start_time}")
    request.log_start_time = start_time
    return None


def auth_middleware(request: Request) -> Response:
    """Middleware de autenticación de ejemplo"""
    # En una implementación real, verificaríamos tokens, etc.
    auth_header = request.get_header("authorization")
    if not auth_header:
        # Si no hay autorización en endpoints protegidos, retornar error
        # Aquí se podría verificar la ruta para decidir si es necesaria la autenticación
        pass
    
    return None


def rate_limit_middleware(request: Request) -> Response:
    """Middleware de limitación de peticiones de ejemplo"""
    # En una implementación real, usaríamos Redis o alguna base de datos
    # para llevar un conteo de peticiones por IP
    client_ip = request.client_ip or "unknown"
    
    # Aquí la lógica real de limitación de peticiones
    # Por ahora, solo continuar con la cadena
    return None