"""
Script de utilidad para probar la conexión con el servicio persistente
"""
import urllib.request
import json


def test_api_connection():
    """Prueba la conexión con el API persistente"""
    base_url = "http://localhost:8086"
    
    print("Probando conexión con el servicio persistente en", base_url)
    
    # Probar endpoint de estado
    try:
        with urllib.request.urlopen(f"{base_url}/api/status") as response:
            data = json.loads(response.read().decode('utf-8'))
            print("✓ Conexión exitosa al servicio persistente")
            print(f"  Estado: {data.get('status', 'desconocido')}")
            print(f"  Modo: {data.get('mode', 'desconocido')}")
            print(f"  Servicio: {data.get('service', 'desconocido')}")
            return True
    except Exception as e:
        print(f"✗ Error conectando al servicio persistente: {e}")
        return False


def test_api_endpoints():
    """Prueba diferentes endpoints del API"""
    base_url = "http://localhost:8086"
    
    endpoints = [
        "/api/status",
        "/api/products", 
        "/api/users",
        "/api/products/category/Electrónica"
    ]
    
    print("\nProbando endpoints del API persistente:")
    
    for endpoint in endpoints:
        try:
            with urllib.request.urlopen(f"{base_url}{endpoint}") as response:
                print(f"✓ {endpoint}: {response.status} - {len(response.read())} bytes")
        except Exception as e:
            print(f"✗ {endpoint}: Error - {e}")


if __name__ == "__main__":
    success = test_api_connection()
    if success:
        test_api_endpoints()