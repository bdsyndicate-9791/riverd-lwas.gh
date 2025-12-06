#!/usr/bin/env python3
"""
Worker efímero para phpwkd en Python
Despliega una página de ejemplo siguiendo la arquitectura de socketpair
Se ejecuta una vez por solicitud
"""

import sys
import os
import json
import urllib.parse
from datetime import datetime


class EphemeralPythonWorker:
    def __init__(self, socket_fd):
        """Inicializa el worker con el descriptor de archivo del socketpair"""
        self.socket_fd = int(socket_fd)

    def read_request(self):
        """Lee la solicitud HTTP del descriptor de archivo"""
        data = b''
        content_length = 0

        # Leer la solicitud en bloques
        headers_found = False
        while not headers_found:
            try:
                chunk = os.read(self.socket_fd, 8192)
                if not chunk:
                    break
                data += chunk

                # Verificar si ya recibimos todos los headers (fin con \r\n\r\n)
                if b"\r\n\r\n" in data:
                    headers_found = True
                    # Decodificar solo los headers para buscar Content-Length
                    headers_part = data.split(b"\r\n\r\n")[0].decode('utf-8', errors='ignore')
                    if "Content-Length:" in headers_part or "content-length:" in headers_part:
                        for line in headers_part.split("\r\n"):
                            if line.lower().startswith("content-length:"):
                                try:
                                    content_length = int(line.split(":")[1].strip())
                                except ValueError:
                                    pass
                    break
            except OSError:
                break

        # Si hay cuerpo y conocemos su longitud, leerlo también
        if content_length > 0 and b"\r\n\r\n" in data:
            body_start = data.find(b"\r\n\r\n") + 4
            body_read = len(data) - body_start
            while body_read < content_length:
                try:
                    remaining = content_length - body_read
                    chunk = os.read(self.socket_fd, min(8192, remaining))
                    if not chunk:
                        break
                    data += chunk
                    body_read += len(chunk)
                except OSError:
                    break

        return data.decode('utf-8', errors='ignore') if data else None

    def process_request(self, request):
        """Procesa la solicitud HTTP y devuelve una respuesta"""
        if not request:
            return self.build_400_response("Solicitud vacía")

        # Eliminar espacios en blanco iniciales que pueden causar problemas
        request = request.lstrip()

        # Parsear la solicitud HTTP
        lines = request.split("\r\n")
        if not lines or not lines[0]:
            return self.build_400_response("Solicitud inválida")

        first_line = lines[0]
        parts = first_line.split(" ")

        method = parts[0] if len(parts) > 0 else 'GET'
        uri = parts[1] if len(parts) > 1 else '/'
        # La versión HTTP no se usa en este contexto pero se podría validar

        # Extraer headers
        headers = {}
        body_start = -1
        for i, line in enumerate(lines[1:], 1):
            if line == "":
                body_start = i + 1
                break
            if ":" in line:
                header_parts = line.split(":", 1)
                if len(header_parts) == 2:
                    headers[header_parts[0].strip()] = header_parts[1].strip()

        # Procesar diferentes rutas
        return self.route_request(method, uri)

    def route_request(self, method, uri):
        """Rutea la solicitud a la función correspondiente"""
        # Decodificar URI
        decoded_uri = urllib.parse.unquote(uri)

        if decoded_uri in ["/", "/index.html"]:
            return self.build_index_page()
        elif decoded_uri == "/estado":
            return self.build_estado_page()
        elif decoded_uri == "/stats":
            return self.build_stats_page()
        elif decoded_uri == "/python-info":
            return self.build_python_info_page()
        else:
            return self.build_404_page(decoded_uri)

    def build_index_page(self):
        """Construye la página principal"""
        python_version = sys.version.split()[0]
        pid = os.getpid()

        html = f"""<!DOCTYPE html>
<html lang="es">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Worker Efímero Python - PHPWKD</title>
    <style>
        * {{ margin: 0; padding: 0; box-sizing: border-box; }}
        body {{ font-family: "Arial", sans-serif; background: linear-gradient(135deg, #4b6cb7 0%, #182848 100%); color: white; min-height: 100vh; display: flex; flex-direction: column; align-items: center; justify-content: center; padding: 20px; }}
        .container {{ max-width: 800px; text-align: center; background: rgba(255, 255, 255, 0.1); backdrop-filter: blur(10px); border-radius: 20px; padding: 40px; box-shadow: 0 8px 32px rgba(0, 0, 0, 0.3); }}
        h1 {{ font-size: 2.5em; margin-bottom: 20px; text-shadow: 2px 2px 4px rgba(0, 0, 0, 0.5); }}
        .subtitle {{ font-size: 1.2em; margin-bottom: 30px; opacity: 0.9; }}
        .features {{ margin-top: 30px; text-align: left; }}
        .feature {{ background: rgba(255, 255, 255, 0.1); border-radius: 10px; padding: 15px; margin: 10px 0; }}
        .feature h4 {{ color: #4dccff; margin-bottom: 8px; }}
        .routes {{ margin-top: 20px; text-align: left; }}
        .routes a {{ color: #aaffaa; text-decoration: none; display: block; margin: 8px 0; padding: 10px; background: rgba(255, 255, 255, 0.1); border-radius: 5px; transition: background 0.3s; }}
        .routes a:hover {{ background: rgba(255, 255, 255, 0.2); }}
        .python-info {{ background: rgba(255, 215, 0, 0.2); border-radius: 10px; padding: 15px; margin-top: 20px; text-align: center; }}
    </style>
</head>
<body>
    <div class="container">
        <h1>🐍 Worker Efímero Python PHPWKD</h1>
        <div class="subtitle">Servidor de aplicaciones con workers efímeros en Python</div>

        <div class="python-info">
            <h3>Ejecutándose en Python</h3>
            <p>Versión: {python_version}</p>
            <p>PID: {pid}</p>
        </div>

        <div class="features">
            <div class="feature">
                <h4>🔄 Workers Efímeros</h4>
                <p>Este worker se ejecuta una vez por solicitud</p>
            </div>
            <div class="feature">
                <h4>⚡ Ejecución Rápida</h4>
                <p>Sin overhead de persistencia innecesaria</p>
            </div>
            <div class="feature">
                <h4>🔒 Aislamiento Total</h4>
                <p>Cada solicitud se procesa en un nuevo proceso</p>
            </div>
        </div>

        <div class="routes">
            <h3>🔗 Rutas Disponibles:</h3>
            <a href="/">/ - Página principal (esta página)</a>
            <a href="/estado">/estado - Información del worker</a>
            <a href="/stats">/stats - Estadísticas técnicas</a>
            <a href="/python-info">/python-info - Información de Python</a>
        </div>
    </div>
</body>
</html>"""

        return self.build_http_response(html, 200, 'text/html; charset=utf-8')

    def build_estado_page(self):
        """Construye la página de estado del worker"""
        data = {
            'worker_id': os.getpid(),
            'fecha_creacion': datetime.now().isoformat(),
            'python_version': sys.version,
            'python_implementation': sys.implementation.name,
            'platform': sys.platform,
            'executable': sys.executable,
            'cwd': os.getcwd(),
            'argv': sys.argv
        }

        content_json = json.dumps(data, indent=2, ensure_ascii=False)

        html = f"""<!DOCTYPE html>
<html lang="es">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Estado del Worker Python - PHPWKD</title>
    <style>
        body {{ font-family: "Courier New", monospace; background: #1a1a1a; color: #4dff88; padding: 20px; margin: 0; }}
        pre {{ background: #000; padding: 20px; border-radius: 5px; overflow: auto; white-space: pre-wrap; color: #4dff88; }}
        h1 {{ color: #4dff88; border-bottom: 2px solid #4dff88; padding-bottom: 10px; }}
        .back-link {{ margin-top: 20px; }}
        .back-link a {{ color: #55aaff; text-decoration: none; }}
    </style>
</head>
<body>
    <h1>Estado del Worker Python</h1>
    <pre>{content_json}</pre>
    <div class="back-link">
        <a href="/">← Volver a la página principal</a>
    </div>
</body>
</html>"""

        return self.build_http_response(html, 200, 'text/html; charset=utf-8')

    def build_stats_page(self):
        """Construye la página de estadísticas"""
        import resource
        
        stats = {
            'pid': os.getpid(),
            'python_version': sys.version,
            'platform': sys.platform,
            'start_time': datetime.now().isoformat(),
            'memory_usage_kb': resource.getrusage(resource.RUSAGE_SELF).ru_maxrss,
            'user_time_seconds': resource.getrusage(resource.RUSAGE_SELF).ru_utime,
            'system_time_seconds': resource.getrusage(resource.RUSAGE_SELF).ru_stime,
        }

        content = json.dumps(stats, indent=2, ensure_ascii=False)
        return self.build_http_response(content, 200, 'application/json')

    def build_python_info_page(self):
        """Construye la página con información específica de Python"""
        import platform

        info = {
            'python_version': sys.version,
            'python_implementation': sys.implementation.name,
            'python_compiler': platform.python_compiler(),
            'platform': platform.platform(),
            'architecture': platform.architecture(),
            'processor': platform.processor(),
            'machine': platform.machine(),
            'node': platform.node(),
            'release': platform.release(),
            'system': platform.system(),
        }

        content_json = json.dumps(info, indent=2, ensure_ascii=False)

        html = f"""<!DOCTYPE html>
<html lang="es">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Info Python - PHPWKD</title>
    <style>
        body {{ font-family: Arial, sans-serif; background: #f8f9fa; color: #212529; padding: 20px; margin: 0; }}
        .card {{ background: white; border-radius: 8px; padding: 20px; margin: 10px 0; box-shadow: 0 2px 4px rgba(0,0,0,0.1); }}
        h1, h2 {{ color: #495057; }}
        .back-link {{ margin-top: 20px; }}
        .back-link a {{ color: #0d6efd; text-decoration: none; }}
        .info-grid {{ display: grid; grid-template-columns: repeat(auto-fill, minmax(300px, 1fr)); gap: 15px; margin-top: 20px; }}
        .info-item {{ background: #e9ecef; padding: 10px; border-radius: 5px; }}
        .info-key {{ font-weight: bold; color: #495057; }}
    </style>
</head>
<body>
    <h1>Información de Python</h1>

    <div class="info-grid">
        <div class="info-item">
            <span class="info-key">Versión Python:</span> {info['python_version'].split()[0]}
        </div>
        <div class="info-item">
            <span class="info-key">Implementación:</span> {info['python_implementation']}
        </div>
        <div class="info-item">
            <span class="info-key">Sistema:</span> {info['system']}
        </div>
        <div class="info-item">
            <span class="info-key">Arquitectura:</span> {' '.join(info['architecture'])}
        </div>
    </div>

    <div class="card">
        <h2>Detalles del Sistema</h2>
        <pre>{content_json}</pre>
    </div>

    <div class="back-link">
        <a href="/">← Volver a la página principal</a>
    </div>
</body>
</html>"""

        return self.build_http_response(html, 200, 'text/html; charset=utf-8')

    def build_404_page(self, uri):
        """Construye la página 404"""
        html = f"""<!DOCTYPE html>
<html lang="es">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>404 - Página no encontrada</title>
    <style>
        body {{ font-family: Arial, sans-serif; display: flex; justify-content: center; align-items: center; height: 100vh; margin: 0; background: #f0f0f0; }}
        .error-container {{ text-align: center; padding: 40px; background: white; border-radius: 10px; box-shadow: 0 4px 6px rgba(0,0,0,0.1); }}
        h1 {{ color: #e74c3c; font-size: 3em; margin-bottom: 10px; }}
        p {{ color: #7f8c8d; margin-bottom: 20px; }}
        a {{ color: #3498db; text-decoration: none; }}
    </style>
</head>
<body>
    <div class="error-container">
        <h1>404</h1>
        <p>La ruta <strong>{uri}</strong> no fue encontrada.</p>
        <p><a href="/">← Volver a la página principal</a></p>
    </div>
</body>
</html>"""

        return self.build_http_response(html, 404, 'text/html; charset=utf-8')

    def build_400_response(self, message):
        """Construye una respuesta de error 400"""
        html = f'''<!DOCTYPE html>
<html>
<head>
    <title>400 - Solicitud incorrecta</title>
</head>
<body>
    <h1>400 - Solicitud incorrecta</h1>
    <p>{message}</p>
</body>
</html>'''
        
        return self.build_http_response(html, 400, 'text/html')

    def build_http_response(self, content, status_code=200, content_type='text/html'):
        """Construye una respuesta HTTP completa"""
        status_text = {
            200: 'OK',
            400: 'Bad Request',
            404: 'Not Found',
            500: 'Internal Server Error'
        }.get(status_code, 'OK')
        
        response = f"HTTP/1.1 {status_code} {status_text}\r\n"
        response += f"Content-Type: {content_type}\r\n"
        # Codificar contenido para obtener la longitud correcta
        content_bytes = content.encode('utf-8')
        response += f"Content-Length: {len(content_bytes)}\r\n"
        response += "Connection: close\r\n"
        response += "X-Powered-By: Python-Ephemeral-Worker\r\n"
        response += "\r\n"
        response += content
        
        return response

    def send_response(self, response):
        """Envía la respuesta al servidor a través del descriptor de archivo"""
        try:
            # Codificar la respuesta a bytes
            response_bytes = response.encode('utf-8')

            # Escribir toda la respuesta al descriptor de archivo
            total_sent = 0
            while total_sent < len(response_bytes):
                sent = os.write(self.socket_fd, response_bytes[total_sent:])
                total_sent += sent

        except Exception as e:
            # Si hay un error al enviar la respuesta original, intentar enviar un error
            error_response = self.build_http_response(
                f"Error al enviar respuesta: {str(e)}",
                500,
                'text/plain'
            )
            try:
                error_response_bytes = error_response.encode('utf-8')
                total_sent = 0
                while total_sent < len(error_response_bytes):
                    sent = os.write(self.socket_fd, error_response_bytes[total_sent:])
                    total_sent += sent
            except:
                pass  # Si ni siquiera podemos enviar el error, no hacer nada

    def run(self):
        """Ejecución del worker - una sola vez para solicitudes efímeras"""
        try:
            # Leer la solicitud
            request = self.read_request()
            if request is None:
                # Enviar respuesta de error si no hay solicitud
                error_response = self.build_400_response("No se recibió solicitud")
                self.send_response(error_response)
                return

            # Procesar la solicitud
            response = self.process_request(request)

            # Enviar respuesta
            self.send_response(response)

        except Exception as e:
            # En caso de error, enviar respuesta de error
            error_response = self.build_http_response(
                f"Error interno del worker: {str(e)}",
                500,
                'text/plain'
            )
            try:
                self.send_response(error_response)
            except:
                pass  # Si no se puede enviar la respuesta de error, no hacer nada
        finally:
            try:
                os.close(self.socket_fd)
            except:
                pass


def main():
    if len(sys.argv) < 2:
        print("Error: Se requiere el file descriptor del socket", file=sys.stderr)
        sys.exit(1)

    socket_fd = sys.argv[1]
    worker = EphemeralPythonWorker(int(socket_fd))
    worker.run()


if __name__ == "__main__":
    main()