"""
Ejemplos de middleware personalizado para PyBlack Framework
"""

import time
import json
from request_response import Request, Response


def rate_limit_middleware(request):
    """
    Middleware de limitación de peticiones (ejemplo básico)
    Nota: En una implementación real se usaría Redis u otra base de datos
    """
    client_ip = request.get_header('x-forwarded-for', request.client_ip)
    
    # Por simplicidad, en este ejemplo solo registramos
    print(f"Petición de: {client_ip} a {request.path}")
    
    # En una implementación real, aquí se verificaría
    # si el cliente ha superado su límite de peticiones
    return None  # Continuar con la cadena


def validation_middleware(request):
    """
    Middleware para validar ciertos campos en las solicitudes
    """
    # Validar que ciertos endpoints tengan headers específicos
    if request.path.startswith('/api/secure'):
        content_type = request.get_header('content-type', '')
        
        if request.method in ['POST', 'PUT', 'PATCH'] and not content_type:
            return Response().text("Content-Type es requerido", 400)
    
    return None  # Continuar con la cadena


def data_transformation_middleware(request):
    """
    Middleware para transformar datos entrantes
    """
    # En este ejemplo, convertimos ciertos parámetros
    if request.path.startswith('/api/transform'):
        # Por ejemplo, podríamos transformar el body antes de que llegue al handler
        pass
    
    return None  # Continuar con la cadena


def response_enrichment_middleware(request):
    """
    Middleware para enriquecer las respuestas (ejecutado antes de que se procese la solicitud)
    Nota: Este middleware no puede modificar directamente la respuesta aquí,
    pero puede preparar la solicitud para que otros componentes actúen
    """
    # Añadir información a la solicitud que otros componentes pueden usar
    request.processing_start_time = time.time()
    request.framework_version = "PyBlack 2.0"
    
    return None  # Continuar con la cadena


def error_handling_middleware(request):
    """
    Middleware para manejo de errores
    """
    # En este ejemplo, simplemente continuaríamos normalmente
    # pero en una implementación real podríamos capturar excepciones
    # que ocurran en la cadena de procesamiento
    return None  # Continuar con la cadena