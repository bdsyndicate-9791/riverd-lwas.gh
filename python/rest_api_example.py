"""
Ejemplo completo de API REST usando PyBlack Framework Avanzado
Este ejemplo demuestra todas las capacidades del framework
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


# Base de datos simulada
database = {
    "users": [
        {"id": 1, "name": "Alice Johnson", "email": "alice@example.com", "role": "admin"},
        {"id": 2, "name": "Bob Smith", "email": "bob@example.com", "role": "user"},
        {"id": 3, "name": "Carol Davis", "email": "carol@example.com", "role": "user"}
    ],
    "posts": [
        {"id": 1, "title": "Primer Post", "content": "Contenido del primer post", "user_id": 1},
        {"id": 2, "title": "Segundo Post", "content": "Contenido del segundo post", "user_id": 2}
    ]
}


@get("/api/status")
def get_status(request):
    """Endpoint para verificar el estado del servicio"""
    return Response().json({
        "status": "ok",
        "timestamp": time.time(),
        "version": "2.0",
        "framework": "PyBlack Advanced"
    })


@get("/api/users")
def get_all_users(request):
    """Obtener todos los usuarios"""
    return Response().json(database["users"])


@get("/api/user/{user_id:int}")
def get_user(request):
    """Obtener un usuario por ID"""
    user_id = int(request.route_params.get('user_id'))
    
    user = next((u for u in database["users"] if u["id"] == user_id), None)
    if user:
        return Response().json(user)
    else:
        return Response().text("Usuario no encontrado", 404)


@get("/api/user/{username:string}")
def get_user_by_name(request):
    """Obtener un usuario por nombre de usuario"""
    username = request.route_params.get('username')
    
    user = next((u for u in database["users"] if u["name"].lower() == username.lower()), None)
    if user:
        return Response().json(user)
    else:
        return Response().text("Usuario no encontrado", 404)


@post("/api/user")
def create_user(request):
    """Crear un nuevo usuario"""
    json_data = request.get_body_json()
    
    if not json_data or "name" not in json_data or "email" not in json_data:
        return Response().text("Nombre y email son requeridos", 400)
    
    # Generar nuevo ID
    new_id = max([u["id"] for u in database["users"]], default=0) + 1
    
    new_user = {
        "id": new_id,
        "name": json_data["name"],
        "email": json_data["email"],
        "role": json_data.get("role", "user")
    }
    
    database["users"].append(new_user)
    
    return Response().json(new_user, 201)


@put("/api/user/{user_id:int}")
def update_user(request):
    """Actualizar un usuario existente"""
    user_id = int(request.route_params.get('user_id'))
    json_data = request.get_body_json()
    
    for i, user in enumerate(database["users"]):
        if user["id"] == user_id:
            # Actualizar solo los campos proporcionados
            if "name" in json_data:
                database["users"][i]["name"] = json_data["name"]
            if "email" in json_data:
                database["users"][i]["email"] = json_data["email"]
            if "role" in json_data:
                database["users"][i]["role"] = json_data["role"]
            
            return Response().json(database["users"][i])
    
    return Response().text("Usuario no encontrado", 404)


@delete("/api/user/{user_id:int}")
def delete_user(request):
    """Eliminar un usuario"""
    user_id = int(request.route_params.get('user_id'))
    
    for i, user in enumerate(database["users"]):
        if user["id"] == user_id:
            deleted_user = database["users"].pop(i)
            return Response().json(deleted_user)
    
    return Response().text("Usuario no encontrado", 404)


@get("/api/user/{user_id:int}/posts")
def get_user_posts(request):
    """Obtener todos los posts de un usuario"""
    user_id = int(request.route_params.get('user_id'))
    
    user_exists = any(u["id"] == user_id for u in database["users"])
    if not user_exists:
        return Response().text("Usuario no encontrado", 404)
    
    user_posts = [post for post in database["posts"] if post["user_id"] == user_id]
    return Response().json(user_posts)


@post("/api/user/{user_id:int}/posts")
def create_post_for_user(request):
    """Crear un post para un usuario específico"""
    user_id = int(request.route_params.get('user_id'))
    json_data = request.get_body_json()
    
    user_exists = any(u["id"] == user_id for u in database["users"])
    if not user_exists:
        return Response().text("Usuario no encontrado", 404)
    
    if not json_data or "title" not in json_data or "content" not in json_data:
        return Response().text("Título y contenido son requeridos", 400)
    
    # Generar nuevo ID para el post
    new_id = max([p["id"] for p in database["posts"]], default=0) + 1
    
    new_post = {
        "id": new_id,
        "title": json_data["title"],
        "content": json_data["content"],
        "user_id": user_id,
        "created_at": time.time()
    }
    
    database["posts"].append(new_post)
    
    return Response().json(new_post, 201)


def auth_middleware(request):
    """Middleware de autenticación simple (simulado)"""
    # En una implementación real, se verificarían tokens de autorización
    # Para este ejemplo, permitimos todo pero registramos el acceso
    protected_paths = ["/api/user/{user_id}/posts"]
    
    auth_header = request.get_header("authorization")
    if protected_paths and request.path.startswith("/api/user/") and "post" in request.path:
        if not auth_header:
            print(f"Advertencia: Intento de acceso a {request.path} sin autorización")
    
    return None  # Continuar con la cadena de procesamiento


def main():
    """Función principal para ejecución del worker"""
    # Obtener descriptor de socket del argumento
    if len(sys.argv) > 1:
        try:
            socket_fd = int(sys.argv[1])
        except ValueError:
            print("Error: El argumento debe ser un número de descriptor de socket")
            sys.exit(1)
    else:
        socket_fd = None  # Para pruebas
    
    # Crear instancia del framework
    worker = WorkerFramework(mode='persistent', socket_fd=socket_fd)
    
    # Añadir middlewares
    worker.add_middleware(auth_middleware)
    worker.add_middleware(logging_middleware)
    worker.add_middleware(TimingMiddleware())
    
    # Añadir middleware de CORS
    cors_middleware = CorsMiddleware(allow_origin="*")
    worker.add_middleware(lambda req: cors_middleware(req))
    
    print("API REST PyBlack Avanzada lista para usar!")
    print("Endpoints disponibles:")
    for route in worker.get_routes_info():
        print(f"  {', '.join(route['methods'])} {route['path']}")
    
    # Ejecutar el worker
    worker.run()


if __name__ == '__main__':
    main()