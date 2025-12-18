# Chapter 9: Microservices Architecture

## What are Microservices?

**Microservices** is an architectural style where an application is built as a collection of small, independent services that communicate over a network.

### Monolith vs Microservices

**Monolith (Traditional):**
```
┌────────────────────────────┐
│    Single Application      │
│                            │
│  ┌──────────────────────┐ │
│  │  User Management     │ │
│  │  Product Catalog     │ │
│  │  Order Processing    │ │
│  │  Payment            │ │
│  │  Notifications      │ │
│  └──────────────────────┘ │
│                            │
│    One Database            │
└────────────────────────────┘
```

**Microservices:**
```
┌─────────┐  ┌─────────┐  ┌─────────┐  ┌─────────┐  ┌─────────┐
│  User   │  │Product  │  │ Order   │  │Payment  │  │  Email  │
│ Service │  │Service  │  │Service  │  │Service  │  │Service  │
└────┬────┘  └────┬────┘  └────┬────┘  └────┬────┘  └────┬────┘
     │            │            │            │            │
  ┌──┴──┐     ┌──┴──┐     ┌──┴──┐     ┌──┴──┐     ┌──┴──┐
  │ DB  │     │ DB  │     │ DB  │     │ DB  │     │Queue│
  └─────┘     └─────┘     └─────┘     └─────┘     └─────┘
```

---

## Characteristics of Microservices

### 1. **Single Responsibility**
Each service does ONE thing well

```
User Service: Authentication, user profiles
Product Service: Product catalog, search
Order Service: Order management
Payment Service: Payment processing
```

---

### 2. **Independent Deployment**
Deploy services independently without affecting others

```
Update Product Service → Only redeploy Product Service
Other services keep running ✅
```

---

### 3. **Decentralized Data**
Each service has its own database

```
User Service → User Database (PostgreSQL)
Product Service → Product Database (MongoDB)
Order Service → Order Database (PostgreSQL)
```

---

### 4. **Communication via APIs**
Services talk through well-defined APIs (REST, gRPC, messaging)

```
Order Service needs user info:
→ Call User Service API: GET /api/users/123
```

---

### 5. **Technology Diversity**
Each service can use different tech stack

```
User Service: Python + PostgreSQL
Product Service: Node.js + MongoDB
Payment Service: Java + MySQL
Email Service: Go + RabbitMQ
```

---

## Benefits of Microservices

### 1. **Scalability**
Scale services independently based on demand

```
Product Service: 10 instances (high traffic)
User Service: 3 instances (medium traffic)
Payment Service: 5 instances (moderate traffic)
Email Service: 2 instances (low traffic)
```

**Monolith:** Must scale entire app (expensive!)

---

### 2. **Independent Deployment**
Ship features faster

```
Team A: Updates Product Service (deploy immediately)
Team B: Updates Order Service (deploy independently)
No coordination needed! ✅
```

**Monolith:** Must deploy entire app (risky!)

---

### 3. **Fault Isolation**
One service failing doesn't crash entire system

```
Payment Service down → Other services still work
Users can browse products, add to cart
Just can't check out temporarily
```

**Monolith:** One bug crashes everything 💥

---

### 4. **Technology Flexibility**
Use best tool for each job

```
Real-time chat: Node.js (async I/O)
ML recommendations: Python (scikit-learn)
Payment processing: Java (enterprise libraries)
```

**Monolith:** Stuck with one tech stack

---

### 5. **Team Autonomy**
Teams own services end-to-end

```
Team Payment:
- Owns Payment Service
- Makes all decisions
- Deploys independently
- On-call for their service
```

**Monolith:** Teams step on each other

---

## Drawbacks of Microservices

### 1. **Complexity**
```
Monolith: 1 app, 1 database, 1 deployment
Microservices: 20 services, 20 databases, 20 deployments
→ Much more complex! 😰
```

---

### 2. **Network Latency**
```
Monolith: Function call (1 microsecond)
Microservices: Network call (10 milliseconds)
→ 10,000x slower!
```

---

### 3. **Data Consistency**
```
Monolith: ACID transactions across tables ✅
Microservices: Distributed transactions (hard!) 😞
```

---

### 4. **Testing Complexity**
```
Monolith: Test one app
Microservices: Test 20 services + interactions
→ Integration testing nightmare
```

---

### 5. **Operational Overhead**
```
Need:
- Service discovery
- Load balancing
- Monitoring (20 services!)
- Log aggregation
- Distributed tracing
- API gateway
```

---

## When to Use Microservices

### ✅ Use Microservices When:

**1. Large, complex application**
```
Multiple teams (>3)
Many features
Needs different scaling patterns
```

**2. Need independent scalability**
```
Video processing service needs 50 servers
User service needs 5 servers
```

**3. Multiple teams**
```
Each team owns a service
Autonomous deployment
Clear boundaries
```

**4. Long-term project**
```
Will evolve over years
Technology may change
Team will grow
```

---

### ❌ Start with Monolith When:

**1. Small team (<5 people)**
```
Overhead not worth it
Coordination is easy
```

**2. Early stage/MVP**
```
Requirements unclear
Rapid changes needed
Need to pivot quickly
```

**3. Simple application**
```
Few features
One scaling pattern
Single team
```

**4. Limited resources**
```
Can't manage complexity
No DevOps expertise
```

---

## Microservices Communication Patterns

### 1. Synchronous: REST API

**Request-Response pattern**

```cpp
#include <string>
#include <cpp-httplib/httplib.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// Order Service calls User Service
json get_user_info(int user_id) {
    httplib::Client cli("http://user-service");
    auto res = cli.Get("/api/users/" + std::to_string(user_id));
    
    if (res && res->status == 200) {
        return json::parse(res->body);
    }
    throw std::runtime_error("Failed to get user info");
}

Order create_order(int user_id, const Items& items) {
    auto user = get_user_info(user_id);  // Synchronous call
    auto order = save_order(user, items);
    return order;
}
```

**Pros:**
- ✅ Simple, familiar
- ✅ Immediate response
- ✅ Easy to debug

**Cons:**
- ❌ Tight coupling
- ❌ Cascading failures (user service down = order service fails)
- ❌ Higher latency

---

### 2. Synchronous: gRPC

**Faster than REST (binary protocol)**

```protobuf
// user.proto
service UserService {
  rpc GetUser(UserRequest) returns (UserResponse);
}

message UserRequest {
  int32 user_id = 1;
}

message UserResponse {
  int32 id = 1;
  string name = 2;
  string email = 3;
}
```

```cpp
#include <grpcpp/grpcpp.h>
#include "user.grpc.pb.h"
#include <iostream>

// Order Service
auto channel = grpc::CreateChannel(
    "user-service:50051", 
    grpc::InsecureChannelCredentials()
);

auto stub = UserService::NewStub(channel);

UserRequest request;
request.set_user_id(123);

UserResponse response;
grpc::ClientContext context;

grpc::Status status = stub->GetUser(&context, request, &response);

if (status.ok()) {
    std::cout << response.name() << std::endl;
} else {
    std::cerr << "RPC failed: " << status.error_message() << std::endl;
}
```

**Pros:**
- ✅ Faster than REST (binary)
- ✅ Strong typing (protobuf)
- ✅ Bi-directional streaming

**Cons:**
- ❌ Less human-readable
- ❌ Steeper learning curve

---

### 3. Asynchronous: Message Queue

**Event-driven pattern**

```cpp
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// Order Service (Publisher)
Order create_order(int user_id, const Items& items) {
    auto order = save_order(user_id, items);
    
    // Publish event (fire and forget)
    message_queue.publish("order.created", json{
        {"order_id", order.id},
        {"user_id", user_id},
        {"items", items}
    });
    
    return order;  // Return immediately!
}

// Email Service (Subscriber)
void send_confirmation_email(const json& event) {
    send_email(event["user_id"], "Order confirmed!");
}
message_queue.subscribe("order.created", send_confirmation_email);

// Inventory Service (Subscriber)
void update_inventory(const json& event) { /* ... */ }
message_queue.subscribe("order.created", update_inventory
def update_inventory(event):
    for item in event['items']:
        decrease_stock(item['product_id'])

# Analytics Service (Subscriber)
@message_queue.subscribe('order.created')
def track_order(event):
    log_analytics(event)
```

**Pros:**
- ✅ Loose coupling
- ✅ Fault tolerant (retry on failure)
- ✅ Easy to add new subscribers
- ✅ Better scalability

**Cons:**
- ❌ More complex
- ❌ Eventual consistency
- ❌ Harder to debug

---

### 4. Service Mesh (Istio, Linkerd)

**Infrastructure layer for service communication**

```
Benefits:
- Automatic load balancing
- Circuit breaking
- Retries
- Timeouts
- Observability
- Security (mTLS)
```

---

## Data Management Patterns

### 1. Database per Service (Recommended)

**Each service owns its data**

```
User Service → User DB
Product Service → Product DB
Order Service → Order DB
```

**Pros:**
- ✅ Loose coupling
- ✅ Independent scaling
- ✅ Technology diversity

**Cons:**
- ❌ No joins across services
- ❌ Distributed transactions complex

---

### 2. Shared Database (Anti-pattern)

**All services access same database**

```
User Service ──┐
Product Service├→ Shared Database
Order Service ─┘
```

**Why it's bad:**
- ❌ Tight coupling
- ❌ Schema changes affect all services
- ❌ No independent deployment
- ❌ Defeats purpose of microservices!

**Verdict:** Avoid unless migrating from monolith

---

### 3. Saga Pattern (Distributed Transactions)

**Problem:** Need to update multiple services atomically

**Example:** Create order (update inventory, charge payment, send email)

#### Choreography-Based Saga

```cpp
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// Order Service
void create_order(int user_id, const Items& items) {
    auto order = save_order(user_id, items, "PENDING");
    publish("order.created", json{{"order_id", order.id}, {"items", items}});
}

// Inventory Service
void reserve_inventory(const json& event) {
    if (can_reserve(event["items"])) {
        reserve_items(event["items"]);
        publish("inventory.reserved", event);
    } else {
        publish("inventory.failed", event);
    }
}
subscribe("order.created", reserve_inventory);

// Payment Service
void charge_payment(const json& event) {
    if (charge_successful()) {
        publish("payment.completed", event);
    } else {
        publish("payment.failed", event);
        // Inventory service will listen and rollback
    }
}
subscribe("inventory.reserved", charge_payment);

// Order Service
void finalize_order(const json& event) {
    update_order_status(event["order_id"], "CONFIRMED");
}
subscribe("payment.completed", finalize_order);

void cancel_order(const json& event) {
    update_order_status(event["order_id"], "CANCELLED");
}
subscribe("payment.failed", cancel_order);
```

---

#### Orchestration-Based Saga

```cpp
// Order Orchestrator
class OrderSaga {
public:
    void execute(int user_id, const Items& items) {
        int order_id = create_order(user_id, items);
        
        try {
            // Step 1: Reserve inventory
            inventory_service.reserve(order_id, items);
            
            // Step 2: Charge payment
            payment_service.charge(order_id, total);
            
            // Step 3: Send email
            email_service.send_confirmation(user_id, order_id);
            
            // Success!
            update_order_status(order_id, "CONFIRMED");
            
        } catch (const InventoryException& e) {
            // Rollback: nothing to undo yet
            update_order_status(order_id, "CANCELLED")
            
        except PaymentException:
            # Rollback: Release inventory
            self.inventory_service.release(order_id, items)
            self.update_order_status(order_id, 'CANCELLED')
```

---

### 4. CQRS (Command Query Responsibility Segregation)

**Separate read and write models**

```
Write Model (Commands):
POST /orders → Order Service → PostgreSQL (normalized)

Read Model (Queries):
GET /orders → Query Service → Elasticsearch (denormalized)

Synchronization:
Order Service publishes events → Query Service updates Elasticsearch
```

**Benefits:**
- Optimize reads independently from writes
- Scale read replicas
- Different data models for different needs

---

### 5. Event Sourcing

**Store all changes as events, not current state**

```sql
-- Traditional (current state)
orders: id=123, status='SHIPPED', total=99.99

-- Event Sourcing (all events)
events:
- OrderCreated: {order_id: 123, total: 99.99}
- PaymentProcessed: {order_id: 123, amount: 99.99}
- OrderShipped: {order_id: 123, tracking: 'ABC123'}

Current state = replay all events
```

**Benefits:**
- Complete audit trail
- Time travel (replay to any point)
- Easy to add new features (replay events)

**Challenges:**
- More complex
- Storage grows continuously

---

## Microservices Patterns

### 1. API Gateway

**Single entry point for all clients**

```
Mobile App ──┐
Web App ────┼→ [API Gateway] → User Service
Desktop App─┘                → Product Service
                             → Order Service
                             → Payment Service
```

**Responsibilities:**
- Routing
- Authentication
- Rate limiting
- Request aggregation
- Response transformation

**Example (Node.js):**
```javascript
// API Gateway
app.get('/api/order/:id', async (req, res) => {
    // Call multiple services
    const [order, user, products] = await Promise.all([
        orderService.getOrder(req.params.id),
        userService.getUser(order.user_id),
        productService.getProducts(order.product_ids)
    ]);
    
    // Aggregate response
    res.json({
        order,
        user: { name: user.name, email: user.email },
        products
    });
});
```

---

### 2. Backend for Frontend (BFF)

**Separate gateway for each client type**

```
Mobile App → Mobile BFF → Services
Web App → Web BFF → Services
Admin Portal → Admin BFF → Services
```

**Why:**
- Mobile needs less data (bandwidth)
- Web needs more data (larger screen)
- Different authentication flows

---

### 3. Circuit Breaker

**Prevent cascading failures**

```cpp
#include <string>
#include <chrono>
#include <cpp-httplib/httplib.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

class CircuitBreaker {
    int failure_count = 0;
    const int failure_threshold = 5;
    const int recovery_timeout = 60;
    enum State { CLOSED, OPEN, HALF_OPEN } state = CLOSED;
    std::chrono::steady_clock::time_point last_failure_time;
    
public:
    json call_user_service(int user_id) {
        if (state == OPEN) {
            auto now = std::chrono::steady_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::seconds>(
                now - last_failure_time
            );
            
            if (duration.count() >= recovery_timeout) {
                state = HALF_OPEN;
            } else {
                throw std::runtime_error("Circuit is OPEN");
            }
        }
        
        try {
            httplib::Client cli("http://user-service");
            auto res = cli.Get("/users/" + std::to_string(user_id));
            
            if (res && res->status == 200) {
                if (state == HALF_OPEN) state = CLOSED;
                failure_count = 0;
                return json::parse(res->body);
            }
            throw std::runtime_error("Request failed");
            
        } catch (...) {
            failure_count++;
            last_failure_time = std::chrono::steady_clock::now();
            
            if (failure_count >= failure_threshold) {
                state = OPEN;
            }
            throw;
        }
    }
};

// After 5 failures → Circuit OPEN (fail fast)
// After 60 seconds → Circuit HALF-OPEN (try again)
// If success → Circuit CLOSED (normal operation)
```

**States:**
```
CLOSED (normal) → 5 failures → OPEN (fail fast)
                                  ↓ (60 seconds)
CLOSED ← success ← HALF-OPEN (try one request)
```

---

### 4. Service Discovery

**Services find each other dynamically**

**Without discovery:**
```cpp
// Hardcoded (bad!)
const std::string USER_SERVICE_URL = "http://user-service-1:3000";
```

**With discovery (Consul, Eureka):**
```cpp
#include <string>

// Service registers itself
service_registry.register_service("user-service", "10.0.1.5", 3000);

// Other services discover it
std::string user_service_url = service_registry.get("user-service");  // Returns available instance
```

---

### 5. Health Checks

**Monitor service health**

```cpp
#include <nlohmann/json.hpp>
#include <algorithm>

using json = nlohmann::json;

// Health endpoint
std::pair<json, int> health_check() {
    json checks = {
        {"database", check_database_connection()},
        {"redis", check_redis_connection()},
        {"disk_space", check_disk_space()}
    };
    
    bool all_healthy = std::all_of(
        checks.begin(), checks.end(),
        [](const auto& item) { return item.value().get<bool>(); }
    );
    
    if (all_healthy) {
        return {json{{"status", "healthy"}, {"checks", checks}}, 200};
    } else {
        return {json{{"status", "unhealthy"}, {"checks", checks}}, 503};
    }
}
```

**Load balancer uses health checks:**
```
if health_check fails:
    remove service from load balancer
else:
    add service to load balancer
```

---

## Observability in Microservices

### 1. Centralized Logging

**Aggregate logs from all services**

```cpp
#include <spdlog/spdlog.h>
#include <spdlog/sinks/syslog_sink.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// Each service logs with context
auto logger = spdlog::get("order-service");
logger->info("Order created - order_id: {}, user_id: {}, trace_id: {}",
            123, 456, "abc123");

// Or with structured logging
json log_entry = {
    {"message", "Order created"},
    {"order_id", 123},
    {"user_id", 456},
    {"service", "order-service"},
    {"trace_id", "abc123"}  // For correlation
};
logger->info(log_entry.dump());

// Logs sent to central system (ELK stack)
// Service 1 ──┐
// Service 2 ──┼→ Elasticsearch → Kibana (search UI)
// Service 3 ──┘
```

**Tools:** ELK (Elasticsearch, Logstash, Kibana), Splunk, Datadog

---

### 2. Distributed Tracing

**Track request across services**

```
Request flow:
API Gateway (trace_id: abc123, span_id: 1)
  ↓
Order Service (trace_id: abc123, span_id: 2)
  ↓
User Service (trace_id: abc123, span_id: 3)
  ↓
Payment Service (trace_id: abc123, span_id: 4)
```

**Visualization:**
```
Timeline:
API Gateway     [========] 150ms
└─ Order        [=====] 100ms
   └─ User      [==] 30ms
   └─ Payment   [===] 50ms
```

**Tools:** Jaeger, Zipkin, AWS X-Ray

---

### 3. Metrics

**Track performance metrics**

```
Metrics per service:
- Request count
- Error rate
- Latency (P50, P95, P99)
- CPU/Memory usage
- Database query time
```

**Tools:** Prometheus + Grafana, Datadog, New Relic

---

### 4. Alerting

```
Alert rules:
- Error rate > 5% → Page on-call engineer
- Latency P99 > 1000ms → Send Slack notification
- CPU > 80% for 5 minutes → Auto-scale
```

---

## Deployment Strategies

### 1. Blue-Green Deployment

```
Blue (current): v1.0 → 100% traffic
Green (new): v2.0 → 0% traffic

Deploy v2.0 to Green → Test → Switch traffic to Green → Blue becomes standby
```

---

### 2. Canary Deployment

```
v1.0 → 95% traffic
v2.0 → 5% traffic (canary)

Monitor metrics:
- If good → Increase to 10%, 25%, 50%, 100%
- If bad → Rollback immediately
```

---

### 3. Rolling Deployment

```
10 instances of service:
Replace 2 instances → Monitor → Replace 2 more → ... → All replaced
```

---

## Real-World Example: E-commerce Platform

### Architecture

```
┌─────────────┐
│ API Gateway │
└──────┬──────┘
       │
   ┌───┴────┬──────────┬──────────┬──────────┬──────────┐
   ↓        ↓          ↓          ↓          ↓          ↓
┌──────┐ ┌────────┐ ┌───────┐ ┌─────────┐ ┌───────┐ ┌──────┐
│ User │ │Product│ │ Order │ │ Payment │ │ Email │ │Search│
└──┬───┘ └───┬────┘ └───┬───┘ └────┬────┘ └───┬───┘ └───┬──┘
   │         │          │          │          │         │
┌──┴──┐  ┌──┴──┐   ┌───┴───┐  ┌───┴───┐  ┌───┴───┐ ┌──┴──┐
│PG DB│  │Mongo│   │PG DB  │  │PG DB  │  │Queue  │ │Elastic│
└─────┘  └─────┘   └───────┘  └───────┘  └───────┘ └──────┘
```

### Service Breakdown

**User Service:**
- Tech: Python + PostgreSQL
- Responsibilities: Authentication, user profiles
- Scale: 5 instances

**Product Service:**
- Tech: Node.js + MongoDB
- Responsibilities: Product catalog, search
- Scale: 10 instances (high read traffic)

**Order Service:**
- Tech: Java + PostgreSQL
- Responsibilities: Order management, cart
- Scale: 8 instances

**Payment Service:**
- Tech: Go + PostgreSQL
- Responsibilities: Payment processing (PCI compliant)
- Scale: 5 instances (CPU-intensive encryption)

**Email Service:**
- Tech: Python + RabbitMQ
- Responsibilities: Send emails asynchronously
- Scale: 3 instances

**Search Service:**
- Tech: Elasticsearch
- Responsibilities: Full-text product search
- Scale: 6 instances

---

## Migration from Monolith

### Strangler Fig Pattern

**Gradually replace monolith pieces**

```
Step 1: Monolith (all traffic)

Step 2: Extract User Service
API Gateway → User Service (authentication)
           → Monolith (everything else)

Step 3: Extract Product Service
API Gateway → User Service
           → Product Service
           → Monolith (order, payment)

Step 4: Extract Order Service
API Gateway → User Service
           → Product Service
           → Order Service
           → Monolith (payment)

Step 5: Extract Payment Service
API Gateway → User Service
           → Product Service
           → Order Service
           → Payment Service
           → Monolith (EMPTY - decommission!)
```

---

## Common Mistakes

❌ **Starting with microservices too early** - Start monolith, split when needed
❌ **Too many small services** - "Nano-services" are unmanageable
❌ **Shared database** - Defeats purpose of microservices
❌ **Synchronous communication everywhere** - Creates tight coupling
❌ **No API gateway** - Clients call services directly (messy)
❌ **Poor observability** - Can't debug distributed systems
❌ **No circuit breakers** - Cascading failures
❌ **Inconsistent patterns** - Each service different (chaos)

---

## Best Practices

✅ **Start with monolith** - Split when you have clear boundaries
✅ **Design around business capabilities** - Not technical layers
✅ **Database per service** - True independence
✅ **Use async communication** - Message queues for events
✅ **Implement circuit breakers** - Prevent cascading failures
✅ **Centralize logging** - Essential for debugging
✅ **Distributed tracing** - Track requests across services
✅ **Automate everything** - CI/CD, testing, deployment
✅ **Service contracts** - Clear API specifications
✅ **Health checks** - Every service must have /health endpoint

---

## Key Takeaways

✅ Microservices = small, independent services
✅ Benefits: Scalability, independence, fault isolation
✅ Drawbacks: Complexity, network latency, distributed data
✅ Start with monolith, migrate to microservices when needed
✅ Use async communication (message queues) for loose coupling
✅ Database per service for true independence
✅ API Gateway as single entry point
✅ Observability (logging, tracing, metrics) is critical
✅ Don't overcomplicate - only use when benefits outweigh costs

## Next Steps

Continue to **10_API_Design.md** to learn REST, GraphQL, and gRPC!
