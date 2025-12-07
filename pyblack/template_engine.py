"""
Sistema de plantillas para PyBlack Framework
Autor: Benjamin Samchez Cardenas
"""

import re
import json
from typing import Any, Dict, List, Union


class TemplateEngine:
    """
    Motor de plantillas para PyBlack Framework
    Soporta variables, condicionales, bucles y filtros
    """
    
    def __init__(self):
        self.filters = {
            'join': self._filter_join,
            'upper': self._filter_upper,
            'lower': self._filter_lower,
            'json': self._filter_json,
            'default': self._filter_default,
            'length': self._filter_length,
            'type': self._filter_type
        }
    
    def _filter_join(self, value: Union[List, tuple], separator: str = ', ') -> str:
        """Filtro para unir elementos de una lista con un separador"""
        return separator.join(map(str, value))
    
    def _filter_upper(self, value: str) -> str:
        """Filtro para convertir a mayúsculas"""
        return str(value).upper()
    
    def _filter_lower(self, value: str) -> str:
        """Filtro para convertir a minúsculas"""
        return str(value).lower()
    
    def _filter_json(self, value: Any) -> str:
        """Filtro para convertir a JSON"""
        return json.dumps(value, ensure_ascii=False)
    
    def _filter_default(self, value: Any, default: Any = '') -> Any:
        """Filtro para valor por defecto"""
        return value if value else default

    def _filter_length(self, value: Any) -> int:
        """Filtro para obtener la longitud de una lista o string"""
        if hasattr(value, '__len__'):
            return len(value)
        return 0

    def _filter_type(self, value: Any) -> str:
        """Filtro para obtener el tipo de una variable"""
        return type(value).__name__
    
    def _apply_filter(self, value: Any, filter_expr: str) -> Any:
        """Aplica un filtro a un valor"""
        if '|' in filter_expr:
            # Manejar cadena de filtros: value|filter1|filter2
            filters = filter_expr.split('|')
            current_value = value
            for f in filters:
                f = f.strip()
                if '(' in f:
                    # Filtro con argumento como join(', ')
                    match = re.match(r'(\w+)\((.*)\)', f)
                    if match:
                        name, args = match.groups()
                        args = args.strip().strip('"\'')
                        if name in self.filters:
                            current_value = self.filters[name](current_value, args)
                elif f in self.filters:
                    current_value = self.filters[f](current_value)
            return current_value
        else:
            # Filtro simple sin argumentos
            filter_name = filter_expr.strip()
            if filter_name in self.filters:
                return self.filters[filter_name](value)
            return value
    
    def _get_value_from_context(self, var_expr: str, context: Dict[str, Any]) -> Any:
        """Obtiene un valor de la variable desde el contexto"""
        var_expr = var_expr.strip()
        if '.' in var_expr:
            # Acceso a propiedades: obj.property
            parts = var_expr.split('.')
            current = context
            for part in parts:
                if isinstance(current, dict) and part in current:
                    current = current[part]
                else:
                    return None
            return current
        else:
            # Variable simple
            return context.get(var_expr)
    
    def _process_variables(self, template: str, context: Dict[str, Any]) -> str:
        """Procesa variables {{var}} y {{var|filter}}"""
        # Procesar variables con filtros: {{var|filter}}
        # Expresión regular para detectar {{ variable | filtro }}
        filter_pattern = r'\{\{\s*([^|]+?)\s*\|\s*([^\}]+?)\s*\}\}'
        for match in re.findall(filter_pattern, template):
            var_expr, filter_expr = match
            var_expr = var_expr.strip()
            filter_expr = filter_expr.strip()
            
            # Encontrar la expresión exacta en el template
            full_match = re.search(r'\{\{\s*' + re.escape(var_expr) + r'\s*\|\s*' + re.escape(filter_expr) + r'\s*\}\}', template)
            if full_match:
                value = self._get_value_from_context(var_expr, context)
                if value is not None:
                    processed_value = self._apply_filter(value, filter_expr)
                    template = template.replace(full_match.group(0), str(processed_value))
        
        # Procesar variables simples: {{var}}
        # Usar una expresión que no incluya variables ya procesadas con filtros
        simple_pattern = r'\{\{\s*([^{]+?)\s*\}\}'
        for var_expr in re.findall(simple_pattern, template):
            var_expr = var_expr.strip()
            # Asegurarse de que no contenga un filtro
            if '|' not in var_expr:
                value = self._get_value_from_context(var_expr, context)
                if value is not None:
                    if isinstance(value, (dict, list)):
                        str_value = json.dumps(value, ensure_ascii=False)
                    else:
                        str_value = str(value)
                    # Encontrar la expresión exacta en el template y reemplazarla
                    pattern = r'\{\{\s*' + re.escape(var_expr) + r'\s*\}\}'
                    template = re.sub(pattern, str_value, template)
        
        return template
    
    def _process_loops(self, template: str, context: Dict[str, Any]) -> str:
        """Procesa bucles {% for item in list %} ... {% endfor %} y {% for item in list %} ... {% else %} ... {% endfor %}"""
        while '{% for ' in template and '{% endfor %}' in template:
            # Primero intentar con patrón que incluye 'else'
            pattern_with_else = r'\{\%\s*for\s+(\w+)\s+in\s+(\w+)\s*\%\}(.*?)\{\%\s*else\s*\%\}(.*?)\{\%\s*endfor\s*\%\}'
            match = re.search(pattern_with_else, template, re.DOTALL)

            if match:
                item_var, list_var, loop_content, else_content = match.groups()

                # Obtener la lista del contexto
                list_val = context.get(list_var)
                if not isinstance(list_val, list):
                    # Si no es una lista válida, usar contenido else
                    replacement = else_content
                elif len(list_val) == 0:
                    # Si la lista está vacía, usar contenido else
                    replacement = else_content
                else:
                    # Si hay elementos, procesar normalmente
                    loop_result = ""
                    for item in list_val:
                        # Crear contexto para este ítem
                        item_context = context.copy()
                        item_context[item_var] = item

                        if isinstance(item, dict):
                            # Agregar propiedades del diccionario al contexto
                            item_context.update(item)

                        # Procesar el contenido del bucle con todos los elementos
                        item_content = self._process_template_recursive(loop_content, item_context)
                        loop_result += item_content

                    replacement = loop_result

                template = template.replace(match.group(0), replacement)
                continue

            # Si no hay 'else', usar el patrón normal
            pattern_no_else = r'\{\%\s*for\s+(\w+)\s+in\s+(\w+)\s*\%\}(.*?)\{\%\s*endfor\s*\%\}'
            match = re.search(pattern_no_else, template, re.DOTALL)

            if match:
                item_var, list_var, loop_content = match.groups()

                # Obtener la lista del contexto
                list_val = context.get(list_var)
                if not isinstance(list_val, list) or len(list_val) == 0:
                    # Si no es una lista o está vacía, reemplazar con vacío o procesar else si existe
                    template = template.replace(match.group(0), "")
                    continue

                # Generar contenido para cada ítem
                loop_result = ""
                for item in list_val:
                    # Crear contexto para este ítem
                    item_context = context.copy()
                    item_context[item_var] = item

                    if isinstance(item, dict):
                        # Agregar propiedades del diccionario al contexto
                        item_context.update(item)

                    # Procesar el contenido del bucle con todos los elementos
                    item_content = self._process_template_recursive(loop_content, item_context)
                    loop_result += item_content

                template = template.replace(match.group(0), loop_result)
            else:
                break

        return template
    
    def _process_conditionals(self, template: str, context: Dict[str, Any]) -> str:
        """Procesa condicionales {% if %} ... {% endif %} y {% if %} ... {% else %} ... {% endif %}"""
        while '{% if ' in template and '{% endif %}' in template:
            # Patrón para if-else-endif
            pattern_with_else = r'\{\%\s*if\s+([^\%]+?)\s*\%\}(.*?)\{\%\s*else\s*\%\}(.*?)\{\%\s*endif\s*\%\}'
            match = re.search(pattern_with_else, template, re.DOTALL)
            
            if match:
                condition, if_content, else_content = match.groups()
                
                if self._evaluate_condition(condition.strip(), context):
                    replacement = self._process_template_recursive(if_content, context)
                else:
                    replacement = self._process_template_recursive(else_content, context)
                
                template = template.replace(match.group(0), replacement)
                continue
            
            # Patrón para if-endif
            pattern_no_else = r'\{\%\s*if\s+([^\%]+?)\s*\%\}(.*?)\{\%\s*endif\s*\%\}'
            match = re.search(pattern_no_else, template, re.DOTALL)
            
            if match:
                condition, content = match.groups()
                
                if self._evaluate_condition(condition.strip(), context):
                    replacement = self._process_template_recursive(content, context)
                else:
                    replacement = ""
                
                template = template.replace(match.group(0), replacement)
            else:
                break
        
        return template
    
    def _process_template_recursive(self, template: str, context: Dict[str, Any]) -> str:
        """Procesa una plantilla recursivamente con todos los elementos"""
        # Procesar bucles
        template = self._process_loops(template, context)
        # Procesar condicionales
        template = self._process_conditionals(template, context)
        # Procesar variables
        template = self._process_variables(template, context)
        
        return template
    
    def _evaluate_condition(self, condition: str, context: Dict[str, Any]) -> bool:
        """Evalúa una condición simple"""
        condition = condition.strip()

        # Depuración - mostrar qué condición se está evaluando
        print(f"DEBUG _evaluate_condition: condition='{condition}', context keys={list(context.keys())}")

        # Caso: variable == 'valor' o variable == "valor"
        equality_match = re.match(r"(.+?)\s*==\s*(['\"])(.*?)\2", condition)
        if equality_match:
            var_expr = equality_match.group(1).strip()
            expected_value = equality_match.group(3)

            actual_value = self._get_value_from_context(var_expr, context)
            result = str(actual_value) == expected_value
            print(f"DEBUG equality: '{var_expr}' == '{expected_value}' -> '{actual_value}' == '{expected_value}' = {result}")
            return result

        # Caso: variable != 'valor'
        inequality_match = re.match(r"(.+?)\s*!=\s*(['\"])(.*?)\2", condition)
        if inequality_match:
            var_expr = inequality_match.group(1).strip()
            expected_value = inequality_match.group(3)

            actual_value = self._get_value_from_context(var_expr, context)
            result = str(actual_value) != expected_value
            print(f"DEBUG inequality: '{var_expr}' != '{expected_value}' -> '{actual_value}' != '{expected_value}' = {result}")
            return result

        # Caso: variable (evaluar si existe y es verdadero)
        if condition in context:
            value = context[condition]
            print(f"DEBUG simple condition: '{condition}' exists in context, value={value}, type={type(value)}, length={len(value) if hasattr(value, '__len__') else 'N/A'}")

            # Para listas, considerar vacía como falsa
            if isinstance(value, list):
                result = len(value) > 0
                print(f"DEBUG list evaluation: list has {len(value)} items, result={result}")
                return result
            # Para otros tipos, usar bool()
            result = bool(value)
            print(f"DEBUG other type evaluation: bool({value}) = {result}")
            return result

        # Acceso a propiedades como obj.property
        if '.' in condition:
            value = self._get_value_from_context(condition, context)
            result = bool(value)
            print(f"DEBUG property evaluation: '{condition}' -> {value}, result={result}")
            return result

        print(f"DEBUG condition not found: '{condition}' not in context, result=False")
        return False
    
    def render(self, template_content: str, context: Dict[str, Any] = None) -> str:
        """Renderiza una plantilla con el contexto proporcionado"""
        if context is None:
            context = {}
        
        # Realizar un procesamiento iterativo hasta que ya no haya cambios
        # o se alcance un número máximo de iteraciones para evitar bucles infinitos
        max_iterations = 5
        current_result = template_content
        prev_result = ""
        iteration = 0
        
        while current_result != prev_result and iteration < max_iterations:
            prev_result = current_result
            current_result = self._process_template_recursive(current_result, context)
            iteration += 1
        
        return current_result


# Instancia global del motor de plantillas para uso en PyBlack
template_engine = TemplateEngine()