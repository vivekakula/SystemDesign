# Chapter 11: CAP Theorem

## What is CAP Theorem?

**CAP Theorem** states that in a distributed system, you can only guarantee **TWO out of THREE** properties:

- **C**onsistency - All nodes see the same data at the same time
- **A**vailability - Every request gets a response (success or failure)
- **P**artition Tolerance - System continues working despite network failures

```
        C (Consistency)
           /\
          /  \
         /    \
        /  ??  \
       /        \
      /          \
     /______________\
    A              P
(Availability)  (Partition Tolerance)

Pick any TWO
```

---

## The Three Properties Explained

### C - Consistency

**Definition:** All nodes return the same data at the same time

**Example:**
```
User updates profile picture on Node 1
→ Immediately visible on Node 2 and Node 3
→ No stale data anywhere
```

**Visual:**
```
Time 0: Write to Node 1 (balance = $100)
Time 1: Read from Node 2 → $100 ✅ (consistent)
Time 2: Read from Node 3 → $100 ✅ (consistent)
```

**Strong consistency:** All reads see latest write
**Eventual consistency:** Reads might see old data temporarily

---

### A - Availability

**Definition:** Every request receives a response (not error), even if some nodes are down

**Example:**
```
Node 1 is down
→ Request goes to Node 2
→ Returns data (maybe stale, but responds!)
→ System is available ✅
```

**Visual:**
```
5 nodes: N1, N2, N3, N4, N5
N1 crashes → User can still access via N2-N5
System remains available ✅
```

---

### P - Partition Tolerance

**Definition:** System continues functioning when network splits (network partition)

**Example:**
```
Network issue splits cluster:
Data Center 1: N1, N2 (can't talk to DC2)
Data Center 2: N3, N4 (can't talk to DC1)

System continues operating ✅
```

**Visual:**
```
       [N1 N2]  ╳╳╳  [N3 N4]
        DC 1    (network    DC 2
                 partition)

Both sides keep working (partition tolerance)
```

**Note:** In real distributed systems, network failures WILL happen, so partition tolerance is mandatory.

---

## The Choice: CA, CP, or AP?

Since partitions will occur, you really choose between:
- **CP:** Consistency + Partition Tolerance (sacrifice Availability)
- **AP:** Availability + Partition Tolerance (sacrifice Consistency)

**CA systems don't exist in distributed systems** (partitions happen!)

---

## CP Systems (Consistency + Partition Tolerance)

**When partition occurs:** Block reads/writes to maintain consistency

### Example: Banking System

```
Scenario: Network partition between Data Centers

Data Center 1 (has master) → Accepts writes ✅
Data Center 2 (replica) → Rejects writes ❌
→ Ensures no conflicting writes
→ Data stays consistent ✅
→ Some users can't access (availability sacrificed) ❌
```

**Visual:**
```
User A writes to DC1: balance = $100 ✅
Network partition occurs ╳╳╳
User B reads from DC2: ERROR "Service unavailable" ❌
(Better than showing wrong balance!)
```

---

### CP Databases

**1. MongoDB (with majority write concern)**
```cpp
#include <mongocxx/client.hpp>
#include <bsoncxx/builder/stream/document.hpp>

using bsoncxx::builder::stream::document;
using bsoncxx::builder::stream::finalize;

// Requires majority of nodes to confirm write
mongocxx::client client{mongocxx::uri{}};
auto collection = client["mydb"]["mycollection"];

mongocxx::options::insert insert_opts;
mongocxx::write_concern wc;
wc.acknowledge_level(mongocxx::write_concern::level::k_majority);
insert_opts.write_concern(wc);

auto doc = document{} << "user_id" << 123 
                      << "balance" << 100 
                      << finalize;
                      
collection.insert_one(doc.view(), insert_opts);
// If partition → write fails rather than risk inconsistency
```

**2. HBase**
```
Strong consistency for row-level operations
Partition → Some regions unavailable
```

**3. Redis (single master)**
```
Master-replica setup
Partition → Replicas can't serve writes
Consistency maintained
```

**4. Consul, Zookeeper**
```
Used for distributed coordination
Must maintain consistency (e.g., leader election)
Partition → Some nodes unavailable
```

---

### When to Choose CP

✅ **Financial transactions** - Wrong balance unacceptable
✅ **Inventory management** - Overselling is worse than "out of stock" error
✅ **Booking systems** - Double booking is unacceptable
✅ **Distributed locks** - Two processes can't hold same lock
✅ **Configuration management** - All servers must see same config

**Trade-off:** Some requests fail during network issues (acceptable for critical data)

---

## AP Systems (Availability + Partition Tolerance)

**When partition occurs:** Accept reads/writes on all nodes, resolve conflicts later

### Example: Social Media

```
Scenario: Network partition between Data Centers

Data Center 1 → Accepts likes ✅
Data Center 2 → Accepts likes ✅
→ Both keep working (available) ✅
→ Like counts might differ temporarily ❌
→ Eventually sync and resolve (eventual consistency)
```

**Visual:**
```
User A (DC1) likes post → Counter = 100
Network partition ╳╳╳
User B (DC2) likes post → Counter = 95 (stale)
Both writes accepted ✅
Later sync: Counter = 101 (merged) ✅
```

---

### AP Databases

**1. Cassandra**
```sql
-- Always available, even during partitions
-- Uses tunable consistency
SELECT * FROM users WHERE id = 123;
-- Returns data even if some nodes down
-- Might be slightly stale
```

**2. DynamoDB**
```cpp
#include <aws/dynamodb/DynamoDBClient.h>
#include <aws/dynamodb/model/GetItemRequest.h>

Aws::DynamoDB::DynamoDBClient client;

// Eventually consistent reads (default)
Aws::DynamoDB::Model::GetItemRequest request;
request.SetTableName("MyTable");
request.AddKey("user_id", Aws::DynamoDB::Model::AttributeValue().SetN("123"));

auto outcome = client.GetItem(request);
// Always returns data (might be slightly old)

// Strongly consistent reads (optional)
Aws::DynamoDB::Model::GetItemRequest strong_request;
strong_request.SetTableName("MyTable");
strong_request.AddKey("user_id", Aws::DynamoDB::Model::AttributeValue().SetN("123"));
strong_request.SetConsistentRead(true);  // Might fail during partition

auto strong_outcome = client.GetItem(strong_request);
```

**3. Couchbase**
```
Designed for high availability
Automatic conflict resolution
Cross-datacenter replication
```

**4. Riak**
```
Focus on availability
Tunable consistency (per request)
Vector clocks for conflict resolution
```

---

### When to Choose AP

✅ **Social media feeds** - Stale like count okay
✅ **Analytics dashboards** - Approximate numbers acceptable
✅ **Shopping cart** - Availability more important than exact count
✅ **Content delivery** - Slightly old article okay
✅ **Caching** - Stale cache better than no cache

**Trade-off:** Temporary inconsistencies (acceptable for non-critical data)

---

## Real-World Examples

### Banking (CP System)

```
Transfer $100 from Account A to Account B

Without Consistency:
Node 1: Deduct $100 from A ✅
Network partition ╳╳╳
Node 2: Add $100 to B ✅
Node 1 crashes before sync
→ $100 LOST! 💥 Unacceptable!

With CP (Consistency + Partition tolerance):
Node 1: Deduct $100 from A
Network partition ╳╳╳
→ ABORT transaction ❌
→ Money safe ✅
→ User sees error (acceptable)
```

**Implementation:**
```cpp
#include <stdexcept>

class PartitionError : public std::runtime_error {
public:
    PartitionError(const std::string& msg) : std::runtime_error(msg) {}
};

class ServiceUnavailable : public std::runtime_error {
public:
    ServiceUnavailable(const std::string& msg) : std::runtime_error(msg) {}
};

void transfer_money(int from_account, int to_account, double amount) {
    auto transaction = begin_transaction();
    
    try {
        // Require all nodes to confirm (consistency)
        deduct(from_account, amount, Consistency::STRONG);
        add(to_account, amount, Consistency::STRONG);
        commit(transaction);
    } catch (const PartitionError& e) {
        rollback(transaction);
        throw ServiceUnavailable("Please try again later");
    }
}
```

---

### Social Media (AP System)

```
User likes a post

Without Availability:
Node 1 available ✅
Network partition ╳╳╳
Node 2 unavailable
→ User sees error ❌ Bad UX!

With AP (Availability + Partition tolerance):
Node 1: Record like ✅
Network partition ╳╳╳
Node 2: Record like ✅ (independent)
→ Both work! ✅
→ Sync later (eventual consistency)
→ Like count might differ briefly (acceptable)
```

**Implementation:**
```cpp
#include <nlohmann/json.hpp>
#include <thread>
#include <future>

using json = nlohmann::json;

json like_post(int user_id, int post_id) {
    // Write to local node (always available)
    local_node.increment_likes(post_id);
    
    // Async replication to other nodes
    std::async(std::launch::async, [post_id]() {
        replicate_async(other_nodes, post_id, 1);
    });
    
    return json{{"status", "success"}};  // Always succeeds!
}
```

---

## Consistency Models

### 1. Strong Consistency (CP)

**Guarantee:** Read always returns latest write

```
Time 0: Write X = 1
Time 1: Read X → 1 ✅ (always latest)
Time 2: Write X = 2
Time 3: Read X → 2 ✅ (always latest)
```

**Implementation:** Distributed locks, quorum writes, synchronous replication

**Examples:** Relational databases, MongoDB (w=majority), HBase

---

### 2. Eventual Consistency (AP)

**Guarantee:** If no new writes, eventually all reads return same value

```
Time 0: Write X = 1 (on Node 1)
Time 1: Read X from Node 2 → 0 (stale) ❌
Time 2: Replication completes
Time 3: Read X from Node 2 → 1 ✅ (consistent)
```

**Time to consistency:** Milliseconds to seconds

**Examples:** Cassandra, DynamoDB, DNS, Riak

---

### 3. Causal Consistency

**Guarantee:** Causally related operations seen in order

```
User A: Posts "Going to beach"
User B: Comments "Have fun!" (caused by post)

All users see:
1. Post appears first ✅
2. Comment appears second ✅

Never:
1. Comment appears first ❌
2. Post appears second ❌
```

---

### 4. Read-Your-Writes Consistency

**Guarantee:** User sees their own writes immediately

```
User updates profile picture
→ Immediately sees new picture ✅

Other users might see old picture temporarily (eventual consistency)
```

**Implementation:**
```cpp
#include <chrono>
#include <optional>

using namespace std::chrono_literals;

void update_profile(int user_id, const ProfileData& data) {
    // Write to master
    master.update(user_id, data);
    
    // Tag user's session to read from master
    session.set("read_from_master", true, 60s);  // ttl=60
}

Profile get_profile(int user_id) {
    if (session.get("read_from_master").value_or(false)) {
        return master.query(user_id);  // Own writes visible
    } else {
        return replica.query(user_id);  // Eventually consistent
    }
}
```

---

### 5. Monotonic Reads

**Guarantee:** If user reads X = 1, subsequent reads won't return X = 0

```
Time 1: Read X → 1
Time 2: Read X → 2 ✅ (forward progress)
Time 3: Read X → 2 ✅ (same is ok)
Time 4: Read X → 1 ❌ (going backward not allowed!)
```

**Implementation:** Sticky sessions (same user → same replica)

---

## Quorum-Based Systems

**Balance between CP and AP** using tunable consistency

### Read/Write Quorum

```
N = Total nodes (e.g., 5)
W = Write quorum (e.g., 3 nodes must confirm)
R = Read quorum (e.g., 3 nodes must respond)

If R + W > N → Strong consistency
```

**Example configurations:**

**1. Strong Consistency (CP-like)**
```
N = 5, R = 3, W = 3
R + W = 6 > 5 → Guaranteed to overlap ✅
Always read latest write
```

**2. Eventual Consistency (AP-like)**
```
N = 5, R = 1, W = 1
R + W = 2 < 5 → No overlap guarantee
Fast but might read stale data
```

**3. Balanced**
```
N = 5, R = 2, W = 3
Reasonable consistency and performance
```

---

### Cassandra Example

```sql
-- Strong consistency
SELECT * FROM users WHERE id = 123
  USING CONSISTENCY QUORUM;  -- Read from majority

INSERT INTO users (id, name) VALUES (123, 'Alice')
  USING CONSISTENCY QUORUM;  -- Write to majority

-- High availability
SELECT * FROM users WHERE id = 123
  USING CONSISTENCY ONE;  -- Read from any node

INSERT INTO users (id, name) VALUES (123, 'Alice')
  USING CONSISTENCY ONE;  -- Write to one node
```

---

## Conflict Resolution Strategies

### 1. Last Write Wins (LWW)

**Rule:** Most recent timestamp wins

```
Node 1: Write X = 1 at T1
Node 2: Write X = 2 at T2 (T2 > T1)
Resolution: X = 2 ✅
```

**Problem:** Clock skew can cause issues

---

### 2. Version Vectors (Vector Clocks)

**Track causality:**

```
User A updates profile:
Version: {Node1: 1, Node2: 0, Node3: 0}

User B updates profile (concurrent):
Version: {Node1: 0, Node2: 1, Node3: 0}

Conflict detected → Application decides resolution
```

---

### 3. CRDTs (Conflict-Free Replicated Data Types)

**Mathematically proven to converge**

```
Counter CRDT (grow-only):
Node 1: increment(5) → 5
Node 2: increment(3) → 3
Merge: 5 + 3 = 8 ✅ (deterministic)
```

**Examples:**
- G-Counter (grow-only counter)
- PN-Counter (positive-negative counter)
- G-Set (grow-only set)
- OR-Set (observed-remove set)

---

### 4. Application-Level Resolution

**Let application decide:**

```python
def merge_profiles(profile1, profile2):
    return {
        'name': profile2['name'],  # Take latest name
        'email': profile1['email'],  # Keep original email
        'friends': set(profile1['friends']) | set(profile2['friends'])  # Union
    }
```

---

## Network Partitions in Practice

### Partition Scenarios

**1. Data Center Isolation**
```
AWS US-East ╳╳╳ AWS EU-West
Can't communicate but both operational
```

**2. Node Isolation**
```
Node 1, 2, 3 → Working
Node 4 → Isolated (network issue)
```

**3. Split Brain**
```
Cluster splits into two halves
Both think they're primary → Disaster!
```

---

### Handling Partitions

**Split-Brain Prevention (Quorum)**

```
5-node cluster splits:
Group A: 3 nodes → Has majority ✅ Continues operating
Group B: 2 nodes → No majority ❌ Stops accepting writes

When network heals:
Group B syncs from Group A
```

---

## CAP Theorem Misconceptions

### Myth 1: "You must choose two"

**Reality:** You choose what happens DURING partition
- Normal operation: Both C and A possible
- During partition: Choose C or A

---

### Myth 2: "NoSQL = AP, SQL = CP"

**Reality:** 
- MongoDB: Can be CP or AP (tunable)
- Cassandra: Can be CP or AP (tunable)
- PostgreSQL: Can have eventual consistency (logical replication)

---

### Myth 3: "AP means inconsistent"

**Reality:** AP means **eventually consistent**
- Inconsistency window: Milliseconds to seconds
- Most of the time: Consistent!
- Only during partition: Temporary inconsistency

---

## Practical Guidelines

### Choose CP When:

✅ **Data correctness critical**
```
- Financial transactions
- Inventory (no overselling)
- Bookings (no double booking)
- Passwords, security tokens
```

✅ **Can tolerate downtime**
```
Better to show error than wrong data
```

---

### Choose AP When:

✅ **Availability critical**
```
- Social media feeds
- Recommendations
- Analytics
- Caching
- Shopping cart
```

✅ **Can tolerate temporary inconsistency**
```
Stale data better than no data
```

---

### Hybrid Approach

**Different consistency for different data:**

```
User Service:
- Profile data: AP (eventual consistency ok)
- Password: CP (strong consistency required)

E-commerce:
- Product catalog: AP (stale price ok for 1 second)
- Inventory: CP (no overselling!)
- Shopping cart: AP (availability important)
- Payment: CP (consistency critical)
```

---

## Real-World System Examples

### Amazon DynamoDB (AP)

**Design:**
```
Always available (AP)
Eventual consistency by default
Optional strong consistency per request
```

**Use case:**
```
Shopping cart: Must be available
Slight staleness acceptable
```

---

### Google Spanner (CP with high availability)

**Design:**
```
Strong consistency (CP)
Global distribution
Atomic clocks for ordering
```

**Use case:**
```
AdWords billing: Must be accurate
High availability through redundancy
```

---

### Cassandra (Tunable)

**Design:**
```
Tunable consistency per operation
QUORUM: Strong consistency
ONE: High availability
```

**Use case:**
```
Flexible: Choose per query
```

---

### MongoDB (Tunable)

**Design:**
```
w=majority: Strong consistency (CP)
w=1: High availability (AP)
readConcern levels for reads
```

---

## PACELC Theorem (Extended CAP)

**Even without partition, latency vs consistency trade-off exists:**

```
PAC: If Partition, choose Availability or Consistency
ELC: Else (no partition), choose Latency or Consistency

PACELC
```

**Examples:**

**PA/EL:** DynamoDB - Partition: Available, Else: Low Latency
**PC/EC:** HBase - Partition: Consistent, Else: Consistent
**PA/EC:** Cassandra - Partition: Available, Else: Consistent (configurable)

---

## Monitoring Consistency

### Metrics to Track

**1. Replication Lag**
```
How far behind are replicas?
< 100ms: Good
> 1s: Investigate
```

**2. Conflict Rate**
```
How often do conflicts occur?
High rate → Consider CP system
```

**3. Partition Frequency**
```
How often do partitions happen?
Rare: Can tolerate
Frequent: Need robust handling
```

**4. Availability**
```
% of requests successful
Target: 99.9% (CP) or 99.99% (AP)
```

---

## Key Takeaways

✅ CAP: Consistency, Availability, Partition Tolerance - pick 2
✅ In practice: Partition tolerance required → Choose C or A
✅ CP: Banking, inventory, bookings (consistency critical)
✅ AP: Social media, caching, recommendations (availability critical)
✅ Eventual consistency: Temporary inconsistency, converges eventually
✅ Quorum systems: Tunable consistency (Cassandra, DynamoDB)
✅ Different data needs different consistency levels
✅ Monitor replication lag and availability

## Next Steps

Continue to **12_Consistency_Patterns.md** for deeper dive into consistency!
