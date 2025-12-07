"""
Worker principal del sitio web frontend para PyBlack
Este worker se comunica con los servicios persistentes en el puerto 8086
"""
import sys
import os
import json
import time

# Añadir el directorio pyblack al path para importar módulos
sys.path.insert(0, '/home/bds/ophelia-software/riverd-lwas/pyblack')

from advanced_core import WorkerFramework
from request_response import Response
from router import get, post
from middleware import logging_middleware

# Importar controladores
sys.path.insert(0, '/home/bds/ophelia-software/riverd-lwas/python/webExample')
from controllers.frontend_controller import FrontendController

def main():
    # Obtener descriptor de socket del argumento (proporcionado por RiverD)
    if len(sys.argv) > 1:
        try:
            socket_fd = int(sys.argv[1])
        except ValueError:
            print("Error: El argumento debe ser un número de descriptor de socket")
            sys.exit(1)
    else:
        # Para pruebas locales, socket_fd será None
        socket_fd = None

    # Crear instancia del framework en modo efímero
    worker = WorkerFramework(mode='ephemeral', socket_fd=socket_fd)

    # Añadir middleware de logging
    worker.add_middleware(logging_middleware)

    # Crear instancia del controlador principal
    controller = FrontendController()

    # Definir rutas del frontend
    @get("/")
    def home_handler(request):
        return controller.home_handler(request)

    @get("/products")
    def products_handler(request):
        return controller.products_handler(request)

    @get("/product/{product_id:int}")
    def product_detail_handler(request):
        return controller.product_detail_handler(request)

    @get("/users")
    def users_handler(request):
        return controller.users_handler(request)


    @get("/api/status")
    def api_status_handler(request):
        return controller.api_status_handler(request)


    # Iniciar el worker
    worker.run()

if __name__ == '__main__':
    main()