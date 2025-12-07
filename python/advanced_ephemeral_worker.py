"""
Ejemplo de worker efímero avanzado usando PyBlack Framework
Este worker procesa una sola solicitud y luego termina su ejecución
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


# Definir rutas con decoradores
@get("/api/status")
def status_handler(request):
    """Endpoint para verificar el estado del servicio"""
    return Response().json({
        "status": "ok",
        "timestamp": time.time(),
        "mode": "ephemeral",
        "message": "Hola desde worker efímero avanzado!"
    })


@get("/api/user/{user_id:int}")
def user_handler(request):
    """Endpoint para obtener información de un usuario por ID"""
    user_id = request.route_params.get('user_id')
    return Response().json({
        "user_id": int(user_id),
        "name": f"Usuario {user_id}",
        "type": "ephemeral"
    })


@post("/api/data")
def data_handler(request):
    """Endpoint para recibir datos"""
    json_data = request.get_body_json()
    return Response().json({
        "received_data": json_data,
        "method": "POST",
        "path": "/api/data",
        "processed_by": "ephemeral_worker"
    })


def custom_middleware(request):
    """Middleware personalizado de ejemplo"""
    print(f"Middleware ejecutado para: {request.method} {request.path}")
    # Puedes modificar la solicitud o interrumpir la cadena retornando una Response
    return None  # Continuar con la cadena


def main():
    # Obtener descriptor de socket del argumento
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
    
    # Añadir middleware personalizado
    worker.add_middleware(custom_middleware)
    worker.add_middleware(logging_middleware)
    
    # Alternativamente, podríamos haber definido rutas con worker.add_route
    # por ejemplo:
    # worker.add_route("/api/test", test_handler, ["GET", "POST"])
    
    print(f"Worker efímero avanzado listo para procesar solicitud")
    print(f"Rutas disponibles: {worker.get_routes_info()}")
    
    # Ejecutar el worker
    worker.run()


if __name__ == '__main__':
    main()