#!/usr/bin/env python3
"""
Script de prueba para verificar serialización JSON en el framework
"""

import sys
sys.path.append('/home/bds/ophelia-software/riverd-lwas/pyblack')

import json

# Datos como se usan en el servicio
test_data = [
    {"id": 1, "name": "Laptop Gamer Pro", "price": 1299.99, "description": "Laptop de alta gama para gaming", "category": "Electrónica", "stock": 15},
    {"id": 2, "name": "Smartphone Ultra", "price": 899.99, "description": "Teléfono inteligente con cámara avanzada", "category": "Electrónica", "stock": 25}
]

print("Datos originales:")
print(repr(test_data))
print("\nCon json.dumps:")
json_str = json.dumps(test_data)
print(json_str)
print("\nRepresentación:")
print(repr(json_str))