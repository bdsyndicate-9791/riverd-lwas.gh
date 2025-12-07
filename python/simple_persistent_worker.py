"""
Worker persistente de prueba - versión simplificada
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


@get("/api/status")
def status_handler(request):
    """Endpoint para verificar el estado del servicio"""
    return Response().json({
        "status": "ok",
        "timestamp": time.time(),
        "mode": "persistent",
        "message": "Hola desde worker persistente de prueba!"
    })


@get("/api/test")
def test_handler(request):
    """Endpoint simple de prueba"""
    return Response().json({
        "message": "Test endpoint working",
        "path": "/api/test"
    })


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

    # Añadir middleware de logging
    worker.add_middleware(logging_middleware)

    # Ejecutar el worker
    worker.run()


if __name__ == '__main__':
    main()