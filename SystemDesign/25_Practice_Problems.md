# Chapter 25: Practice Problems

## How to Use This Chapter

For each problem:
1. **Try it yourself first** (45 minutes)
2. **Review the solution**
3. **Identify gaps in your approach**
4. **Practice again**

---

## Problem 1: Design TinyURL (Easy)

### Problem Statement
Design a URL shortening service like bit.ly.

**Requirements:**
- Users submit long URL → get short URL
- Clicking short URL → redirects to original
- Track click count
- URLs never expire

**Scale:**
- 100M URLs created per year
- 1000:1 read-to-write ratio

### Solution Approach

**1. Requirements Clarification (What to ask):**
```
- Custom short URLs allowed?
- Analytics needed?
- Expiration?
- Security (prevent malicious URLs)?
```

**2. Capacity Estimation:**
```
Writes: 100M/year ≈ 3 URLs/second
Reads: 3000 redirects/second
Storage: 100M × 1KB = 100GB/year → 500GB (5 years)
```

**3. API Design:**
```
POST /api/shorten
{
  "long_url": "https://example.com/very/long/url"
}
→ Returns: {"short_url": "https://tiny.url/abc123"}

GET /abc123
→ 301 Redirect to long URL
```

**4. High-Level Design:**
```
Client → Load Balancer → App Servers → Cache (Redis) → Database
```

**5. Key Decisions:**

**Short URL Generation:**
```
Option 1: Base62 encoding of auto-increment ID
- ID: 12345 → Base62: "dnh"
- Simple, collision-free
- ✅ Recommended

Option 2: Hash (MD5/SHA)
- Take first 7 characters
- Risk of collisions
- Need collision handling
```

**Database Schema:**
```sql
CREATE TABLE urls (
    id BIGINT PRIMARY KEY AUTO_INCREMENT,
    short_code VARCHAR(10) UNIQUE NOT NULL,
    original_url VARCHAR(2048) NOT NULL,
    created_at TIMESTAMP,
    clicks BIGINT DEFAULT 0,
    INDEX idx_short_code (short_code)
);
```

**Caching:**
```
Cache popular URLs in Redis
- Key: short_code
- Value: original_url
- TTL: 24 hours
```

**6. Scaling:**
```
- Database sharding by short_code hash
- Redis cluster for caching
- CDN not really needed (redirects, not content)
```

---

## Problem 2: Design Instagram (Medium)

### Problem Statement
Design Instagram - photo sharing social network.

**Core Features:**
- Upload photos
- Follow users
- View feed (photos from followed users)
- Like and comment
- Search users

**Scale:**
- 500M users
- 50M daily active users
- 100M photos uploaded per day

### Solution Approach

**1. Capacity Estimation:**
```
Storage:
- 100M photos/day × 2MB = 200TB/day
- Annual: 73PB
- With 3 copies: 219PB

Traffic:
- Reads: Very heavy (browsing feeds)
- Writes: 100M uploads/day = 1200/sec
```

**2. Core Components:**

**Feed Generation:**
```
Approach: Fan-out on Write (Push)

When user posts photo:
1. Get list of followers
2. Insert photo_id into each follower's feed
3. Store in Redis (sorted set by timestamp)

Redis structure:
Key: user:{user_id}:feed
Value: Sorted set of photo IDs (score = timestamp)

ZADD user:123:feed 1704110400 photo_456
```

**Problem: Celebrities**
```
Celebrity with 10M followers:
- Can't insert into 10M feeds instantly
- Solution: Hybrid approach
  * Normal users: Fan-out on write
  * Celebrities: Fan-out on read (fetch at request time)
```

**3. Database Design:**

```sql
-- Users
CREATE TABLE users (
    user_id BIGINT PRIMARY KEY,
    username VARCHAR(50) UNIQUE,
    email VARCHAR(100),
    profile_picture_url VARCHAR(500)
);

-- Photos
CREATE TABLE photos (
    photo_id BIGINT PRIMARY KEY,
    user_id BIGINT,
    image_url VARCHAR(500),
    caption TEXT,
    created_at TIMESTAMP,
    INDEX idx_user_id (user_id)
);

-- Follows
CREATE TABLE follows (
    follower_id BIGINT,
    followee_id BIGINT,
    created_at TIMESTAMP,
    PRIMARY KEY (follower_id, followee_id),
    INDEX idx_followee_id (followee_id)
);

-- Likes
CREATE TABLE likes (
    photo_id BIGINT,
    user_id BIGINT,
    created_at TIMESTAMP,
    PRIMARY KEY (photo_id, user_id)
);
```

**4. Photo Upload Flow:**
```
1. User uploads photo
2. Upload to S3 (presigned URL)
3. Generate thumbnails (async worker)
   - Full size: 2MB
   - Medium: 500KB
   - Thumbnail: 50KB
4. Store in CDN
5. Insert metadata to database
6. Fan-out to followers' feeds
```

**5. Scaling:**
```
- Database: Shard by user_id
- Photos: Object storage (S3) + CDN
- Feed: Redis cluster
- Search: Elasticsearch
```

---

## Problem 3: Design Uber (Hard)

### Problem Statement
Design a ride-sharing platform.

**Core Features:**
- Riders request rides
- Drivers accept rides
- Real-time location tracking
- ETA calculation
- Fare calculation

**Scale:**
- 10M daily active riders
- 1M active drivers
- 10M rides per day

### Solution Approach

**1. Key Challenges:**
```
- Real-time location updates (200K updates/second)
- Finding nearby drivers efficiently
- Matching riders to drivers
- Handling network failures
```

**2. Real-Time Location:**

**WebSocket Architecture:**
```
Driver App → WebSocket → Location Service → Redis Geospatial
                                          → Rider App (via WebSocket)
```

**Redis Geospatial:**
```
GEOADD drivers:locations -122.4194 37.7749 driver_123
GEORADIUS drivers:locations -122.4194 37.7749 5 km
→ Returns all drivers within 5km
```

**3. Matching Algorithm:**
```cpp
#include <vector>
#include <string>
#include <sw/redis++/redis++.h>

struct Location {
    double lng;
    double lat;
};

std::string find_driver(const Location& rider_location, const std::string& ride_type) {
    sw::redis::Redis redis("tcp://127.0.0.1:6379");
    
    // 1. Get nearby drivers (5km radius)
    std::vector<std::string> nearby;
    redis.georadius("drivers:locations",
                   std::make_pair(rider_location.lng, rider_location.lat),
                   5.0,
                   sw::redis::GeoUnit::KM,
                   std::back_inserter(nearby));
    
    // 2. Filter by availability and ride type
    std::vector<std::string> available;
    for (const auto& driver : nearby) {
        if (is_available(driver) && matches_type(driver, ride_type)) {
            available.push_back(driver);
        }
    }
    
    // 3. Rank by:
    //    - Distance (closest first)
    //    - Rating (higher better)
    //    - Acceptance rate (higher better)
    auto ranked = rank_drivers(available);
    
    // 4. Send request to top 5 drivers
    for (size_t i = 0; i < std::min(ranked.size(), size_t(5)); i++) {
        send_ride_request(driver, ride_details)
    
    # 5. First to accept gets the ride
```

**4. ETA Calculation:**
```
Use external API (Google Maps) or:
- Pre-computed route data
- Current traffic conditions
- Historical data
- Time of day
```

**5. Database Schema:**
```sql
CREATE TABLE rides (
    ride_id BIGINT PRIMARY KEY,
    rider_id BIGINT,
    driver_id BIGINT,
    status VARCHAR(20), -- requested, accepted, in_progress, completed
    pickup_location POINT,
    destination POINT,
    fare DECIMAL(10,2),
    created_at TIMESTAMP
);
```

**6. Scaling:**
```
- Geographic sharding (by city)
- WebSocket servers: 100+ servers for 1M concurrent connections
- Redis cluster for location data
- Database: Shard by city or user_id
```

---

## Problem 4: Design Netflix (Hard)

### Problem Statement
Design a video streaming platform.

**Core Features:**
- Browse catalog
- Stream videos
- Personalized recommendations
- Multiple quality options
- Resume watching

**Scale:**
- 200M subscribers
- 1B hours watched per week

### Solution Approach

**1. Key Components:**

**Video Storage:**
```
Original upload (4K)
    ↓
Encoding Pipeline (FFmpeg)
    ↓
Multiple qualities: 4K, 1080p, 720p, 480p, 360p
    ↓
Object Storage (S3)
    ↓
CDN (edge caching)
```

**2. Adaptive Streaming (HLS):**
```
Video broken into 10-second segments
Master playlist lists available qualities
Player selects quality based on bandwidth

Example: playlist.m3u8
#EXTM3U
#EXT-X-STREAM-INF:BANDWIDTH=8000000,RESOLUTION=1920x1080
1080p/playlist.m3u8
#EXT-X-STREAM-INF:BANDWIDTH=5000000,RESOLUTION=1280x720
720p/playlist.m3u8
```

**3. CDN Strategy:**
```
Popular videos:
- Pre-populate CDN edges
- High cache hit rate

Unpopular videos:
- Cache on-demand
- Pull from origin when needed

Netflix Open Connect:
- Place cache servers inside ISPs
- Reduces transit costs
- Lower latency
```

**4. Recommendation System:**
```
Collaborative Filtering:
- "Users similar to you watched..."

Content-Based:
- "Similar genres, actors, directors..."

Hybrid:
- Combine multiple signals
- Machine learning model

Implementation:
- Offline: Batch process (Spark) generates recommendations daily
- Online: Real-time adjustments based on current session
- Store in cache for fast access
```

**5. Handling New Release (Stranger Things Season 5):**
```
1. Pre-upload to all CDN edges (week before)
2. Predictive pre-caching (based on who's likely to watch)
3. Scale up:
   - More CDN bandwidth
   - More streaming servers
   - Database read replicas
4. Monitor metrics:
   - Concurrent streams
   - Buffering ratio
   - CDN hit rate
```

---

## Problem 5: Design WhatsApp (Hard)

### Problem Statement
Design a real-time messaging platform.

**Core Features:**
- One-on-one messaging
- Group chats
- Online status
- Message delivery status
- Media sharing

**Scale:**
- 2B users
- 100B messages per day

### Solution Approach

**1. Real-Time Messaging:**

**WebSocket Architecture:**
```
User A → WebSocket → Chat Server → Message Queue → Chat Server → User B
                                ↓
                             Database
```

**2. Message Delivery:**
```cpp
#include <string>
#include <chrono>
#include <sw/redis++/redis++.h>

struct Message {
    std::string sender_id;
    std::string receiver_id;
    std::string content;
    int64_t timestamp;
    std::string status;
};

void send_message(const std::string& sender_id, 
                 const std::string& receiver_id,
                 const std::string& content) {
    sw::redis::Redis redis("tcp://127.0.0.1:6379");
    
    // 1. Store in database
    auto now = std::chrono::system_clock::now().time_since_epoch().count();
    
    Message msg{sender_id, receiver_id, content, now, "sent"};
    std::string message_id = db.insert(msg);
    
    // 2. Check if receiver is online
    std::string online_key = "user:" + receiver_id + ":online";
    if (redis.exists(online_key)) {
        // Deliver immediately via WebSocket
        ws_send(receiver_id, msg);
        update_status(message_id, "delivered");
    } else {
        // Queue for later delivery
        std::string pending_key = "user:" + receiver_id + ":pending";
        redis.lpush(pending_key, message_id);
        // Send push notification
        send_push(receiver_id, "New message");
    }
}
```

**3. Database Choice:**
```
Cassandra (NoSQL):
- High write throughput (100B messages/day)
- Horizontal scalability
- Good for time-series data

Schema:
CREATE TABLE messages (
    chat_id UUID,
    message_id UUID,
    sender_id UUID,
    content TEXT,
    timestamp BIGINT,
    PRIMARY KEY (chat_id, timestamp, message_id)
) WITH CLUSTERING ORDER BY (timestamp DESC);
```

**4. Group Chat:**
```
Option 1: Fan-out on write
- Send message to each member
- Fast reads, slow writes for large groups

Option 2: Pub/Sub
- Publish to group channel
- Members subscribe
- Better for large groups (256 members)
```

**5. End-to-End Encryption:**
```
1. Each user has public/private key pair
2. Sender encrypts with receiver's public key
3. Server forwards encrypted message (can't read)
4. Receiver decrypts with their private key
```

---

## Problem 6: Design Twitter (Medium)

### Key Points

**Timeline Generation:**
```
Fan-out on Write (Push):
- When tweet posted, push to all followers' timelines
- Pros: Fast reads
- Cons: Slow writes for celebrities

Fan-out on Read (Pull):
- When user requests timeline, fetch from followed users
- Pros: Fast writes
- Cons: Slow reads

Hybrid (Twitter's approach):
- Normal users: Fan-out on write
- Celebrities: Fan-out on read
- Best of both worlds
```

**Search:**
```
Elasticsearch for full-text search:
- Index tweets by keywords
- Search by hashtags, users, text
- Ranked results
```

---

## Problem 7: Design YouTube (Hard)

### Key Points

**Video Processing:**
```
1. Upload (Presigned S3 URL)
2. Transcode (parallel workers):
   - 4K: 25 Mbps
   - 1080p: 8 Mbps
   - 720p: 5 Mbps
   - 480p: 2.5 Mbps
3. Store in object storage
4. Distribute to CDN
```

**View Count:**
```
Challenge: Billions of views, can't update DB for each

Solution: Batch updates
1. Increment in Redis (fast)
2. Every 5 minutes, flush to database
3. Reduces DB writes by 1000x
```

---

## Problem 8: Design Dropbox (Hard)

### Key Points

**File Sync:**
```
Challenge: Sync files across devices

Approach:
1. Chunking (split files into 4MB chunks)
2. Metadata tracking (version, modified time)
3. Delta sync (only changed chunks)
4. Conflict resolution (last-write-wins or manual)
```

**Deduplication:**
```
Hash-based:
- Calculate SHA-256 of each chunk
- If hash exists, don't upload (reference existing)
- Saves storage space
```

**Implementation:**
```
1. Client monitors file system changes
2. On change, chunk file
3. Calculate hashes
4. Upload new chunks only
5. Update metadata
6. Notify other devices (via push or polling)
```

---

## Problem 9: Design Rate Limiter (Easy)

### Key Points

**Algorithm: Token Bucket**
```cpp
#include <chrono>
#include <mutex>

class TokenBucket {
private:
    int capacity;
    double tokens;
    double refill_rate;
    std::chrono::steady_clock::time_point last_refill;
    std::mutex mtx;
    
    void refill() {
        auto now = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration<double>(now - last_refill);
        double elapsed = duration.count();
        
        tokens = std::min((double)capacity, tokens + elapsed * refill_rate);
        last_refill = now;
    }
    
public:
    TokenBucket(int cap, double rate) 
        : capacity(cap), tokens(cap), refill_rate(rate),
          last_refill(std::chrono::steady_clock::now()) {}
    
    bool allow_request() {
        std::lock_guard<std::mutex> lock(mtx);
        refill();
        
        if (tokens >= 1.0) {
            tokens -= 1.0;
            return true;
        }
        return false;
    }
};
```

**Distributed (Redis):**
```lua
local key = KEYS[1]
local limit = ARGV[1]
local window = ARGV[2]

local current = redis.call('INCR', key)
if current == 1 then
    redis.call('EXPIRE', key, window)
end

if current > limit then
    return 0
else
    return 1
end
```

---

## Problem 10: Design Web Crawler (Medium)

### Key Points

**Architecture:**
```
URL Frontier (Queue) → Fetch (Download) → Parse (Extract links) → Dedup → Store
```

**Challenges:**
```
1. Politeness: Don't overwhelm sites
   - Rate limit per domain
   - robots.txt compliance

2. URL Deduplication:
   - Use Bloom filter or hash set
   - Normalize URLs

3. Priority:
   - PageRank-like scoring
   - Important pages first

4. Distributed:
   - Partition by URL hash
   - Each worker handles subset
```

---

## Practice Schedule

### Week 1-2: Easy Problems
- URL Shortener
- Paste Bin
- Rate Limiter

### Week 3-4: Medium Problems
- Twitter
- Instagram
- Stack Overflow
- Web Crawler

### Week 5-6: Hard Problems
- Uber
- WhatsApp
- Netflix
- YouTube

### Week 7-8: Mixed Practice
- Random problem daily
- Time yourself (45 min)
- Compare with solutions

---

## Self-Assessment Rubric

After each practice, rate yourself:

**Requirements (1-5):**
- [ ] Did I ask clarifying questions?
- [ ] Did I understand scope?

**Design (1-5):**
- [ ] Did I draw clear diagrams?
- [ ] Did I explain components?

**Depth (1-5):**
- [ ] Did I discuss trade-offs?
- [ ] Did I identify bottlenecks?

**Communication (1-5):**
- [ ] Did I think out loud?
- [ ] Was I organized?

**Scaling (1-5):**
- [ ] Did I discuss scaling?
- [ ] Did I do capacity estimation?

**Target:** 4+ in all areas

---

## Additional Resources

**Practice Platforms:**
- System Design Primer (GitHub)
- Educative.io (Grokking System Design)
- ByteByteGo
- LeetCode System Design

**Mock Interviews:**
- Pramp (free peer interviews)
- Interviewing.io
- Friends/colleagues

**Reading:**
- Designing Data-Intensive Applications (Martin Kleppmann)
- System Design Interview (Alex Xu)

---

**Next:** Chapter 26 - Metrics & Calculations
