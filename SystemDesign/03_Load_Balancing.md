# Chapter 3: Load Balancing

## What is a Load Balancer?

A **load balancer** is a traffic cop for your servers. It sits between users and your servers, distributing incoming requests so no single server gets overwhelmed.

```
                    Load Balancer
                         |
        +----------------+----------------+
        |                |                |
    Server 1         Server 2         Server 3
    (33% load)       (33% load)       (33% load)
```

### Without Load Balancer
```
All Traffic → Single Server → 💥 CRASH!
```

### With Load Balancer
```
Traffic → Load Balancer → Server 1 (25%)
                       → Server 2 (25%)
                       → Server 3 (25%)
                       → Server 4 (25%)
                       ✅ All healthy!
```

---

## Why Do We Need Load Balancers?

### 1. **Distribute Load**
One server handles 1,000 req/sec. But you get 5,000 req/sec? Load balancer splits across 5 servers.

### 2. **High Availability**
If Server 1 crashes, load balancer routes all traffic to Server 2 & 3. Users don't notice!

### 3. **Scalability**
Need more capacity? Add servers behind load balancer. Remove them when traffic drops.

### 4. **Health Checks**
Load balancer constantly checks if servers are alive. Removes dead servers automatically.

### 5. **Zero Downtime Deployments**
Deploy new version to Server 1, load balancer stops sending traffic there. Deploy to Server 2, 3, etc. Users never experience downtime!

---

## Load Balancing Algorithms

### 1. Round Robin (Most Common)

**How it works:** Send requests to servers in order, then repeat

```
Request 1 → Server 1
Request 2 → Server 2
Request 3 → Server 3
Request 4 → Server 1  (cycle repeats)
Request 5 → Server 2
```

**Pros:**
- Simple
- Equal distribution
- Good for servers with identical capacity

**Cons:**
- Doesn't account for server load
- Ignores request complexity (all requests treated equally)

**Use case:** When all servers are identical and requests are similar

---

### 2. Least Connections

**How it works:** Send request to server with fewest active connections

```
Server 1: 10 active connections
Server 2: 5 active connections   ← Next request goes here!
Server 3: 8 active connections
```

**Pros:**
- Better distribution for long-lived connections
- Accounts for actual server load

**Cons:**
- Slightly more complex
- Requires tracking connection count

**Use case:** WebSocket servers, long-polling, database connections

---

### 3. Weighted Round Robin

**How it works:** Assign weights based on server capacity

```
Server 1 (weight: 5) → Gets 50% of traffic
Server 2 (weight: 3) → Gets 30% of traffic
Server 3 (weight: 2) → Gets 20% of traffic
```

**Example:**
```
Request 1 → Server 1
Request 2 → Server 1
Request 3 → Server 2
Request 4 → Server 1
Request 5 → Server 2
Request 6 → Server 3
Request 7 → Server 1
...pattern continues
```

**Use case:** When you have different sized servers (e.g., one powerful server, two smaller ones)

---

### 4. IP Hash

**How it works:** Hash the client's IP address to determine which server handles the request

```
Client IP: 192.168.1.5
Hash(192.168.1.5) % 3 = 2
→ Always goes to Server 2
```

**Pros:**
- Same client always hits same server
- Good for maintaining server-side state
- Simple session persistence

**Cons:**
- Uneven distribution if few clients
- Sticky sessions can be problematic

**Use case:** When you need session affinity but can't use sticky cookies

---

### 5. Least Response Time

**How it works:** Send request to server with fastest response time + fewest connections

```
Server 1: 50ms avg, 10 connections → Score: 60
Server 2: 30ms avg, 5 connections  → Score: 35 ← Winner!
Server 3: 40ms avg, 8 connections  → Score: 48
```

**Pros:**
- Best user experience (fastest responses)
- Adapts to server performance

**Cons:**
- Complex to implement
- Requires continuous monitoring

**Use case:** When user experience is critical, servers have different performance

---

### 6. Random

**How it works:** Pick a random server for each request

**Pros:**
- Simple
- Works surprisingly well at scale

**Cons:**
- Can be uneven with low traffic

**Use case:** Simple systems, stateless applications

---

## Load Balancer Layers

### Layer 4 (Transport Layer) - Fast

**What it sees:** IP address, port number
**Decisions based on:** TCP/UDP connection info

```
Client → Load Balancer (looks at IP:Port) → Server
```

**Pros:**
- ⚡ Very fast (no need to inspect packet contents)
- 🔒 Secure (encrypted traffic passes through)
- 💪 Can handle millions of connections

**Cons:**
- ❌ Can't route based on URL path
- ❌ Can't do content-based routing
- ❌ No SSL termination

**Example:** AWS Network Load Balancer, HAProxy in TCP mode

**Use case:** High-performance scenarios, non-HTTP protocols

---

### Layer 7 (Application Layer) - Smart

**What it sees:** HTTP headers, cookies, URL paths, request body
**Decisions based on:** Application-level data

```
Client → Load Balancer (reads HTTP request) → Routes based on URL/header → Server
```

**Capabilities:**
```
/api/*        → API Server Pool
/images/*     → Image Server Pool
/admin/*      → Admin Server Pool
```

**Pros:**
- 🧠 Smart routing (URL-based, header-based)
- 🔒 SSL termination (offload encryption from servers)
- 🔍 Inspect and modify requests
- 📊 Content-based decisions

**Cons:**
- 🐌 Slower than Layer 4 (must parse HTTP)
- 💰 More expensive (more CPU needed)

**Example:** AWS Application Load Balancer, NGINX, HAProxy in HTTP mode

**Use case:** Microservices, content-based routing, web applications

---

## Health Checks

Load balancers continuously check if servers are healthy. If a server fails, it's removed from the pool.

### Types of Health Checks

**1. TCP Health Check**
```
Every 5 seconds: Try to connect to Server:80
If connection succeeds → Healthy ✅
If connection fails → Unhealthy ❌
```

**2. HTTP Health Check**
```
Every 10 seconds: GET /health
If returns 200 OK → Healthy ✅
If returns 500 or timeout → Unhealthy ❌
```

**3. Custom Health Check**
```
GET /health-check
Server checks:
- Database connection: OK ✅
- Redis connection: OK ✅
- Disk space > 10%: OK ✅
→ Return 200 if all pass
```

### Health Check Configuration
```yaml
healthCheck:
  path: /health
  interval: 10s          # Check every 10 seconds
  timeout: 3s            # Wait max 3 seconds for response
  unhealthyThreshold: 3  # Mark unhealthy after 3 failures
  healthyThreshold: 2    # Mark healthy after 2 successes
```

**Example scenario:**
```
Server 2 crashes
↓
Health check fails (attempt 1)
↓
Health check fails (attempt 2)
↓
Health check fails (attempt 3)
↓
Server 2 marked UNHEALTHY → No traffic sent
↓
Server 2 comes back online
↓
Health check succeeds (attempt 1)
↓
Health check succeeds (attempt 2)
↓
Server 2 marked HEALTHY → Traffic resumes
```

---

## Session Persistence (Sticky Sessions)

**Problem:** User logs in → Session stored on Server 1 → Next request goes to Server 2 → User appears logged out!

### Solution 1: Sticky Sessions
```
User → Load Balancer (sets cookie) → Server 1
User → Load Balancer (reads cookie) → Server 1 (same server!)
```

**How it works:**
```
1. First request → Load Balancer sends to Server 1
2. Load Balancer sets cookie: lb_server=server1
3. All future requests from this user → Server 1
```

**Pros:** Simple, works with existing code
**Cons:** Uneven distribution, problematic if server crashes

---

### Solution 2: Shared Session Storage (Better!)
```
User → Server 1 → Session stored in Redis
User → Server 2 → Session read from Redis ✅
```

**Implementation:**
```cpp
#include <string>
#include <sw/redis++/redis++.h>

// Store session in Redis, not server memory
std::string session_id = generate_session_id();
redis.set("session:" + session_id, user_data);
cookie.set("session_id", session_id);

// Any server can read it
std::string session_key = "session:" + request.cookies["session_id"];
auto user_data = redis.get(session_key);
if (user_data) {
    // Use *user_data
}
```

**Pros:** 
- Any server can handle any request
- True scalability
- Session persists even if servers restart

**Cons:** 
- Requires external storage (Redis)
- Slightly higher latency (network call)

**Verdict:** Always use shared storage for production systems!

---

## Load Balancer Placement

### 1. Internet-Facing Load Balancer
```
Internet → Public Load Balancer → Web Servers
```
**Use:** Front-end, public APIs

---

### 2. Internal Load Balancer
```
Web Servers → Internal Load Balancer → API Servers
API Servers → Internal Load Balancer → Database Replicas
```
**Use:** Microservice communication, internal services

---

### 3. Multi-Tier Architecture
```
Internet 
  ↓
Public Load Balancer
  ↓
[Web Servers]
  ↓
Internal Load Balancer 1
  ↓
[API Servers]
  ↓
Internal Load Balancer 2
  ↓
[Database Read Replicas]
```

---

## Popular Load Balancing Solutions

### 1. **NGINX** (Open Source)
```nginx
upstream backend {
    server backend1.example.com;
    server backend2.example.com;
    server backend3.example.com;
}

server {
    location / {
        proxy_pass http://backend;
    }
}
```
**Pros:** Free, fast, widely used
**Use:** Small to medium scale

---

### 2. **HAProxy** (Open Source)
```
frontend http_front
   bind *:80
   default_backend http_back

backend http_back
   balance roundrobin
   server server1 192.168.1.10:80 check
   server server2 192.168.1.11:80 check
```
**Pros:** Very fast, reliable, feature-rich
**Use:** High-performance scenarios

---

### 3. **AWS Elastic Load Balancer**
- **ALB** (Application) - Layer 7, HTTP/HTTPS
- **NLB** (Network) - Layer 4, ultra-fast
- **CLB** (Classic) - Legacy, avoid

**Pros:** Managed, auto-scaling, integrates with AWS
**Cons:** Costs money, vendor lock-in

---

### 4. **Cloud Load Balancers**
- **Google Cloud Load Balancing**
- **Azure Load Balancer**
- **Cloudflare Load Balancing**

**Pros:** Fully managed, global distribution
**Use:** Production applications

---

## Global Load Balancing (DNS-based)

For multi-region deployments:

```
User in USA → DNS → us-east.example.com (Virginia)
User in Europe → DNS → eu-west.example.com (Ireland)
User in Asia → DNS → ap-south.example.com (Singapore)
```

**How it works:**
1. DNS looks at user's location (IP geolocation)
2. Returns IP of nearest data center
3. Reduces latency by 100-500ms

**Tools:**
- AWS Route 53
- Cloudflare Load Balancing
- Azure Traffic Manager

---

## Load Balancer Failure (HA)

**Problem:** Load balancer is single point of failure!

**Solution:** Use multiple load balancers with failover

```
                Primary LB (Active)
                      ↓
     [Virtual IP: 10.0.0.100]
                      |
              +-------+-------+
              |               |
         Secondary LB     Secondary LB
         (Standby)        (Standby)

If primary fails → Secondary takes over VIP in seconds
```

**Technologies:**
- **Keepalived** (VRRP protocol)
- **Heartbeat**
- Cloud-managed (AWS ELB is automatically HA)

---

## Real-World Example: Netflix

```
User request → AWS Route 53 (DNS load balancing)
              → Nearest AWS region
              → ELB (Elastic Load Balancer)
              → [Hundreds of EC2 instances]
              → Zuul (API Gateway with load balancing)
              → Microservices (each with internal load balancing)
```

**Load balancing at every layer!**

---

## Performance Optimization

### 1. Connection Pooling
Instead of creating new backend connections for each request, reuse them.

```
Load Balancer maintains pool of 100 connections to each server
→ Eliminates TCP handshake overhead
→ 10x faster!
```

### 2. HTTP Keep-Alive
Keep connections open for multiple requests

```
Without keep-alive:
Request 1 → Open connection → Close connection
Request 2 → Open connection → Close connection (slow!)

With keep-alive:
Request 1 → Open connection
Request 2 → Reuse connection ✅ (fast!)
Request 3 → Reuse connection ✅
```

### 3. Compression
Load balancer compresses responses before sending to client

```
HTML response: 100 KB → Compressed: 20 KB
→ 5x faster transfer
→ Lower bandwidth costs
```

---

## Common Mistakes

❌ **No health checks** → Dead servers still receive traffic
❌ **Single load balancer** → Single point of failure
❌ **Session in server memory** → Sticky sessions required, poor scaling
❌ **No monitoring** → Can't see which servers are struggling
❌ **Wrong algorithm** → Round robin when you need least connections

---

## Practical Exercise

**Scenario:** You have 3 web servers. Here's the current state:

```
Server 1: 50 active connections, 100ms response time
Server 2: 20 active connections, 50ms response time
Server 3: 40 active connections, 80ms response time
```

**Question:** New request arrives. Which server should handle it using:
1. Round Robin? → Depends on previous request, could be any
2. Least Connections? → Server 2 (20 connections)
3. Least Response Time? → Server 2 (50ms, 20 connections)

**Answer:** Server 2 wins for both smart algorithms!

---

## Key Takeaways

✅ Load balancers distribute traffic across multiple servers
✅ They provide high availability, scalability, and health monitoring
✅ Layer 4 (fast) vs Layer 7 (smart) - choose based on needs
✅ Always use shared storage for sessions (not sticky sessions)
✅ Health checks are critical - configure them properly
✅ Use multiple load balancers for true high availability
✅ Different algorithms for different scenarios

## Next Steps

Continue to **04_Caching.md** to learn how to make your system lightning fast!
