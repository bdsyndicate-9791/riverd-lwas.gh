#!/usr/bin/env python3
"""
Script de prueba para el sistema de routing
"""

import sys
sys.path.append('/home/bds/ophelia-software/riverd-lwas/pyblack')

from router import Route
from request_response import HTTPMethod

# Crear una ruta de ejemplo
route = Route("/api/user/{user_id:int}", [HTTPMethod.GET], lambda x: x)

print(f"Ruta original: /api/user/{{user_id:int}}")
print(f"Patrón regex: {route.regex.pattern}")
print(f"Parámetros: {route.param_names}")

# Probar coincidencias
test_paths = [
    "/api/user/123",
    "/api/user/abc",
    "/api/user/123/extra",
    "/api/user/",
    "/api/user/456"
]

for path in test_paths:
    match = route.regex.match(path)
    if match:
        print(f"✓ '{path}' coincide. Parámetros: {match.groups()}")
    else:
        print(f"✗ '{path}' NO coincide")