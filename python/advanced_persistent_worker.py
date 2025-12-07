"""
Ejemplo de worker persistente avanzado usando PyBlack Framework
Este worker mantiene su ejecución y procesa múltiples solicitudes
"""

import sys
import os
import time

# Añadir el directorio pyblack al path para importar módulos
sys.path.append('/home/bds/ophelia-software/riverd-lwas/pyblack')

from advanced_core import WorkerFramework
from request_response import Response
from router import get, post, put, delete
from middleware import logging_middleware, CorsMiddleware, TimingMiddleware


# Definir rutas con decoradores
@get("/api/status")
def status_handler(request):
    """Endpoint para verificar el estado del servicio"""
    return Response().json({
        "status": "ok",
        "timestamp": time.time(),
        "mode": "persistent",
        "message": "Hola desde worker persistente avanzado!",
        "uptime": time.time()
    })


@get("/api/user/{user_id:int}")
def user_handler(request):
    """Endpoint para obtener información de un usuario por ID"""
    user_id = request.route_params.get('user_id')
    return Response().json({
        "user_id": int(user_id),
        "name": f"Usuario {user_id}",
        "type": "persistent",
        "timestamp": time.time()
    })


@get("/api/user/{username:string}")
def user_by_name_handler(request):
    """Endpoint para obtener información de un usuario por nombre"""
    username = request.route_params.get('username')
    return Response().json({
        "username": username,
        "type": "persistent",
        "description": f"Perfil del usuario {username}"
    })


@post("/api/data")
def data_handler(request):
    """Endpoint para recibir datos"""
    json_data = request.get_body_json()
    return Response().json({
        "received_data": json_data,
        "method": "POST",
        "path": "/api/data",
        "processed_by": "persistent_worker",
        "timestamp": time.time()
    })


@put("/api/user/{user_id:int}")
def update_user_handler(request):
    """Endpoint para actualizar información de un usuario"""
    user_id = request.route_params.get('user_id')
    json_data = request.get_body_json()
    return Response().json({
        "user_id": int(user_id),
        "updated_data": json_data,
        "method": "PUT",
        "message": f"Usuario {user_id} actualizado"
    })


@delete("/api/user/{user_id:int}")
def delete_user_handler(request):
    """Endpoint para eliminar un usuario"""
    user_id = request.route_params.get('user_id')
    return Response().json({
        "user_id": int(user_id),
        "method": "DELETE",
        "message": f"Usuario {user_id} eliminado"
    })


def auth_middleware(request):
    """Middleware de autenticación simple de ejemplo"""
    # En un caso real, verificaríamos tokens de autorización
    auth_header = request.get_header("authorization")
    
    # Permitir rutas públicas
    public_paths = ["/api/status"]
    if request.path in public_paths:
        return None
    
    # Para este ejemplo, simplemente registrar que se intentó acceder
    print(f"Intento de acceso a {request.path} con auth: {'Sí' if auth_header else 'No'}")
    return None  # Permitir todas las solicitudes en este ejemplo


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
    
    # Crear instancia del framework en modo persistente
    worker = WorkerFramework(mode='persistent', socket_fd=socket_fd)
    
    # Añadir middlewares
    worker.add_middleware(auth_middleware)
    worker.add_middleware(logging_middleware)
    worker.add_middleware(TimingMiddleware())
    
    # Añadir middleware de CORS
    cors_middleware = CorsMiddleware(allow_origin="*")
    worker.add_middleware(lambda req: cors_middleware(req))
    
    print(f"Worker persistente avanzado iniciado")
    print(f"Rutas disponibles: {worker.get_routes_info()}")
    
    # Ejecutar el worker
    worker.run()


if __name__ == '__main__':
    main()