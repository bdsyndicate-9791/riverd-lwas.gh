"""
Controlador del frontend para PyBlack
Se encarga de consumir las APIs del servicio persistente y preparar datos para las vistas
"""
import sys
import os
import json
import urllib.request
import urllib.parse
from urllib.error import URLError, HTTPError

# Asegurar que las rutas estén correctamente configuradas
sys.path.insert(0, '/home/bds/ophelia-software/riverd-lwas/pyblack')

from request_response import Response

# Importar el motor de plantillas
from template_engine import template_engine


class FrontendController:
    """Controlador principal para las vistas del frontend"""

    def __init__(self):
        # URL base del servicio persistente
        self.api_base_url = "http://localhost:8086"

    def _make_api_request(self, endpoint, method="GET", data=None):
        """Método auxiliar para hacer solicitudes al API persistente"""
        url = f"{self.api_base_url}{endpoint}"

        try:
            if method == "POST" and data:
                # Convertir datos a JSON
                json_data = json.dumps(data).encode('utf-8')
                req = urllib.request.Request(url, data=json_data, headers={
                    'Content-Type': 'application/json'
                }, method=method)
            else:
                req = urllib.request.Request(url, method=method)

            # Hacer la solicitud
            with urllib.request.urlopen(req) as response:
                response_data = response.read().decode('utf-8')
                return json.loads(response_data) if response_data else None
        except HTTPError as e:
            # Manejar errores HTTP
            print(f"HTTP Error {e.code}: {e.reason} for {url}")
            return None
        except URLError as e:
            # Manejar errores de URL
            print(f"URL Error: {e.reason} for {url}")
            return None
        except Exception as e:
            # Manejar otros errores
            print(f"Error making request to {url}: {e}")
            return None

    def home_handler(self, request):
        """Manejar la página de inicio"""
        # Obtener datos básicos del API
        status_data = self._make_api_request("/api/status")
        products = self._make_api_request("/api/products")

        # Preparar datos para la vista
        context = {
            "title": "Bienvenido a PyBlack Shop",
            "status": status_data,
            "products": products[:3] if products else [],  # Mostrar solo los primeros 3 productos
            "all_products_count": len(products) if products else 0
        }

        # Renderizar la vista
        html_content = self._render_template("home.html", context)
        return Response().html(html_content)

    def products_handler(self, request):
        """Manejar la página de productos"""
        # Obtener productos del API (mismo patrón que debug_handler)
        products = self._make_api_request("/api/products")

        context = {
            "title": "Productos Disponibles",
            "products": products if products else []
        }

        html_content = self._render_template("products.html", context)
        return Response().html(html_content)

    def product_detail_handler(self, request):
        """Manejar la página de detalle de producto"""
        product_id = int(request.route_params.get('product_id'))
        product = self._make_api_request(f"/api/product/{product_id}")

        if not product:
            # Si no se encuentra el producto, mostrar mensaje en la plantilla
            context = {
                "title": "Producto no encontrado",
                "product": None
            }
        else:
            context = {
                "title": f"Detalle - {product['name']}",
                "product": product
            }

        html_content = self._render_template("product_detail.html", context)
        return Response().html(html_content)

    def users_handler(self, request):
        """Manejar la página de usuarios"""
        users = self._make_api_request("/api/users")

        context = {
            "title": "Usuarios",
            "users": users
        }

        html_content = self._render_template("users.html", context)
        return Response().html(html_content)



    def api_status_handler(self, request):
        """Devolver el estado del API persistente"""
        status_data = self._make_api_request("/api/status")
        if status_data:
            return Response().json(status_data)
        else:
            return Response().json({"error": "No se pudo conectar con el servicio persistente"}, 500)

    def _render_template(self, template_name, context):
        """Renderizar una plantilla HTML con contexto usando el motor de plantillas"""
        try:
            # Leer la plantilla desde el directorio views
            with open(f"/home/bds/ophelia-software/riverd-lwas/python/webExample/views/{template_name}", 'r', encoding='utf-8') as f:
                template_content = f.read()

            print(f"DEBUG: Template {template_name} loaded, context: {list(context.keys()) if context else 'None'}")
            print(f"DEBUG: Context title value: {context.get('title', 'NOT FOUND')}")

            # Usar el motor de plantillas para renderizar
            result = template_engine.render(template_content, context)
            print(f"DEBUG: Template rendered successfully")
            return result
        except FileNotFoundError:
            # Plantilla por defecto si no existe el archivo
            error_msg = f"ERROR: Plantilla {template_name} no encontrada"
            print(error_msg)
            return f"<html><body><h1>{error_msg}</h1></body></html>"
        except Exception as e:
            import traceback
            error_msg = f"ERROR al renderizar plantilla {template_name}: {e}"
            print(error_msg)
            print(f"DEBUG: Context: {context}")
            print(f"Traceback: {traceback.format_exc()}")
            return f"<html><body><h1>{error_msg}</h1></body></html>"