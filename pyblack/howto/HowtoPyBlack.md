# PyBlack Framework Usage Manual

## Table of Contents

1. [Introduction](#introduction)
2. [Installation](#installation)
3. [Basic Concepts](#basic-concepts)
4. [Creating Ephemeral Workers](#creating-ephemeral-workers)
5. [Creating Persistent Workers](#creating-persistent-workers)
6. [Routing System](#routing-system)
7. [Middleware](#middleware)
8. [Handling Requests and Responses](#handling-requests-and-responses)
9. [Configuration with RiverD](#configuration-with-riverd)
10. [Best Practices](#best-practices)

## Introduction

PyBlack is a professional framework for creating ephemeral and persistent workers in the RiverD server, with full support for routing, middleware, and advanced abstractions.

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

## Basic Concepts

### Operation Modes

PyBlack supports two operation modes:

- **Ephemeral**: The worker processes a single request and then terminates
- **Persistent**: The worker keeps its process active and can process multiple requests

### Main Components

1. **WorkerFramework**: Main class that manages the worker lifecycle
2. **Request**: Represents the incoming HTTP request
3. **Response**: Represents the outgoing HTTP response
4. **Router**: Routing system to map URLs to handlers
5. **Middleware**: System for pre-processing requests

## Creating Ephemeral Workers

Ephemeral workers process a single request and terminate. They are ideal for simple tasks that do not require maintaining state between requests.

### Basic Example

```python
import sys
import os
import time

# Add pyblack directory to path to import modules
sys.path.append('/home/bds/ophelia-software/riverd-lwas/pyblack')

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

@post("/api/data")
def data_handler(request):
    """Endpoint to receive data"""
    json_data = request.get_body_json()
    return Response().json({
        "received_data": json_data,
        "method": "POST",
        "path": "/api/data",
        "processed_by": "ephemeral_worker"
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

    # Run the worker
    worker.run()

if __name__ == '__main__':
    main()
```

### Ephemeral Workers Characteristics

- Process a single request and terminate
- Ideal for simple and autonomous operations
- Less resource overhead
- Greater isolation between requests

## Creating Persistent Workers

Persistent workers keep their process active and can process multiple requests, which is more efficient for high-load applications.

### Basic Example

```python
import sys
import os
import time

# Add pyblack directory to path to import modules
sys.path.append('/home/bds/ophelia-software/riverd-lwas/pyblack')

from advanced_core import WorkerFramework
from request_response import Response
from router import get, post, put, delete

# Persistent data (just as example - use database in production)
data_store = {
    "users": [
        {"id": 1, "name": "Alice", "email": "alice@example.com"},
        {"id": 2, "name": "Bob", "email": "bob@example.com"}
    ]
}

@get("/api/status")
def status_handler(request):
    """Endpoint to check service status"""
    return Response().json({
        "status": "ok",
        "timestamp": time.time(),
        "mode": "persistent",
        "message": "Hello from persistent worker!",
        "uptime": time.time()
    })

@get("/api/users")
def get_users(request):
    """Get all users"""
    return Response().json(data_store["users"])

@get("/api/user/{user_id:int}")
def get_user(request):
    """Get user by ID"""
    user_id = int(request.route_params.get('user_id'))

    user = next((u for u in data_store["users"] if u["id"] == user_id), None)
    if user:
        return Response().json(user)
    else:
        return Response().text("User not found", 404)

@post("/api/user")
def create_user(request):
    """Create a new user"""
    json_data = request.get_body_json()

    if not json_data or "name" not in json_data or "email" not in json_data:
        return Response().text("Name and email are required", 400)

    # Generate new ID
    new_id = max([u["id"] for u in data_store["users"]], default=0) + 1

    new_user = {
        "id": new_id,
        "name": json_data["name"],
        "email": json_data["email"]
    }

    data_store["users"].append(new_user)

    return Response().json(new_user, 201)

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

    # Create framework instance in persistent mode
    worker = WorkerFramework(mode='persistent', socket_fd=socket_fd)

    # Optional: Add middlewares
    # worker.add_middleware(my_middleware)

    # Run the worker
    worker.run()

if __name__ == '__main__':
    main()
```

### Persistent Workers Characteristics

- Process multiple requests during their lifecycle
- Higher efficiency for high concurrency applications
- Can maintain state between requests (be careful with consistency)
- Require proper resource management to avoid leaks

## Routing System

PyBlack provides an advanced routing system with support for typed parameters.

### Basic Routes

```python
from pyblack.router import get, post, put, delete

@get("/api/hello")
def hello_handler(request):
    return Response().text("Hello World!")

@post("/api/data")
def data_handler(request):
    return Response().json({"message": "Data received"})
```

### Typed Parameter Routes

```python
# Integer parameter
@get("/api/user/{user_id:int}")
def get_user_by_id(request):
    user_id = int(request.route_params.get('user_id'))
    # user_id is guaranteed to be an integer
    return Response().json({"id": user_id, "name": f"User {user_id}"})

# String parameter
@get("/api/profile/{username:string}")
def get_profile_by_name(request):
    username = request.route_params.get('username')
    return Response().json({"username": username, "type": "profile"})

# UUID parameter (if implemented)
@get("/api/resource/{resource_id:uuid}")
def get_resource(request):
    resource_id = request.route_params.get('resource_id')
    return Response().json({"id": resource_id})
```

### Supported HTTP Methods

PyBlack supports the main HTTP methods:

- `@get(path)`: To retrieve resources
- `@post(path)`: To create resources
- `@put(path)`: To update resources
- `@delete(path)`: To delete resources
- `@patch(path)`: For partial updates

## Middleware

Middlewares allow processing requests before they reach handlers and responses after being generated by handlers.

### Create Custom Middleware

```python
from pyblack.request_response import Request, Response

def auth_middleware(request):
    """Authentication middleware"""
    auth_header = request.get_header("authorization")

    # In a real case, tokens would be verified here, etc.
    # If the chain should be interrupted, return Response
    # If continuing, return None

    if not auth_header and request.path.startswith('/api/secure'):
        return Response().text("Unauthorized", 401)

    # Continue with the chain
    return None

def logging_middleware(request):
    """Logging middleware"""
    import time
    print(f"[{time.strftime('%Y-%m-%d %H:%M:%S')}] {request.method} {request.path}")
    # Continue with the chain
    return None

def timing_middleware(request):
    """Timing middleware"""
    import time
    request.start_time = time.time()
    # Continue with the chain
    return None

# Middleware usage
worker.add_middleware(auth_middleware)
worker.add_middleware(logging_middleware)
worker.add_middleware(timing_middleware)
```

### Predefined Middleware

PyBlack includes some useful middlewares:

- `logging_middleware`: To log requests
- `CorsMiddleware`: To handle CORS
- `TimingMiddleware`: To measure processing times

## Handling Requests and Responses

### Request Class

The Request class provides methods to access different parts of the request:

```python
def my_handler(request):
    # Basic information
    method = request.method  # GET, POST, etc.
    path = request.path      # /api/users/123
    client_ip = request.client_ip  # Client IP

    # Headers
    auth = request.get_header("authorization", "default_value")
    content_type = request.headers.get("content-type")

    # Query parameters
    page = request.get_query_param("page", "1")
    search = request.get_query_param("search", "")

    # Request body
    body_text = request.body
    json_data = request.get_body_json()  # If JSON
    form_data = request.get_form_data()  # If form

    # Route parameters (if defined in the route)
    user_id = request.route_params.get('user_id')

    return Response().json({"received": True})
```

### Response Class

The Response class facilitates the creation of different response types:

```python
def my_handler(request):
    # JSON response
    return Response().json({"message": "success", "data": []})

    # Text response
    return Response().text("Operation completed", 200)

    # HTML response
    html_content = "<h1>Hello World</h1>"
    return Response().html(html_content)

    # Response with custom status code
    return Response().text("Resource not found", 404)

    # Response with custom headers
    response = Response().json({"data": "value"})
    response.headers["X-Custom-Header"] = "custom_value"
    return response
```

## Configuration with RiverD

To use PyBlack with RiverD, you need to create an INI configuration file:

### Ephemeral worker configuration example:

```ini
; Configuration for PyBlack ephemeral worker
; ephemeral_config.ini

[server]
port = 8080

[workers]
num_workers = 2
binary_path = /usr/bin/python3
worker_path = /path/to/your/ephemeral_worker.py

[logging]
enabled = 1
log_file = /tmp/pyblack_ephemeral.log
level = 1

[limits]
max_connections = 50
client_timeout = 30
connections_per_ip = 5
max_request_size = 1048576

[http]
supported_versions = 1.1
keep_alive = 0
max_requests_per_connection = 1
```

### Persistent worker configuration example:

```ini
; Configuration for PyBlack persistent worker
; persistent_config.ini

[server]
port = 8081

[workers]
num_workers = 4
binary_path = /usr/bin/python3
worker_path = /path/to/your/persistent_worker.py

[logging]
enabled = 1
log_file = /tmp/pyblack_persistent.log
level = 1

[limits]
max_connections = 100
client_timeout = 60
connections_per_ip = 10
max_request_size = 2097152

[http]
supported_versions = 1.1
keep_alive = 1
max_requests_per_connection = 100
```

### Execution with RiverD

```bash
./riverd -c ephemeral_config.ini
# or
./riverd -c persistent_config.ini
```

## Best Practices

### 1. Security

- Always validate user inputs
- Use authentication middlewares for protected routes
- Sanitize data before processing

### 2. Error Handling

```python
def safe_handler(request):
    try:
        # Handler logic
        result = complex_operation()
        return Response().json(result)
    except ValueError as e:
        return Response().text(f"Validation error: {str(e)}", 400)
    except Exception as e:
        # In production, do not expose internal error messages
        return Response().text("Internal Server Error", 500)
```

### 3. Resource Management

In persistent workers, especially important:

- Keep database connections open during the worker's lifecycle to improve performance
- Release memory from large objects between requests to prevent memory leaks
- Use context managers when possible for temporary resources
- Close connections and release resources only when the worker terminates

### 4. Proper Logging

```python
import logging

def handler_with_logging(request):
    logging.info(f"Processing request: {request.method} {request.path}")

    # Process request
    result = process_request(request)

    logging.info(f"Request processed successfully: {request.path}")
    return Response().json(result)
```

### 5. Route Parameters

- Use specific types in route parameters for automatic validation
- Validate additional ranges or formats as needed

### 6. Performance

- For high concurrency, use persistent workers
- In persistent workers, avoid storing global state that is not thread-safe
- Use persistent database connections when possible