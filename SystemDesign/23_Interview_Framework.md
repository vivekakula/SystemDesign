# Chapter 23: System Design Interview Framework

## The System Design Interview

**Duration:** 45-60 minutes

**Goal:** Design a large-scale system collaboratively with interviewer

**What interviewers look for:**
- Problem-solving approach
- Communication skills
- Technical knowledge
- Trade-off analysis
- Handling ambiguity

---

## The Framework (7 Steps)

### Step 1: Requirements Clarification (5 minutes)

**Ask questions to understand the problem:**

```
Functional Requirements:
- What are the core features?
- What's out of scope?
- Who are the users?

Non-Functional Requirements:
- How many users?
- Read-heavy or write-heavy?
- Latency requirements?
- Consistency vs availability?
```

**Example: Design Twitter**

```
YOU: "What features should we support?"
INTERVIEWER: "Posting tweets, following users, timeline."

YOU: "Should we include direct messages?"
INTERVIEWER: "No, focus on the core features."

YOU: "How many users?"
INTERVIEWER: "500 million users, 100 million daily active."

YOU: "What's the read/write ratio?"
INTERVIEWER: "Very read-heavy, 100:1."

YOU: "Any latency requirements?"
INTERVIEWER: "Timeline should load in under 500ms."
```

**✅ DO:**
- Ask clarifying questions
- Define scope explicitly
- Get numbers

**❌ DON'T:**
- Jump into solution immediately
- Assume requirements
- Stay silent

---

### Step 2: Capacity Estimation (5 minutes)

**Calculate scale:**

```
Traffic:
- Daily active users (DAU)
- Requests per second (QPS)
- Peak traffic (3x average)

Storage:
- Data per item
- Growth rate
- Retention period

Bandwidth:
- Incoming (writes)
- Outgoing (reads)
```

**Example:**

```
YOU: "Let me estimate the scale..."

Traffic:
100M DAU
Avg 10 tweets viewed per user per day
= 1B views per day
= 1B / 86400 seconds ≈ 12,000 requests/second
Peak: 36,000 requests/second

Storage:
200M tweets per day
Tweet size: 280 chars × 2 bytes = 560 bytes
+ metadata: 200 bytes
= ~1 KB per tweet
Daily: 200 GB
Annual: 73 TB

YOU: "Does this sound reasonable?"
INTERVIEWER: "Yes, that's about right."
```

**Tips:**
- Use round numbers
- Show your math
- It's okay to be approximate
- Confirm with interviewer

---

### Step 3: System Interface (API Design) (5 minutes)

**Define main APIs:**

```
POST /api/v1/tweets
GET /api/v1/timeline
POST /api/v1/follow
GET /api/v1/user/{id}
```

**Example:**

```
YOU: "Here are the main APIs we'll need:

POST /api/v1/tweets
{
  "text": "Hello World",
  "user_id": "12345"
}

GET /api/v1/timeline?user_id=12345&limit=20
Returns: List of tweets from followed users
"

INTERVIEWER: "Makes sense. Let's move on to the design."
```

**✅ DO:**
- Show 2-3 main APIs
- Include key parameters
- Keep it simple

**❌ DON'T:**
- Design every single endpoint
- Spend too much time here
- Over-complicate

---

### Step 4: High-Level Design (10 minutes)

**Draw block diagram:**

```
┌──────────┐
│  Client  │
└─────┬────┘
      │
      ▼
┌─────────────┐
│     CDN     │
└─────────────┘
      │
      ▼
┌─────────────┐
│Load Balancer│
└──────┬──────┘
       │
       ▼
┌──────────────┐
│ App Servers  │
└───┬──────┬───┘
    │      │
    ▼      ▼
┌────────┐ ┌────────┐
│ Cache  │ │   DB   │
└────────┘ └────────┘
```

**Walk through:**

```
YOU: "At a high level, here's the architecture:

1. Client requests go through CDN for static content
2. Load balancer distributes traffic to app servers
3. App servers handle business logic
4. Cache (Redis) for frequently accessed data
5. Database for persistent storage

For Twitter, we'd have:
- CDN for profile images, media
- Load balancer for API requests
- App servers to generate timelines
- Redis cache for recent tweets, user data
- Database for all tweets, user relationships

Does this make sense so far?"

INTERVIEWER: "Yes, good start. How would you handle the timeline generation?"
```

**✅ DO:**
- Start simple
- Explain each component
- Use standard components (load balancer, cache, etc.)
- Ask for feedback

**❌ DON'T:**
- Start with details
- Use obscure technologies
- Assume interviewer understands

---

### Step 5: Detailed Design (15-20 minutes)

**Dive deep into 2-3 components:**

**Interviewer will guide:**

```
INTERVIEWER: "Let's focus on how to generate the timeline efficiently."

YOU: "Sure. There are two main approaches:

Approach 1: Fan-out on Write (Push)
- When user posts tweet, push to all followers' timelines
- Timeline reads are fast (pre-computed)
- But write is slow for celebrity with 10M followers

Approach 2: Fan-out on Read (Pull)
- When user requests timeline, fetch tweets from all followed users
- Write is fast
- But timeline reads are slow (query many users)

I'd suggest a hybrid:
- Normal users: Fan-out on write
- Celebrities: Fan-out on read (fetch at request time)

This gives us fast reads for most users while avoiding slow writes for celebrities.

What do you think?"

INTERVIEWER: "Good. How would you store the timeline?"
```

**Continue discussion:**

```
YOU: "For storage, I'd use:

1. Timeline Service writes to Redis:
   Key: user_id:timeline
   Value: List of tweet IDs (sorted by timestamp)
   
2. Keep last 1000 tweets in cache
   
3. For older tweets, fall back to database query

This gives us:
- Fast timeline loads (from cache)
- Reasonable storage (not all tweets for all users)
- Fallback to DB for history

Should we discuss how to handle reads and writes at scale?"
```

**Topics to cover (based on interview direction):**
- Data models
- Algorithms
- Caching strategy
- Database design
- Scaling approach
- Failure handling

---

### Step 6: Identify Bottlenecks (5 minutes)

**Discuss potential issues:**

```
YOU: "Let me identify some bottlenecks:

1. Timeline Generation:
   - Problem: Celebrities have millions of followers
   - Solution: Hybrid approach (fan-out on write for normal, fan-out on read for celebrities)

2. Database:
   - Problem: Single database can't handle 12K QPS
   - Solution: Sharding by user_id, read replicas

3. Hot Spots:
   - Problem: One tweet goes viral, millions of requests
   - Solution: Cache aggressively, CDN for media

4. Single Point of Failure:
   - Problem: If cache goes down, DB overloaded
   - Solution: Redis cluster, cache fallback logic
"
```

---

### Step 7: Scaling & Extensions (5 minutes)

**How to scale further:**

```
YOU: "To scale to billions of users:

1. Geographic Distribution:
   - Deploy in multiple regions (US, EU, Asia)
   - Route users to nearest datacenter
   - Replicate data across regions

2. Database Scaling:
   - Shard by user_id (10 shards → 100 shards)
   - Separate databases for different features:
     * Timeline service → Cassandra
     * User data → PostgreSQL
     * Media metadata → DynamoDB

3. Caching:
   - Multi-layer cache (L1: in-memory, L2: Redis cluster)
   - Cache popular tweets globally
   - Cache user timelines per-datacenter

4. Additional Features:
   - Search: Elasticsearch for full-text search
   - Analytics: Kafka + Spark for real-time analytics
   - Recommendations: ML pipeline for suggested follows
"
```

---

## Common Mistakes

### ❌ 1. Jumping to Solution

```
BAD:
"We'll use Kubernetes with microservices, Kafka for messaging, 
Elasticsearch for search, and deploy on AWS."

GOOD:
"First, let me understand the requirements..."
```

### ❌ 2. Being Quiet

```
BAD: (Draws for 5 minutes in silence)

GOOD: "I'm thinking about how to handle the timeline generation. 
There are a few approaches..."
```

### ❌ 3. Not Asking Questions

```
BAD: Makes assumptions about requirements

GOOD: "Should the system prioritize consistency or availability?"
```

### ❌ 4. Over-Engineering

```
BAD: "We'll use a service mesh with Istio, implement CQRS with event 
sourcing, use GraphQL federation..."

GOOD: "Let's start with a simple architecture and scale as needed."
```

### ❌ 5. Not Considering Trade-offs

```
BAD: "We'll use NoSQL because it's faster."

GOOD: "NoSQL gives us horizontal scalability but we lose ACID 
transactions. For this use case, I think the trade-off is worth it 
because..."
```

---

## The RADIO Framework (Alternative)

**Requirements** - Gather requirements
**Architecture** - High-level design  
**Data Model** - Database schema
**Interface** - API design
**Optimizations** - Scaling, caching

---

## Example: Complete Interview

**Problem: Design URL Shortener**

```
[Requirements - 3 minutes]
YOU: "To clarify:
- Users submit long URLs, get short URLs
- Clicking short URL redirects to original
- Any analytics needed?"
INTERVIEWER: "Yes, track click count."
YOU: "Scale?"
INTERVIEWER: "100M URLs created per month, 10:1 read/write ratio."

[Estimation - 3 minutes]
YOU: "Let me calculate:
- Writes: 100M/month ≈ 40/second
- Reads: 400/second
- Storage: 100M × 1KB = 100GB/month
- 5 years: 6TB"

[API - 2 minutes]
YOU: "Main APIs:
POST /api/shorten → Creates short URL
GET /{shortCode} → Redirects to long URL"

[High-Level - 5 minutes]
YOU: (Draws diagram)
"Client → Load Balancer → App Servers → Cache/DB
- Cache stores recent mappings
- DB stores all mappings
- Short code generated using Base62 encoding"

[Detailed - 15 minutes]
YOU: "For short code generation, I propose Base62 encoding:
- Take auto-increment ID from database
- Convert to Base62 (a-z, A-Z, 0-9)
- 7 characters = 62^7 = 3.5 trillion combinations
Alternatively, could use hash function, but collisions possible..."

INTERVIEWER: "How would you handle 1 million requests per second?"
YOU: "That's 1000x more. I'd add:
- CDN for caching popular short URLs
- Database sharding (10 shards → 100 shards)
- Redis cluster for caching
- Geographic distribution..."

[Bottlenecks - 3 minutes]
YOU: "Potential issues:
1. Database writes could be bottleneck → Use write buffer
2. Cache misses on new URLs → Pre-warm cache
3. Single point of failure → Replicate database"

[Wrap up]
INTERVIEWER: "Good job. Any questions for me?"
```

---

## Time Management

```
┌────────────────────────────────────┐
│ 45-Minute Interview Breakdown      │
├────────────────────────────────────┤
│ Requirements:        5 min   (11%) │
│ Estimation:          5 min   (11%) │
│ API Design:          5 min   (11%) │
│ High-Level Design:  10 min   (22%) │
│ Detailed Design:    15 min   (33%) │
│ Bottlenecks/Scale:   5 min   (11%) │
└────────────────────────────────────┘
```

**If running out of time:**
- "I'm conscious of time, let me summarize the key points..."
- "Shall we focus on [specific component] in detail?"

---

## Pro Tips

### 1. Think Out Loud
**Always explain your thought process:**

```
GOOD: "I'm considering two approaches: SQL vs NoSQL. 
For this use case, we need ACID transactions for payments, 
so I'd lean towards SQL..."

BAD: (Silently thinking)
```

### 2. Draw Diagrams
**Visual communication is powerful:**

```
Before: "We have load balancers distributing traffic to multiple 
app servers which query the database through a caching layer."

After: (Simple diagram showing components and arrows)
→ Instant clarity
```

### 3. Use Standard Terms
```
GOOD: "CDN", "Load Balancer", "Cache", "Database"
BAD: "Distributed content distributor", "Request router"
```

### 4. Be Ready to Pivot
```
INTERVIEWER: "That's interesting, but what if we had 1000x more traffic?"
YOU: "Great question! Let me adjust the design..."
(Don't defend your original design, adapt)
```

### 5. Show Trade-offs
```
"Approach A gives us consistency but lower availability.
Approach B gives us availability but eventual consistency.
Given this is a social media feed where eventual consistency 
is acceptable, I'd choose Approach B."
```

---

## Practice Checklist

Before your interview, make sure you can:

- [ ] Design Twitter / Instagram / Facebook
- [ ] Design URL shortener
- [ ] Design YouTube / Netflix
- [ ] Design Uber / Lyft
- [ ] Design WhatsApp / Messenger
- [ ] Explain CAP theorem
- [ ] Discuss caching strategies
- [ ] Explain database sharding
- [ ] Discuss load balancing algorithms
- [ ] Explain consistency patterns

---

## Key Takeaways

✅ **Clarify requirements first** - Don't assume
✅ **Communicate constantly** - Think out loud
✅ **Start simple, then scale** - Don't over-engineer
✅ **Discuss trade-offs** - No perfect solution
✅ **Draw diagrams** - Visual > verbal
✅ **Ask for feedback** - It's collaborative

---

## Mock Interview Questions

1. Design a news feed system (Facebook/Instagram)
2. Design a web crawler
3. Design a chat system (WhatsApp)
4. Design a ride-sharing service (Uber)
5. Design a file storage system (Dropbox/Google Drive)
6. Design a video streaming service (YouTube/Netflix)
7. Design a search engine
8. Design a recommendation system
9. Design a rate limiter
10. Design a key-value store

---

**Next:** Chapter 24 - Common Mistakes
