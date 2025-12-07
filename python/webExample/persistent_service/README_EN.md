# PyBlack Persistent Services - API REST (Separated Architecture)

## General Description

PyBlack Persistent Services is an API REST built with the PyBlack framework in **persistent mode**. This application provides backend services for products, users, and orders, implementing an architecture clearly separated by responsibilities.

## Architecture

The project implements a **persistent microservices** architecture that:

- Remains active and can process multiple requests
- Provides a complete REST API for data management
- Maintains state between requests (persistent data)
- Communicates with clients through standard HTTP endpoints

## Responsibility Structure

### 1. Models (`models/`)

- **`api_data.py`**: Defines the data structure and data access layer
- Manages in-memory data for products, users, and orders
- Provides methods for basic data access and manipulation operations

### 2. Controllers (`controllers/`)

- **`api_controller.py`**: Coordinates logic between services and HTTP layer
- Maps HTTP endpoints to business operations
- Handles conversion between input/output formats and internal models

### 3. Services (`services/`)

- **`product_service.py`**: Manages business logic related to products
- **`user_service.py`**: Manages business logic related to users
- **`order_service.py`**: Manages business logic related to orders
- Centralize domain-specific logic
- Validate business rules and coordinate complex operations

### 4. Utilities (`utils/`)

- Reusable supporting components
- Common utility functions

### 5. Main Worker (`persistence_services_separated.py`)

- Links high-level components
- Defines routes and handlers
- Main system coordinator

## Components

### 1. `persistence_services_separated.py`

Is the main **persistent worker** that:

- Uses PyBlack's persistent mode (keeps the process active and processes multiple requests)
- Defines the API REST routes
- Coordinates controllers
- Provides endpoints for products, users, and orders

### 2. `persistence_services_separated_config.ini`

Configuration file that defines:

- Listening port: 8086
- Number of workers: 4
- Worker type: persistent
- Script path: `persistence_services_separated.py`
- Limits and logging parameters

## Available Endpoints

### Service Status
- **GET** `/api/status` - Check service status

### Products
- **GET** `/api/products` - Gets all products (optionally filtered by category)
- **GET** `/api/product/{id}` - Gets a specific product
- **POST** `/api/products` - Creates a new product
- **GET** `/api/products/category/{name}` - Gets products by category
- **GET** `/api/search/products?q={query}` - Searches products by name or category

### Users
- **GET** `/api/users` - Gets all users
- **GET** `/api/user/{id}` - Gets a specific user

### Orders
- **POST** `/api/orders` - Creates a new order
- **GET** `/api/orders/user/{user_id}` - Gets orders for a specific user

## Technical Features

- **Persistent Mode**: The worker maintains its process active and processes multiple requests
- **REST API**: Standardized interface for CRUD operations
- **Persistent Data**: Data remains in memory during the worker's lifetime
- **Validation**: Data validation and business rules
- **Basic Security**: Authentication middleware base (yet to be fully implemented)

## Configuration and Execution

### Direct Execution
```bash
./riverd -c python/webExample/persistent_service/persistence_services_separated_config.ini
```

### API Access
Once started, the API will be available at `http://localhost:8086/api/`

## Benefits of the Separated Architecture

### Separation of Responsibilities

- **Models**: Data structure and data access logic
- **Services**: Business logic and domain rules
- **Controllers**: Coordination logic between HTTP layer and services
- **Utilities**: Reusable support functions

### Benefits

- **Greater Maintainability**: Code easier to understand and modify
- **Reusability**: Reusable components in different parts
- **Testing Ease**: Each component can be tested individually
- **Scalability**: Easy to add new functionalities
- **Clarity**: More readable and structured code

## Design Patterns Implemented

1. **Service Pattern**: Business logic encapsulated in specific services
2. **Facade Pattern**: Controllers as facades between HTTP and business services
3. **Dependency Injection**: Services injected into controllers
4. **Data Access Object**: APIData model as data access layer
5. **Command Coordinator**: Controller as command coordinator

## Directory Structure

```
persistent_service/
├── controllers/
│   └── api_controller.py      # Main API controller
├── models/
│   └── api_data.py            # Data model
├── services/
│   ├── product_service.py     # Product service
│   ├── user_service.py        # User service
│   └── order_service.py       # Order service
├── utils/                     # Utility files (empty now)
├── persistence_services_separated.py    # Main worker
├── persistence_services_separated_config.ini  # Configuration
└── README.md                  # Module documentation
```

## Architecture Benefits

- **Maintainability**: Well-structured code separated by responsibilities
- **Scalability**: Easy to extend functionalities and services
- **Testability**: Individual components easy to test
- **Clarity**: Easier system comprehension
- **Flexibility**: Ability to change components without affecting others
- **Reusability**: Components reusable in different contexts
- **Consistency**: Homogeneous architecture serves as model for other modules
- **Debuggability**: Facilitates identification and resolution of specific problems
- **Collaboration**: Better work division among developers

## Comparison with Monolithic Version

The responsibility-separated version significantly improves the original version in several aspects:

| Aspect | Monolithic Version | Separated Version |
|--------|-------------------|------------------|
| **File Size** | >280 lines in single file | Divided into several small modules |
| **Maintainability** | Difficult due to coupling | Easy thanks to separation of responsibilities |
| **Testability** | Difficult to isolate components | Easy to test each service separately |
| **Reusability** | Almost null | High reusability of services |
| **Understanding** | Complex due to mixing of logic | Clear and direct |
| **Scalability** | Limited and costly | Easy expansion |

## Implementation Guide

When extending the functionality of the persistent services:

1. **Add new models**: Extend `api_data.py` or create new models in the `models/` directory
2. **Add new services**: Create new files in the `services/` directory following the existing pattern
3. **Add new endpoints**: Extend `api_controller.py` and define new routes in the main worker
4. **Modify existing logic**: Locate the correct layer (model, service or controller) to make changes

## Good Practices Implemented

- **Single Responsibility Principle**: Each component has a single responsibility
- **Dependency Injection**: Services are injected rather than created internally
- **Interface Segregation**: Small and well-defined interfaces
- **Clean Architecture**: Clear separation between business layers and presentation layers
- **Standard HTTP Status Codes**: Correct usage of HTTP status codes
- **Error Handling**: Adequate error handling and descriptive messages
- **Consistent JSON Responses**: Uniform format for all JSON responses

## Integration with PyBlack Framework

This architecture integrates perfectly with the PyBlack framework:
- Maintains compatibility with ephemeral and persistent modes
- Uses the advanced routing system with typed parameters
- Leverages middleware capabilities
- Maintains security and request validation
- Complies with HTTP standards