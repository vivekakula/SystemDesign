# Chapter 14: Design URL Shortener

## Problem Statement

Design a URL shortening service like bit.ly or TinyURL where users can:
- Submit long URLs and get short URLs
- Click short URLs to be redirected to original URLs
- Track click analytics (optional)

**Example:**
```
Long URL:  https://www.example.com/very/long/path?param1=value1&param2=value2
Short URL: https://short.ly/aB3xZ9
```

**Scale:**
- 100 million URLs shortened per month
- 10:1 read-to-write ratio
- 100 billion redirects per month

---

## Step 1: Requirements Clarification

### Functional Requirements

✅ **Core features:**
- Given a URL, generate a shorter and unique alias
- When users access short URL, redirect to original URL
- Custom short URLs (optional)
- Expiration time for URLs (optional)
- Analytics: track number of clicks

✅ **Out of scope:**
- User accounts and authentication
- URL validation
- Link preview

---

### Non-Functional Requirements

✅ **Availability** - High availability (redirects must always work)
✅ **Latency** - Redirection should be fast (< 100ms)
✅ **Scalability** - Handle billions of redirects
✅ **Durability** - URLs should not be lost
✅ **Unpredictability** - Short URLs should not be easily guessable

---

## Step 2: Capacity Estimation

### Traffic

**Writes (URL shortening):**
```
100M new URLs per month
= 100M / (30 days × 24 hours × 3600 sec)
= ~40 URLs/second

Peak traffic (3x): 120 URLs/second
```

**Reads (redirects):**
```
100:1 read/write ratio
= 40 URLs/sec × 100 = 4,000 redirects/second
Peak: 12,000 redirects/second
```

---

### Storage

**URL data:**
```
Each URL entry:
- Short URL: 7 characters
- Original URL: 500 characters (average)
- Created date: 8 bytes
- User ID: 8 bytes
- Total: ~1 KB per URL

100M URLs/month × 12 months × 5 years = 6 billion URLs
Storage: 6B × 1 KB = 6 TB
```

**With replication (3x): ~18 TB**

---

### Bandwidth

**Incoming:**
```
40 URLs/sec × 1 KB = 40 KB/second
```

**Outgoing:**
```
4,000 redirects/sec × 1 KB = 4 MB/second
```

---

## Step 3: System Interface (API Design)

### Create Short URL
```
POST /api/v1/shorten
{
  "original_url": "https://www.example.com/very/long/path",
  "custom_alias": "mylink",     // optional
  "expiration_date": "2025-12-31" // optional
}

Response: 201 Created
{
  "short_url": "https://short.ly/aB3xZ9",
  "original_url": "https://www.example.com/very/long/path",
  "created_at": "2025-01-01T10:00:00Z",
  "expiration_date": null
}
```

---

### Redirect (GET request)
```
GET /aB3xZ9

Response: 301 Moved Permanently
Location: https://www.example.com/very/long/path
```

Note: 301 (permanent) vs 302 (temporary)
- 301: Browsers cache, no analytics tracking
- 302: No caching, can track each click (better for analytics)

---

### Get Analytics (Optional)
```
GET /api/v1/analytics/aB3xZ9

Response: 200 OK
{
  "short_url": "https://short.ly/aB3xZ9",
  "clicks": 15234,
  "created_at": "2025-01-01T10:00:00Z",
  "last_accessed": "2025-01-15T14:30:00Z"
}
```

---

## Step 4: Database Design

### Schema

**URLs Table:**
```sql
CREATE TABLE urls (
    id BIGINT PRIMARY KEY AUTO_INCREMENT,
    short_code VARCHAR(10) UNIQUE NOT NULL,
    original_url VARCHAR(2048) NOT NULL,
    user_id BIGINT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    expiration_date TIMESTAMP,
    INDEX idx_short_code (short_code),
    INDEX idx_user_id (user_id)
);
```

**Analytics Table (separate for performance):**
```sql
CREATE TABLE analytics (
    id BIGINT PRIMARY KEY AUTO_INCREMENT,
    short_code VARCHAR(10) NOT NULL,
    clicked_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    user_ip VARCHAR(45),
    user_agent VARCHAR(256),
    referrer VARCHAR(256),
    INDEX idx_short_code (short_code),
    INDEX idx_clicked_at (clicked_at)
);
```

---

## Step 5: High-Level Design

### Basic Architecture

```
┌─────────┐
│ Client  │
└────┬────┘
     │
     ▼
┌─────────────────┐
│  Load Balancer  │
└────┬────────────┘
     │
     ▼
┌─────────────────────────────┐
│   Application Servers       │
│  (Stateless API servers)    │
└────┬───────────────┬────────┘
     │               │
     ▼               ▼
┌──────────┐    ┌─────────────┐
│  Cache   │    │  Database   │
│ (Redis)  │    │  (Primary)  │
└──────────┘    └─────┬───────┘
                      │
                ┌─────┴────────┐
                │   Replicas   │
                │  (Read-only) │
                └──────────────┘
```

---

## Step 6: Detailed Design

### 6.1 URL Encoding/Short Code Generation

**Challenge:** How to generate unique short codes?

**Option 1: Hash Function**
```
MD5(original_url) → Take first 7 characters

Pros: Fast, deterministic
Cons: Collisions possible, predictable
```

**Option 2: Base62 Encoding (RECOMMENDED)**
```
Base62 alphabet: [a-z, A-Z, 0-9] = 62 characters

For 7-character short code:
62^7 = 3.5 trillion possible combinations

Algorithm:
1. Generate unique ID (auto-increment or UUID)
2. Convert ID to Base62

Example:
ID: 12345 → Base62: "3d7"
ID: 999999 → Base62: "4c91"
```

**Implementation:**
```cpp
#include <string>
#include <algorithm>

const std::string BASE62 = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";

std::string encode_base62(long long num) {
    if (num == 0) {
        return std::string(1, BASE62[0]);
    }
    
    std::string result;
    while (num > 0) {
        result += BASE62[num % 62];
        num /= 62;
    }
    
    std::reverse(result.begin(), result.end());
    return result;
}

long long decode_base62(const std::string& str) {
    long long num = 0;
    for (char ch : str) {
        size_t pos = BASE62.find(ch);
        num = num * 62 + pos;
    }
    return num;
}
```

**Option 3: Random String + Collision Check**
```cpp
#include <string>
#include <random>

std::string generate_short_code(int length = 7) {
    const std::string charset = 
        "0123456789"
        "abcdefghijklmnopqrstuvwxyz"
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, charset.size() - 1);
    
    while (true) {
        std::string code;
        code.reserve(length);
        
        for (int i = 0; i < length; ++i) {
            code += charset[dis(gen)];
        }
        
        // Check if code exists in DB
        if (!db.exists(code)) {
            return code;
        }
    }
}
```

---

### 6.2 URL Shortening Flow

```
1. User submits long URL
   ↓
2. Check if URL already shortened (optional)
   - Query cache/DB by original_url
   - If exists, return existing short code
   ↓
3. Generate unique short code
   - Get next ID from ID generator
   - Convert to Base62
   ↓
4. Store mapping in database
   - short_code → original_url
   ↓
5. Cache the mapping (Redis)
   ↓
6. Return short URL to user
```

---

### 6.3 URL Redirection Flow

```
1. User clicks short URL (GET /aB3xZ9)
   ↓
2. Check cache (Redis)
   - HIT: Return original URL → Redirect (fast path)
   - MISS: Continue to step 3
   ↓
3. Query database
   - Find original_url by short_code
   ↓
4. Store in cache for future requests
   ↓
5. Log analytics event (async)
   - Message queue → Analytics service
   ↓
6. Return 302 redirect to original URL
```

**Code Example:**
```cpp
#include <string>
#include <optional>
#include <chrono>
#include <sw/redis++/redis.h>
#include <nlohmann/json.hpp>
// Using cpp-httplib or similar web framework
#include <httplib.h>

using namespace sw::redis;

// Handler for GET /<short_code>
void handle_redirect(const httplib::Request& req, httplib::Response& res) {
    std::string short_code = req.matches[1].str();
    
    // Check cache first
    auto redis = Redis("tcp://127.0.0.1:6379");
    auto original_url = redis.get(short_code);
    
    if (!original_url) {
        // Cache miss - query database
        auto url_record = db.query(
            "SELECT original_url FROM urls WHERE short_code = $1",
            short_code
        );
        
        if (!url_record) {
            res.status = 404;
            res.set_content("URL not found", "text/plain");
            return;
        }
        
        original_url = url_record.original_url;
        
        // Cache for 24 hours
        redis.setex(short_code, std::chrono::seconds(86400), *original_url);
    }
    
    // Log click asynchronously
    nlohmann::json analytics_event = {
        {"short_code", short_code},
        {"timestamp", std::chrono::system_clock::now().time_since_epoch().count()},
        {"ip", req.remote_addr}
    };
    queue.publish("analytics", analytics_event.dump());
    
    // Return 302 redirect
    res.status = 302;
    res.set_header("Location", *original_url);
}
```

---

### 6.4 Unique ID Generation

**Challenge:** Need globally unique IDs for encoding

**Option 1: Database Auto-Increment**
```sql
CREATE TABLE url_id_generator (
    id BIGINT PRIMARY KEY AUTO_INCREMENT
);

-- Request ID:
INSERT INTO url_id_generator VALUES ();
SELECT LAST_INSERT_ID();
```

Pros: Simple
Cons: Single point of failure, doesn't scale

**Option 2: Twitter Snowflake (RECOMMENDED)**
```
64-bit ID structure:
┌─────────────────┬──────────┬──────────┬────────────┐
│  Timestamp(41)  │ DC(5)    │ Machine(5)│ Sequence(12)│
└─────────────────┴──────────┴──────────┴────────────┘

- Timestamp: 41 bits (69 years)
- Datacenter ID: 5 bits (32 datacenters)
- Machine ID: 5 bits (32 machines per DC)
- Sequence: 12 bits (4096 IDs per millisecond)

Total IDs per second: 4096 × 1000 = 4M per machine
```

**Option 3: UUID**
```
Pros: No coordination needed
Cons: 128 bits (too long), not sortable
```

---

### 6.5 Caching Strategy

**What to cache:**
- Popular URLs (80/20 rule - 20% URLs get 80% traffic)
- Recently created URLs

**Cache structure (Redis):**
```
Key: short_code
Value: original_url
TTL: 24 hours

Example:
SET aB3xZ9 "https://example.com/long/url" EX 86400
GET aB3xZ9
```

**Cache eviction:**
- LRU (Least Recently Used)
- Keep most popular URLs in cache

**Cache size estimation:**
```
20% of 6 billion URLs = 1.2 billion entries
1.2B × 1 KB = 1.2 TB cache
Distributed across multiple Redis instances
```

---

### 6.6 Analytics System

**Challenge:** Recording billions of clicks without slowing redirects

**Solution: Asynchronous Processing**

```
┌─────────────┐
│ API Server  │
└──────┬──────┘
       │ (fire and forget)
       ▼
┌─────────────┐
│ Message     │
│ Queue       │
│ (Kafka)     │
└──────┬──────┘
       │
       ▼
┌─────────────┐      ┌──────────────┐
│ Analytics   │ ──→  │  Analytics   │
│ Worker      │      │  Database    │
└─────────────┘      │ (Cassandra)  │
                     └──────────────┘
```

**Why separate analytics DB?**
- High write volume (billions of records)
- Doesn't affect redirect performance
- Can use time-series database (Cassandra, ClickHouse)

**Analytics schema:**
```
Partition by short_code and date
- Efficient for queries like "clicks per day"
- Easy to aggregate
```

---

## Step 7: Database Scaling

### Sharding Strategy

**Shard by short_code hash:**
```
shard_num = hash(short_code) % num_shards

Example with 10 shards:
- "aB3xZ9" → hash → 7 → Shard 7
- "xY2kL1" → hash → 3 → Shard 3
```

**Benefits:**
- Even distribution
- Fast lookups (know exactly which shard)

---

### Replication

```
┌─────────────┐
│   Primary   │  (Writes)
└──────┬──────┘
       │
   ┌───┴────┐
   ▼        ▼
┌──────┐ ┌──────┐
│Replica│ │Replica│  (Reads)
└───────┘ └───────┘
```

- Master-slave replication
- Writes to primary
- Reads from replicas (10:1 ratio means replicas handle most traffic)

---

## Step 8: Additional Features

### 8.1 Custom Aliases

**Challenge:** User wants "short.ly/google" instead of "short.ly/aB3xZ9"

**Solution:**
```
1. Check if custom alias is available
2. If available, use it instead of generated code
3. If taken, return error
```

**Risk:** Namespace pollution, vanity URL squatting

---

### 8.2 Expiration

**Approaches:**

**Option 1: Lazy Deletion**
```
- Store expiration_date in DB
- On redirect, check if expired
- If expired, return 404
- Cleanup expired URLs periodically (cron job)
```

**Option 2: Active Deletion**
```
- Background job runs daily
- Deletes expired URLs
- Frees up short codes for reuse
```

---

### 8.3 Security

**Preventing Abuse:**

1. **Rate Limiting**
   - Limit shortening requests per IP/user
   - Prevent spam

2. **URL Validation**
   - Check for malicious URLs
   - Integrate with Safe Browsing API

3. **Authentication** (for premium features)
   - API keys for programmatic access
   - User accounts for analytics

---

## Step 9: Bottlenecks and Solutions

### Bottleneck 1: Database Writes
**Problem:** 120 URLs/sec is manageable, but analytics writes are huge

**Solution:**
- Separate analytics to different DB
- Use message queue for async processing
- Batch writes

---

### Bottleneck 2: Cache Misses
**Problem:** Cold cache = slow redirects

**Solution:**
- Pre-warm cache with popular URLs
- Increase cache hit ratio with better eviction policy
- Multiple cache layers (L1, L2)

---

### Bottleneck 3: Single Point of Failure
**Problem:** If ID generator fails, can't create short URLs

**Solution:**
- Multiple ID generator instances
- Each instance has unique machine ID (Snowflake)
- Load balance across generators

---

## Complete Architecture Diagram

```
                    ┌──────────────┐
                    │   Client     │
                    └──────┬───────┘
                           │
                           ▼
                   ┌───────────────┐
                   │ Load Balancer │
                   │   (Nginx)     │
                   └───────┬───────┘
                           │
          ┌────────────────┼────────────────┐
          ▼                ▼                ▼
    ┌──────────┐     ┌──────────┐    ┌──────────┐
    │API Server│     │API Server│    │API Server│
    └────┬─────┘     └────┬─────┘    └────┬─────┘
         │                │               │
         │         ┌──────┴──────┐        │
         │         │             │        │
         ▼         ▼             ▼        ▼
    ┌────────────────┐      ┌────────────────┐
    │  Redis Cache   │      │   Database     │
    │  (Distributed) │      │   (Sharded)    │
    └────────────────┘      └────────────────┘
         │                         │
         │                         │
         │                  ┌──────┴──────┐
         │                  ▼             ▼
         │            ┌─────────┐   ┌─────────┐
         │            │Replica 1│   │Replica 2│
         │            └─────────┘   └─────────┘
         │
         ▼
    ┌─────────────┐
    │Message Queue│
    │  (Kafka)    │
    └──────┬──────┘
           │
           ▼
    ┌──────────────┐      ┌───────────────┐
    │  Analytics   │ ───→ │  Analytics DB │
    │   Worker     │      │  (Cassandra)  │
    └──────────────┘      └───────────────┘
```

---

## Key Takeaways

✅ **Use Base62 encoding** for short, readable URLs
✅ **Cache aggressively** - 80/20 rule makes caching very effective
✅ **Async analytics** - Don't let analytics slow down redirects
✅ **Shard database** - For handling billions of URLs
✅ **Use Snowflake IDs** - Distributed unique ID generation
✅ **302 over 301** - For analytics tracking

---

## Interview Tips

1. **Clarify read/write ratio early** - Drives caching decisions
2. **Discuss Base62 encoding** - Shows understanding of encoding schemes
3. **Mention collisions** - And how to handle them
4. **Separate analytics** - Shows performance awareness
5. **Talk about abuse prevention** - Rate limiting, validation

---

## Practice Questions

1. How would you handle 1 million requests per second?
2. What if same long URL is submitted multiple times?
3. How to implement URL expiration efficiently?
4. How to prevent malicious URLs?
5. How to guarantee global uniqueness without coordination?

---

**Next:** Chapter 15 - Design YouTube (Video Streaming Platform)
