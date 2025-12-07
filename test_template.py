import sys
sys.path.append('/home/bds/ophelia-software/riverd-lwas/pyblack')

from template_engine import template_engine

# Test simple
template = "<h1>{{title}}</h1>"
context = {"title": "Test Title"}

result = template_engine.render(template, context)
print("Resultado:", result)