"""
Servicios persistentes para el sitio web PyBlack - versión con responsabilidades separadas
API REST para productos, usuarios y pedidos
"""

import sys
import os
import time

# Añadir el directorio pyblack al path para importar módulos
sys.path.append('/home/bds/ophelia-software/riverd-lwas/pyblack')

from advanced_core import WorkerFramework
from request_response import Response
from router import get, post, put, delete
from middleware import logging_middleware, CorsMiddleware

from controllers.api_controller import APIController


# Crear instancia del controlador principal
api_controller = APIController()


@get("/api/status")
def status_handler(request):
    """Endpoint para verificar el estado del servicio"""
    return api_controller.status_handler(request)


@get("/api/products")
def get_products(request):
    """Obtener todos los productos"""
    return api_controller.get_products_handler(request)


@get("/api/product/{product_id:int}")
def get_product(request):
    """Obtener un producto por ID"""
    return api_controller.get_product_handler(request)


@get("/api/products/category/{category_name:string}")
def get_products_by_category(request):
    """Obtener productos por categoría"""
    return api_controller.get_products_by_category_handler(request)


@post("/api/products")
def create_product(request):
    """Crear un nuevo producto (solo para admins)"""
    return api_controller.create_product_handler(request)


@get("/api/users")
def get_users(request):
    """Obtener todos los usuarios"""
    return api_controller.get_users_handler(request)


@get("/api/user/{user_id:int}")
def get_user(request):
    """Obtener un usuario por ID"""
    return api_controller.get_user_handler(request)


@post("/api/orders")
def create_order(request):
    """Crear un nuevo pedido"""
    return api_controller.create_order_handler(request)


@get("/api/orders/user/{user_id:int}")
def get_user_orders(request):
    """Obtener pedidos de un usuario"""
    return api_controller.get_user_orders_handler(request)


@get("/api/search/products")
def search_products(request):
    """Buscar productos por nombre o categoría"""
    return api_controller.search_products_handler(request)


@get("/api/visits")
def get_visits(request):
    """Obtener contador de visitas"""
    return api_controller.get_visits_handler(request)


@post("/api/visits/increment")
def increment_visits(request):
    """Incrementar contador de visitas"""
    return api_controller.increment_visits_handler(request)


def auth_middleware(request):
    """Middleware simple para autenticación (simplificado para ejemplo)"""
    # En una implementación real, validaríamos tokens de autenticación
    # Por simplicidad, permitimos todo en este ejemplo
    return None


def main():
    # Obtener descriptor de socket del argumento
    if len(sys.argv) > 1:
        try:
            socket_fd = int(sys.argv[1])
        except ValueError:
            print("Error: El argumento debe ser un número de descriptor de socket")
            sys.exit(1)
    else:
        socket_fd = None

    # Crear instancia del framework en modo persistente
    worker = WorkerFramework(mode='persistent', socket_fd=socket_fd)

    # Añadir middlewares
    worker.add_middleware(auth_middleware)
    worker.add_middleware(logging_middleware)

    # Añadir middleware de CORS
    cors_middleware = CorsMiddleware(allow_origin="*")
    worker.add_middleware(lambda req: cors_middleware(req))

    print(f"Worker persistente de servicios iniciado")
    for route in worker.get_routes_info():
        print(f"  {', '.join(route['methods'])} {route['path']}")

    # Ejecutar el worker
    worker.run()


if __name__ == '__main__':
    main()