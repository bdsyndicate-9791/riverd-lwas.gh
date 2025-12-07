"""
Servicios persistentes para el sitio web PyBlack - versión corregida
API REST para productos, usuarios y pedidos
"""

import sys
import os
import time
import random
import json  # Importar explícitamente json para asegurar la serialización

# Añadir el directorio pyblack al path para importar módulos
sys.path.append('/home/bds/ophelia-software/riverd-lwas/pyblack')

from advanced_core import WorkerFramework
from request_response import Response
from router import get, post, put, delete
from middleware import logging_middleware, CorsMiddleware


# Datos persistentes para la API
API_DATA = {
    "products": [
        {"id": 1, "name": "Laptop Gamer Pro", "price": 1299.99, "description": "Laptop de alta gama para gaming", "category": "Electrónica", "stock": 15},
        {"id": 2, "name": "Smartphone Ultra", "price": 899.99, "description": "Teléfono inteligente con cámara avanzada", "category": "Electrónica", "stock": 25},
        {"id": 3, "name": "Silla Ergonómica", "price": 299.99, "description": "Silla cómoda para oficina", "category": "Muebles", "stock": 8},
        {"id": 4, "name": "Teclado Mecánico", "price": 89.99, "description": "Teclado mecánico con retroiluminación", "category": "Electrónica", "stock": 30},
        {"id": 5, "name": "Auriculares Inalámbricos", "price": 149.99, "description": "Auriculares con cancelación de ruido", "category": "Electrónica", "stock": 20}
    ],
    "users": [
        {"id": 1, "name": "Juan Pérez", "email": "juan@example.com", "role": "customer"},
        {"id": 2, "name": "Ana García", "email": "ana@example.com", "role": "customer"},
        {"id": 3, "name": "Carlos López", "email": "carlos@example.com", "role": "admin"}
    ],
    "orders": [
        {"id": 1, "user_id": 1, "product_ids": [1, 2], "total": 2199.98, "date": "2023-01-15", "status": "completed"},
        {"id": 2, "user_id": 2, "product_ids": [3], "total": 299.99, "date": "2023-02-20", "status": "pending"}
    ]
}


@get("/api/status")
def status_handler(request):
    """Endpoint para verificar el estado del servicio"""
    return Response().json({
        "status": "ok",
        "timestamp": time.time(),
        "mode": "persistent",
        "service": "PyBlack Persistent Services",
        "uptime": time.time()
    })


@get("/api/products")
def get_products(request):
    """Obtener todos los productos"""
    # Permitir filtrado por categoría
    category = request.get_query_param("category")
    if category:
        filtered_products = [p for p in API_DATA["products"] if p["category"].lower() == category.lower()]
    else:
        filtered_products = API_DATA["products"]
    
    # Convertir explícitamente a JSON string para asegurar serialización correcta
    response = Response()
    response.body = json.dumps(filtered_products)
    response.status_code = 200
    response.headers['Content-Type'] = 'application/json'
    response.headers['Content-Length'] = str(len(response.body.encode('utf-8')))
    return response


@get("/api/product/{product_id:int}")
def get_product(request):
    """Obtener un producto por ID"""
    product_id = int(request.route_params.get('product_id'))
    product = next((p for p in API_DATA["products"] if p["id"] == product_id), None)
    
    if product:
        return Response().json(product)
    else:
        return Response().text("Producto no encontrado", 404)


@get("/api/products/category/{category_name:string}")
def get_products_by_category(request):
    """Obtener productos por categoría"""
    category_name = request.route_params.get('category_name')
    products = [p for p in API_DATA["products"] if p["category"].lower() == category_name.lower()]
    
    # Convertir explícitamente a JSON string para asegurar serialización correcta
    response = Response()
    response.body = json.dumps(products)
    response.status_code = 200
    response.headers['Content-Type'] = 'application/json'
    response.headers['Content-Length'] = str(len(response.body.encode('utf-8')))
    return response


@post("/api/products")
def create_product(request):
    """Crear un nuevo producto (solo para admins)"""
    json_data = request.get_body_json()
    
    if not json_data:
        return Response().text("Datos inválidos", 400)
    
    # Validar campos requeridos
    required_fields = ["name", "price", "description", "category", "stock"]
    for field in required_fields:
        if field not in json_data:
            return Response().text(f"Campo '{field}' es requerido", 400)
    
    # Generar nuevo ID
    new_id = max([p["id"] for p in API_DATA["products"]], default=0) + 1
    
    new_product = {
        "id": new_id,
        "name": json_data["name"],
        "price": float(json_data["price"]),
        "description": json_data["description"],
        "category": json_data["category"],
        "stock": int(json_data["stock"])
    }
    
    API_DATA["products"].append(new_product)
    
    return Response().json(new_product, 201)


@get("/api/users")
def get_users(request):
    """Obtener todos los usuarios"""
    # Convertir explícitamente a JSON string
    response = Response()
    response.body = json.dumps(API_DATA["users"])
    response.status_code = 200
    response.headers['Content-Type'] = 'application/json'
    response.headers['Content-Length'] = str(len(response.body.encode('utf-8')))
    return response


@get("/api/user/{user_id:int}")
def get_user(request):
    """Obtener un usuario por ID"""
    user_id = int(request.route_params.get('user_id'))
    user = next((u for u in API_DATA["users"] if u["id"] == user_id), None)
    
    if user:
        return Response().json(user)
    else:
        return Response().text("Usuario no encontrado", 404)


@post("/api/orders")
def create_order(request):
    """Crear un nuevo pedido"""
    json_data = request.get_body_json()
    
    if not json_data or "user_id" not in json_data or "product_ids" not in json_data:
        return Response().text("user_id y product_ids son requeridos", 400)
    
    user_id = json_data["user_id"]
    product_ids = json_data["product_ids"]
    
    # Validar que el usuario exista
    user = next((u for u in API_DATA["users"] if u["id"] == user_id), None)
    if not user:
        return Response().text("Usuario no encontrado", 404)
    
    # Validar que los productos existan y tengan stock
    products = []
    total = 0
    for pid in product_ids:
        product = next((p for p in API_DATA["products"] if p["id"] == pid), None)
        if not product:
            return Response().text(f"Producto con ID {pid} no encontrado", 404)
        if product["stock"] <= 0:
            return Response().text(f"Producto {pid} sin stock disponible", 400)
        products.append(product)
        total += product["price"]
    
    # Crear el pedido
    new_id = max([o["id"] for o in API_DATA["orders"]], default=0) + 1
    
    new_order = {
        "id": new_id,
        "user_id": user_id,
        "product_ids": product_ids,
        "total": round(total, 2),
        "date": time.strftime('%Y-%m-%d'),
        "status": "pending"
    }
    
    API_DATA["orders"].append(new_order)
    
    # Actualizar stock de productos
    for pid in product_ids:
        product = next((p for p in API_DATA["products"] if p["id"] == pid), None)
        if product and product["stock"] > 0:
            product["stock"] -= 1
    
    return Response().json(new_order, 201)


@get("/api/orders/user/{user_id:int}")
def get_user_orders(request):
    """Obtener pedidos de un usuario"""
    user_id = int(request.route_params.get('user_id'))
    
    user_orders = [order for order in API_DATA["orders"] if order["user_id"] == user_id]
    
    # Convertir explícitamente a JSON string
    response = Response()
    response.body = json.dumps(user_orders)
    response.status_code = 200
    response.headers['Content-Type'] = 'application/json'
    response.headers['Content-Length'] = str(len(response.body.encode('utf-8')))
    return response


@get("/api/search/products")
def search_products(request):
    """Buscar productos por nombre o categoría"""
    query = request.get_query_param("q", "")
    if not query:
        # Convertir explícitamente a JSON string
        response = Response()
        response.body = json.dumps(API_DATA["products"])
        response.status_code = 200
        response.headers['Content-Type'] = 'application/json'
        response.headers['Content-Length'] = str(len(response.body.encode('utf-8')))
        return response
    
    # Buscar en nombre y categoría (sin distinguir mayúsculas/minúsculas)
    results = []
    for product in API_DATA["products"]:
        if query.lower() in product["name"].lower() or query.lower() in product["category"].lower():
            results.append(product)
    
    # Convertir explícitamente a JSON string
    response = Response()
    response.body = json.dumps(results)
    response.status_code = 200
    response.headers['Content-Type'] = 'application/json'
    response.headers['Content-Length'] = str(len(response.body.encode('utf-8')))
    return response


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