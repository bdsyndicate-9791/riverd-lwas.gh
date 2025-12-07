"""
Sitio web de ejemplo usando PyBlack Framework en modo efímero
"""

import sys
import os
import time

# Añadir el directorio pyblack al path para importar módulos
sys.path.append('/home/bds/ophelia-software/riverd-lwas/pyblack')

from advanced_core import WorkerFramework
from request_response import Response
from router import get, post
from middleware import logging_middleware

from controllers.main_site_controller import MainController


# Crear instancia del controlador principal
controller = MainController()


@get("/")
def home_handler(request):
    """Página de inicio"""
    return controller.home_handler(request)


@get("/about")
def about_handler(request):
    """Página de información"""
    return controller.about_handler(request)


@get("/products")
def products_handler(request):
    """Página de productos"""
    return controller.products_handler(request)


@get("/product/{product_id:int}")
def product_detail_handler(request):
    """Página de detalle de producto"""
    return controller.product_detail_handler(request)


@get("/contact")
def contact_handler(request):
    """Página de contacto"""
    return controller.contact_handler(request)


@post("/contact")
def contact_post_handler(request):
    """Manejar el envío del formulario de contacto"""
    return controller.contact_post_handler(request)


def custom_middleware(request):
    """Middleware para registrar solicitudes"""
    print(f"[{time.strftime('%Y-%m-%d %H:%M:%S')}] {request.method} {request.path}")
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

    # Crear instancia del framework en modo efímero
    worker = WorkerFramework(mode='ephemeral', socket_fd=socket_fd)

    # Añadir middlewares
    worker.add_middleware(custom_middleware)
    worker.add_middleware(logging_middleware)

    print(f"Worker efímero webExample iniciado")
    for route in worker.get_routes_info():
        print(f"  {', '.join(route['methods'])} {route['path']}")

    # Ejecutar el worker
    worker.run()


if __name__ == '__main__':
    main()