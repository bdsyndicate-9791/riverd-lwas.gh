"""
Servicio para gestión de pedidos
"""

import time

class OrderService:
    """Servicio para operaciones relacionadas con pedidos"""
    
    def __init__(self, api_data):
        self.api_data = api_data
    
    def create_order(self, order_data):
        """Crea un nuevo pedido"""
        if not order_data or "user_id" not in order_data or "product_ids" not in order_data:
            raise ValueError("user_id y product_ids son requeridos")
        
        user_id = order_data["user_id"]
        product_ids = order_data["product_ids"]
        
        # Validar que el usuario exista
        user = self.api_data.find_item_by_id(self.api_data.users, user_id)
        if not user:
            raise ValueError("Usuario no encontrado")
        
        # Validar que los productos existan y tengan stock
        products = []
        total = 0
        for pid in product_ids:
            product = self.api_data.find_item_by_id(self.api_data.products, pid)
            if not product:
                raise ValueError(f"Producto con ID {pid} no encontrado")
            if product["stock"] <= 0:
                raise ValueError(f"Producto {pid} sin stock disponible")
            products.append(product)
            total += product["price"]
        
        # Crear el pedido
        new_id = self.api_data.get_max_id(self.api_data.orders) + 1
        
        new_order = {
            "id": new_id,
            "user_id": user_id,
            "product_ids": product_ids,
            "total": round(total, 2),
            "date": time.strftime('%Y-%m-%d'),
            "status": "pending"
        }
        
        self.api_data.add_item(self.api_data.orders, new_order)
        
        # Actualizar stock de productos
        for pid in product_ids:
            product = self.api_data.find_item_by_id(self.api_data.products, pid)
            if product and product["stock"] > 0:
                product["stock"] -= 1
        
        return new_order
    
    def get_user_orders(self, user_id):
        """Obtiene pedidos de un usuario"""
        return [order for order in self.api_data.orders if order["user_id"] == user_id]