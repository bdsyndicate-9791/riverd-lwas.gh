# Complete Manual of PyBlack Framework

> **Important Note:** This framework is in active development phase and is considered beta. Any feedback, suggestions, or bug reports are appreciated to continue improving its functionality and stability.

## Table of Contents
1. [Introduction](#introduction)
2. [Installation](#installation)
3. [Main Components](#main-components)
4. [Operation Modes](#operation-modes)
5. [Routing System](#routing-system)
6. [Middleware](#middleware)
7. [Request and Response](#request-and-response)
8. [Template Engine](#template-engine)
9. [Known Limitations](#known-limitations)
10. [How to Build an Ephemeral Application](#how-to-build-an-ephemeral-application)
11. [How to Create a Persistent Service](#how-to-create-a-persistent-service)

## Introduction

PyBlack is a framework for creating ephemeral and persistent workers in the RiverD server, with full support for routing, middleware, and advanced abstractions. It enables developers to create high-quality web applications and API services with a clean architecture and separation of concerns.

### Key Features

- Complete abstractions: Classes `Request` and `Response` with useful methods
- Advanced routing system: Support for parameterized routes and different HTTP methods
- Middleware: Middleware system for pre-processing requests
- Route parameters: Support for typed route parameters (e.g., `{user_id:int}`)
- Content management: Support for JSON, forms, and other content types
- Robust error handling: Integrated error handling system

## Installation

PyBlack does not require external installation, but is imported directly into your project:

```python
import sys
sys.path.append('/path/to/pyblack')

from pyblack.advanced_core import WorkerFramework
from pyblack.request_response import Response
from pyblack.router import get, post
from pyblack.middleware import logging_middleware
```

## Main Components

### WorkerFramework
Main class that manages the worker lifecycle. Allows creating ephemeral or persistent workers that communicate with RiverD.

### Request
Represents the incoming HTTP request. Provides methods to access query parameters, headers, request body, and more.

### Response
Represents the outgoing HTTP response. Allows building JSON, HTML, text, and other format responses.

### Router
Routing system to map URLs to handlers. Allows defining routes with parameters and different HTTP methods.

### Middleware
System for pre-processing requests. Enables implementing functionalities such as logging, authentication, CORS handling, etc.

## Operation Modes

PyBlack supports two operation modes:

### Ephemeral
- The worker processes a single request and then terminates its execution
- Ideal for simple tasks that do not require maintaining state between requests
- Uses fewer resources since it does not maintain an active process

### Persistent
- The worker keeps its process active and can process multiple requests
- Ideal for applications that need to maintain state or active connections
- Keeps data in memory between requests

## Routing System

The routing system allows defining HTTP routes using decorators or manual methods:

### Available Decorators
- `@get(path)`: Defines a GET route
- `@post(path)`: Defines a POST route
- `@put(path)`: Defines a PUT route
- `@delete(path)`: Defines a DELETE route
- `@patch(path)`: Defines a PATCH route

### Route Parameters
The system supports typed parameters in routes:
- `{id:int}` - Integer parameter
- `{name:string}` - Text parameter
- `{uuid:uuid}` - UUID parameter (standard format)

### Router Limitations
- The router uses regular expressions for route matching, which can result in problems with complex or nested routes
- There is no explicit system to detect duplicate or ambiguous routes
- Routes with parameters must be defined with specific types; otherwise, they are assumed to be 'string'

## Middleware

The middleware system allows processing requests before they reach handlers, enabling functionalities such as logging, authentication, CORS handling, etc.

### Middleware Types
- Function middleware: Function that receives a request and returns a response or None
- Class middleware: Class that implements the `__call__` method with processing logic

### How to Create Middleware as Function
```python
def timing_middleware(request):
    import time
    start = time.time()
    request.start_time = start  # Store information in the request
    return None  # Continue with the middleware chain

def auth_middleware(request):
    # Verify authentication
    auth_header = request.get_header("authorization")
    if not auth_header:
        # If there is no authorization, return response directly
        return Response().text("Unauthorized", 401)
    return None  # Continue with the middleware chain
```

### How to Create Middleware as Class
```python
class LoggerMiddleware:
    def __call__(self, request):
        start_time = time.time()
        print(f"[{time.strftime('%Y-%m-%d %H:%M:%S')}] {request.method} {request.path}")
        request.processing_start_time = start_time
        return None  # Do not interrupt the chain
```

### How to Add Middlewares to a Worker
```python
# For middleware as function
worker.add_middleware(timing_middleware)
worker.add_middleware(auth_middleware)

# Middleware can be added anytime before starting the worker
```

### Available Functions
- `add_middleware(middleware)`: Adds a middleware to the worker
- Execution in FIFO order (the first added is the first to execute)

### Middleware Limitations
- Middlewares execute sequentially and may affect performance if not optimized
- If a middleware returns a response, the middleware chain is interrupted
- Middlewares cannot modify the original request persistently for all subsequent middlewares beyond adding properties to the Request object

## Request and Response

### Request Class
Provides methods to access:
- HTTP Headers: `get_header(name, default)`
- Query parameters: `get_query_param(name, default)`
- Body as JSON: `get_body_json()`
- Form data: `get_form_data()`

### Response Class
Offers methods to build responses:
- `json(data, status_code)`: Builds JSON response
- `text(text, status_code)`: Builds text response
- `html(html, status_code)`: Builds HTML response

### Request/Response Limitations
- JSON and form parsing is simple and does not have automatic validation support
- No support for data streaming
- Cookies are handled in a basic manner, without advanced security features

## Template Engine

PyBlack includes a template engine that supports:
- Variables: `{{variable}}`
- Variables with filters: `{{variable|filter}}`
- Conditionals: `{% if condition %}...{% endif %}`
- Loops: `{% for item in list %}...{% endfor %}`
- Loops with else: `{% for item in list %}...{% else %}...{% endfor %}`

### Available Filters
- `join`: Joins list elements with a separator
- `upper`/`lower`: Converts to uppercase/lowercase
- `json`: Converts to JSON format
- `default`: Default value if variable is falsy
- `length`: Gets the length of a list or string
- `type`: Gets the type of the variable

### Template Engine Limitations
- Does not support all advanced features of engines like Jinja2 or Django Templates
- Regular expressions used for processing may have problems with deeply nested structures
- No support for template inheritance or extendable blocks
- The system may have problems with special character strings or complex nesting
- Processing of nested loops may have unexpected behavior in certain cases

## Known Limitations

### General Limitations
- No support for WebSocket or protocols different from HTTP
- The framework does not include ORM functionalities for databases
- No integrated authentication system beyond basic middleware
- Error handling is simple and does not include advanced traceability

### Router Limitations
- Regular expressions may fail with special characters in routes
- No support for routes with complex expressions
- The order of route definitions may affect matching

### Template Engine Limitations
- The system has not been completely tested with complex nested structures
- May have problems with nested loops and conditionals inside loops
- No support for inclusive templates or imports

## How to Build an Ephemeral Application

Ephemeral applications process a single request and terminate execution. They are ideal for simple tasks or that do not require maintaining state.

### Basic Example

```python
import sys
import time

# Add pyblack directory to path to import modules
sys.path.append('/path/to/pyblack')

from advanced_core import WorkerFramework
from request_response import Response
from router import get, post

@get("/api/status")
def status_handler(request):
    """Endpoint to check service status"""
    return Response().json({
        "status": "ok",
        "timestamp": time.time(),
        "mode": "ephemeral",
        "message": "Hello from ephemeral worker!"
    })

@get("/api/user/{user_id:int}")
def user_handler(request):
    """Endpoint to get user information by ID"""
    user_id = request.route_params.get('user_id')
    return Response().json({
        "user_id": int(user_id),
        "name": f"User {user_id}",
        "type": "ephemeral"
    })

def main():
    # Get socket descriptor from argument (provided by RiverD)
    if len(sys.argv) > 1:
        try:
            socket_fd = int(sys.argv[1])
        except ValueError:
            print("Error: Argument must be a socket descriptor number")
            sys.exit(1)
    else:
        # For local testing, socket_fd will be None
        socket_fd = None

    # Create framework instance in ephemeral mode
    worker = WorkerFramework(mode='ephemeral', socket_fd=socket_fd)

    # Optional: Add middlewares
    # worker.add_middleware(my_middleware)

    # Start the worker
    worker.run()

if __name__ == '__main__':
    main()
```

### Ephemeral Applications Characteristics
- Each request creates a new worker instance
- No data persistence between requests
- Ideal for simple and quick operations
- Efficient resource usage for lightweight applications

## How to Create a Persistent Service

Persistent services keep their process active and can process multiple requests, keeping data in memory between requests.

### Basic Example

```python
import sys
import time

# Add pyblack directory to path to import modules
sys.path.append('/path/to/pyblack')

from advanced_core import WorkerFramework
from request_response import Response
from router import get, post
from middleware import logging_middleware

# Persistent data for the API
API_DATA = {
    "products": [
        {"id": 1, "name": "Product 1", "price": 100.0, "stock": 10},
        {"id": 2, "name": "Product 2", "price": 200.0, "stock": 5}
    ],
    "users": [
        {"id": 1, "name": "User 1", "email": "user@example.com"}
    ]
}

@get("/api/status")
def status_handler(request):
    """Endpoint to check service status"""
    return Response().json({
        "status": "ok",
        "timestamp": time.time(),
        "mode": "persistent",
        "service": "Persistent PyBlack Service"
    })

@get("/api/products")
def get_products(request):
    """Get all products"""
    return Response().json(API_DATA["products"])

@post("/api/products")
def create_product(request):
    """Create a new product"""
    json_data = request.get_body_json()

    # Generate new ID
    new_id = max([p["id"] for p in API_DATA["products"]], default=0) + 1

    new_product = {
        "id": new_id,
        "name": json_data["name"],
        "price": float(json_data["price"]),
        "stock": int(json_data["stock"])
    }

    API_DATA["products"].append(new_product)

    return Response().json(new_product, status_code=201)

def main():
    socket_fd = int(sys.argv[1]) if len(sys.argv) > 1 else None
    worker = WorkerFramework(mode='persistent', socket_fd=socket_fd)

    # Add logging middleware
    worker.add_middleware(logging_middleware)

    worker.run()

if __name__ == '__main__':
    main()
```

### Persistent Services Characteristics
- The process remains active and can process multiple requests
- Due to the process remaining active, data can be maintained in memory between requests
- Ideal for APIs that require complex operations or state maintenance
- More efficient for applications with high concurrency
- Python manages memory automatically, so there is no need for manual memory control

### Special Considerations for Persistent Services
- It is important to properly manage the service lifecycle
- The framework includes signal handling for clean shutdown
- It is recommended to include logging and monitoring middleware
- Error handling must be robust to avoid service failure