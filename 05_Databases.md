# Chapter 5: Databases - SQL vs NoSQL

## What is a Database?

A **database** is organized storage for your application's data. It's where everything lives: users, posts, orders, everything.

Think of it as a digital filing cabinet that lets you:
- ✅ Store data permanently
- ✅ Search and retrieve quickly
- ✅ Update information
- ✅ Ensure data integrity

---

## The Two Main Types

### SQL (Relational Databases)
Structured data in tables with relationships

```
Users Table          Posts Table
+----+-------+       +----+--------+---------+
| id | name  |       | id | title  | user_id |
+----+-------+       +----+--------+---------+
| 1  | Alice |<------| 1  | Hello  | 1       |
| 2  | Bob   |       | 2  | World  | 1       |
+----+-------+       +----+--------+---------+
```

### NoSQL (Non-Relational Databases)
Flexible structure, various models

```json
{
  "id": "user123",
  "name": "Alice",
  "posts": [
    {"title": "Hello"},
    {"title": "World"}
  ]
}
```

---

## SQL Databases (Relational)

### Key Characteristics

**1. Structured Schema**
```sql
CREATE TABLE users (
    id INT PRIMARY KEY,
    name VARCHAR(100) NOT NULL,
    email VARCHAR(100) UNIQUE,
    created_at TIMESTAMP DEFAULT NOW()
);
```
Schema defined upfront, enforced strictly.

**2. ACID Properties**

- **Atomicity:** All or nothing (transaction succeeds completely or fails completely)
- **Consistency:** Data follows all rules
- **Isolation:** Concurrent transactions don't interfere
- **Durability:** Once saved, data persists even if system crashes

**3. Relationships**
```sql
-- Join tables
SELECT users.name, posts.title
FROM users
JOIN posts ON users.id = posts.user_id
WHERE users.id = 1;
```

**4. SQL Language**
Powerful query language standardized across databases

---

### Popular SQL Databases

#### 1. PostgreSQL (Popular General-Purpose Choice)

**Strengths:**
- ✅ Feature-rich (JSON, arrays, full-text search)
- ✅ ACID compliant
- ✅ Great for complex queries
- ✅ Open source, free
- ✅ Excellent for geospatial data (PostGIS)

**Trade-offs:**
- Write throughput depends on the workload and configuration; some specialized databases handle particular high-write workloads better.
- Horizontal scaling is possible, but often requires more planning than scaling a purpose-built distributed database.

**Use case:** 
- Complex applications
- Financial systems
- Analytics
- Most web applications

**Who uses it:** Instagram, Uber, Netflix, Spotify

---

#### 2. MySQL

**Strengths:**
- ✅ Very popular, lots of resources
- ✅ Fast for simple queries
- ✅ Easy to learn
- ✅ Great ecosystem

**Weaknesses:**
- ❌ Less feature-rich than PostgreSQL
- ❌ Some storage engines not ACID

**Use case:**
- Web applications
- Content management systems
- E-commerce

**Who uses it:** Facebook, YouTube, Twitter (historically)

---

#### 3. SQL Server (Microsoft)

**Strengths:**
- ✅ Great Windows integration
- ✅ Excellent enterprise support
- ✅ Powerful tools (SSMS)

**Weaknesses:**
- ❌ Expensive licensing
- ❌ Windows-centric

**Use case:** Enterprise applications, .NET applications

---

#### 4. SQLite

**Strengths:**
- ✅ Serverless (just a file)
- ✅ Zero configuration
- ✅ Perfect for mobile/embedded

**Weaknesses:**
- ❌ No concurrent writes
- ❌ Not for high-traffic apps

**Use case:** Mobile apps, desktop apps, prototypes

---

### When to Use SQL

✅ **Complex queries with joins** - Multiple table relationships
✅ **ACID transactions required** - Banking, payments
✅ **Structured data** - Well-defined schema
✅ **Data integrity critical** - No duplicate emails, valid foreign keys
✅ **Reporting and analytics** - Aggregate functions, GROUP BY

**Examples:**
- Banking systems
- E-commerce platforms
- CRM systems
- Inventory management
- Most web applications

---

## NoSQL Databases (Non-Relational)

### Key Characteristics

**1. Flexible Schema**
```json
// Document 1
{"name": "Alice", "age": 30}

// Document 2 - different fields OK!
{"name": "Bob", "email": "bob@example.com", "hobbies": ["gaming"]}
```

**2. Horizontal Scalability**
Many NoSQL databases support distributing data across servers. Sharding and operations still require planning.

**3. High Performance**
Often designed for specific access patterns; performance depends on the product, configuration, and workload.

**4. Consistency depends on the database**
Some NoSQL databases allow temporary differences between replicas; others offer stronger consistency. Check the guarantees of the specific product and configuration.

---

### Types of NoSQL Databases

## 1. Document Databases (Most Popular)

**Structure:** JSON-like documents

```json
{
  "_id": "user123",
  "name": "Alice",
  "email": "alice@example.com",
  "addresses": [
    {
      "type": "home",
      "street": "123 Main St",
      "city": "NYC"
    },
    {
      "type": "work",
      "street": "456 Office Ave",
      "city": "SF"
    }
  ],
  "orders": [
    {"id": "order1", "total": 99.99},
    {"id": "order2", "total": 149.99}
  ]
}
```

### MongoDB (A Common Document Database)

**Strengths:**
- ✅ Flexible schema
- ✅ Easy to learn
- ✅ Great for rapid development
- ✅ Rich query language
- ✅ Good scalability

**Trade-offs:**
- Multi-document transactions are supported, but can add overhead compared with single-document operations.
- Flexible documents can use more storage when fields are repeated.
- Relationship-heavy queries may be less natural or efficient than in a relational database.

**Query example:**
```javascript
// Find all users in NYC
db.users.find({ "addresses.city": "NYC" })

// Update nested field
db.users.updateOne(
  { "_id": "user123" },
  { $set: { "addresses.0.city": "Boston" } }
)
```

**Use case:**
- Content management
- User profiles
- Product catalogs
- Mobile applications
- Rapid prototyping

**Who uses it:** eBay, Forbes, Adobe

---

### CouchDB

**Strengths:**
- ✅ Multi-master replication
- ✅ Offline-first (sync when online)
- ✅ Built-in REST API
- ✅ Great for mobile

**Use case:** Mobile apps with offline support

---

## 2. Key-Value Stores

**Structure:** Simple key → value mapping

```
key: "user:123"        value: {"name": "Alice", "age": 30}
key: "session:abc"     value: "user_id=123&logged_in=true"
key: "cart:xyz"        value: ["item1", "item2", "item3"]
```

### Redis (Most Popular)

**Strengths:**
- ✅ ⚡ Extremely fast (in-memory)
- ✅ Rich data structures (lists, sets, sorted sets, hashes)
- ✅ Pub/Sub messaging
- ✅ Persistence options
- ✅ Atomic operations

**Commands:**
```bash
SET user:123 "Alice"
GET user:123  # Returns: "Alice"

LPUSH queue "task1"
RPOP queue   # FIFO queue

ZADD leaderboard 100 "player1"
ZADD leaderboard 200 "player2"
ZRANGE leaderboard 0 -1  # Sorted by score
```

**Use case:**
- **Caching** (most common!)
- Session storage
- Real-time leaderboards
- Rate limiting
- Message queues
- Pub/Sub

**Who uses it:** Twitter, GitHub, Snapchat, Stack Overflow

---

### DynamoDB (AWS)

**Strengths:**
- ✅ Fully managed (no servers)
- ✅ Auto-scaling
- ✅ Single-digit millisecond latency
- ✅ Integrated with AWS

**Weaknesses:**
- ❌ AWS vendor lock-in
- ❌ Limited query patterns
- ❌ Expensive at scale

**Use case:** Serverless applications, AWS-heavy architecture

---

## 3. Column-Family Stores

**Structure:** Data organized by columns, not rows

```
Row Key: user123
+-----------+-------+-------+-------+
| Column    | name  | email | age   |
+-----------+-------+-------+-------+
| Value     | Alice | a@... | 30    |
+-----------+-------+-------+-------+

Row Key: user456
+-----------+-------+--------+
| Column    | name  | phone  |
+-----------+-------+--------+
| Value     | Bob   | 555... |
+-----------+-------+--------+
```

### Cassandra

**Strengths:**
- ✅ Massive scalability (petabytes)
- ✅ No single point of failure
- ✅ Fast writes
- ✅ Multi-datacenter replication
- ✅ Linear scalability

**Weaknesses:**
- ❌ Eventual consistency
- ❌ Complex to operate
- ❌ Limited query flexibility

**Use case:**
- Time-series data (IoT sensors)
- Event logging
- Messaging apps
- High-write workloads

**Who uses it:** Netflix, Apple, Uber

---

### HBase

**Strengths:**
- ✅ Built on Hadoop
- ✅ Good for analytics
- ✅ Random read/write

**Use case:** Big data analytics, recommendation engines

---

## 4. Graph Databases

**Structure:** Nodes (entities) and edges (relationships)

```
(Alice)-[:FOLLOWS]->(Bob)
(Alice)-[:LIKES]->(Post1)
(Bob)-[:LIKES]->(Post1)
(Bob)-[:FOLLOWS]->(Charlie)
```

### Neo4j

**Strengths:**
- ✅ Excellent for relationship queries
- ✅ Cypher query language (intuitive)
- ✅ Fast traversals

**Query example:**
```cypher
// Find Alice's friends who like the same post
MATCH (alice:User {name: "Alice"})-[:FOLLOWS]->(friend)
      -[:LIKES]->(post)<-[:LIKES]-(alice)
RETURN friend.name, post.title
```

**Use case:**
- Social networks (friends, followers)
- Recommendation engines
- Fraud detection
- Knowledge graphs
- Network analysis

**Who uses it:** LinkedIn, eBay, Walmart

---

## 5. Search Databases

### Elasticsearch

**Strengths:**
- ✅ Full-text search
- ✅ Real-time indexing
- ✅ Fuzzy search, typo tolerance
- ✅ Analytics
- ✅ RESTful API

**Query example:**
```json
{
  "query": {
    "match": {
      "title": {
        "query": "laptap",  // Typo!
        "fuzziness": "AUTO"  // Still finds "laptop"
      }
    }
  }
}
```

**Use case:**
- Site search
- Log analysis (ELK stack)
- Real-time analytics
- Product search

**Who uses it:** Wikipedia, GitHub, Netflix

---

## SQL vs NoSQL: Quick Comparison

| Feature | Relational databases | NoSQL databases |
|---------|----------------------|-----------------|
| **Schema** | Often defined and enforced | Varies by model; often flexible |
| **Scaling** | Vertical scaling is common; horizontal scaling is also possible | Horizontal distribution is common, but still requires planning |
| **Transactions** | ACID transactions are widely supported | Guarantees vary by product; some support ACID transactions |
| **Queries** | Rich queries and joins are common | Query features depend on the data model; joins may be limited |
| **Data Structure** | Tables, rows | Documents, key-value, etc. |
| **Common Fit** | Related data, constraints, and varied queries | Workloads with specific access patterns or flexible data |
| **Examples** | PostgreSQL, MySQL | MongoDB, Redis, Cassandra |

---

## When to Use What?

### Use SQL When:

✅ **Data is structured and relationships are important**
```
Users → Orders → OrderItems → Products
```

✅ **ACID compliance is critical**
```
Banking: Transfer $100 from Account A to Account B
→ Must be atomic (both succeed or both fail)
```

✅ **Complex queries with joins**
```sql
SELECT users.name, COUNT(orders.id) as order_count
FROM users
LEFT JOIN orders ON users.id = orders.user_id
GROUP BY users.id
HAVING COUNT(orders.id) > 10;
```

✅ **Data integrity is crucial**
```
Email must be unique
Foreign keys must be valid
Age must be > 0
```

---

### Use NoSQL When:

✅ **Records have varying fields and a flexible schema fits the access pattern**
```json
// Different documents can have different fields; validation may still be needed.
{"name": "Alice", "new_field": "value"}
```

✅ **Need to distribute data across servers, and the database fits your access patterns**
```
Handling 1 billion users across 1000 servers
```

✅ **Rapid development, prototyping**
```
A flexible schema can speed iteration, but you still need a data model and validation.
```

✅ **Simple queries on massive data**
```
Look up a user by an indexed key: typically fast; exact cost depends on the database and index.
Return k posts from an index: work grows with the number of posts returned (k).
```

✅ **A specific database can meet the workload's write-throughput needs**
```
Logging 1 million events/second
IoT sensor data
```

---

## Polyglot Persistence

**Use multiple databases in one application!**

```
PostgreSQL    → User accounts, orders (ACID)
Redis         → Sessions, caching (speed)
Elasticsearch → Product search (full-text)
MongoDB       → Product catalogs (flexible schema)
Cassandra     → Event logging (high writes)
```

**Example: E-commerce Architecture**

```
┌──────────────────────────────────────────┐
│          Application Servers             │
└──────────────────────────────────────────┘
          ↓            ↓            ↓
    PostgreSQL      Redis      Elasticsearch
    (User data,   (Cache,      (Product
     Orders)       Sessions)     Search)
```

**Benefits:**
- Use the right tool for each job
- Optimize performance
- Reduce bottlenecks

**Drawbacks:**
- More complexity
- Multiple systems to manage
- More cost

---

## Database Performance Optimization

### 1. Indexing (Most Important!)

**Without index:**
```sql
SELECT * FROM users WHERE email = 'alice@example.com';
-- Scans ALL rows (table scan) → O(n) → Slow! 🐌
```

**With index:**
```sql
CREATE INDEX idx_email ON users(email);
SELECT * FROM users WHERE email = 'alice@example.com';
-- Uses index (B-tree lookup) → O(log n) → Fast! ⚡
```

**Impact:**
- 1 million rows
- Without index: 5 seconds
- With index: 5 milliseconds (1000x faster!)

---

### 2. Query Optimization

**Bad:**
```sql
-- Fetches ALL columns (wasteful)
SELECT * FROM users WHERE id = 123;
```

**Good:**
```sql
-- Fetches only needed columns
SELECT name, email FROM users WHERE id = 123;
```

**Bad:**
```sql
-- N+1 query problem
for user in users:
    orders = db.query("SELECT * FROM orders WHERE user_id = ?", user.id)
    # Executes 1000 queries for 1000 users!
```

**Good:**
```sql
-- Single query with join
SELECT users.name, orders.id
FROM users
LEFT JOIN orders ON users.id = orders.user_id
WHERE users.active = true;
-- Executes 1 query for all users
```

---

### 3. Connection Pooling

**Bad:**
```cpp
#include <vector>
#include <string>

// Create new connection for each request (slow!)
for (const auto& request : requests) {
    auto conn = database.connect();  // Expensive!
    auto result = conn.query("SELECT ...");
    conn.close();
}
```

**Good:**
```cpp
#include <vector>
#include <memory>

// Reuse connections from pool
auto pool = create_connection_pool(20);

for (const auto& request : requests) {
    auto conn = pool.get_connection();  // Fast!
    auto result = conn->query("SELECT ...");
    pool.release_connection(conn);
}
```

**Impact:** 10-100x faster connection reuse

---

### 4. Caching (Covered in Chapter 4)

```cpp
#include <string>
#include <optional>

// Check cache first, then database
std::string cache_key = "user:" + std::to_string(user_id);
auto user = cache.get(cache_key);

if (!user) {
    user = db.query("SELECT * FROM users WHERE id = ?", user_id);
    cache.set(cache_key, *user, 3600);  // ttl=3600
}
```

---

## Practical Example: Design a Blog System

### Requirements:
- Users can write posts
- Posts have comments
- Users can follow each other
- Search posts by title/content

### Solution: Polyglot Approach

**1. PostgreSQL - Core Data**
```sql
-- Users table
CREATE TABLE users (
    id SERIAL PRIMARY KEY,
    username VARCHAR(50) UNIQUE,
    email VARCHAR(100) UNIQUE,
    created_at TIMESTAMP DEFAULT NOW()
);

-- Posts table
CREATE TABLE posts (
    id SERIAL PRIMARY KEY,
    user_id INT REFERENCES users(id),
    title VARCHAR(200),
    content TEXT,
    created_at TIMESTAMP DEFAULT NOW()
);

-- Comments table
CREATE TABLE comments (
    id SERIAL PRIMARY KEY,
    post_id INT REFERENCES posts(id),
    user_id INT REFERENCES users(id),
    text TEXT,
    created_at TIMESTAMP DEFAULT NOW()
);

-- Follows (relationships)
CREATE TABLE follows (
    follower_id INT REFERENCES users(id),
    following_id INT REFERENCES users(id),
    PRIMARY KEY (follower_id, following_id)
);
```

**2. Redis - Sessions & Cache**
```cpp
#include <string>
#include <chrono>
#include <sw/redis++/redis++.h>

using namespace std::chrono_literals;

// User session
redis.setex("session:" + session_id, 3600s, user_id);

// Cache popular posts
redis.setex("post:" + std::to_string(post_id), 600s, post_data);
```

**3. Elasticsearch - Search**
```json
// Index posts for search
{
  "title": "Introduction to System Design",
  "content": "System design is...",
  "author": "Alice",
  "tags": ["tech", "tutorial"]
}
```

**4. Query patterns:**

```cpp
#include <string>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// Get post with comments (PostgreSQL)
auto post = db.query(R"(
    SELECT posts.*, users.username, 
           comments.text, comments.created_at
    FROM posts
    JOIN users ON posts.user_id = users.id
    LEFT JOIN comments ON posts.id = comments.post_id
    WHERE posts.id = ?
)", post_id);

// Search posts (Elasticsearch)
json search_query = {
    {"query", {
        {"multi_match", {
            {"query", "system design"},
            {"fields", json::array({"title", "content"})}
        }}
    }}
};
auto results = es.search(search_query);
```

---

## Common Mistakes

❌ **Using NoSQL for everything** - SQL is great for most apps!
❌ **No indexes** - Queries are 1000x slower
❌ **SELECT *** - Fetching unnecessary data
❌ **N+1 queries** - Use joins or batch queries
❌ **No connection pooling** - Creating connections is expensive
❌ **Ignoring database locks** - Deadlocks can occur
❌ **Not monitoring slow queries** - Can't optimize what you don't measure

---

## Key Takeaways

✅ SQL for structured data, complex queries, ACID transactions
✅ NoSQL for flexibility, scalability, simple queries
✅ Use polyglot persistence (multiple databases)
✅ Indexes are critical for performance
✅ Connection pooling is essential
✅ Cache frequently accessed data
✅ Choose database based on access patterns, not hype
✅ PostgreSQL is excellent default choice for most apps

## Next Steps

Continue to **06_Database_Advanced.md** for sharding, replication, and scaling strategies!
