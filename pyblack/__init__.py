"""
PyBlack Framework - Inicialización del paquete
"""

from .advanced_core import WorkerFramework
from .request_response import Request, Response
from .router import Router, get, post, put, delete, patch, add_middleware
from .middleware import Middleware, MiddlewareManager

__version__ = "2.0.0"
__author__ = "Benjamin Samchez Cardenas"
__all__ = [
    'WorkerFramework', 
    'Request', 
    'Response', 
    'Router', 
    'get', 
    'post', 
    'put', 
    'delete', 
    'patch', 
    'add_middleware',
    'Middleware',
    'MiddlewareManager'
]