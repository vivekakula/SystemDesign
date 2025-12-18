# Chapter 6: Advanced Database Concepts

## Database Replication

**Replication** means copying data from one database server to multiple servers. It provides:
- ✅ High availability (if one server fails)
- ✅ Better read performance (distribute load)
- ✅ Data redundancy (backup)

---

### Master-Slave Replication (Most Common)

```
                   Master (Primary)
                  [Handles WRITES]
                         |
        +----------------+----------------+
        ↓                ↓                ↓
    Slave 1          Slave 2          Slave 3
  [READ only]      [READ only]      [READ only]
```

**How it works:**
1. All writes go to Master
2. Master records changes in a log
3. Slaves continuously pull and apply changes
4. Reads distributed across all slaves

**Advantages:**
- ✅ Scale read capacity (add more slaves)
- ✅ Simple to implement
- ✅ Backup (slaves are copies)

**Disadvantages:**
- ❌ Master is single point of failure
- ❌ Replication lag (slaves slightly behind)
- ❌ Writes don't scale (still one master)

**Configuration example (MySQL):**
```sql
-- On Master
CREATE USER 'replication_user'@'%' IDENTIFIED BY 'password';
GRANT REPLICATION SLAVE ON *.* TO 'replication_user'@'%';

-- On Slave
CHANGE MASTER TO
  MASTER_HOST='master_ip',
  MASTER_USER='replication_user',
  MASTER_PASSWORD='password';
START SLAVE;
```

---

### Master-Master Replication

```
    Master 1  <──────>  Master 2
   [READ/WRITE]      [READ/WRITE]
```

**How it works:**
- Both servers accept writes
- Changes replicate bi-directionally
- Both can fail over to each other

**Advantages:**
- ✅ No single point of failure
- ✅ Both servers active

**Disadvantages:**
- ❌ Write conflicts possible
- ❌ Complex conflict resolution
- ❌ Not truly scalable writes

**Use case:** High availability for moderate write loads

---

### Multi-Master Replication

```
Master 1  <──>  Master 2
   ↑ ↓            ↑ ↓
   ↓ ↑            ↓ ↑
Master 3  <──>  Master 4
```

**Advantages:**
- ✅ Write to any node
- ✅ Geographic distribution
- ✅ No single point of failure

**Disadvantages:**
- ❌ Complex conflict resolution
- ❌ Eventual consistency
- ❌ Difficult to manage

**Use case:** Global applications, CRDTs

---

### Replication Lag

**Problem:** Slaves are slightly behind master

```
Time 0s: User updates profile on Master
Time 0.1s: Read from Slave → Old data! 😞
Time 0.5s: Replication completes
Time 1s: Read from Slave → New data! ✅
```

**Solutions:**

**1. Read from Master after Write**
```cpp
#include <string>
#include <optional>

void update_user(int user_id, const Data& data) {
    master_db.update(user_id, data);
    
    // Force next read from master for this user
    std::string cache_key = "read_from_master:" + std::to_string(user_id);
    cache.set(cache_key, true, 5);  // ttl=5
}

User get_user(int user_id) {
    std::string cache_key = "read_from_master:" + std::to_string(user_id);
    if (cache.get(cache_key)) {
        return master_db.query(user_id);  // Read from master
    }
    return slave_db.query(user_id);  // Read from slave
}
```

**2. Read Your Writes Consistency**
```cpp
#include <chrono>
#include <thread>
#include <optional>

using namespace std::chrono_literals;

// Track last write timestamp
int64_t update_user(int user_id, const Data& data) {
    int64_t timestamp = master_db.update(user_id, data);
    session["last_write"] = timestamp;
    return timestamp;
}

User get_user(int user_id) {
    auto last_write = session.find("last_write");
    if (last_write != session.end()) {
        // Wait until slave catches up
        while (slave_db.get_replication_timestamp() < last_write->second) {
            std::this_thread::sleep_for(10ms);
        }
    }
    return slave_db.query(user_id);
}
```

**3. Monotonic Reads**
Ensure user always reads from same slave (or ahead in time)

---

## Database Sharding (Horizontal Partitioning)

**Sharding** means splitting data across multiple database servers.

### Why Shard?

**Problem:** Single database can't handle:
- Too much data (100 TB won't fit)
- Too many queries (1M queries/sec)
- Too much storage needed

**Solution:** Split data across multiple databases

---

### Sharding Strategies

#### 1. Range-Based Sharding

**Rule:** Split by value ranges

```
Shard 1: Users with ID 1-1,000,000
Shard 2: Users with ID 1,000,001-2,000,000
Shard 3: Users with ID 2,000,001-3,000,000
```

**Advantages:**
- ✅ Simple to implement
- ✅ Range queries easy (get users 100-200)

**Disadvantages:**
- ❌ Uneven distribution (newer users more active)
- ❌ Hotspots (all new users hit last shard)

**Use case:** Time-series data, logs

---

#### 2. Hash-Based Sharding (Most Common)

**Rule:** Hash the key, use modulo to determine shard

```cpp
#include <functional>

int get_shard(int user_id, int num_shards = 4) {
    std::hash<int> hasher;
    return hasher(user_id) % num_shards;
}

// Examples:
// get_shard(123) → 3  (all data for user 123 on shard 3)
// get_shard(456) → 1  (all data for user 456 on shard 1)
```

```
hash(user_id) % 4:
- Result 0 → Shard 0
- Result 1 → Shard 1
- Result 2 → Shard 2
- Result 3 → Shard 3
```

**Advantages:**
- ✅ Even distribution
- ✅ No hotspots
- ✅ Predictable

**Disadvantages:**
- ❌ Range queries impossible
- ❌ Adding shards requires rehashing everything

**Use case:** Most applications (users, orders, products)

---

#### 3. Consistent Hashing

**Problem with simple hashing:** Adding/removing shards reshuffles ALL data

```
4 shards: hash(user_id) % 4
Add 5th shard: hash(user_id) % 5  ← Most data moves! 😞
```

**Solution:** Consistent hashing - only K/n data moves (K=keys, n=nodes)

**How it works:**
```
Imagine a ring (0-360°):
- Hash servers onto ring: S1=45°, S2=120°, S3=240°
- Hash keys onto ring: User123=75°, User456=200°
- Each key stored on next server clockwise
  
User123 (75°) → S2 (120°)
User456 (200°) → S3 (240°)

Add S4 at 180°:
- Only keys between 120° and 180° move to S4
- Other data stays put! ✅
```

**Advantages:**
- ✅ Minimal data movement when adding/removing shards
- ✅ Even distribution

**Disadvantages:**
- ❌ Complex to implement
- ❌ Need virtual nodes for balance

**Use case:** Distributed caches (Redis cluster), Cassandra

---

#### 4. Geography-Based Sharding

**Rule:** Shard by location

```
US Shard: Users in USA
EU Shard: Users in Europe
Asia Shard: Users in Asia
```

**Advantages:**
- ✅ Data locality (fast access)
- ✅ Regulatory compliance (GDPR)

**Disadvantages:**
- ❌ Uneven load
- ❌ Cross-region queries expensive

**Use case:** Global applications with regional data

---

#### 5. Directory-Based Sharding

**Rule:** Lookup table determines shard

```
Lookup Table:
user_id | shard
--------|------
123     | 0
456     | 1
789     | 2
```

**Advantages:**
- ✅ Flexible (can move users between shards)
- ✅ No need to rehash

**Disadvantages:**
- ❌ Lookup table is bottleneck
- ❌ Lookup table can be huge

**Use case:** When you need flexibility

---

### Challenges with Sharding

#### 1. Cross-Shard Queries

**Problem:** JOIN across shards is expensive/impossible

```sql
-- User on Shard 1, Posts on Shard 2
SELECT users.name, posts.title
FROM users
JOIN posts ON users.id = posts.user_id;  -- Impossible! 😞
```

**Solutions:**
- Denormalize data (duplicate)
- Application-level joins
- Avoid cross-shard queries

---

#### 2. Shard Key Selection

**Bad shard key:**
```cpp
// Uneven! (90% users in USA)
int shard = get_shard_by_country(user_country);
```

**Good shard key:**
```cpp
// Even distribution
std::hash<int> hasher;
int shard = hasher(user_id) % num_shards;
```

**Rules for good shard key:**
- High cardinality (many unique values)
- Even distribution
- Queries usually include shard key

---

#### 3. Resharding

**Problem:** Need to add more shards as data grows

**Process:**
1. Create new shards
2. Migrate data (can take days!)
3. Update application config
4. Remove old shards

**Strategies:**
- Use consistent hashing
- Plan for growth upfront
- Use virtual shards (logical → physical mapping)

---

## Database Partitioning

Similar to sharding, but within a single database instance.

### Horizontal Partitioning (Same as Sharding)

Split rows across multiple tables

```
users_2020 (id, name, created_at)  ← WHERE YEAR(created_at) = 2020
users_2021 (id, name, created_at)  ← WHERE YEAR(created_at) = 2021
users_2022 (id, name, created_at)  ← WHERE YEAR(created_at) = 2022
```

---

### Vertical Partitioning

Split columns into separate tables

**Before:**
```sql
users (id, name, email, password_hash, profile_pic, bio, settings)
```

**After:**
```sql
users (id, name, email, password_hash)           ← Frequently accessed
user_profiles (user_id, profile_pic, bio)        ← Occasionally accessed
user_settings (user_id, settings)                 ← Rarely accessed
```

**Benefits:**
- ✅ Smaller tables = faster queries
- ✅ Separate hot and cold data
- ✅ Better cache utilization

---

## Database Indexing

**Index** is a data structure that improves query speed.

### B-Tree Index (Default)

```
Without index: Scan all 1M rows → 5 seconds
With index:    Tree lookup → 5 milliseconds (1000x faster!)
```

**How it works:**
```
          [50]
         /    \
    [25]        [75]
   /   \       /    \
[10] [40]   [60]  [90]
```

Binary search: O(log n) vs O(n) table scan

**Create index:**
```sql
CREATE INDEX idx_email ON users(email);
CREATE INDEX idx_name_age ON users(name, age);  -- Composite index
```

**When queries use index:**
```sql
-- Uses index
SELECT * FROM users WHERE email = 'alice@example.com';

-- Doesn't use index (function on column)
SELECT * FROM users WHERE LOWER(email) = 'alice@example.com';

-- Uses index (leftmost prefix of composite index)
SELECT * FROM users WHERE name = 'Alice';

-- Doesn't use index (not leftmost)
SELECT * FROM users WHERE age = 30;
```

---

### Hash Index

**Use case:** Exact match queries only

```sql
CREATE INDEX idx_hash_email USING HASH ON users(email);

-- Fast with hash index
SELECT * FROM users WHERE email = 'alice@example.com';

-- Can't use hash index (range query)
SELECT * FROM users WHERE email LIKE 'a%';
```

---

### Full-Text Index

**Use case:** Text search

```sql
CREATE FULLTEXT INDEX idx_fulltext ON posts(title, content);

SELECT * FROM posts 
WHERE MATCH(title, content) AGAINST('system design');
```

---

### Covering Index

**Index includes all columns needed by query**

```sql
-- Index: (user_id, created_at, amount)
CREATE INDEX idx_covering ON orders(user_id, created_at, amount);

-- This query reads ONLY from index (no table access!)
SELECT created_at, amount 
FROM orders 
WHERE user_id = 123;
```

**Benefits:**
- ✅ Extremely fast (no table lookup)

---

### Index Overhead

**Trade-offs:**

**Benefits:**
- ✅ Faster reads

**Costs:**
- ❌ Slower writes (must update index)
- ❌ More storage space
- ❌ Maintenance overhead

**Rule of thumb:** Index columns used in WHERE, JOIN, ORDER BY

**Don't index:**
- Rarely queried columns
- Low cardinality (e.g., boolean)
- Very long strings

---

## Denormalization

**Normalization:** Remove redundancy

```sql
-- Normalized
users (id, name)
posts (id, user_id, title)

-- Query (requires JOIN)
SELECT posts.title, users.name
FROM posts
JOIN users ON posts.user_id = users.id;
```

**Denormalization:** Add redundancy for performance

```sql
-- Denormalized (includes user name)
posts (id, user_id, user_name, title)

-- Query (no JOIN needed!)
SELECT title, user_name FROM posts;
```

**When to denormalize:**
- Read-heavy workloads
- Expensive JOINs
- Acceptable to have stale data

**Challenges:**
- Data duplication
- Update anomalies (must update multiple places)

---

## Database Scaling Patterns

### 1. Read Replicas
```
Master → Slave1, Slave2, Slave3
Writes: Master
Reads: All slaves (load balanced)
```

**When:** Read:Write ratio > 10:1

---

### 2. Write Sharding
```
Write to different shards based on shard key
Shard 1: Users A-M
Shard 2: Users N-Z
```

**When:** Write throughput is bottleneck

---

### 3. CQRS (Command Query Responsibility Segregation)

```
Write Model (PostgreSQL) → Optimized for writes
        ↓ (async sync)
Read Model (Elasticsearch) → Optimized for reads/search
```

**When:** Very different read and write patterns

---

### 4. Event Sourcing

**Instead of storing current state, store all events**

```sql
-- Traditional (current state)
users (id, balance)
id=1, balance=100

-- Event sourcing (all events)
events (id, type, amount)
id=1, type=deposit, amount=100
id=2, type=withdraw, amount=20
id=3, type=deposit, amount=50

Current balance = sum of events = 130
```

**Benefits:**
- Complete audit trail
- Can replay events
- Time travel queries

**Use case:** Financial systems, auditing

---

## Database Performance Monitoring

### Key Metrics

**1. Query Performance**
```sql
-- PostgreSQL: Slow query log
SELECT query, calls, total_time, mean_time
FROM pg_stat_statements
ORDER BY mean_time DESC
LIMIT 10;
```

**2. Index Usage**
```sql
-- PostgreSQL: Unused indexes
SELECT schemaname, tablename, indexname, idx_scan
FROM pg_stat_user_indexes
WHERE idx_scan = 0;
```

**3. Lock Contention**
```sql
-- PostgreSQL: Current locks
SELECT * FROM pg_locks;
```

**4. Connection Pool**
```
Active connections / Max connections
> 80% → Need more capacity
```

**5. Replication Lag**
```sql
-- Seconds behind master
SELECT EXTRACT(EPOCH FROM (now() - pg_last_xact_replay_timestamp()));
```

---

### Tools

- **pgAdmin** - PostgreSQL GUI
- **MySQL Workbench** - MySQL GUI
- **DataGrip** - Multi-DB IDE
- **Datadog** - Monitoring
- **New Relic** - APM with DB monitoring
- **Prometheus + Grafana** - Open source monitoring

---

## Transactions and ACID

### ACID Properties

**A - Atomicity**
```sql
BEGIN TRANSACTION;
UPDATE accounts SET balance = balance - 100 WHERE id = 1;
UPDATE accounts SET balance = balance + 100 WHERE id = 2;
COMMIT;  -- Both succeed or both fail
```

**C - Consistency**
```sql
-- Database enforces rules
ALTER TABLE users ADD CONSTRAINT check_age CHECK (age >= 0);
```

**I - Isolation**
```sql
-- Transaction 1 doesn't see uncommitted changes from Transaction 2
SET TRANSACTION ISOLATION LEVEL READ COMMITTED;
```

**D - Durability**
```sql
-- Once committed, data persists even if power fails
COMMIT;  -- Written to disk
```

---

### Isolation Levels

**1. Read Uncommitted** (Dirty reads possible)
```
T1: UPDATE users SET balance = 100 WHERE id = 1;  (not committed)
T2: SELECT balance FROM users WHERE id = 1;  → Sees 100 😞
T1: ROLLBACK;  ← T2 saw data that never existed!
```

**2. Read Committed** (Default in PostgreSQL)
```
T1: UPDATE users SET balance = 100 WHERE id = 1;  (not committed)
T2: SELECT balance FROM users WHERE id = 1;  → Sees old value ✅
T1: COMMIT;
T2: SELECT balance FROM users WHERE id = 1;  → Now sees 100
```

**3. Repeatable Read**
```
T1: SELECT balance FROM users WHERE id = 1;  → 50
T2: UPDATE users SET balance = 100 WHERE id = 1; COMMIT;
T1: SELECT balance FROM users WHERE id = 1;  → Still 50 ✅
```

**4. Serializable** (Strongest)
```
Transactions execute as if serial (one after another)
Safest but slowest
```

---

## Practical Example: E-commerce Inventory

### Challenge: Prevent overselling

**Bad (Race condition):**
```cpp
// Two requests at same time
int stock = db.query("SELECT stock FROM products WHERE id = 1");  // Returns 1
if (stock > 0) {
    db.execute("UPDATE products SET stock = stock - 1 WHERE id = 1");
}
// Both succeed! Sold 2 items when only 1 in stock 😞
```

**Good (Atomic update):**
```cpp
auto result = db.execute(R"(
    UPDATE products 
    SET stock = stock - 1 
    WHERE id = 1 AND stock > 0
)");

if (result.rows_affected == 0) {
    return "Out of stock";
}
// Atomic! Only one succeeds ✅
```

**Better (Pessimistic locking):**
```cpp
db.execute("BEGIN TRANSACTION");

auto product = db.query("SELECT stock FROM products WHERE id = 1 FOR UPDATE");

if (product.stock > 0) {
    db.execute("UPDATE products SET stock = stock - 1 WHERE id = 1");
    db.execute("COMMIT");
} else {
    db.execute("ROLLBACK");
}
```

---

## Key Takeaways

✅ Replication provides HA and read scaling (master-slave most common)
✅ Sharding splits data across servers for horizontal scaling
✅ Consistent hashing minimizes data movement when resharding
✅ Indexes dramatically speed up queries (1000x+)
✅ Denormalization trades consistency for performance
✅ Monitor slow queries and optimize them
✅ Choose right isolation level for your needs
✅ Use transactions for critical operations

## Next Steps

Continue to **07_Message_Queues.md** to learn about asynchronous processing!
