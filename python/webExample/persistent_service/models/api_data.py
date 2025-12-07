"""
Modelos de datos para los servicios persistentes
"""

class APIData:
    """Clase para manejar los datos persistentes de la API"""
    
    def __init__(self):
        self.products = [
            {"id": 1, "name": "Laptop Gamer Pro", "price": 1299.99, "description": "Laptop de alta gama para gaming", "category": "Electrónica", "stock": 15},
            {"id": 2, "name": "Smartphone Ultra", "price": 899.99, "description": "Teléfono inteligente con cámara avanzada", "category": "Electrónica", "stock": 25},
            {"id": 3, "name": "Silla Ergonómica", "price": 299.99, "description": "Silla cómoda para oficina", "category": "Muebles", "stock": 8},
            {"id": 4, "name": "Teclado Mecánico", "price": 89.99, "description": "Teclado mecánico con retroiluminación", "category": "Electrónica", "stock": 30},
            {"id": 5, "name": "Auriculares Inalámbricos", "price": 149.99, "description": "Auriculares con cancelación de ruido", "category": "Electrónica", "stock": 20}
        ]
        self.users = [
            {"id": 1, "name": "Juan Pérez", "email": "juan@example.com", "role": "customer"},
            {"id": 2, "name": "Ana García", "email": "ana@example.com", "role": "customer"},
            {"id": 3, "name": "Carlos López", "email": "carlos@example.com", "role": "admin"}
        ]
        self.orders = [
            {"id": 1, "user_id": 1, "product_ids": [1, 2], "total": 2199.98, "date": "2023-01-15", "status": "completed"},
            {"id": 2, "user_id": 2, "product_ids": [3], "total": 299.99, "date": "2023-02-20", "status": "pending"}
        ]
        # Contador de visitas persistente
        self.visits = 0
    
    def get_max_id(self, data_list, id_field="id"):
        """Obtiene el ID máximo de una lista de elementos"""
        return max([item[id_field] for item in data_list], default=0)
    
    def find_item_by_id(self, data_list, item_id, id_field="id"):
        """Encuentra un ítem por su ID"""
        return next((item for item in data_list if item[id_field] == item_id), None)
    
    def add_item(self, data_list, new_item):
        """Añade un nuevo ítem a una lista"""
        data_list.append(new_item)