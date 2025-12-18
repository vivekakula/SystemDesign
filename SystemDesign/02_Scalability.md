# Chapter 2: Scalability

## What is Scalability?

**Scalability** is a system's ability to handle increased load by adding resources. It's the difference between a system that works for 100 users vs 100 million users.

### The Growth Problem

**Scenario:** You build an app with 1 server
- Month 1: 100 users → works perfectly
- Month 3: 10,000 users → getting slow
- Month 6: 100,000 users → server crashes constantly
- Month 12: 1,000,000 users → **you need to scale!**

## Two Types of Scaling

### 1. Vertical Scaling (Scale Up) 

**Definition:** Add more power to your existing server

```
Before:                After:
┌─────────────┐       ┌─────────────┐
│  4 GB RAM   │       │  32 GB RAM  │
│  2 CPU      │  →    │  16 CPU     │
│  100 GB SSD │       │  1 TB SSD   │
└─────────────┘       └─────────────┘
```

#### Pros ✅
- **Simple** - No code changes needed
- **No complexity** - Still one server to manage
- **Data consistency** - Everything in one place
- **Quick fix** - Can be done in hours

#### Cons ❌
- **Has limits** - Can't add infinite RAM/CPU
- **Single point of failure** - If server dies, everything stops
- **Expensive** - Bigger machines cost exponentially more
- **Downtime required** - Must restart to upgrade

#### When to Use
- Early stage startups
- Applications with < 10,000 users
- When simplicity is critical
- Database servers (often vertically scaled first)

#### Real Example
**Stack Overflow** ran on a single powerful SQL Server for years, handling millions of requests by making one machine extremely powerful.

---

### 2. Horizontal Scaling (Scale Out)

**Definition:** Add more servers instead of making one server bigger

```
Before:                After:
┌─────────────┐       ┌─────────────┐
│  Server 1   │       │  Server 1   │
│             │       │             │
└─────────────┘       └─────────────┘
                      ┌─────────────┐
                 →    │  Server 2   │
                      │             │
                      └─────────────┘
                      ┌─────────────┐
                      │  Server 3   │
                      │             │
                      └─────────────┘
```

#### Pros ✅
- **Unlimited scaling** - Keep adding servers
- **Fault tolerant** - One server dies, others keep working
- **Cost-effective** - Use commodity hardware
- **No downtime** - Add servers without stopping system

#### Cons ❌
- **Complex** - Need load balancer, session management
- **Data consistency** - Harder to keep data in sync
- **Network overhead** - Servers must communicate
- **Code changes** - App must be stateless

#### When to Use
- Large scale applications
- Systems with > 100,000 users
- When reliability is critical
- Web/API servers (almost always horizontally scaled)

#### Real Example
**Netflix** uses thousands of servers across the globe, adding more during peak hours and removing them during quiet times.

---

## Scaling Different Components

### Web/API Servers (Easy to Scale Horizontally)
```
                  ┌→ Web Server 1
Load Balancer ────┼→ Web Server 2
                  └→ Web Server 3
```

**Why it's easy:** Web servers are typically stateless - they don't store user data, just process requests.

**Requirements:**
- Load balancer to distribute traffic
- Shared session storage (Redis) for user sessions
- Stateless application code

---

### Databases (Hard to Scale Horizontally)

**Challenge:** Databases store state and need consistency

#### Option 1: Read Replicas
```
                     ┌→ Read Replica 1 ──→ Reads
Master (Writes) ─────┼→ Read Replica 2 ──→ Reads
                     └→ Read Replica 3 ──→ Reads
```

**Use case:** 90% reads, 10% writes (most apps)

**How it works:**
- All writes go to master
- Master syncs data to replicas
- Reads distributed across replicas

**Trade-off:** Slight data lag (eventual consistency)

---

#### Option 2: Sharding (Partitioning)
```
Shard 1: Users A-M  ──→  Database 1
Shard 2: Users N-Z  ──→  Database 2
```

**Use case:** When single database can't handle all data

**Sharding strategies:**
- **Range-based:** A-M, N-Z
- **Hash-based:** Hash(user_id) % num_shards
- **Geography-based:** US users, EU users

**Challenges:**
- Queries across shards are expensive
- Rebalancing shards is hard
- Joins between shards impossible

---

### Caching Layer (Horizontal Scaling)
```
                  ┌→ Redis Node 1 (keys: A-G)
Application ──────┼→ Redis Node 2 (keys: H-N)
                  └→ Redis Node 3 (keys: O-Z)
```

**Consistent hashing** ensures keys go to right node even when nodes are added/removed.

---

## The Scaling Journey: 1 to 10 Million Users

### Phase 1: Single Server (1-1,000 users)
```
Users → Single Server (Web + DB)
```
- Everything on one machine
- Cost: $50/month
- Works perfectly fine!

---

### Phase 2: Separate Database (1,000-10,000 users)
```
Users → Web Server
           ↓
        Database Server
```
- Database on separate machine
- Can scale each independently
- Cost: $200/month

---

### Phase 3: Load Balancer + Multiple Servers (10,000-100,000 users)
```
Users → Load Balancer → Web Server 1
                     → Web Server 2
                     → Web Server 3
                          ↓
                      Database
```
- Horizontal scaling of web tier
- Fault tolerance
- Cost: $1,000/month

---

### Phase 4: Add Caching (100,000-500,000 users)
```
Users → Load Balancer → [Web Servers]
                             ↓
                    Cache ← → Database
```
- Redis for frequently accessed data
- Reduces database load by 80%
- Cost: $3,000/month

---

### Phase 5: Database Replication (500,000-1M users)
```
Users → Load Balancer → [Web Servers]
                             ↓
                           Cache
                             ↓
              Master DB (writes) → Slave DB 1 (reads)
                                → Slave DB 2 (reads)
```
- Read/Write separation
- Database redundancy
- Cost: $8,000/month

---

### Phase 6: CDN + Multiple Data Centers (1M-10M users)
```
Users → CDN → Load Balancer → [Web Servers] → Cache → [Databases]
                    ↓
              Data Center 2 (backup/nearby users)
```
- Static content on CDN
- Geographic distribution
- Cost: $50,000/month

---

## Measuring Scalability

### Key Metrics

**1. Requests Per Second (RPS)**
- How many requests can system handle?
- Example: 10,000 RPS

**2. Latency**
- How long does a request take?
- P50: 50% of requests under X ms
- P99: 99% of requests under X ms (focus on this!)

**3. Throughput**
- Data processed per second
- Example: 1 GB/second

**4. Concurrent Users**
- How many users simultaneously?
- Example: 100,000 concurrent users

### Load Testing

**Tools:**
- Apache JMeter
- K6
- Locust
- Artillery

**Example test:**
```bash
# Simulate 1000 users for 5 minutes
k6 run --vus 1000 --duration 5m script.js
```

---

## Bottleneck Identification

### Common Bottlenecks

**1. Database**
```
Symptoms: Slow queries, high CPU on DB server
Solutions: Indexing, caching, read replicas, sharding
```

**2. Network**
```
Symptoms: High latency, timeouts
Solutions: CDN, compression, keep-alive connections
```

**3. CPU**
```
Symptoms: Slow processing, high CPU usage
Solutions: Optimize algorithms, async processing, more servers
```

**4. Memory**
```
Symptoms: Out of memory errors, swapping
Solutions: Optimize memory usage, larger instances, caching
```

### Finding Bottlenecks

**Process:**
1. **Monitor** - Use tools (Datadog, New Relic, Prometheus)
2. **Profile** - Find slow functions (profilers)
3. **Load test** - Simulate traffic, find breaking point
4. **Optimize** - Fix slowest part first (80/20 rule)

---

## Scalability Patterns

### 1. Stateless Architecture
**Bad:**
```cpp
#include <unordered_map>
#include <string>

// Session stored in server memory
std::unordered_map<std::string, std::string> session;
session["user"] = "john";  // Won't work with multiple servers!
```

**Good:**
```cpp
#include <string>
// Using redis-plus-plus or similar Redis C++ client
#include <sw/redis++/redis.h>

using namespace sw::redis;

// Session in Redis, any server can access
auto redis = Redis("tcp://127.0.0.1:6379");
redis.set("session:123", "{\"user\": \"john\"}");
```

### 2. Async Processing
**Bad:**
```cpp
#include <string>

// Send email synchronously (user waits 3 seconds)
void process_request(const std::string& email) {
    send_email(email);  // Blocking call
    return "Success!";
}
```

**Good:**
```cpp
#include <string>
#include <future>
#include <nlohmann/json.hpp>  // For JSON handling
// Using message queue library like RabbitMQ C++ client

// Queue email, return immediately
void process_request(const std::string& email) {
    nlohmann::json task = {
        {"task", "send_email"},
        {"email", email}
    };
    queue.push(task.dump());  // Message queue push
    return "Success! Email will arrive shortly.";
}
```

### 3. Database Connection Pooling
**Bad:**
```cpp
#include <pqxx/pqxx>  // PostgreSQL C++ library

// Create new connection for each request (slow!)
void handle_request() {
    pqxx::connection conn("dbname=mydb user=postgres");
    // ... use connection
}
```

**Good:**
```cpp
#include <pqxx/pqxx>
#include <memory>

// Global connection pool
class ConnectionPool {
    // Connection pool implementation
};

std::shared_ptr<ConnectionPool> pool = std::make_shared<ConnectionPool>();

// Reuse connections from pool (fast!)
void handle_request() {
    auto conn = pool->get_connection();
    // ... use connection
    // Connection automatically returned to pool
}
```

---

## Auto-Scaling

### What is Auto-Scaling?
Automatically add/remove servers based on load

**Example (AWS):**
```
Rules:
- If CPU > 70% for 5 minutes → Add 2 servers
- If CPU < 30% for 10 minutes → Remove 1 server
- Min servers: 2
- Max servers: 20
```

**Benefits:**
- Save money during low traffic
- Handle traffic spikes automatically
- No manual intervention

**Real scenario:**
- Normal hours: 5 servers ($500/month)
- Black Friday: Auto-scales to 50 servers for 1 day
- Total cost: $550 instead of $5,000

---

## Cost vs Performance Trade-off

| Users | Monthly Cost | Architecture |
|-------|-------------|--------------|
| 1K | $50 | Single server |
| 10K | $200 | Web + DB separate |
| 100K | $1,000 | Load balancer + 3 servers |
| 1M | $8,000 | Multi-tier with caching |
| 10M | $50,000 | Global CDN + multiple DCs |
| 100M | $500,000+ | Fully distributed system |

**Key insight:** Don't over-engineer! Scale when needed, not before.

---

## Common Mistakes

❌ **Premature optimization** - Building for 1M users when you have 100
❌ **Scaling wrong component** - Adding web servers when database is the bottleneck
❌ **Ignoring monitoring** - Can't scale what you don't measure
❌ **No load testing** - Discovering limits during real traffic spike
❌ **Stateful servers** - Storing sessions locally prevents scaling

---

## Practical Exercise

**Your task:** You have an app with 50,000 users. Database CPU is at 95%. Web servers at 30%. What do you do?

**Answer:**
1. ✅ Database is bottleneck (not web servers)
2. ✅ Add caching (Redis) to reduce DB load
3. ✅ Add database read replicas
4. ✅ Optimize slow queries (add indexes)
5. ❌ Don't add web servers (not the problem!)

---

## Key Takeaways

✅ Vertical scaling is simpler but has limits
✅ Horizontal scaling is more complex but scales infinitely
✅ Different components scale differently (web easy, DB hard)
✅ Always measure before scaling
✅ Scale incrementally as you grow
✅ Monitor, load test, optimize, repeat

## Next Steps

Continue to **03_Load_Balancing.md** to learn how to distribute traffic across multiple servers.
