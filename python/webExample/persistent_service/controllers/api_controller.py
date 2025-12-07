"""
Controlador de la API
"""

import json
import time

from models.api_data import APIData
from services.product_service import ProductService
from services.user_service import UserService
from services.order_service import OrderService
from services.visit_counter_service import VisitCounterService


class APIController:
    """Controlador principal para los endpoints de la API"""

    def __init__(self):
        self.api_data = APIData()
        self.product_service = ProductService(self.api_data)
        self.user_service = UserService(self.api_data)
        self.order_service = OrderService(self.api_data)
        self.visit_counter_service = VisitCounterService(self.api_data)

    def status_handler(self, request):
        """Endpoint para verificar el estado del servicio"""
        from request_response import Response
        return Response().json({
            "status": "ok",
            "timestamp": time.time(),
            "mode": "persistent",
            "service": "PyBlack Persistent Services",
            "uptime": time.time()
        })

    def get_products_handler(self, request):
        """Endpoint para obtener productos"""
        from request_response import Response
        # Permitir filtrado por categoría
        category = request.get_query_param("category")

        products = self.product_service.get_all_products(category=category)

        # Convertir explícitamente a JSON string para asegurar serialización correcta
        response = Response()
        response.body = json.dumps(products)
        response.status_code = 200
        response.headers['Content-Type'] = 'application/json'
        response.headers['Content-Length'] = str(len(response.body.encode('utf-8')))
        return response

    def get_product_handler(self, request):
        """Endpoint para obtener un producto por ID"""
        from request_response import Response
        product_id = int(request.route_params.get('product_id'))
        product = self.product_service.get_product_by_id(product_id)

        if product:
            return Response().json(product)
        else:
            return Response().text("Producto no encontrado", 404)

    def get_products_by_category_handler(self, request):
        """Endpoint para obtener productos por categoría"""
        from request_response import Response
        category_name = request.route_params.get('category_name')
        products = self.product_service.get_products_by_category(category_name)

        # Convertir explícitamente a JSON string para asegurar serialización correcta
        response = Response()
        response.body = json.dumps(products)
        response.status_code = 200
        response.headers['Content-Type'] = 'application/json'
        response.headers['Content-Length'] = str(len(response.body.encode('utf-8')))
        return response

    def create_product_handler(self, request):
        """Endpoint para crear un nuevo producto"""
        from request_response import Response
        json_data = request.get_body_json()

        try:
            new_product = self.product_service.create_product(json_data)
            return Response().json(new_product, 201)
        except ValueError as e:
            return Response().text(str(e), 400)
        except Exception as e:
            return Response().text(f"Error al crear producto: {str(e)}", 500)

    def get_users_handler(self, request):
        """Endpoint para obtener todos los usuarios"""
        from request_response import Response
        users = self.user_service.get_all_users()

        # Convertir explícitamente a JSON string
        response = Response()
        response.body = json.dumps(users)
        response.status_code = 200
        response.headers['Content-Type'] = 'application/json'
        response.headers['Content-Length'] = str(len(response.body.encode('utf-8')))
        return response

    def get_user_handler(self, request):
        """Endpoint para obtener un usuario por ID"""
        from request_response import Response
        user_id = int(request.route_params.get('user_id'))
        user = self.user_service.get_user_by_id(user_id)

        if user:
            return Response().json(user)
        else:
            return Response().text("Usuario no encontrado", 404)

    def create_order_handler(self, request):
        """Endpoint para crear un nuevo pedido"""
        from request_response import Response
        json_data = request.get_body_json()

        try:
            new_order = self.order_service.create_order(json_data)
            return Response().json(new_order, 201)
        except ValueError as e:
            return Response().text(str(e), 400)
        except Exception as e:
            return Response().text(f"Error al crear pedido: {str(e)}", 500)

    def get_user_orders_handler(self, request):
        """Endpoint para obtener pedidos de un usuario"""
        from request_response import Response
        user_id = int(request.route_params.get('user_id'))
        orders = self.order_service.get_user_orders(user_id)

        # Convertir explícitamente a JSON string
        response = Response()
        response.body = json.dumps(orders)
        response.status_code = 200
        response.headers['Content-Type'] = 'application/json'
        response.headers['Content-Length'] = str(len(response.body.encode('utf-8')))
        return response

    def search_products_handler(self, request):
        """Endpoint para buscar productos"""
        from request_response import Response
        query = request.get_query_param("q", "")
        products = self.product_service.search_products(query)

        # Convertir explícitamente a JSON string
        response = Response()
        response.body = json.dumps(products)
        response.status_code = 200
        response.headers['Content-Type'] = 'application/json'
        response.headers['Content-Length'] = str(len(response.body.encode('utf-8')))
        return response

    def get_visits_handler(self, request):
        """Endpoint para obtener el contador de visitas"""
        from request_response import Response
        visit_count = self.visit_counter_service.get_visit_count()

        response = Response()
        response.body = json.dumps({"visit_count": visit_count})
        response.status_code = 200
        response.headers['Content-Type'] = 'application/json'
        response.headers['Content-Length'] = str(len(response.body.encode('utf-8')))
        return response

    def increment_visits_handler(self, request):
        """Endpoint para incrementar el contador de visitas"""
        from request_response import Response
        new_visit_count = self.visit_counter_service.increment_visits()

        response = Response()
        response.body = json.dumps({"visit_count": new_visit_count})
        response.status_code = 200
        response.headers['Content-Type'] = 'application/json'
        response.headers['Content-Length'] = str(len(response.body.encode('utf-8')))
        return response