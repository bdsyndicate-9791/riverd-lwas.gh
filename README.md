# Riverd LWAS - Linux WEB Application Server

Riverd LWAS is a multi-language web application server with persistent and ephemeral workers, written in C. It efficiently handles HTTP requests through a worker system that can execute different programming languages.

![Riverd LWAS Architecture](LWAS/riverdLWAS2.png)

[![License](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](https://opensource.org/licenses/Apache-2.0)
[![C](https://img.shields.io/badge/Made%20with-C-blue.svg)](https://en.wikipedia.org/wiki/C_(programming_language))
[![PHP](https://img.shields.io/badge/Made%20with-PHP-blue.svg)](https://www.php.net/)
[![Python](https://img.shields.io/badge/Made%20with-Python-blue.svg)](https://www.python.org/)

Documentation is also available in [Spanish (Español)](README-ES.md).

## Main Features

- **Multi-language support**: Can execute workers in any language that implements the defined communication protocol
- **Persistent and ephemeral workers**: The system can manage both types of workers for different usage scenarios
- **Persistent workers**: Workers remain running to process multiple requests, reducing process creation overhead
- **Ephemeral workers**: Workers that run for a single request and then close, useful for applications that don't need persistence
- **Automatic worker management**: The server monitors and recreates workers if they fail or close unexpectedly
- **Support for HTTP/1.1 and HTTP/2**: Can handle requests from different versions of the HTTP protocol
- **Configurable logging system**: Allows registering events, errors, and requests at different levels
- **Flexible configuration**: Can be configured via INI file or command-line parameters
- **Resource limits**: Control of simultaneous connections and per IP, configurable timeouts

## Architecture

The system is composed of:

- **Master server (riverd.c)**: Coordinates worker creation, accepts client connections, and distributes requests among available workers
- **Workers**: Secondary processes that execute application logic and process HTTP requests
- **Communication layer**: Manages communication between master server and workers via socketpairs
- **Protocol system**: Handles routing and adaptation of HTTP requests/responses
- **Logging system**: Records system events
- **Resource control system**: Manages connection limits and other resources

## Installation and Compilation

To compile Riverd LWAS:

```bash
make
```

Or using the build script:

```bash
./build.sh
```

## Usage

### Execution Options

The server can be started with different configurations:

```bash
./riverd [-c config_file] [port] [worker_path] [num_workers]
```

Where:
- `-c config_file`: Path to configuration file (default: server_config.ini)
- `port`: Port to listen on (default: 8080)
- `worker_path`: Path to worker script (default: simple_php_worker.php)
- `num_workers`: Number of workers to use ('auto' for system cores, default: auto)

### Usage Examples

```bash
# Port 8080, default worker, automatic workers
./riverd

# Port 8080, default worker, automatic workers, with custom config
./riverd -c my_config.ini

# Port 9000, default worker, automatic workers
./riverd 9000

# Port 9000, custom worker, automatic workers
./riverd 9000 my_app_worker.php

# Port 9000, custom worker, 8 workers
./riverd 9000 my_app_worker.php 8

# Port 9000, custom worker, workers according to cores
./riverd 9000 my_app_worker.php auto

# Port 9000, custom worker, 8 workers, with custom config
./riverd -c my_config.ini 9000 my_app_worker.php 8
```

## Configuration

The system can be configured via an INI file with the following sections:

### Section [server]
- `port`: Port on which the server will listen

### Section [workers]
- `num_workers`: Number of workers to create (0 to use system cores)
- `binary_path`: Path to language binary (for example, `/usr/bin/php`)
- `worker_path`: Path to worker file (for example, `simple_php_worker.php`)
- `binary_flags`: Additional flags for the language binary

### Section [logging]
- `enabled`: 1 to enable logging, 0 to disable
- `log_file`: Path to log file (default: `/tmp/phpwkd.log`)
- `level`: Logging level (debug, info, warn, error)

### Section [limits]
- `max_connections`: Maximum number of simultaneous connections (0 for unlimited)
- `client_timeout`: Timeout in seconds for client connections (default: 30)
- `connections_per_ip`: Maximum number of connections per IP (0 for unlimited)

### Section [http]
- `supported_versions`: Supported HTTP versions (for example, "1.1,2.0")
- `keep_alive`: 1 to enable keep-alive, 0 to disable
- `max_requests_per_connection`: Maximum number of requests per keep-alive connection

## Communication Protocol

The server communicates with workers using Unix socketpairs. Workers must implement the communication protocol to receive HTTP requests and return valid HTTP responses.

## Ephemeral Configuration Examples and Workers

In the `ephemeral/**` directory you will find configuration examples and ephemeral workers in Python and PHP:

- `ephemeral/`: Contains configuration files for ephemeral workers
  - `ephemeral_config.ini`: Example configuration for an ephemeral worker in PHP
  - `ephemeral_python_config.ini`: Example configuration for an ephemeral worker in Python
- `ephemeral/worker/`: Contains the ephemeral worker files
  - `ephemeral_worker.php`: Example ephemeral worker in PHP
  - `ephemeral_python_worker.py`: Example ephemeral worker in Python

These examples show how to implement ephemeral workers that run once per request and then close, which is useful for applications that don't need persistence and require total isolation between requests.

## BlackCoffee Framework for Riverd LWAS

The `framework/**` directory contains the BlackCoffee framework, a high-performance PHP framework specifically designed to work with Riverd LWAS. This framework allows creating high-performance web applications leveraging persistent PHP workers.

### Framework Features

- **Flexible routing**: Supports routes with parameters and constraints
- **Middleware**: Middleware system for authentication, logging, etc.
- **Controllers**: Controller-based structure for organizing business logic
- **Request/response management**: Complete API for manipulating HTTP requests and responses
- **High performance**: Leverages the server's persistent workers
- **Enhanced security**: Input validation and sanitization to prevent header injection, XSS, and other attacks
- **State cleaning**: Prevents information leaks between requests in persistent workers

### Framework Structure

- `framework/Core/`: Contains the main framework classes
  - `Server.php`: Main server class
  - `Controller.php`: Base class for controllers
- `framework/Http/`: Classes for HTTP request and response handling
  - `HttpRequest.php`: Class for handling HTTP requests
  - `HttpResponse.php`: Class for handling HTTP responses
- `framework/Routing/`: Routing system
  - `Router.php`: Routing system with support for parameterized routes
- `framework/Middleware/`: Middleware components
  - `Middleware.php`: Base class for middlewares
  - `AuthMiddleware.php`: Example authentication middleware
- `framework/docs/`: Detailed framework documentation
  - `Routing.md`: Routing module documentation
  - `HttpRequest_HttpResponse.md`: Request and response documentation
- `framework/`: Main files
  - `PHPPWKF.php`: Main framework file (renamed as BlackCoffee)
  - `composer.json`: Dependencies handling configuration
  - `CHANGELOG.md`: Change log and framework evolution

The BlackCoffee framework is ideal for creating high-performance PHP applications that integrate with Riverd LWAS, allowing to take full advantage of the server's persistent and ephemeral workers architecture.

## Security

- The system includes secure path validation to prevent directory traversal
- The validity of HTTP requests is verified before processing
- Resource control to prevent excessive consumption

## Author

Benjamin Sanchez Cardenas
Email: bsanchezcardenas@gmail.com

## License

Apache 2.0