# 🚀 webeast - Backend for future webpage, built with C++23

## Description
Webeast is a C++23 HTTP server and web backend project built with Boost.Asio. It provides HTTP request handling, routing, middleware, JSON support, static file serving, and lightweight SQL-based ORM. 

The project also includes a backend for an e-commerce application, demonstrating how the server and it's components can be used to build a REST API.

## Project status - MVP 
- Webeast is currently under active development. The project has reached a minimal viable product stage and is not yet intended for production use. Some components, particularly the ORM and overall architecture, require further refinement. 


## Features 
- HTTP request and response handling 
- Static and dynamic route registration 
- Dynamic URL path parameters
- HTTP method support, including GET, POST, PUT and DELETE
- Persistent HTTP connections (Keep-Alive support)
- Synchronous and asynchronous connection handling 
- Thead pool-based request processing 
- Coroutine-based asynchronous processing using Boost.Asio 
- Static file serving and HTML page delivery 
- JSON request and response support through nlohmann::json 
- Middleware support 
- Request execution time logging 
- Configurable logging to standard output for a file 
- TOML-based application configuration 
- Schema validation for incoming data 
- Lightweight SQLite-based ORM

## E-commerce backend 
The repository also contains an e-commerce backend built using Webeast. Its current MVP includes authentication, user management, product and category management, and shopping cart functionality. 

## Prerequisites
Before building Webeast, make sure the following tools and libraries are installed:

## Required tools 
- C++23 compatible compiler:
    - Clang (LLVM)
    - Microsoft Visual C++ (MSVC)
    - GCC
- CMake - a meta build system (project configuration) for generating target build scripts 
- Ninja/Make - build sytem
- Git 

## Required libraries
- [Boost.Asio](https://github.com/boostorg/asio) - asynchronous networking and connection handling 
- [Boost.Regex](https://github.com/boostorg/regex) - regular expression support for dynamic routing 
- [Boost.URL](https://github.com/boostorg/url) - URL parsing and handling 
- [SQLite3](https://sqlite.org/amalgamation.html) - DBMS used by ORM 
- [toml++](https://github.com/marzer/tomlplusplus) - TOML configuration file parsing 
- [nlohmann-json](https://github.com/nlohmann/json) - JSON serialization and deserialization 
- [jwt-cpp](https://github.com/Thalhammer/jwt-cpp) - Header-only library for JWT management 
- [libsodium](https://github.com/jedisct1/libsodium) - C cryptographic library 
- [dotenv](https://github.com/SermetPekin/dotenv) - Header-only library for loading .env files

Make sure that all of the libraries are detected by CMake before configuring the project. 

## Building (*nix systems)
1. Clone the repository
```cmd
git clone https://github.com/enderavour/webeast.git && cd webeast
```
2. Create a build directory 
```cmd
mkdir build && cd build 
```
3. Configure the project using CMake 
```cmd
cmake ..
```
4. Build the project
```cmd
cmake --build . --parallel
```
5. Run the application
```
./webeast
```

## Server runtime modes 
Webeast supports two modes of connection handling, configurable at runtime through ```webeast.toml```. 

### Synchronous mode 
In synchronous mode, incoming connections are accepted and processed using a thread pool. 

Each accepted connection is assigned to a worker task. This allows the server to handle multiple clients concurrently, with the maximum number of active clients controlled by the ```clients_capacity``` configuration parameter. 

### Asynchronous mode 
In asynchronous mode, connection handling is implemented using Boost.Asio asynchronous operations and C++ coroutines. 
This approach allows the server to process multiple connections without dedicating a separate worker thread to each client while waiting for I/O operations. 

The server mode can be selected using the ```server_type``` configuration parameter:
- threaded - processing using a thread pool. 
- async - asynchronous processing using Boost.Asio coroutines. 

## Logging 
Webeast provides a configurable logging system for monitoring server activity and diagnosing errors. 
The logging output is controlled by the ```log_type``` configuration parameter:
- stdout - writes log messages to the standard output 
- file - writes log messages to the configured log file. 
The application also records request execution time, providing basic insight into request processing performance. 

Logging is integrated into different parts of the application, including server operations and database-related fucntionality. 

## Configuration 
Webeast uses a TOML configuration file to define runtime settings. The default configuration file is located at ```config/weabeast.toml```
The configuration allows users to adjust server behaviour, connection limits, file locations, and logging options without changing compilation settings. 

## Example configuration:
```toml
[config]
clients_capacity = 20
static_dir_path = "../static"
db_path = "../db/user.sqlite3"
log_file = "../log/webeast.log"
log_type = "file"
server_type = "async"
```

## Configuration parameters

|    Parameter     |                 Description                     |
| ---------------- | ----------------------------------------------  |
| clients_capacity | Maximum number of concurrently handled clients. |
| static_dir_path  | Path to the directory containing static files.  |
| db_path          | Path to the SQLite databse file.                |
| log_file         | Path to the log file.                           |
| log_type         | Logging destination: stdout or file.            |
| server_type      | Connection handling mode: sync or async.        |

## Path handling 
All configured paths are relative to the location of Webeast executable, not the current working directory. 

This means that the application can be launched from a different working directory without changing the configured paths, provided the relative directory structure remains unchanged. 
For example, ../static refers to a directory named static located one level above the executable's directory. 

Changes to the configuration file take effect when the application is restarted. 


## Testing 
Webeast includes automated HTTP API tests implemented in Python using Pytest and requests libraries. 

The tests interact with the running server by sending actual HTTP requests and checking response status codes, response data, and expected application behaviour. 

### Test organization 
The test suite is divided into separate modules according to API functionality. It currently covers:
- Authentication - user registration, successful login and invalid credentials. 
- Products - retrieving, updating, creating and deleting products, including invalid input and missing resources. 
- Categories - category management and request validation. 
- Shopping Cart - retrieving the cart, adding items, updating cart contents, and clearing the cart. 

## Fixtures and test isolation 
Pytest fixtures are used to simplify test setup and cleanup. 

Shared fixtures provide an HTTP client and the server's base URL. Additional fixtures create temporary test users, categories and products when required. 

Protected endpoints are tested using authentication headers obtained through the registration and login endpoints. Test resources are removed during fixture teardown to reduce interference between individual tests. 

## Running the tests 
Make sure the webeast server is running and accessible at the configured test URL. Then install the Python testing dependencies and execute:
```
python3 -m venv venv 
source venv/bin/activate
pip install pytest requests
cd tests
pytest
```
The test suite is used to verify the behaviour of the HTTP API and to detect regressions during development. 
The tests have been executed against both synchronous and asynchronous server modes. 