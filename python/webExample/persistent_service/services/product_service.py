"""
Servicio para gestión de productos
"""

class ProductService:
    """Servicio para operaciones relacionadas con productos"""
    
    def __init__(self, api_data):
        self.api_data = api_data
    
    def get_all_products(self, category=None):
        """Obtiene todos los productos, opcionalmente filtrados por categoría"""
        if category:
            return [p for p in self.api_data.products if p["category"].lower() == category.lower()]
        return self.api_data.products
    
    def get_product_by_id(self, product_id):
        """Obtiene un producto por ID"""
        return self.api_data.find_item_by_id(self.api_data.products, product_id)
    
    def get_products_by_category(self, category_name):
        """Obtiene productos por categoría"""
        return [p for p in self.api_data.products if p["category"].lower() == category_name.lower()]
    
    def create_product(self, product_data):
        """Crea un nuevo producto"""
        # Validar campos requeridos
        required_fields = ["name", "price", "description", "category", "stock"]
        for field in required_fields:
            if field not in product_data:
                raise ValueError(f"Campo '{field}' es requerido")
        
        # Generar nuevo ID
        new_id = self.api_data.get_max_id(self.api_data.products) + 1
        
        new_product = {
            "id": new_id,
            "name": product_data["name"],
            "price": float(product_data["price"]),
            "description": product_data["description"],
            "category": product_data["category"],
            "stock": int(product_data["stock"])
        }
        
        self.api_data.add_item(self.api_data.products, new_product)
        return new_product
    
    def search_products(self, query):
        """Busca productos por nombre o categoría"""
        if not query:
            return self.api_data.products
            
        results = []
        for product in self.api_data.products:
            if query.lower() in product["name"].lower() or query.lower() in product["category"].lower():
                results.append(product)
        
        return results