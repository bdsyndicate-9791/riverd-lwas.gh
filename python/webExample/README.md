# Practical Example: Ephemeral Web Application and Persistent API Service with PyBlack and RiverD

## Introduction

This document presents a practical example of how to build an ephemeral web application that communicates with a persistent API service, both built with the PyBlack framework and managed by the RiverD server. This architecture demonstrates how distributed applications can be created that communicate with each other efficiently.

## Application Architecture

The solution consists of two main components:

1. **Persistent API Service** - Runs in persistent mode on port 8086
2. **Ephemeral Website** - Runs in ephemeral mode on port 8084

Both components use the PyBlack framework and communicate via REST HTTP calls.

## Components

### Persistent API Service (Port 8086)

**Location:** `/home/bds/ophelia-software/riverd-lwas/python/webExample/persistent_service/`

**Purpose:** Provide a REST API for managing products, users, and orders.

**Characteristics:**
- Operation mode: Persistent
- Port: 8086
- Responsibilities-separated architecture:
  - Models (`models/`)
  - Controllers (`controllers/`)
  - Services (`services/`)
- Maintains data in memory between requests
- Processes multiple requests while maintaining state

**Main endpoints:**
- `GET /api/status` - Check service status
- `GET /api/products` - Get all products
- `GET /api/product/{id}` - Get a specific product
- `GET /api/products/category/{name}` - Get products by category
- `GET /api/users` - Get all users
- `GET /api/user/{id}` - Get a specific user
- `POST /api/orders` - Create a new order
- `GET /api/orders/user/{user_id}` - Get orders for a specific user

### Ephemeral Web Site (Port 8084)

**Location:** `/home/bds/ophelia-software/riverd-lwas/python/webExample/`

**Purpose:** Web interface that consumes the persistent service API and presents information through rendered HTML views.

**Characteristics:**
- Operation mode: Ephemeral
- Port: 8084
- Main controller in `/controllers/frontend_controller.py`
- HTML views in `/views/`
- Consumes persistent service API at `http://localhost:8086`
- Uses professional template engine to render views

**Available pages:**
- `/` - Home page with featured products
- `/products` - Complete list of products
- `/product/{id}` - Detailed view of a product
- `/users` - User list
- `/api/status` - API service status

## Communication Flow

1. The web client requests a page from the ephemeral web site (port 8084)
2. The ephemeral web site processes the request and makes an HTTP call to the persistent service (port 8086)
3. The persistent service responds with the requested data
4. The ephemeral web site processes the data and renders the HTML view using its template engine
5. The ephemeral web site returns the HTML response to the client

## How Application Communications Work

Communication between applications occurs through REST HTTP calls:

```python
def _make_api_request(self, endpoint, method="GET", data=None):
    """Helper method to make requests to the persistent API"""
    url = f"{self.api_base_url}{endpoint}"

    try:
        if method == "POST" and data:
            # Convert data to JSON
            json_data = json.dumps(data).encode('utf-8')
            req = urllib.request.Request(url, data=json_data, headers={
                'Content-Type': 'application/json'
            }, method=method)
        else:
            req = urllib.request.Request(url, method=method)

        # Make the request
        with urllib.request.urlopen(req) as response:
            response_data = response.read().decode('utf-8')
            return json.loads(response_data) if response_data else None
    except HTTPError as e:
        # Handle HTTP errors
        print(f"HTTP Error {e.code}: {e.reason} for {url}")
        return None
    except URLError as e:
        # Handle URL errors
        print(f"URL Error: {e.reason} for {url}")
        return None
    except Exception as e:
        # Handle other errors
        print(f"Error making request to {url}: {e}")
        return None
```

## RiverD Configuration

### Persistent Service Configuration

**File:** `/home/bds/ophelia-software/riverd-lwas/python/webExample/persistent_service/persistence_services_separated_config.ini`

```ini
[server]
port = 8086

[workers]
num_workers = 1
binary_path = /usr/bin/python3
worker_path = /home/bds/ophelia-software/riverd-lwas/python/webExample/persistent_service/persistence_services_separated.py

[logging]
enabled = 1
log_file = /tmp/pyblack_persistence_services_separated.log
level = info
```

### Ephemeral Website Configuration

**File:** `/home/bds/ophelia-software/riverd-lwas/python/webExample/web_frontend_config.ini`

```ini
[server]
port = 8084

[workers]
num_workers = 3
binary_path = /usr/bin/python3
worker_path = /home/bds/ophelia-software/riverd-lwas/python/webExample/web_frontend.py

[logging]
enabled = 1
log_file = /tmp/pyblack_web_frontend.log
level = info
```

## Benefits of this Architecture

1. **Separation of responsibilities:** Business logic resides in the persistent service, while presentation is in the ephemeral website
2. **Scalability:** The website can handle high concurrency with ephemeral workers, while the persistent service maintains data in memory
3. **Flexibility:** Different clients can consume the same API without affecting the presentation layer
4. **Maintainability:** Changes to business logic only require updating the persistent service
5. **Efficiency:** The persistent service maintains data in memory, improving performance

## Development Considerations

### Design Pattern
- The persistent service implements an MVC architecture with clear responsibilities
- The ephemeral website uses a controller pattern to consume the API
- Both components use the PyBlack framework to abstract HTTP transport complexity

### Error Management
- The ephemeral website includes error handling for failed connections with the persistent service
- Both applications log important information for troubleshooting

### Security
- Direct HTTP communication between components (HTTPS recommended in production)
- The persistent service exposes only necessary endpoints
- The ephemeral website acts as an intermediary protecting the API from direct exposure

## Conclusion

This practical example demonstrates how PyBlack and RiverD enable building distributed applications with effective communication between ephemeral and persistent services. The shown architecture illustrates a clear separation of responsibilities where the persistent service manages business logic and the ephemeral website focuses on presentation, all coordinated by the RiverD server.