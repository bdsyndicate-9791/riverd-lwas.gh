"""
PyBlack - Framework para workers efímeros y persistentes (Versión Avanzada)
Autor: Benjamin Samchez Cardenas
Descripción: Framework avanzado con routing, middleware y abstracciones completas
"""

import sys
import socket
import json
import logging
import signal
import os
import time
from typing import Dict, Any, Optional, Callable
from request_response import Request, Response
from router import Router, default_router
from middleware import MiddlewareManager


class WorkerFramework:
    """
    Clase principal del framework para crear workers efímeros o persistentes
    que se comunican con RiverD.
    """
    
    def __init__(self, mode: str = 'ephemeral', socket_fd: Optional[int] = None):
        """
        Inicializa el framework del worker
        
        Args:
            mode (str): 'ephemeral' o 'persistent' para definir el modo de operación
            socket_fd (int, optional): Descriptor de socket para comunicación con RiverD
        """
        self.mode = mode.lower()
        self.socket_fd = socket_fd
        self.socket = None
        self.running = True
        
        # Validar modo
        if self.mode not in ['ephemeral', 'persistent']:
            raise ValueError(f"Modo inválido: {mode}. Use 'ephemeral' o 'persistent'")
        
        # Configurar logging
        logging.basicConfig(
            level=logging.INFO,
            format='%(asctime)s - %(levelname)s - %(message)s'
        )
        self.logger = logging.getLogger(__name__)
        
        # Configurar el socket
        if self.socket_fd is not None:
            self.socket = socket.fromfd(self.socket_fd, socket.AF_UNIX, socket.SOCK_STREAM)
        else:
            # Para pruebas, crear socket directamente
            self.socket = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        
        # Configurar el handler de señales para apagar limpiamente
        signal.signal(signal.SIGINT, self._signal_handler)
        signal.signal(signal.SIGTERM, self._signal_handler)
        
        # Inicializar sistema de routing
        self.router = default_router
        
        # Inicializar sistema de middleware
        self.middleware_manager = MiddlewareManager()
        
        # Almacenar rutas registradas para información
        self.routes_info = []

    def _signal_handler(self, signum, frame):
        """Manejador de señales para apagar limpiamente"""
        self.logger.info(f"Recibida señal {signum}, apagando worker...")
        self.running = False
    
    def add_route(self, path: str, handler: Callable, methods: list = None):
        """Añade una ruta al worker"""
        if methods is None:
            methods = ['GET', 'POST', 'PUT', 'DELETE', 'PATCH']
        
        from .router import HTTPMethod
        method_enums = [HTTPMethod(m.upper()) for m in methods]
        
        self.router.add_route(path, handler, method_enums)
        self.routes_info.append({'path': path, 'methods': methods})
        
        self.logger.info(f"Ruta registrada: {', '.join(methods)} {path}")
    
    def add_middleware(self, middleware: Callable):
        """Añade un middleware al worker"""
        self.middleware_manager.add_middleware_by_function(middleware)
        self.logger.info(f"Middleware registrado: {middleware.__name__ if hasattr(middleware, '__name__') else str(middleware)}")
    
    def use_router(self, router: Router):
        """Establece un router personalizado"""
        self.router = router
    
    def process_request(self, raw_request: str) -> str:
        """
        Procesa una solicitud entrante y devuelve la respuesta
        """
        try:
            # Crear objeto Request
            request = Request(raw_request)
            
            # Ejecutar middlewares
            middleware_result = self.middleware_manager.process_request(request)
            if middleware_result is not None and isinstance(middleware_result, Response):
                return middleware_result.build_response()
            
            # Manejar la solicitud a través del router
            response = self.router.handle_request(request)
            
            # Añadir headers CORS si están presentes
            if hasattr(request, 'cors_headers'):
                for key, value in request.cors_headers.items():
                    response.headers[key] = value
            
            # Medir tiempo si se está usando timing middleware
            if hasattr(request, 'timing_start'):
                processing_time = time.perf_counter() - request.timing_start
                response.headers['X-Response-Time'] = f"{processing_time:.4f}s"
            
            return response.build_response()
            
        except Exception as e:
            self.logger.error(f"Error procesando solicitud: {e}")
            error_response = Response()
            error_response.status_code = 500
            error_response.body = f'Error interno: {str(e)}'
            error_response.headers['Content-Type'] = 'text/plain'
            return error_response.build_response()

    def run_ephemeral(self):
        """
        Ejecución para worker efímero - procesa una sola solicitud y termina
        """
        self.logger.info("Iniciando worker efímero avanzado")

        try:
            # Recibir solicitud del servidor
            raw_request = self.socket.recv(8192).decode('utf-8')

            # Procesar la solicitud
            response = self.process_request(raw_request)

            # Enviar respuesta
            self.socket.sendall(response.encode('utf-8'))

        except Exception as e:
            self.logger.error(f"Error en worker efímero: {e}")
        finally:
            # Cerrar socket y terminar (como debe ser para un worker efímero)
            if self.socket:
                self.socket.close()
            self.logger.info("Worker efímero terminado")
            # Solo salir del proceso hijo, no del proceso padre (servidor)
            # En el contexto de RiverD, simplemente terminamos la ejecución de este worker
            # El proceso se cierra, pero el servidor RiverD principal continúa
            exit(0)  # Usar exit() en lugar de sys.exit() para proceso hijo

    def run_persistent(self):
        """
        Ejecución para worker persistente - mantiene el proceso activo y procesa
        múltiples solicitudes
        """
        self.logger.info("Iniciando worker persistente avanzado")
        
        while self.running:
            try:
                # Recibir solicitud del servidor
                raw_request = self.socket.recv(8192).decode('utf-8')
                
                if not raw_request:
                    break  # Cliente cerró la conexión
                
                # Procesar la solicitud
                response = self.process_request(raw_request)
                
                # Enviar respuesta
                self.socket.sendall(response.encode('utf-8'))
                
                # En modo persistente, el socket se mantiene abierto para nuevas solicitudes
                
            except socket.error as e:
                self.logger.error(f"Error de socket en worker persistente: {e}")
                if self.running:  # Solo volver a intentar si no es un apagado
                    continue
                break
            except Exception as e:
                self.logger.error(f"Error en worker persistente: {e}")
                if self.running:  # Solo volver a intentar si no es un apagado
                    continue
                break
        
        # Cerrar socket al terminar
        if self.socket:
            self.socket.close()
        self.logger.info("Worker persistente terminado")

    def run(self):
        """
        Método principal para ejecutar el worker según su modo
        """
        self.logger.info(f"Iniciando PyBlack Framework en modo {self.mode}")
        
        if self.mode == 'ephemeral':
            self.run_ephemeral()
        elif self.mode == 'persistent':
            self.run_persistent()
    
    def get_routes_info(self):
        """Obtiene información sobre las rutas registradas"""
        return self.routes_info