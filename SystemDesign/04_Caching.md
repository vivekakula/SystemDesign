# Chapter 4: Caching

## What is Caching?

**Caching** is storing copies of data in a fast-access location so you don't have to fetch it from slower storage repeatedly.

Think of it like keeping frequently used items on your desk instead of walking to the storage room every time you need them.

### The Speed Difference

```
RAM (Cache):     ~100 nanoseconds  ⚡ Lightning fast
SSD:             ~100 microseconds  🚗 1,000x slower
HDD:             ~10 milliseconds   🐌 100,000x slower
Network DB:      ~10-100 ms        🐢 1,000,000x slower
```

**One cache hit can be 1000x faster than a database query!**

---

## Why Cache?

### 1. **Reduce Database Load**
```
Without cache: 10,000 requests → 10,000 DB queries
With cache:    10,000 requests → 100 DB queries (99% cache hit rate!)
```

### 2. **Improve Response Time**
```
Database query: 50ms
Cache query:    1ms
→ 50x faster response!
```

### 3. **Save Money**
```
Database: $500/month for high performance
Cache:    $50/month
→ 10x cost reduction
```

### 4. **Handle Traffic Spikes**
Database can handle 1,000 queries/sec → crashes at 10,000
Cache can handle 100,000+ queries/sec → no sweat!

---

## Where to Cache?

### 1. Client-Side Cache (Browser)

**What:** Browser stores HTML, CSS, JS, images locally

```http
Cache-Control: max-age=86400  (cache for 24 hours)
```

**Pros:** 
- Zero server load
- Instant load for returning users
- Reduces bandwidth

**Cons:**
- No control after sending (can't invalidate)
- Storage limited

**Use case:** Static assets (logos, CSS, JS libraries)

---

### 2. CDN Cache

**What:** Edge servers worldwide cache your content

```
User in Tokyo → Tokyo CDN (cached) ⚡ 10ms
User in Tokyo → US Server         ❌ 200ms
```

**Pros:**
- Global distribution
- Handles massive traffic
- DDoS protection

**Cons:**
- Costs money
- Propagation delay for updates

**Use case:** Images, videos, static files

**Popular CDNs:** Cloudflare, AWS CloudFront, Akamai

---

### 3. Application Cache (Server-Side)

**What:** In-memory cache in your application

```cpp
#include <unordered_map>
#include <string>
#include <optional>
#include <memory>

// Simple in-memory cache
std::unordered_map<int, User> cache;

std::optional<User> get_user(int user_id) {
    // Check if user is in cache
    auto it = cache.find(user_id);
    if (it != cache.end()) {
        return it->second;  // ⚡ Fast!
    }
    
    // Query database using parameterized query
    auto user = database.query("SELECT * FROM users WHERE id = $1", user_id);
    cache[user_id] = user;
    return user;
}
```

**Pros:**
- Very fast (no network)
- Simple to implement

**Cons:**
- Lost on restart
- Not shared between servers
- Limited by RAM

**Use case:** Single-server apps, temporary data

---

### 4. Distributed Cache (Redis, Memcached)

**What:** Dedicated caching servers shared by all app servers

```
App Server 1 ─┐
App Server 2 ─┼→ Redis Cluster → Cached data
App Server 3 ─┘
```

**Pros:**
- Shared across all servers
- Persistent (configurable)
- Very fast (1-5ms)
- Scales horizontally

**Cons:**
- Network overhead
- Additional infrastructure
- Costs money

**Use case:** Production systems, multi-server deployments

---

### 5. Database Query Cache

**What:** Database caches query results automatically

```sql
-- MySQL Query Cache (deprecated in 8.0)
SELECT * FROM users WHERE id=123;  -- Cached automatically
```

**Pros:**
- Transparent (no code changes)
- Automatically invalidated

**Cons:**
- Limited effectiveness
- Invalidation on any write
- Modern DBs moved away from this

**Use case:** Read-heavy tables that rarely change

---

## Caching Strategies

### 1. Cache-Aside (Lazy Loading) - Most Common

**How it works:**
```
1. App checks cache
2. If found (cache hit) → return from cache
3. If not found (cache miss) → query database
4. Store result in cache
5. Return to user
```

**Code example:**
```cpp
#include <string>
#include <optional>
#include <sw/redis++/redis.h>
#include <nlohmann/json.hpp>

using namespace sw::redis;

std::optional<Product> get_product(int product_id) {
    // 1. Check cache
    auto redis = Redis("tcp://127.0.0.1:6379");
    std::string cache_key = "product:" + std::to_string(product_id);
    
    auto cached = redis.get(cache_key);
    if (cached) {
        // Parse JSON and return cached product
        auto product = nlohmann::json::parse(*cached);
        return product.get<Product>();  // Cache hit! ⚡
    }
    
    // 2. Cache miss - query database
    auto product = db.query("SELECT * FROM products WHERE id = $1", product_id);
    
    // 3. Store in cache (expire after 1 hour)
    nlohmann::json product_json = product;
    redis.setex(cache_key, std::chrono::seconds(3600), product_json.dump());
    
    // 4. Return
    return product;
}
```

**Pros:**
- Only cache what's needed
- Cache failures don't break system
- Simple to implement

**Cons:**
- Cache miss penalty (3 steps: check cache, query DB, update cache)
- Possible cache stampede

**Use case:** 90% of applications

---

### 2. Read-Through Cache

**How it works:**
```
1. App asks cache for data
2. Cache automatically loads from DB if not present
3. Cache returns data
```

**Code example:**
```cpp
#include <memory>
#include <functional>

// Using a cache library that handles automatic loading
class CacheWithLoader {
public:
    Product get(int product_id, 
                std::function<Product(int)> load_func) {
        // Library handles cache miss automatically
        return cache.get_or_load(product_id, load_func);
    }
};

// Usage
Product product = cache.get(product_id, 
    [](int id) { return db.load_product(id); });
```

**Pros:**
- Simpler application code
- Cache layer handles DB interaction

**Cons:**
- Requires smart cache library
- Less control

**Use case:** When using advanced caching libraries

---

### 3. Write-Through Cache

**How it works:**
```
1. App writes to cache
2. Cache writes to database
3. Both updated together
```

**Code example:**
```cpp
#include <string>
#include <nlohmann/json.hpp>

void update_product(int product_id, const Product& data) {
    std::string cache_key = "product:" + std::to_string(product_id);
    
    // Write to cache
    nlohmann::json product_json = data;
    cache.set(cache_key, product_json.dump());
    
    // Cache automatically writes to database
    // Both are now in sync
}
```

**Pros:**
- Cache always fresh
- No stale data
- Data consistency

**Cons:**
- Slower writes (wait for DB)
- Write penalty even for data never read

**Use case:** When consistency is critical

---

### 4. Write-Behind (Write-Back) Cache

**How it works:**
```
1. App writes to cache (fast!)
2. Return success immediately
3. Cache writes to DB asynchronously
```

**Code example:**
```cpp
#include <string>
#include <nlohmann/json.hpp>

std::string update_product(int product_id, const Product& data) {
    std::string cache_key = "product:" + std::to_string(product_id);
    
    // Write to cache only
    nlohmann::json product_json = data;
    cache.set(cache_key, product_json.dump());
    
    // Queue DB write for later
    nlohmann::json task = {
        {"action", "update_db"},
        {"product_id", product_id},
        {"data", product_json}
    };
    queue.push(task.dump());
    
    return "Success!";  // Fast response!
}
```

**Pros:**
- Very fast writes
- Reduces DB load
- Better performance

**Cons:**
- Risk of data loss (cache crashes before DB write)
- Complexity
- Eventual consistency

**Use case:** High-write scenarios, analytics, logging

---

### 5. Refresh-Ahead

**How it works:**
```
1. Cache tracks access patterns
2. Before expiration, automatically refresh popular items
3. Users never hit slow path
```

**Pros:**
- No cache miss penalty for hot data
- Always fresh

**Cons:**
- Complex
- May refresh unused data
- Requires prediction

**Use case:** High-traffic items (homepage, trending products)

---

## Cache Eviction Policies

When cache is full, which data gets removed?

### 1. LRU (Least Recently Used) - Most Popular

**Rule:** Remove data that hasn't been accessed in longest time

```
Cache: [A, B, C, D, E] (full)
Access pattern: A, B, C, A, B, NEW
→ Remove D (least recently used)
Cache: [A, B, C, NEW, E]
```

**Pros:**
- Good for most workloads
- Simple to understand

**Cons:**
- Doesn't account for access frequency

**Use case:** General purpose caching

---

### 2. LFU (Least Frequently Used)

**Rule:** Remove data accessed least number of times

```
Cache: [A:10, B:5, C:8, D:2, E:7] (full)
→ Remove D (accessed only 2 times)
```

**Pros:**
- Keeps popular items

**Cons:**
- Old items stay forever
- Complex to implement

**Use case:** When access patterns are stable

---

### 3. FIFO (First In, First Out)

**Rule:** Remove oldest item

```
Cache: [A, B, C, D, E] (order added)
→ Remove A (first added)
```

**Pros:**
- Simple

**Cons:**
- Ignores usage patterns
- May remove popular items

**Use case:** Rare, mostly for simplicity

---

### 4. Random

**Rule:** Remove random item

**Pros:**
- Very simple
- Surprisingly effective

**Cons:**
- May remove popular items

**Use case:** Simple systems

---

### 5. TTL (Time To Live)

**Rule:** Items expire after set time

```cpp
#include <chrono>
#include <sw/redis++/redis.h>

using namespace sw::redis;

auto redis = Redis("tcp://127.0.0.1:6379");
redis.setex("key", std::chrono::seconds(3600), "value");  // Expires in 1 hour
```

**Pros:**
- Automatic freshness
- Prevents stale data

**Cons:**
- Fixed time may not fit all data

**Use case:** Combine with LRU for best results

---

## Cache Invalidation

> "There are only two hard things in Computer Science: cache invalidation and naming things." - Phil Karlton

### The Problem

```
1. User updates profile → Database updated
2. Cache still has old data
3. Other users see stale profile 😞
```

### Solution 1: TTL (Time To Live)

**How:** Data expires after X seconds

```cpp
#include <chrono>
#include <sw/redis++/redis.h>
#include <nlohmann/json.hpp>

using namespace sw::redis;

auto redis = Redis("tcp://127.0.0.1:6379");
nlohmann::json user_data = get_user_data(123);
redis.setex("user:123", std::chrono::seconds(300), user_data.dump());  // 5 minutes
```

**Pros:** Simple, automatic
**Cons:** Stale data for TTL duration

**Best for:** Data that changes infrequently

---

### Solution 2: Explicit Invalidation

**How:** Delete cache when data changes

```cpp
#include <string>
#include <sw/redis++/redis.h>

using namespace sw::redis;

void update_user(int user_id, const User& new_data) {
    // 1. Update database
    db.update("users", user_id, new_data);
    
    // 2. Delete cache
    auto redis = Redis("tcp://127.0.0.1:6379");
    std::string cache_key = "user:" + std::to_string(user_id);
    redis.del(cache_key);
    
    // Next read will cache fresh data
}
```

**Pros:** Always fresh after update
**Cons:** Cache miss after every update

**Best for:** Frequently read, occasionally written data

---

### Solution 3: Write-Through

**How:** Update both cache and database

```cpp
#include <string>
#include <sw/redis++/redis.h>
#include <nlohmann/json.hpp>

using namespace sw::redis;

void update_user(int user_id, const User& new_data) {
    // 1. Update database
    db.update("users", user_id, new_data);
    
    // 2. Update cache
    auto redis = Redis("tcp://127.0.0.1:6379");
    std::string cache_key = "user:" + std::to_string(user_id);
    nlohmann::json user_json = new_data;
    redis.set(cache_key, user_json.dump());
}
```

**Pros:** Cache always fresh, no cache miss
**Cons:** More complex

**Best for:** Critical data that must be consistent

---

### Solution 4: Event-Based Invalidation

**How:** Database publishes events, cache subscribes

```cpp
#include <string>
#include <functional>
#include <sw/redis++/redis.h>

using namespace sw::redis;

// When user updates
void update_and_publish(int user_id, const User& data) {
    db.update("users", user_id, data);
    event_bus.publish("user.updated", std::to_string(user_id));
}

// Cache listener
void setup_cache_listener() {
    auto redis = Redis("tcp://127.0.0.1:6379");
    
    event_bus.subscribe("user.updated", 
        [&redis](const std::string& user_id) {
            std::string cache_key = "user:" + user_id;
            redis.del(cache_key);
        });
}
```

**Pros:** Decoupled, scalable
**Cons:** Complex, eventual consistency

**Best for:** Microservices, distributed systems

---

## Common Caching Patterns

### 1. Object Caching

Cache entire objects/entities

```cpp
#include <sw/redis++/redis.h>
#include <nlohmann/json.hpp>

using namespace sw::redis;

// Cache user object
struct User {
    int id;
    std::string name;
    std::string email;
};

User user{123, "John", "john@example.com"};

nlohmann::json user_json = {
    {"id", user.id},
    {"name", user.name},
    {"email", user.email}
};

auto redis = Redis("tcp://127.0.0.1:6379");
redis.set("user:123", user_json.dump());
```

**Use:** User profiles, products, articles

---

### 2. Page/Fragment Caching

Cache rendered HTML

```cpp
#include <string>
#include <chrono>
#include <sw/redis++/redis.h>

using namespace sw::redis;

// Cache entire homepage
std::string html = render_template("homepage.html");

auto redis = Redis("tcp://127.0.0.1:6379");
redis.setex("page:homepage", std::chrono::seconds(60), html);
```

**Use:** Mostly static pages, admin dashboards

---

### 3. Query Result Caching

Cache database query results

```cpp
#include <string>
#include <chrono>
#include <functional>
#include <sw/redis++/redis.h>

using namespace sw::redis;

auto redis = Redis("tcp://127.0.0.1:6379");

// Hash the query for cache key
std::string sql_query = "SELECT * FROM products WHERE category = 'electronics'";
size_t query_hash = std::hash<std::string>{}(sql_query);
std::string cache_key = "query:" + std::to_string(query_hash);

auto result = redis.get(cache_key);
if (!result) {
    auto query_result = db.execute(sql_query);
    redis.setex(cache_key, std::chrono::seconds(300), query_result);
    result = query_result;
}
```

**Use:** Complex queries, aggregations, reports

---

### 4. Session Caching

Store user sessions

```cpp
#include <string>
#include <chrono>
#include <sw/redis++/redis.h>
#include <nlohmann/json.hpp>

using namespace sw::redis;

auto redis = Redis("tcp://127.0.0.1:6379");

// Store session
std::string session_id = "abc123";
nlohmann::json session_data = {/* session info */};
redis.setex("session:" + session_id, 
            std::chrono::seconds(3600), 
            session_data.dump());

// Any server can access
auto session = redis.get("session:" + session_id);
```

**Use:** User authentication, shopping carts

---

### 5. API Response Caching

Cache external API calls

```cpp
#include <string>
#include <chrono>
#include <sw/redis++/redis.h>

using namespace sw::redis;

std::string get_weather(const std::string& city) {
    auto redis = Redis("tcp://127.0.0.1:6379");
    std::string cache_key = "weather:" + city;
    
    auto weather = redis.get(cache_key);
    if (!weather) {
        // Call external weather API
        std::string weather_data = external_api.get_weather(city);
        redis.setex(cache_key, std::chrono::seconds(1800), weather_data);  // 30 min
        return weather_data;
    }
    
    return *weather;
}
```

**Use:** Third-party APIs, slow services

---

## Redis vs Memcached

### Redis (Recommended)

**Features:**
- Data structures (strings, lists, sets, hashes, sorted sets)
- Persistence (save to disk)
- Pub/Sub messaging
- Transactions
- Lua scripting
- Replication

**Use case:** General purpose, rich features needed

```cpp
#include <string>
#include <chrono>
#include <sw/redis++/redis.h>

using namespace sw::redis;

// Redis examples
auto redis = Redis("tcp://127.0.0.1:6379");

redis.set("key", "value");
redis.lpush("queue", "item");
redis.zadd("leaderboard", "user123", 1500.0);  // user: score
redis.setex("key", std::chrono::seconds(3600), "value");  // With TTL
```

---

### Memcached (Simpler, Faster)

**Features:**
- Only key-value strings
- No persistence
- Simpler = slightly faster
- Lower memory overhead

**Use case:** Pure caching, simplicity needed

```cpp
#include <string>
#include <libmemcached/memcached.h>

// Memcached examples (using libmemcached)
memcached_st *memc = memcached_create(nullptr);
memcached_server_add(memc, "localhost", 11211);

// Set with expiration
const char* key = "key";
const char* value = "value";
memcached_set(memc, key, strlen(key), value, strlen(value), 
              3600, 0);  // 3600 seconds expiration

// Get
size_t value_length;
uint32_t flags;
memcached_return_t rc;
char* result = memcached_get(memc, key, strlen(key), 
                             &value_length, &flags, &rc);
```

---

**Verdict:** Use **Redis** unless you have specific reason for Memcached

---

## Cache Stampede Problem

### The Problem

```
1. Popular cache key expires
2. 10,000 requests arrive simultaneously
3. All find cache empty (cache miss)
4. All 10,000 query database at once
5. Database crashes! 💥
```

### Solution 1: Lock Pattern

```cpp
#include <string>
#include <chrono>
#include <thread>
#include <sw/redis++/redis.h>

using namespace sw::redis;

Product get_product(int product_id) {
    auto redis = Redis("tcp://127.0.0.1:6379");
    std::string cache_key = "product:" + std::to_string(product_id);
    
    auto data = redis.get(cache_key);
    if (data) {
        return parse_product(*data);
    }
    
    // Try to acquire lock
    std::string lock_key = "lock:product:" + std::to_string(product_id);
    
    // SET with NX (only set if not exists) and EX (expiration)
    if (redis.set(lock_key, "1", std::chrono::seconds(10), 
                  UpdateType::NOT_EXIST)) {
        // Only one request gets here
        auto product = db.query("SELECT * FROM products WHERE id=$1", product_id);
        redis.setex(cache_key, std::chrono::seconds(3600), serialize(product));
        redis.del(lock_key);
        return product;
    } else {
        // Others wait and retry
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        return get_product(product_id);  // Retry
    }
}
```

---

### Solution 2: Probabilistic Early Expiration

```cpp
#include <string>
#include <random>
#include <chrono>
#include <future>
#include <sw/redis++/redis.h>

using namespace sw::redis;

Product get_product(int product_id) {
    auto redis = Redis("tcp://127.0.0.1:6379");
    std::string cache_key = "product:" + std::to_string(product_id);
    
    auto data = redis.get(cache_key);
    
    // Refresh cache randomly before expiration
    if (data) {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<> dis(0.0, 1.0);
        
        if (dis(gen) < 0.1) {  // 10% chance
            // Async refresh
            std::async(std::launch::async, background_refresh, product_id);
        }
        return parse_product(*data);
    }
    
    // Cache miss
    auto product = db.query("SELECT * FROM products WHERE id=$1", product_id);
    redis.setex(cache_key, std::chrono::seconds(3600), serialize(product));
    
    return product;
}
```

---

### Solution 3: Permanent Cache + Background Refresh

```cpp
#include <string>
#include <vector>
#include <sw/redis++/redis.h>

using namespace sw::redis;

void cache_product_permanently(int product_id, const Product& data) {
    auto redis = Redis("tcp://127.0.0.1:6379");
    std::string cache_key = "product:" + std::to_string(product_id);
    // Cache never expires (no TTL)
    redis.set(cache_key, serialize(data));
}

// Background job refreshes every hour
void refresh_popular_products() {
    auto redis = Redis("tcp://127.0.0.1:6379");
    auto popular_products = get_popular_products();
    
    for (int product_id : popular_products) {
        auto data = db.query("SELECT * FROM products WHERE id=$1", product_id);
        std::string cache_key = "product:" + std::to_string(product_id);
        redis.set(cache_key, serialize(data));
    }
}

// Use scheduler or cron to run refresh_popular_products() every hour
```

---

## Cache Patterns for Different Data

### 1. User Profiles (Read Heavy)

```cpp
// TTL: 1 hour
// Strategy: Cache-aside
// Invalidation: On update
redis.setex("user:" + std::to_string(user_id), 
            std::chrono::hours(1), 
            user_data);
```

### 2. Product Listings (Read Heavy)

```cpp
// TTL: 5 minutes
// Strategy: Cache-aside + Refresh-ahead for popular
// Invalidation: On admin update
redis.setex("products:list", 
            std::chrono::minutes(5), 
            product_list);
```

### 3. Shopping Cart (Read/Write Balanced)

```cpp
// TTL: Session duration (1 hour)
// Strategy: Write-through
// Invalidation: On checkout or session end
redis.setex("cart:" + session_id, 
            std::chrono::hours(1), 
            cart_data);
```

### 4. Analytics (Write Heavy)

```cpp
// TTL: N/A
// Strategy: Write-behind
// Invalidation: Batch write to DB every 5 minutes
// Use message queue for async DB writes
queue.push(analytics_event);
```

### 5. Static Content (Rarely Changes)

```cpp
// TTL: 1 day
// Strategy: CDN + Browser cache
// Invalidation: Manual on deploy
redis.setex("static:css:main", 
            std::chrono::hours(24), 
            css_content);
```

---

## Monitoring Cache Performance

### Key Metrics

**1. Hit Rate**
```
Hit Rate = Cache Hits / Total Requests × 100%

Good: > 90%
Okay: 70-90%
Bad: < 70%
```

**2. Miss Rate**
```
Miss Rate = Cache Misses / Total Requests × 100%
```

**3. Eviction Rate**
```
How often items are removed due to full cache
High eviction = need more memory
```

**4. Average Latency**
```
Cache: < 5ms
If higher: network issues or overloaded
```

**5. Memory Usage**
```
Used / Total Memory

> 90% = consider scaling
```

### Monitoring Tools

- **Redis:** `redis-cli info stats`
- **Prometheus + Grafana**
- **Datadog, New Relic**
- **AWS CloudWatch**

---

## Real-World Example: Twitter Timeline

### Without Cache
```
User opens Twitter → Query follows (1,000 users) → Query tweets from each → Sort → Display
Time: 5,000ms 😞
Database: Overloaded 💥
```

### With Cache
```
User opens Twitter → Check Redis for cached timeline → Return
Time: 10ms ⚡
Database: Happy 😊

Background job: Pre-compute timelines every minute, store in Redis
```

**Cache structure:**
```cpp
#include <string>
#include <vector>
#include <sw/redis++/redis++.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// Key: user:123:timeline
// Value: [tweet_1, tweet_2, ..., tweet_50]  (latest 50 tweets)
json tweets_json = tweets;  // Assuming tweets is a vector/array
redis.set("user:123:timeline", tweets_json.dump());

// On timeline request
auto tweets_str = redis.get("user:123:timeline");  // ⚡ Fast!
if (tweets_str) {
    auto tweets = json::parse(*tweets_str);
}
```

---

## Best Practices

✅ **Set appropriate TTL** - Not too short (more DB load), not too long (stale data)
✅ **Use cache for frequently read data** - Don't cache what's read once
✅ **Monitor hit rates** - If < 80%, investigate why
✅ **Handle cache failures gracefully** - App should work without cache
✅ **Use consistent key naming** - `user:123`, `product:456`, etc.
✅ **Implement cache warming** - Pre-populate cache for popular items
✅ **Compress large values** - Save memory
✅ **Use connection pooling** - Don't create new connection per request
✅ **Separate cache per environment** - Dev, staging, prod

---

## Common Mistakes

❌ **Caching everything** - Wastes memory, no benefit for rarely accessed data
❌ **No TTL** - Stale data lives forever
❌ **Ignoring cache failures** - App breaks when cache is down
❌ **Not monitoring** - Can't optimize what you don't measure
❌ **Caching user-specific data without proper keys** - Data leaks!
❌ **Large objects in cache** - Consider caching smaller pieces
❌ **No invalidation strategy** - Users see outdated data

---

## Practical Exercise

**Scenario:** E-commerce site with 100,000 products

**Questions:**
1. Should you cache all products?
2. What TTL for product details?
3. When to invalidate cache?
4. How to handle cache stampede for hot products?

**Answers:**
1. Cache popular products (80/20 rule - 20% products get 80% traffic)
2. TTL: 1 hour (products don't change often)
3. Invalidate on admin update + daily refresh for all
4. Use locking pattern or refresh-ahead for top 100 products

---

## Key Takeaways

✅ Caching dramatically improves performance (10-1000x faster)
✅ Cache-aside is most common strategy (90% of cases)
✅ Always set TTL to prevent stale data
✅ Redis is better than Memcached for most use cases
✅ Monitor hit rate - aim for > 90%
✅ Cache stampede is real - use locks or probabilistic refresh
✅ Invalidation is hard - combine TTL with explicit invalidation
✅ Don't cache everything - focus on frequently accessed data

## Next Steps

Continue to **05_Databases.md** to learn about SQL vs NoSQL and when to use each!
