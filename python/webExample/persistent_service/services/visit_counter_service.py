"""
Servicio para gestión del contador de visitas
"""

class VisitCounterService:
    """Servicio para operaciones relacionadas con el contador de visitas"""

    def __init__(self, api_data):
        self.api_data = api_data

    def increment_visits(self):
        """Incrementa el contador de visitas"""
        self.api_data.visits += 1
        return self.api_data.visits

    def get_visit_count(self):
        """Obtiene el contador actual de visitas"""
        return self.api_data.visits

    def reset_visits(self):
        """Reinicia el contador de visitas"""
        self.api_data.visits = 0
        return self.api_data.visits