"""
PyBlack - Framework para workers efímeros y persistentes
Autor: Benjamin Samchez Cardenas
Descripción: Framework avanzado con routing, middleware y abstracciones completas
"""
import sys
import socket
import json
import logging
import signal
import os
import re
from urllib.parse import parse_qs, urlparse
from typing import Dict, Any, Callable, List, Optional, Union
from enum import Enum


class HTTPMethod(Enum):
    """Enum para métodos HTTP"""
    GET = "GET"
    POST = "POST"
    PUT = "PUT"
    DELETE = "DELETE"
    PATCH = "PATCH"
    HEAD = "HEAD"
    OPTIONS = "OPTIONS"


class Request:
    """Clase para representar una solicitud HTTP entrante"""
    
    def __init__(self, raw_request: str):
        self.raw_request = raw_request
        self.method: str = ""
        self.path: str = ""
        self.query_params: Dict[str, Any] = {}
        self.headers: Dict[str, str] = {}
        self.body: str = ""
        self.json_data: Optional[Dict[str, Any]] = None
        self.form_data: Dict[str, Any] = {}
        self.route_params: Dict[str, str] = {}
        self.client_ip: str = ""
        
        self._parse_request(raw_request)

    def _parse_request(self, raw_request: str):
        """Parsea la solicitud HTTP"""
        try:
            # Dividir solicitud en líneas
            lines = raw_request.split('\r\n')
            if not lines:
                return
            
            # Parsear línea de solicitud
            request_line = lines[0]
            parts = request_line.split(' ')
            if len(parts) >= 3:
                self.method, path_with_query, _ = parts[0], parts[1], parts[2]
            
            # Parsear path y query params
            parsed_url = urlparse(path_with_query)
            self.path = parsed_url.path
            self.query_params = parse_qs(parsed_url.query, keep_blank_values=True)
            
            # Parsear headers y body
            headers = {}
            body = ""
            header_end_idx = -1
            
            for i, line in enumerate(lines[1:], 1):
                if line == "":
                    header_end_idx = i
                    break
                if ':' in line:
                    key, value = line.split(':', 1)
                    headers[key.strip().lower()] = value.strip()
            
            if header_end_idx != -1 and header_end_idx + 1 < len(lines):
                body = '\r\n'.join(lines[header_end_idx + 1:])
            
            self.headers = headers
            self.body = body
            
            # Parsear JSON si el content-type es application/json
            if headers.get('content-type', '').startswith('application/json'):
                try:
                    self.json_data = json.loads(body)
                except json.JSONDecodeError:
                    pass
            
            # Parsear form data si el content-type es application/x-www-form-urlencoded
            if headers.get('content-type', '').startswith('application/x-www-form-urlencoded'):
                try:
                    self.form_data = parse_qs(body, keep_blank_values=True)
                    # Simplificar valores de un solo elemento
                    for key, value_list in self.form_data.items():
                        if len(value_list) == 1:
                            self.form_data[key] = value_list[0]
                except:
                    pass
        except Exception as e:
            logging.error(f"Error parsing request: {e}")
    
    def get_header(self, name: str, default: str = "") -> str:
        """Obtiene un header por nombre"""
        return self.headers.get(name.lower(), default)
    
    def get_query_param(self, name: str, default: str = "") -> str:
        """Obtiene un parámetro de query por nombre"""
        value = self.query_params.get(name, [])
        return value[0] if value else default
    
    def get_body_json(self) -> Optional[Dict[str, Any]]:
        """Obtiene el cuerpo como JSON"""
        return self.json_data
    
    def get_form_data(self) -> Dict[str, Any]:
        """Obtiene los datos del formulario"""
        return self.form_data


class Response:
    """Clase para representar una respuesta HTTP"""
    
    def __init__(self, body: Union[str, Dict[str, Any]] = "", status_code: int = 200, headers: Optional[Dict[str, str]] = None):
        self.body = body
        self.status_code = status_code
        self.headers = headers or {}
        self.cookies: Dict[str, str] = {}
    
    def json(self, data: Dict[str, Any], status_code: int = 200) -> 'Response':
        """Crea una respuesta JSON"""
        self.body = data
        self.status_code = status_code
        self.headers['Content-Type'] = 'application/json'
        return self
    
    def text(self, text: str, status_code: int = 200) -> 'Response':
        """Crea una respuesta de texto"""
        self.body = text
        self.status_code = status_code
        self.headers['Content-Type'] = 'text/plain'
        return self
    
    def html(self, html: str, status_code: int = 200) -> 'Response':
        """Crea una respuesta HTML"""
        self.body = html
        self.status_code = status_code
        self.headers['Content-Type'] = 'text/html'
        return self
    
    def set_cookie(self, name: str, value: str, expires: Optional[str] = None, path: str = "/"):
        """Establece una cookie"""
        cookie = f"{name}={value}; Path={path}"
        if expires:
            cookie += f"; Expires={expires}"
        self.cookies[name] = cookie
    
    def build_response(self) -> str:
        """Construye la respuesta HTTP para enviar al servidor"""
        # Convertir body a string si es un diccionario
        if isinstance(self.body, dict):
            body_str = json.dumps(self.body)
        else:
            body_str = str(self.body)
        
        # Ajustar Content-Length
        self.headers['Content-Length'] = str(len(body_str.encode('utf-8')))
        
        # Construir respuesta
        status_texts = {
            200: "OK",
            201: "Created",
            400: "Bad Request",
            401: "Unauthorized",
            403: "Forbidden",
            404: "Not Found",
            500: "Internal Server Error"
        }
        status_text = status_texts.get(self.status_code, "Unknown")
        
        response_lines = [f"HTTP/1.1 {self.status_code} {status_text}"]
        
        # Añadir headers
        for key, value in self.headers.items():
            response_lines.append(f"{key}: {value}")
        
        # Añadir cookies
        for cookie in self.cookies.values():
            response_lines.append(f"Set-Cookie: {cookie}")
        
        response_lines.append("")  # Línea vacía entre headers y body
        response_lines.append(body_str)
        
        return '\r\n'.join(response_lines)