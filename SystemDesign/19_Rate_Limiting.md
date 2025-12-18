# Chapter 19: Rate Limiting

## What is Rate Limiting?

Rate limiting is a technique to control the rate of requests a user/client can make to an API or service within a specific time window.

**Purpose:**
- 🛡️ **Prevent abuse** - Stop malicious actors from overwhelming system
- 💰 **Cost control** - Limit expensive operations
- ⚖️ **Fair usage** - Ensure all users get fair share of resources
- 🔒 **Security** - Prevent DDoS attacks, brute force attempts

---

## Common Use Cases

### 1. API Rate Limiting
```
Free tier: 100 requests/hour
Premium tier: 10,000 requests/hour
Enterprise: Unlimited
```

### 2. Login Attempts
```
5 failed login attempts → Lock account for 15 minutes
Prevents brute force password attacks
```

### 3. Message Sending
```
WhatsApp: 256 messages to a group in short time → Temporary ban
Email: 500 emails/day for new accounts
```

### 4. Resource-Intensive Operations
```
Video uploads: 10 per day
Report generation: 5 per hour
Database exports: 1 per day
```

---

## Rate Limiting Algorithms

### 1. Token Bucket 🪣 (RECOMMENDED)

**Concept:**
- Bucket holds tokens
- Each request consumes 1 token
- Tokens refill at fixed rate
- If no tokens available, request rejected

**Example:**
```
Bucket capacity: 10 tokens
Refill rate: 1 token/second

Time 0: User makes 5 requests → 5 tokens left
Time 5: 5 tokens refilled → 10 tokens
Time 6: User makes 12 requests → 2 accepted, 10 rejected
```

**Implementation:**
```cpp
#include <chrono>
#include <algorithm>
#include <mutex>

class TokenBucket {
private:
    double capacity;
    double tokens;
    double refill_rate;  // tokens per second
    std::chrono::steady_clock::time_point last_refill;
    std::mutex mtx;
    
    void refill() {
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration<double>(now - last_refill).count();
        
        // Add tokens based on time elapsed
        double tokens_to_add = elapsed * refill_rate;
        tokens = std::min(capacity, tokens + tokens_to_add);
        last_refill = now;
    }
    
public:
    TokenBucket(double cap, double rate) 
        : capacity(cap), tokens(cap), refill_rate(rate),
          last_refill(std::chrono::steady_clock::now()) {}
    
    bool allow_request(double tokens_needed = 1.0) {
        std::lock_guard<std::mutex> lock(mtx);
        refill();
        
        if (tokens >= tokens_needed) {
            tokens -= tokens_needed;
            return true;  // Allow request
        }
        
        return false;  // Reject request
    }
};

// Usage
TokenBucket bucket(10.0, 1.0);  // capacity=10, refill_rate=1

if (bucket.allow_request()) {
    // Process request
    handle_request();
} else {
    // Reject request - return HTTP 429
    return error_response(429, "Rate limit exceeded");
}
```

**Pros:**
- ✅ Allows bursts (up to capacity)
- ✅ Smooth rate over time
- ✅ Memory efficient

**Cons:**
- ❌ Slightly complex to implement

---

### 2. Leaky Bucket 💧

**Concept:**
- Requests enter bucket
- Bucket "leaks" at constant rate
- If bucket full, new requests rejected

**Analogy:** Water bucket with hole at bottom

```
┌─────────────────┐
│  Requests       │
│  ↓ ↓ ↓ ↓       │
│ ┌───────────┐   │
│ │  Bucket   │   │
│ │ (Queue)   │   │
│ └─────┬─────┘   │
│       │         │
│       ↓         │
│  Processed at   │
│  constant rate  │
└─────────────────┘
```

**Implementation:**
```cpp
#include <queue>
#include <thread>
#include <mutex>
#include <chrono>
#include <condition_variable>

class LeakyBucket {
private:
    size_t capacity;
    double leak_rate;  // requests per second
    std::queue<Request> queue;
    std::mutex mtx;
    std::condition_variable cv;
    bool running;
    std::thread leak_thread;
    
    void leak() {
        while (running) {
            std::unique_lock<std::mutex> lock(mtx);
            if (!queue.empty()) {
                Request request = queue.front();
                queue.pop();
                lock.unlock();
                
                process_request(request);
            } else {
                lock.unlock();
            }
            
            // Sleep based on leak rate
            std::this_thread::sleep_for(
                std::chrono::milliseconds(static_cast<int>(1000.0 / leak_rate))
            );
        }
    }
    
    void process_request(const Request& request) {
        // Process the request
    }
    
public:
    LeakyBucket(size_t cap, double rate) 
        : capacity(cap), leak_rate(rate), running(true) {
        // Start background thread to process queue
        leak_thread = std::thread(&LeakyBucket::leak, this);
    }
    
    ~LeakyBucket() {
        running = false;
        if (leak_thread.joinable()) {
            leak_thread.join();
        }
    }
    
    bool add_request(const Request& request) {
        std::lock_guard<std::mutex> lock(mtx);
        if (queue.size() < capacity) {
            queue.push(request);
            cv.notify_one();
            return true;
        }
        return false;  // Bucket full
    }
};

// Usage
LeakyBucket bucket(100, 10.0);  // capacity=100, leak_rate=10

if (bucket.add_request(request)) {
    return {"status", "queued"};
} else {
    return error_response(429, "Queue full");
}
```

**Pros:**
- ✅ Smooth, constant output rate
- ✅ Good for QoS (Quality of Service)

**Cons:**
- ❌ Doesn't allow bursts
- ❌ Requires background processing

---

### 3. Fixed Window Counter

**Concept:**
- Divide time into fixed windows (e.g., 1 minute)
- Count requests in current window
- Reset counter at start of new window

**Example:**
```
Limit: 100 requests/minute

Window 1 (12:00:00 - 12:00:59):
  12:00:30 → Request 1 (count: 1)
  12:00:45 → Request 2 (count: 2)
  12:00:58 → Request 100 (count: 100)
  12:00:59 → Request 101 → REJECTED

Window 2 (12:01:00 - 12:01:59):
  12:01:00 → Request 1 (count: 1) ← Counter reset
```

**Implementation:**
```cpp
#include <unordered_map>
#include <string>
#include <chrono>
#include <mutex>

class FixedWindowCounter {
private:
    int max_requests;
    int window_size;  // seconds
    std::unordered_map<std::string, int> counters;
    std::mutex mtx;
    
public:
    FixedWindowCounter(int max_req, int window) 
        : max_requests(max_req), window_size(window) {}
    
    bool allow_request(const std::string& user_id) {
        std::lock_guard<std::mutex> lock(mtx);
        
        // Get current window
        auto now = std::chrono::system_clock::now();
        auto seconds = std::chrono::duration_cast<std::chrono::seconds>(
            now.time_since_epoch()
        ).count();
        long long current_window = seconds / window_size;
        
        std::string key = user_id + ":" + std::to_string(current_window);
        
        // Check counter
        if (counters[key] < max_requests) {
            counters[key]++;
            return true;
        }
        
        return false;
    }
    
    void cleanup_old_windows() {
        std::lock_guard<std::mutex> lock(mtx);
        
        auto now = std::chrono::system_clock::now();
        auto seconds = std::chrono::duration_cast<std::chrono::seconds>(
            now.time_since_epoch()
        ).count();
        long long current_window = seconds / window_size;
        
        std::vector<std::string> keys_to_delete;
        for (const auto& [key, count] : counters) {
            size_t pos = key.find(':');
            long long window = std::stoll(key.substr(pos + 1));
            if (window < current_window - 1) {
                keys_to_delete.push_back(key);
            }
        }
        
        for (const auto& key : keys_to_delete) {
            counters.erase(key);
        }
    }
};

// Usage
FixedWindowCounter limiter(100, 60);  // max_requests=100, window_size=60

if (limiter.allow_request(user_id)) {
    // Process request
} else {
    return error_response(429, "Rate limit exceeded");
}
```

**Pros:**
- ✅ Simple to implement
- ✅ Memory efficient

**Cons:**
- ❌ Boundary issue (can allow 2x requests at boundary)

**Boundary Problem:**
```
Window 1: 12:00:00 - 12:00:59
  12:00:59 → 100 requests

Window 2: 12:01:00 - 12:01:59
  12:01:00 → 100 requests

Total in 2 seconds: 200 requests (double the limit!)
```

---

### 4. Sliding Window Log

**Concept:**
- Keep log of all request timestamps
- Count requests in last N seconds
- Remove old timestamps

**Example:**
```
Limit: 100 requests/minute

Current time: 12:01:30

Request log:
[12:00:35, 12:00:40, 12:00:45, ..., 12:01:28, 12:01:30]

Count requests after 12:00:30 (60 seconds ago): 95 requests
→ Allow request

Remove timestamps before 12:00:30
```

**Implementation:**
```cpp
#include <unordered_map>
#include <deque>
#include <string>
#include <chrono>
#include <mutex>

class SlidingWindowLog {
private:
    int max_requests;
    int window_size;  // seconds
    std::unordered_map<std::string, std::deque<double>> logs;
    std::mutex mtx;
    
public:
    SlidingWindowLog(int max_req, int window) 
        : max_requests(max_req), window_size(window) {}
    
    bool allow_request(const std::string& user_id) {
        std::lock_guard<std::mutex> lock(mtx);
        
        auto now = std::chrono::system_clock::now();
        double now_seconds = std::chrono::duration<double>(
            now.time_since_epoch()
        ).count();
        double cutoff = now_seconds - window_size;
        
        // Remove old timestamps
        auto& user_logs = logs[user_id];
        while (!user_logs.empty() && user_logs.front() < cutoff) {
            user_logs.pop_front();
        }
        
        // Check if under limit
        if (user_logs.size() < static_cast<size_t>(max_requests)) {
            user_logs.push_back(now_seconds);
            return true;
        }
        
        return false;
    }
};

// Usage
SlidingWindowLog limiter(100, 60);  // max_requests=100, window_size=60

if (limiter.allow_request(user_id)) {
    // Process request
} else {
    return error_response(429, "Rate limit exceeded");
}
```

**Pros:**
- ✅ Very accurate
- ✅ No boundary issues

**Cons:**
- ❌ Memory intensive (stores all timestamps)
- ❌ Expensive for high traffic

---

### 5. Sliding Window Counter (HYBRID)

**Concept:**
- Combine fixed window + sliding window
- More accurate than fixed window
- Less memory than sliding log

**Formula:**
```
Current window count + (Previous window count × overlap percentage)
```

**Example:**
```
Limit: 100 requests/minute

Previous window (12:00): 80 requests
Current window (12:01): 30 requests
Current time: 12:01:30 (50% into window)

Estimated count = 30 + (80 × 50%) = 30 + 40 = 70 requests
→ Allow request (under 100)
```

**Implementation:**
```cpp
#include <unordered_map>
#include <string>
#include <chrono>
#include <mutex>

class SlidingWindowCounter {
private:
    int max_requests;
    int window_size;
    std::unordered_map<std::string, int> counters;
    std::mutex mtx;
    
public:
    SlidingWindowCounter(int max_req, int window) 
        : max_requests(max_req), window_size(window) {}
    
    bool allow_request(const std::string& user_id) {
        std::lock_guard<std::mutex> lock(mtx);
        
        auto now = std::chrono::system_clock::now();
        double now_seconds = std::chrono::duration<double>(
            now.time_since_epoch()
        ).count();
        
        long long current_window = static_cast<long long>(now_seconds / window_size);
        long long previous_window = current_window - 1;
        
        // Calculate overlap percentage
        double elapsed_time = now_seconds - (current_window * window_size);
        double overlap_percentage = 1.0 - (elapsed_time / window_size);
        
        // Get counts
        std::string current_key = user_id + ":" + std::to_string(current_window);
        std::string previous_key = user_id + ":" + std::to_string(previous_window);
        
        int current_count = counters[current_key];
        int previous_count = counters[previous_key];
        
        // Calculate weighted count
        double weighted_count = current_count + (previous_count * overlap_percentage);
        
        if (weighted_count < max_requests) {
            counters[current_key]++;
            return true;
        }
        
        return false;
    }
};

// Usage
SlidingWindowCounter limiter(100, 60);  // max_requests=100, window_size=60
```

**Pros:**
- ✅ Good accuracy
- ✅ Memory efficient
- ✅ Handles boundary issues

**Cons:**
- ❌ Slightly complex
- ❌ Approximation (not 100% accurate)

---

## Algorithm Comparison

| Algorithm | Accuracy | Memory | Allows Bursts | Complexity |
|-----------|----------|--------|---------------|------------|
| Token Bucket | High | Low | ✅ Yes | Medium |
| Leaky Bucket | High | Medium | ❌ No | Medium |
| Fixed Window | Low | Low | ✅ Yes | Low |
| Sliding Log | Very High | High | ❌ No | High |
| Sliding Counter | High | Low | ✅ Yes | Medium |

**Recommended for most cases: Token Bucket** or **Sliding Window Counter**

---

## Distributed Rate Limiting

**Challenge:** Multiple servers need to share rate limit state

### Solution 1: Redis (RECOMMENDED)

```python
import redis

class DistributedRateLimiter:
    def __init__(self, redis_client, max_requests, window_size):
        self.redis = redis_client
        self.max_requests = max_requests
        self.window_size = window_size
    
    def allow_request(self, user_id):
        key = f"rate_limit:{user_id}"
        
        # Use Redis pipeline for atomicity
        pipe = self.redis.pipeline()
        
        # Increment counter
        pipe.incr(key)
        
        # Set expiry (if key is new)
        pipe.expire(key, self.window_size)
        
        # Execute
        result = pipe.execute()
        count = result[0]
        
        return count <= self.max_requests

# Usage
redis_client = redis.Redis(host='localhost', port=6379)
limiter = DistributedRateLimiter(redis_client, max_requests=100, window_size=60)

if limiter.allow_request(user_id):
    # Process request
    pass
else:
    return {"error": "Rate limit exceeded"}, 429
```

**Using Redis Lua Script (Better):**
```cpp
#include <string>
#include <sw/redis++/redis.h>

using namespace sw::redis;

const std::string RATE_LIMIT_SCRIPT = R"(
local key = KEYS[1]
local limit = tonumber(ARGV[1])
local window = tonumber(ARGV[2])
local current = redis.call('INCR', key)

if current == 1 then
    redis.call('EXPIRE', key, window)
end

if current > limit then
    return 0
else
    return 1
end
)";

class RedisRateLimiter {
    Redis redis;
    int max_requests;
    int window_size;
    std::string script_sha;
    
public:
    RedisRateLimiter(const std::string& redis_uri, int max_req, int window)
        : redis(redis_uri), max_requests(max_req), window_size(window) {
        // Load script into Redis and get SHA
        script_sha = redis.script_load(RATE_LIMIT_SCRIPT);
    }
    
    bool allow_request(const std::string& user_id) {
        std::string key = "rate_limit:" + user_id;
        
        // Execute Lua script (atomic)
        std::vector<std::string> keys = {key};
        std::vector<std::string> args = {
            std::to_string(max_requests),
            std::to_string(window_size)
        };
        
        auto result = redis.evalsha<long long>(script_sha, keys.begin(), keys.end(),
                                                args.begin(), args.end());
        
        return result == 1;
    }
};

// Usage
RedisRateLimiter limiter("tcp://127.0.0.1:6379", 100, 60);

if (limiter.allow_request(user_id)) {
    // Process request
} else {
    return error_response(429, "Rate limit exceeded");
}
```

**Why Lua Script?**
- ✅ Atomic operation (no race conditions)
- ✅ Single round-trip to Redis
- ✅ Faster

---

### Solution 2: Sticky Sessions

```
┌─────────┐
│  User   │
└────┬────┘
     │
     ▼
┌─────────────┐
│Load Balancer│ ← Consistent hashing by user_id
└────┬────────┘
     │
     ├──→ Server 1 (handles user_id % 3 == 0)
     ├──→ Server 2 (handles user_id % 3 == 1)
     └──→ Server 3 (handles user_id % 3 == 2)
```

**Pros:**
- No shared state needed
- Each server tracks its own users

**Cons:**
- Doesn't work if server dies
- Uneven load distribution

---

## Rate Limiting by Different Keys

### 1. By User
```python
key = f"rate_limit:user:{user_id}"
```

### 2. By IP Address
```python
key = f"rate_limit:ip:{ip_address}"
```

### 3. By API Key
```python
key = f"rate_limit:api_key:{api_key}"
```

### 4. By Endpoint
```python
key = f"rate_limit:endpoint:{endpoint}:user:{user_id}"
```

### 5. Combination
```python
# Different limits for different endpoints
if endpoint == '/api/expensive_operation':
    limit = 10  # 10 requests/hour
elif endpoint == '/api/cheap_operation':
    limit = 1000  # 1000 requests/hour
```

---

## HTTP Headers for Rate Limiting

**Standard headers:**
```
HTTP/1.1 429 Too Many Requests
X-RateLimit-Limit: 100
X-RateLimit-Remaining: 0
X-RateLimit-Reset: 1704110400
Retry-After: 60
```

**Implementation:**
```cpp
#include <string>
#include <chrono>
#include <sw/redis++/redis.h>
// Using cpp-httplib or similar web framework
#include <httplib.h>

using namespace sw::redis;

void add_rate_limit_headers(httplib::Response& response, 
                           const std::string& user_id,
                           int max_requests) {
    auto redis = Redis("tcp://127.0.0.1:6379");
    std::string key = "rate_limit:" + user_id;
    
    // Get current count
    auto current_count_opt = redis.get(key);
    int current_count = current_count_opt ? std::stoi(*current_count_opt) : 0;
    int remaining = std::max(0, max_requests - current_count);
    
    // Get reset time
    auto ttl = redis.ttl(key);
    auto now = std::chrono::system_clock::now();
    auto reset_time = std::chrono::system_clock::to_time_t(now) + ttl;
    
    // Add headers
    response.set_header("X-RateLimit-Limit", std::to_string(max_requests));
    response.set_header("X-RateLimit-Remaining", std::to_string(remaining));
    response.set_header("X-RateLimit-Reset", std::to_string(reset_time));
    
    if (remaining == 0) {
        response.set_header("Retry-After", std::to_string(ttl));
    }
}
```

---

## Advanced Techniques

### 1. Tiered Rate Limiting

```cpp
#include <unordered_map>
#include <string>
#include <limits>

std::unordered_map<std::string, int> TIER_LIMITS = {
    {"free", 100},
    {"basic", 1000},
    {"premium", 10000},
    {"enterprise", std::numeric_limits<int>::max()}
};

int get_rate_limit(const User& user) {
    std::string tier = get_user_tier(user.id);
    return TIER_LIMITS[tier];
}
```

---

### 2. Dynamic Rate Limiting

**Adjust limits based on system load:**
```cpp
#include <cstdint>

int get_dynamic_limit() {
    double system_load = get_cpu_usage();
    
    if (system_load > 0.9) {
        return 50;  // Reduce limit
    } else if (system_load > 0.7) {
        return 100;  // Normal limit
    } else {
        return 200;  // Increase limit (system has capacity)
    }
}
```

---

### 3. User Reputation

```cpp
#include <string>

int get_limit_for_user(const std::string& user_id) {
    int reputation = get_user_reputation(user_id);
    
    if (reputation > 90) {
        return 1000;  // Trusted user
    } else if (reputation > 50) {
        return 500;   // Normal user
    } else {
        return 100;   // New/suspicious user
    }
}
```

---

### 4. Cost-Based Rate Limiting

**Different operations cost different tokens:**
```cpp
#include <unordered_map>
#include <string>

std::unordered_map<std::string, int> OPERATION_COSTS = {
    {"read", 1},
    {"write", 5},
    {"delete", 10},
    {"report_generation", 50}
};

bool allow_operation(const std::string& user_id, 
                     const std::string& operation,
                     TokenBucket& bucket) {
    int cost = OPERATION_COSTS[operation];
    return bucket.allow_request(cost);
}
```

---

## Implementation Example (Express.js Middleware)

```javascript
const redis = require('redis');
const client = redis.createClient();

const rateLimiter = (options) => {
    const { max, windowMs, keyGenerator } = options;
    
    return async (req, res, next) => {
        const key = keyGenerator(req);
        const windowKey = `rate_limit:${key}:${Math.floor(Date.now() / windowMs)}`;
        
        try {
            const current = await client.incr(windowKey);
            
            if (current === 1) {
                await client.expire(windowKey, Math.ceil(windowMs / 1000));
            }
            
            // Set headers
            res.setHeader('X-RateLimit-Limit', max);
            res.setHeader('X-RateLimit-Remaining', Math.max(0, max - current));
            
            if (current > max) {
                res.status(429).json({
                    error: 'Too many requests',
                    retryAfter: Math.ceil(windowMs / 1000)
                });
            } else {
                next();
            }
        } catch (error) {
            // On error, allow request (fail open)
            next();
        }
    };
};

// Usage
app.use('/api/', rateLimiter({
    max: 100,
    windowMs: 60 * 1000, // 1 minute
    keyGenerator: (req) => req.ip
}));
```

---

## Testing Rate Limiting

```cpp
#include <iostream>
#include <thread>
#include <chrono>
#include <cassert>

void test_rate_limiter() {
    TokenBucket limiter(5.0, 1.0);  // capacity=5, refill_rate=1
    
    // Test 1: Should allow 5 requests
    for (int i = 0; i < 5; i++) {
        assert(limiter.allow_request() == true);
    }
    
    // Test 2: 6th request should be rejected
    assert(limiter.allow_request() == false);
    
    // Test 3: After 2 seconds, should allow 2 more
    std::this_thread::sleep_for(std::chrono::seconds(2));
    assert(limiter.allow_request() == true);
    assert(limiter.allow_request() == true);
    assert(limiter.allow_request() == false);
    
    std::cout << "All tests passed!" << std::endl;
}

int main() {
    test_rate_limiter();
    return 0;
}
```

---

## Key Takeaways

✅ **Token Bucket** - Best for most use cases (allows bursts)
✅ **Use Redis** - For distributed rate limiting
✅ **Lua scripts** - For atomic operations
✅ **Different limits** - For different tiers/endpoints
✅ **Proper headers** - X-RateLimit-* and Retry-After
✅ **Fail open** - Allow requests if rate limiter fails

---

## Interview Tips

1. **Start with simple algorithm** (Fixed Window), then improve
2. **Discuss distributed challenges** - Shows systems thinking
3. **Mention Redis + Lua** - Industry standard solution
4. **Talk about different keys** - IP, user, API key, endpoint
5. **HTTP 429** status code for rate limiting

---

## Practice Questions

1. How would you implement rate limiting for anonymous users?
2. What happens if Redis goes down?
3. How to prevent user from creating multiple accounts to bypass limits?
4. How to implement "pay to increase limit"?
5. Difference between throttling and rate limiting?

---

**Next:** Chapter 20 - Security
