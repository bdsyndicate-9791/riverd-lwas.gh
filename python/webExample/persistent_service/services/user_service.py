"""
Servicio para gestión de usuarios
"""

class UserService:
    """Servicio para operaciones relacionadas con usuarios"""
    
    def __init__(self, api_data):
        self.api_data = api_data
    
    def get_all_users(self):
        """Obtiene todos los usuarios"""
        return self.api_data.users
    
    def get_user_by_id(self, user_id):
        """Obtiene un usuario por ID"""
        return self.api_data.find_item_by_id(self.api_data.users, user_id)