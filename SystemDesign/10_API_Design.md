# Chapter 10: API Design - REST, GraphQL, gRPC

## What is an API?

**API (Application Programming Interface)** is a contract that defines how different software components communicate.

Think of it as a **menu at a restaurant**:
- Menu lists what you can order (endpoints)
- You place order (request)
- Kitchen prepares food (server processes)
- Waiter brings food (response)

---

## REST (Representational State Transfer)

**Most popular API style** - Uses HTTP methods and URLs

### Core Principles

**1. Resource-Based URLs**
```
GET    /users           # List all users
GET    /users/123       # Get specific user
POST   /users           # Create new user
PUT    /users/123       # Update entire user
PATCH  /users/123       # Update partial user
DELETE /users/123       # Delete user
```

**2. HTTP Methods (Verbs)**
```
GET    - Read (safe, idempotent)
POST   - Create (not idempotent)
PUT    - Update/Replace (idempotent)
PATCH  - Partial update (idempotent)
DELETE - Remove (idempotent)
```

**3. Stateless**
Each request contains all information needed (no server-side sessions)

**4. Standard HTTP Status Codes**
```
200 OK - Success
201 Created - Resource created
204 No Content - Success, no body
400 Bad Request - Client error
401 Unauthorized - Authentication required
403 Forbidden - No permission
404 Not Found - Resource doesn't exist
500 Internal Server Error - Server error
503 Service Unavailable - Server down
```

---

### REST API Example

```http
# Get all users
GET /api/v1/users HTTP/1.1
Host: example.com
Authorization: Bearer abc123token

Response: 200 OK
{
  "users": [
    {"id": 1, "name": "Alice", "email": "alice@example.com"},
    {"id": 2, "name": "Bob", "email": "bob@example.com"}
  ],
  "total": 2,
  "page": 1
}
```

```http
# Create user
POST /api/v1/users HTTP/1.1
Host: example.com
Content-Type: application/json

{
  "name": "Charlie",
  "email": "charlie@example.com",
  "password": "secret123"
}

Response: 201 Created
{
  "id": 3,
  "name": "Charlie",
  "email": "charlie@example.com",
  "created_at": "2025-01-01T10:00:00Z"
}
```

```http
# Update user
PATCH /api/v1/users/3 HTTP/1.1
Content-Type: application/json

{
  "name": "Charles"
}

Response: 200 OK
{
  "id": 3,
  "name": "Charles",
  "email": "charlie@example.com"
}
```

```http
# Delete user
DELETE /api/v1/users/3 HTTP/1.1

Response: 204 No Content
```

---

### REST Best Practices

#### 1. Versioning

**URL versioning (most common):**
```
/api/v1/users
/api/v2/users
```

**Header versioning:**
```http
GET /api/users
Accept: application/vnd.example.v1+json
```

**Query parameter:**
```
/api/users?version=1
```

---

#### 2. Pagination

```http
GET /api/v1/users?page=2&limit=20

Response:
{
  "data": [...],
  "pagination": {
    "page": 2,
    "limit": 20,
    "total": 150,
    "pages": 8,
    "next": "/api/v1/users?page=3&limit=20",
    "prev": "/api/v1/users?page=1&limit=20"
  }
}
```

**Cursor-based (better for large datasets):**
```http
GET /api/v1/users?cursor=eyJpZCI6MTAwfQ&limit=20

Response:
{
  "data": [...],
  "next_cursor": "eyJpZCI6MTIwfQ"
}
```

---

#### 3. Filtering & Sorting

```http
# Filter
GET /api/v1/users?status=active&age_min=18

# Sort
GET /api/v1/users?sort=created_at&order=desc

# Multiple fields
GET /api/v1/users?sort=name,created_at&order=asc,desc
```

---

#### 4. Field Selection (Sparse Fieldsets)

```http
# Get only needed fields
GET /api/v1/users/123?fields=id,name,email

Response:
{
  "id": 123,
  "name": "Alice",
  "email": "alice@example.com"
}
```

---

#### 5. Nested Resources

```http
# Get user's posts
GET /api/v1/users/123/posts

# Create post for user
POST /api/v1/users/123/posts

# Get specific post
GET /api/v1/posts/456  (not /users/123/posts/456)
```

**Rule:** Max 2 levels deep

---

#### 6. Error Responses

```json
{
  "error": {
    "code": "VALIDATION_ERROR",
    "message": "Invalid input data",
    "details": [
      {
        "field": "email",
        "message": "Email is required"
      },
      {
        "field": "age",
        "message": "Age must be at least 18"
      }
    ],
    "timestamp": "2025-01-01T10:00:00Z",
    "request_id": "abc123"
  }
}
```

---

#### 7. Rate Limiting Headers

```http
HTTP/1.1 200 OK
X-RateLimit-Limit: 1000
X-RateLimit-Remaining: 987
X-RateLimit-Reset: 1672531200
```

---

#### 8. HATEOAS (Hypermedia)

**Include links to related resources:**

```json
{
  "id": 123,
  "name": "Alice",
  "_links": {
    "self": "/api/v1/users/123",
    "posts": "/api/v1/users/123/posts",
    "friends": "/api/v1/users/123/friends"
  }
}
```

---

### REST Pros & Cons

**Pros:**
- ✅ Simple, easy to understand
- ✅ Cacheable (HTTP caching)
- ✅ Stateless
- ✅ Wide tooling support
- ✅ Works with any language

**Cons:**
- ❌ Over-fetching (get more data than needed)
- ❌ Under-fetching (need multiple requests)
- ❌ Versioning can be messy
- ❌ No type safety

---

## GraphQL

**Query language for APIs** - Client specifies exactly what data it needs

### Basic Concepts

**Schema Definition:**
```graphql
type User {
  id: ID!
  name: String!
  email: String!
  posts: [Post!]!
  friends: [User!]!
}

type Post {
  id: ID!
  title: String!
  content: String!
  author: User!
  comments: [Comment!]!
}

type Query {
  user(id: ID!): User
  users(limit: Int, offset: Int): [User!]!
  post(id: ID!): Post
}

type Mutation {
  createUser(name: String!, email: String!): User!
  updateUser(id: ID!, name: String): User!
  deleteUser(id: ID!): Boolean!
}
```

---

### Query Example

**Client request:**
```graphql
query {
  user(id: "123") {
    name
    email
    posts {
      title
      comments {
        text
        author {
          name
        }
      }
    }
  }
}
```

**Response:**
```json
{
  "data": {
    "user": {
      "name": "Alice",
      "email": "alice@example.com",
      "posts": [
        {
          "title": "Hello World",
          "comments": [
            {
              "text": "Great post!",
              "author": {
                "name": "Bob"
              }
            }
          ]
        }
      ]
    }
  }
}
```

**Same data in REST:**
```
GET /users/123             → Get user
GET /users/123/posts       → Get posts
GET /posts/1/comments      → Get comments for post 1
GET /users/456             → Get comment author
... (N+1 queries problem)
```

---

### Mutations

```graphql
mutation {
  createUser(name: "Charlie", email: "charlie@example.com") {
    id
    name
    email
  }
}
```

**Response:**
```json
{
  "data": {
    "createUser": {
      "id": "456",
      "name": "Charlie",
      "email": "charlie@example.com"
    }
  }
}
```

---

### Subscriptions (Real-time)

```graphql
subscription {
  newComment(postId: "123") {
    text
    author {
      name
    }
  }
}
```

**Server pushes updates via WebSocket when new comment added**

---

### GraphQL Server Example (Node.js)

```javascript
const { ApolloServer, gql } = require('apollo-server');

// Schema
const typeDefs = gql`
  type User {
    id: ID!
    name: String!
    email: String!
  }

  type Query {
    user(id: ID!): User
    users: [User!]!
  }

  type Mutation {
    createUser(name: String!, email: String!): User!
  }
`;

// Resolvers
const resolvers = {
  Query: {
    user: (parent, { id }) => {
      return getUserById(id);
    },
    users: () => {
      return getAllUsers();
    }
  },
  Mutation: {
    createUser: (parent, { name, email }) => {
      return createUser(name, email);
    }
  }
};

const server = new ApolloServer({ typeDefs, resolvers });
server.listen().then(({ url }) => {
  console.log(`Server ready at ${url}`);
});
```

---

### GraphQL Pros & Cons

**Pros:**
- ✅ No over-fetching (get exactly what you need)
- ✅ No under-fetching (one request for all data)
- ✅ Strong typing
- ✅ Introspection (auto-documentation)
- ✅ Versioning not needed (evolve schema)

**Cons:**
- ❌ More complex than REST
- ❌ Harder to cache (POST requests)
- ❌ N+1 query problem (need DataLoader)
- ❌ File uploads awkward
- ❌ Rate limiting harder

---

## gRPC

**High-performance RPC framework** - Uses Protocol Buffers (binary format)

### Protocol Buffers (.proto file)

```protobuf
syntax = "proto3";

service UserService {
  rpc GetUser(UserRequest) returns (UserResponse);
  rpc ListUsers(ListUsersRequest) returns (ListUsersResponse);
  rpc CreateUser(CreateUserRequest) returns (UserResponse);
  rpc StreamUsers(StreamRequest) returns (stream UserResponse);
}

message UserRequest {
  int32 id = 1;
}

message UserResponse {
  int32 id = 1;
  string name = 2;
  string email = 3;
  int64 created_at = 4;
}

message CreateUserRequest {
  string name = 1;
  string email = 2;
}

message ListUsersRequest {
  int32 limit = 1;
  int32 offset = 2;
}

message ListUsersResponse {
  repeated UserResponse users = 1;
  int32 total = 2;
}

message StreamRequest {
  // Empty or filters
}
```

---

### gRPC Server (C++)

```cpp
#include <grpcpp/grpcpp.h>
#include "user.grpc.pb.h"

class UserServiceImpl final : public UserService::Service {
    grpc::Status GetUser(grpc::ServerContext* context,
                        const UserRequest* request,
                        UserResponse* response) override {
        auto user = get_user_by_id(request->id());
        response->set_id(user.id);
        response->set_name(user.name);
        response->set_email(user.email);
        return grpc::Status::OK;
    }
    
    grpc::Status CreateUser(grpc::ServerContext* context,
                           const CreateUserRequest* request,
                           UserResponse* response) override {
        auto user = create_user(request->name(), request->email());
        response->set_id(user.id);
        response->set_name(user.name);
        response->set_email(user.email);
        return grpc::Status::OK;
    }
    
    grpc::Status StreamUsers(grpc::ServerContext* context,
                            const StreamRequest* request,
                            grpc::ServerWriter<UserResponse>* writer) override {
        for (const auto& user : get_all_users()) {
            UserResponse response;
            response.set_id(user.id);
            response.set_name(user.name);
            response.set_email(user.email);
            writer->Write(response);
        }
        return grpc::Status::OK;
    }
};

// Start server
void RunServer() {
    std::string server_address("0.0.0.0:50051");
    UserServiceImpl service;
    
    grpc::ServerBuilder builder;
    builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
    builder.RegisterService(&service);
    
    std::unique_ptr<grpc::Server> server(builder.BuildAndStart());
    server->Wait();
}
```

---

### gRPC Client

```cpp
#include <grpcpp/grpcpp.h>
#include "user.grpc.pb.h"
#include <iostream>

class UserClient {
    std::unique_ptr<UserService::Stub> stub_;
    
public:
    UserClient(std::shared_ptr<grpc::Channel> channel)
        : stub_(UserService::NewStub(channel)) {}
    
    void SimpleRPC() {
        UserRequest request;
        request.set_id(123);
        
        UserResponse response;
        grpc::ClientContext context;
        
        grpc::Status status = stub_->GetUser(&context, request, &response);
        if (status.ok()) {
            std::cout << "User: " << response.name() << ", " 
                     << response.email() << std::endl;
        }
    }
    
    void CreateUserRPC() {
        CreateUserRequest request;
        request.set_name("Alice");
        request.set_email("alice@example.com");
        
        UserResponse response;
        grpc::ClientContext context;
        
        stub_->CreateUser(&context, request, &response);
    }
    
    void StreamingRPC() {
        StreamRequest request;
        UserResponse response;
        grpc::ClientContext context;
        
        auto reader = stub_->StreamUsers(&context, request);
        while (reader->Read(&response)) {
            std::cout << "User: " << response.name() << std::endl;
        }
        reader->Finish();
    }
};

int main() {
    auto channel = grpc::CreateChannel(
        "localhost:50051",
        grpc::InsecureChannelCredentials()
    );
    UserClient client(channel);
    client.SimpleRPC();
}
```

---

### gRPC Communication Patterns

**1. Unary RPC (Simple Request-Response)**
```
Client → Server
Client ← Server
```

**2. Server Streaming**
```
Client → Server
Client ← Server (stream of responses)
```

**3. Client Streaming**
```
Client → Server (stream of requests)
Client ← Server
```

**4. Bidirectional Streaming**
```
Client ↔ Server (both stream simultaneously)
```

---

### gRPC Pros & Cons

**Pros:**
- ✅ Very fast (binary protocol)
- ✅ Strong typing (Protocol Buffers)
- ✅ Bi-directional streaming
- ✅ Multiple languages (code generation)
- ✅ Efficient (smaller payload)

**Cons:**
- ❌ Not human-readable (binary)
- ❌ Limited browser support
- ❌ Steeper learning curve
- ❌ More complex debugging

---

## API Comparison

| Feature | REST | GraphQL | gRPC |
|---------|------|---------|------|
| **Format** | JSON (text) | JSON (text) | Protobuf (binary) |
| **Speed** | Medium | Medium | Very Fast |
| **Learning Curve** | Easy | Medium | Hard |
| **Caching** | Easy (HTTP) | Hard | Hard |
| **Streaming** | SSE/WebSocket | Subscriptions | Native |
| **Browser Support** | ✅ Full | ✅ Full | ⚠️ Limited (gRPC-Web) |
| **Tooling** | Excellent | Good | Good |
| **Use Case** | Public APIs | Complex queries | Microservices |

---

## When to Use What?

### Use REST When:
- ✅ Public API (external clients)
- ✅ Simple CRUD operations
- ✅ Caching important
- ✅ Wide client compatibility needed
- ✅ Human-readable API desired

**Examples:** Public APIs, simple web services

---

### Use GraphQL When:
- ✅ Complex data relationships
- ✅ Mobile apps (reduce requests)
- ✅ Flexible querying needed
- ✅ Rapid frontend development
- ✅ Avoid over/under-fetching

**Examples:** Social media apps, dashboards, mobile apps

---

### Use gRPC When:
- ✅ Microservices communication
- ✅ Performance critical
- ✅ Streaming needed
- ✅ Strong typing required
- ✅ Internal APIs only

**Examples:** Backend services, real-time systems, IoT

---

## API Security

### 1. Authentication

**API Keys:**
```http
GET /api/users
X-API-Key: abc123secret
```

**Bearer Tokens (JWT):**
```http
GET /api/users
Authorization: Bearer eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9...
```

**OAuth 2.0:**
```
User → Login → Authorization Server → Access Token → API
```

---

### 2. Rate Limiting

**Prevent abuse:**

```cpp
#include <unordered_map>
#include <chrono>
#include <string>

class RateLimiter {
    struct RateInfo {
        int count;
        std::chrono::steady_clock::time_point window_start;
    };
    
    std::unordered_map<std::string, RateInfo> limits;
    const int max_requests = 100;
    const std::chrono::hours window{1};
    
public:
    bool allow_request(const std::string& api_key) {
        auto now = std::chrono::steady_clock::now();
        auto& info = limits[api_key];
        
        if (now - info.window_start >= window) {
            info.count = 0;
            info.window_start = now;
        }
        
        if (info.count < max_requests) {
            info.count++;
            return true;
        }
        return false;  // Rate limit exceeded
    }
};

// Usage in API handler
Response get_users(const Request& request) {
    std::string api_key = request.headers["X-API-Key"];
    if (!rate_limiter.allow_request(api_key)) {
        return Response(429, "Rate limit exceeded");
    }
    return Response(200, get_all_users());
}
```

**Algorithms:**
- **Fixed Window:** 100 requests per hour
- **Sliding Window:** 100 requests per rolling hour
- **Token Bucket:** Burst tolerance
- **Leaky Bucket:** Smooth rate

---

### 3. Input Validation

```cpp
#include <string>
#include <optional>
#include <regex>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

struct ValidationError {
    std::string field;
    std::string message;
};

std::optional<std::vector<ValidationError>> validate_user(const json& data) {
    std::vector<ValidationError> errors;
    
    // Validate name
    if (!data.contains("name") || !data["name"].is_string()) {
        errors.push_back({"name", "Name is required"});
    } else {
        std::string name = data["name"];
        if (name.length() < 1 || name.length() > 100) {
            errors.push_back({"name", "Name must be 1-100 characters"});
        }
    }
    
    // Validate email
    if (!data.contains("email") || !data["email"].is_string()) {
        errors.push_back({"email", "Email is required"});
    } else {
        std::string email = data["email"];
        std::regex email_regex(R"((\w+)(\.|_)?(\w*)@(\w+)(\.(\w+))+)");
        if (!std::regex_match(email, email_regex)) {
            errors.push_back({"email", "Invalid email format"});
        }
    }
    
    // Validate age
    if (data.contains("age")) {
        if (!data["age"].is_number_integer()) {
            errors.push_back({"age", "Age must be an integer"});
        } else {
            int age = data["age"];
            if (age < 0 || age > 150) {
                errors.push_back({"age", "Age must be 0-150"});
            }
        }
    }
    
    return errors.empty() ? std::nullopt : std::make_optional(errors);
}

Response create_user_handler(const Request& request) {
    auto errors = validate_user(request.body_json);
    if (errors) {
        json error_response = {{"errors", *errors}};
        return Response(400, error_response);
    }
    
    auto user = create_user(request.body_json);
    return Response(201, user);
}
```

---

### 4. CORS (Cross-Origin Resource Sharing)

```cpp
#include <string>
#include <vector>

class CORSMiddleware {
    std::vector<std::string> allowed_origins = {"https://example.com"};
    std::vector<std::string> allowed_methods = {"GET", "POST"};
    std::vector<std::string> allowed_headers = {"Content-Type", "Authorization"};
    
public:
    void add_cors_headers(Response& response, const Request& request) {
        std::string origin = request.headers["Origin"];
        
        // Check if origin is allowed
        auto it = std::find(allowed_origins.begin(), allowed_origins.end(), origin);
        if (it != allowed_origins.end()) {
            response.headers["Access-Control-Allow-Origin"] = origin;
        }
        
        response.headers["Access-Control-Allow-Methods"] = "GET, POST";
        response.headers["Access-Control-Allow-Headers"] = "Content-Type, Authorization";
    }
};

// Usage in API handler
Response api_handler(const Request& request) {
    Response response = handle_request(request);
    cors_middleware.add_cors_headers(response, request);
    return response;
}
```

---

### 5. HTTPS Only

```nginx
# Nginx - Redirect HTTP to HTTPS
server {
    listen 80;
    server_name api.example.com;
    return 301 https://$server_name$request_uri;
}

server {
    listen 443 ssl;
    server_name api.example.com;
    ssl_certificate /path/to/cert.pem;
    ssl_certificate_key /path/to/key.pem;
}
```

---

## API Documentation

### OpenAPI (Swagger) for REST

```yaml
openapi: 3.0.0
info:
  title: User API
  version: 1.0.0
paths:
  /users:
    get:
      summary: List all users
      parameters:
        - name: limit
          in: query
          schema:
            type: integer
            default: 20
      responses:
        '200':
          description: Success
          content:
            application/json:
              schema:
                type: array
                items:
                  $ref: '#/components/schemas/User'
    post:
      summary: Create user
      requestBody:
        required: true
        content:
          application/json:
            schema:
              $ref: '#/components/schemas/CreateUserRequest'
      responses:
        '201':
          description: Created
components:
  schemas:
    User:
      type: object
      properties:
        id:
          type: integer
        name:
          type: string
        email:
          type: string
```

**Tools:** Swagger UI, Redoc, Postman

---

### GraphQL Introspection

**Built-in documentation:**

```graphql
{
  __schema {
    types {
      name
      description
      fields {
        name
        type {
          name
        }
      }
    }
  }
}
```

**Tools:** GraphQL Playground, GraphiQL

---

## API Versioning Strategies

### 1. URL Versioning (Recommended)

```
/api/v1/users
/api/v2/users
```

**Pros:** Clear, easy to route
**Cons:** URL changes

---

### 2. Header Versioning

```http
GET /api/users
Accept: application/vnd.example.v1+json
```

**Pros:** Clean URLs
**Cons:** Less visible

---

### 3. Query Parameter

```
/api/users?version=1
```

**Pros:** Easy to test
**Cons:** Messy URLs

---

## Performance Optimization

### 1. Compression

```cpp
#include <zlib.h>
#include <string>
#include <vector>

std::string gzip_compress(const std::string& data) {
    z_stream stream;
    stream.zalloc = Z_NULL;
    stream.zfree = Z_NULL;
    stream.opaque = Z_NULL;
    
    deflateInit2(&stream, Z_DEFAULT_COMPRESSION, Z_DEFLATED,
                15 + 16, 8, Z_DEFAULT_STRATEGY);  // +16 for gzip
    
    stream.avail_in = data.size();
    stream.next_in = (Bytef*)data.data();
    
    std::vector<char> compressed(deflateBound(&stream, data.size()));
    stream.avail_out = compressed.size();
    stream.next_out = (Bytef*)compressed.data();
    
    deflate(&stream, Z_FINISH);
    compressed.resize(stream.total_out);
    deflateEnd(&stream);
    
    return std::string(compressed.begin(), compressed.end());
}

// Middleware to auto-compress responses
Response compress_middleware(Response response) {
    if (response.body.size() > 1024) {  // Only compress if > 1KB
        response.body = gzip_compress(response.body);
        response.headers["Content-Encoding"] = "gzip";
    }
    return response;
}
```

---

### 2. Pagination

```cpp
#include <nlohmann/json.hpp>
#include <string>

using json = nlohmann::json;

Response get_users_handler(const Request& request) {
    int page = request.query_params.contains("page") ? 
              std::stoi(request.query_params["page"]) : 1;
    int limit = request.query_params.contains("limit") ? 
               std::stoi(request.query_params["limit"]) : 20;
    
    auto paginated_result = User::query()
        .paginate(page, limit);
    
    json response_data = {
        {"data", json::array()},
        {"page", page},
        {"total", paginated_result.total}
    };
    
    for (const auto& user : paginated_result.items) {
        response_data["data"].push_back(user.to_json());
    }
    
    return Response(200, response_data);
}
```

---

### 3. Caching

```cpp
#include <sw/redis++/redis++.h>
#include <chrono>
#include <optional>

using namespace std::chrono_literals;

class CacheMiddleware {
    sw::redis::Redis redis;
    
public:
    CacheMiddleware() : redis("tcp://127.0.0.1:6379") {}
    
    std::optional<std::string> get_cached(const std::string& key) {
        return redis.get(key);
    }
    
    void set_cached(const std::string& key, const std::string& value, 
                   std::chrono::seconds ttl = 300s) {
        redis.setex(key, ttl, value);
    }
};

Response get_user_handler(int user_id) {
    std::string cache_key = "user:" + std::to_string(user_id);
    
    // Check cache first
    auto cached = cache.get_cached(cache_key);
    if (cached) {
        return Response(200, *cached);
    }
    
    // Cache miss - query database
    auto user = User::query().get(user_id);
    std::string user_json = user.to_json().dump();
    
    // Cache for 5 minutes
    cache.set_cached(cache_key, user_json, 300s);
    
    return Response(200, user_json);
}
```

---

### 4. Database Optimization

```cpp
#include <vector>
#include <iostream>

// Bad: N+1 queries
void bad_example() {
    auto users = User::query().all();
    for (const auto& user : users) {
        auto posts = user.get_posts();  // Separate query for each user!
        std::cout << posts.size() << std::endl;
    }
}

// Good: Eager loading
void good_example() {
    auto users = User::query()
        .with_related("posts")  // JOIN in single query
        .all();
    
    for (const auto& user : users) {
        std::cout << user.posts.size() << std::endl;  // No additional queries!
    }
}
```

---

## API Testing

```cpp
#include <cpp-httplib/httplib.h>
#include <nlohmann/json.hpp>
#include <cassert>

using json = nlohmann::json;

void test_get_user() {
    httplib::Client cli("http://api.example.com");
    auto res = cli.Get("/users/123");
    
    assert(res->status == 200);
    auto data = json::parse(res->body);
    assert(data["name"] == "Alice");
}

void test_create_user() {
    httplib::Client cli("http://api.example.com");
    
    json data = {{"name", "Bob"}, {"email", "bob@example.com"}};
    auto res = cli.Post("/users", data.dump(), "application/json");
    
    assert(res->status == 201);
    auto response_data = json::parse(res->body);
    assert(response_data.contains("id"));
}

void test_rate_limiting() {
    httplib::Client cli("http://api.example.com");
    httplib::Result res;
    
    for (int i = 0; i < 101; i++) {
        res = cli.Get("/users");
    }
    
    assert(res->status == 429);  // Too Many Requests
}

int main() {
    test_get_user();
    test_create_user();
    test_rate_limiting();
    return 0;
}
```

---

## Common Mistakes

❌ **Not versioning API** - Breaking changes hurt clients
❌ **No rate limiting** - Abuse and DDoS
❌ **Poor error messages** - Hard to debug
❌ **No pagination** - Return 1 million records!
❌ **Ignoring HTTP methods** - Using GET for everything
❌ **No authentication** - Security nightmare
❌ **Not validating input** - SQL injection, XSS
❌ **Exposing internal errors** - Security risk

---

## Best Practices

✅ **Use semantic HTTP methods** - GET, POST, PUT, DELETE properly
✅ **Version your API** - /api/v1/
✅ **Implement rate limiting** - Protect your server
✅ **Use HTTPS everywhere** - Security first
✅ **Validate all input** - Never trust clients
✅ **Return proper status codes** - 200, 201, 400, 404, 500
✅ **Document your API** - OpenAPI/Swagger
✅ **Implement pagination** - Don't return everything
✅ **Use caching** - Reduce server load
✅ **Monitor and log** - Track API usage

---

## Key Takeaways

✅ REST: Simple, cacheable, best for public APIs
✅ GraphQL: Flexible, no over/under-fetching, great for complex UIs
✅ gRPC: Fast, efficient, best for microservices
✅ Choose based on use case, not hype
✅ Security is critical (auth, rate limiting, validation)
✅ Document your API (OpenAPI, GraphQL introspection)
✅ Version from day 1
✅ Test thoroughly

## Next Steps

Continue to **11_CAP_Theorem.md** to learn about distributed systems trade-offs!
