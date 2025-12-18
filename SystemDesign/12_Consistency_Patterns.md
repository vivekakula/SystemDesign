# Chapter 12: Consistency Patterns

## What is Consistency?

**Consistency** determines when and how changes made to data become visible to other users/processes.

**Simple example:**
```
User A updates status: "On vacation"
User B reads status: When do they see the new status?
```

---

## Strong Consistency

**Definition:** Read always returns the most recent write

**Guarantee:** After write completes, ALL subsequent reads see that write

### Example

```
Time T0: Write X = 5 (completes)
Time T1: Read X → 5 ✅ (always!)
Time T2: Write X = 10 (completes)
Time T3: Read X → 10 ✅ (always!)
Time T4: Read X → 10 ✅ (never returns old value)
```

---

### Implementation: Synchronous Replication

```python
def write_with_strong_consistency(key, value):
    # Write to primary
    primary.write(key, value)
    
    # Wait for ALL replicas to confirm
    for replica in replicas:
        replica.write(key, value)  # Blocks until complete
        
    return "Success"  # Only after all replicas updated
```

**Visual:**
```
Client → Primary → Replica 1 (wait ⏳)
               → Replica 2 (wait ⏳)
               → Replica 3 (wait ⏳)
All ACK → Return success ✅
```

---

### Pros & Cons

**Pros:**
- ✅ Simple mental model (always latest)
- ✅ No data conflicts
- ✅ Safe for critical data

**Cons:**
- ❌ Slower writes (wait for all replicas)
- ❌ Lower availability (if replica down, write fails)
- ❌ Higher latency

---

### When to Use

✅ **Financial transactions** - Balance must be accurate
✅ **Inventory systems** - Prevent overselling
✅ **User authentication** - Password changes immediate
✅ **Configuration** - All servers see same config

---

### Databases with Strong Consistency

- **PostgreSQL** (synchronous replication)
- **MySQL** (semi-synchronous replication)
- **MongoDB** (w=majority, readConcern=linearizable)
- **Google Spanner**
- **etcd, Consul** (for coordination)

---

## Eventual Consistency

**Definition:** If no new writes, eventually all reads return same value

**Guarantee:** Changes propagate asynchronously; temporary inconsistency okay

### Example

```
Time T0: Write X = 5 (on Node 1)
Time T1: Read from Node 1 → 5 ✅
Time T2: Read from Node 2 → 0 ❌ (not synced yet)
Time T3: Replication completes
Time T4: Read from Node 2 → 5 ✅ (now consistent)
```

---

### Implementation: Asynchronous Replication

```python
def write_with_eventual_consistency(key, value):
    # Write to primary
    primary.write(key, value)
    
    # Queue replication (don't wait)
    replication_queue.push({
        'key': key,
        'value': value,
        'replicas': replicas
    })
    
    return "Success"  # Return immediately!

# Background worker
async def replicate():
    while True:
        task = replication_queue.pop()
        for replica in task['replicas']:
            replica.write(task['key'], task['value'])
```

**Visual:**
```
Client → Primary → Return success ✅ (immediate)
               ↓
         Queue (async)
               ↓
         Replica 1, 2, 3 (later)
```

---

### Convergence Time

**How long until consistent?**

```
Typical: 10ms - 1000ms
Depends on:
- Network latency
- Replication lag
- System load
```

---

### Pros & Cons

**Pros:**
- ✅ Fast writes (no waiting)
- ✅ High availability (works even if replicas down)
- ✅ Lower latency
- ✅ Scales better

**Cons:**
- ❌ Temporary inconsistency
- ❌ Complex to reason about
- ❌ Possible conflicts

---

### When to Use

✅ **Social media** - Like count can be approximate
✅ **Product catalogs** - Price update can take few seconds
✅ **DNS** - Changes propagate globally (TTL-based)
✅ **Caching** - Stale cache acceptable
✅ **Analytics** - Approximate numbers okay

---

### Databases with Eventual Consistency

- **DynamoDB** (default mode)
- **Cassandra** (consistency=ONE)
- **Riak**
- **CouchDB**
- **Redis** (with replication)

---

## Read-Your-Writes Consistency

**Definition:** User sees their own writes immediately, but not necessarily others'

**Guarantee:** If user writes, their subsequent reads see that write

### Example

```
Alice writes: status = "On vacation"
Alice reads: status → "On vacation" ✅ (sees own write)

Bob reads: status → "At work" ❌ (hasn't propagated yet)
Bob reads (later): status → "On vacation" ✅ (eventually consistent)
```

---

### Implementation

```python
def write_data(user_id, key, value):
    # Write to master
    master.write(key, value, timestamp=now())
    
    # Tag user session with write timestamp
    redis.set(f"last_write:{user_id}", now(), ex=60)
    
    return "Success"

def read_data(user_id, key):
    last_write = redis.get(f"last_write:{user_id}")
    
    if last_write:
        # User wrote recently → read from master
        return master.read(key)
    else:
        # User hasn't written → read from replica (faster)
        return replica.read(key)
```

**Alternative: Session stickiness**
```python
# Route user's requests to same replica
def get_replica(user_id):
    replica_id = hash(user_id) % num_replicas
    return replicas[replica_id]
```

---

### Use Cases

✅ **User profiles** - See own updates immediately
✅ **Post creation** - Author sees post right away
✅ **Settings** - User sees own preference changes

---

## Monotonic Reads

**Definition:** If user reads X = 5, subsequent reads never return X < 5

**Guarantee:** No "going backward in time"

### Example

```
Time T1: Read X → 5 ✅
Time T2: Read X → 7 ✅ (forward progress)
Time T3: Read X → 7 ✅ (same is okay)
Time T4: Read X → 3 ❌ (backward - NOT ALLOWED!)
```

---

### Implementation

```python
# Sticky sessions - same user → same replica
def get_replica_for_user(user_id):
    # Hash user to specific replica
    replica_id = consistent_hash(user_id) % num_replicas
    return replicas[replica_id]

# Or track last read version
def read_data(user_id, key):
    last_version = redis.get(f"last_version:{user_id}")
    
    # Ensure we read at least this version
    data, version = replica.read_at_least(key, min_version=last_version)
    
    # Update last seen version
    redis.set(f"last_version:{user_id}", version)
    
    return data
```

---

### Use Cases

✅ **Conversation threads** - Messages appear in order
✅ **News feeds** - Don't see then un-see posts
✅ **Transaction history** - No disappearing transactions

---

## Monotonic Writes

**Definition:** Writes from same user are applied in order

**Guarantee:** If user writes X then Y, all replicas see X before Y

### Example

```
User writes: status = "Going to lunch"
User writes: status = "Back from lunch"

All replicas see:
1. "Going to lunch" ✅
2. "Back from lunch" ✅

Never:
1. "Back from lunch" ❌
2. "Going to lunch" ❌
```

---

### Implementation

```python
def write_data(user_id, key, value):
    # Get sequence number for this user
    seq = redis.incr(f"write_seq:{user_id}")
    
    # Write with sequence number
    master.write(key, value, sequence=seq, user_id=user_id)
    
    # Replicas apply writes in sequence order
    replicate_with_sequence(key, value, seq, user_id)
```

---

## Causal Consistency

**Definition:** Causally related operations seen in same order by everyone

**Guarantee:** If A causes B, everyone sees A before B

### Example

```
Alice: Posts "Going to beach" (Event A)
Bob: Sees post, replies "Have fun!" (Event B - caused by A)

All users see:
1. Post appears ✅
2. Reply appears ✅

Never:
1. Reply appears ❌ (without post)
2. Post appears later
```

---

### Implementation: Vector Clocks

```python
class VectorClock:
    def __init__(self, node_id, num_nodes):
        self.node_id = node_id
        self.clock = [0] * num_nodes
    
    def increment(self):
        self.clock[self.node_id] += 1
    
    def update(self, other_clock):
        for i in range(len(self.clock)):
            self.clock[i] = max(self.clock[i], other_clock[i])
    
    def happens_before(self, other):
        # Check if this clock happened before other
        return (all(self.clock[i] <= other.clock[i] for i in range(len(self.clock))) 
                and any(self.clock[i] < other.clock[i] for i in range(len(self.clock))))

# Usage
node1_clock = VectorClock(node_id=0, num_nodes=3)
node1_clock.increment()  # [1, 0, 0]

node2_clock = VectorClock(node_id=1, num_nodes=3)
node2_clock.update(node1_clock.clock)  # [1, 0, 0]
node2_clock.increment()  # [1, 1, 0] - causally after node1

if node1_clock.happens_before(node2_clock):
    print("Node2 event happened after Node1")
```

---

### Use Cases

✅ **Comment threads** - See post before reply
✅ **Collaborative editing** - See edits in logical order
✅ **Chat apps** - Message order preserved

---

## Session Consistency

**Definition:** Within a session, reads are consistent with writes

**Guarantee:** For duration of session:
- Read-your-writes
- Monotonic reads
- Monotonic writes

### Implementation

```python
class Session:
    def __init__(self, session_id):
        self.session_id = session_id
        self.replica = self.select_replica()  # Sticky
        self.last_write_version = 0
    
    def write(self, key, value):
        version = self.replica.write(key, value)
        self.last_write_version = max(self.last_write_version, version)
        return version
    
    def read(self, key):
        # Read at least last written version
        return self.replica.read_at_version(key, self.last_write_version)
```

---

## Linearizability (Strict Consistency)

**Definition:** Operations appear instantaneous; total order exists

**Guarantee:** Strongest consistency - as if single copy of data exists

### Example

```
Linearizable:
T1: Write X = 1 (completes at T1)
T2: Write X = 2 (completes at T2)
T3: Read X → 2 ✅ (after T2)
T4: Read X → 2 ✅ (never returns 1 after seeing 2)

Real-time order preserved
```

---

### Implementation

```python
# Requires distributed consensus (Paxos, Raft)
def linearizable_write(key, value):
    # Propose value to consensus group
    proposal_id = generate_unique_id()
    
    # Phase 1: Prepare (get promise from majority)
    promises = []
    for node in majority_of_nodes():
        promise = node.prepare(proposal_id)
        promises.append(promise)
    
    # Phase 2: Accept (get acceptance from majority)
    acceptances = []
    for node in majority_of_nodes():
        acceptance = node.accept(proposal_id, value)
        acceptances.append(acceptance)
    
    # Committed!
    return "Success"
```

---

### Use Cases

✅ **Distributed locks** - Only one process holds lock
✅ **Leader election** - Only one leader at a time
✅ **Strongly consistent databases** - Google Spanner

---

## Quorum Consistency

**Definition:** Read/write from majority of nodes ensures consistency

**Formula:**
```
N = Total replicas
R = Read quorum
W = Write quorum

If R + W > N → Guaranteed consistency
```

### Examples

**Strong consistency:**
```
N = 5 replicas
R = 3 (read from 3)
W = 3 (write to 3)
R + W = 6 > 5 ✅ Guaranteed overlap
```

**Eventual consistency:**
```
N = 5 replicas
R = 1 (read from 1)
W = 1 (write to 1)
R + W = 2 < 5 ❌ No guarantee
```

---

### Implementation (Cassandra)

```sql
-- Write with quorum
INSERT INTO users (id, name) VALUES (123, 'Alice')
  USING CONSISTENCY QUORUM;
-- Waits for 3/5 nodes to acknowledge

-- Read with quorum
SELECT * FROM users WHERE id = 123
  USING CONSISTENCY QUORUM;
-- Reads from 3/5 nodes, returns latest version

-- Fast write (eventual consistency)
INSERT INTO users (id, name) VALUES (123, 'Alice')
  USING CONSISTENCY ONE;
-- Returns immediately after 1 node

-- Fast read
SELECT * FROM users WHERE id = 123
  USING CONSISTENCY ONE;
-- Reads from 1 node (might be stale)
```

---

## Conflict Resolution

### 1. Last Write Wins (LWW)

**Rule:** Most recent timestamp wins

```python
def merge_with_lww(value1, value2):
    if value1.timestamp > value2.timestamp:
        return value1
    else:
        return value2

# Example
value1 = {'name': 'Alice', 'timestamp': 1000}
value2 = {'name': 'Bob', 'timestamp': 1001}
result = merge_with_lww(value1, value2)
# Result: {'name': 'Bob', 'timestamp': 1001}
```

**Problem:** Clock skew can cause issues

---

### 2. Version Vectors

**Track causality:**

```python
class VersionVector:
    def __init__(self):
        self.vector = {}
    
    def increment(self, node_id):
        self.vector[node_id] = self.vector.get(node_id, 0) + 1
    
    def merge(self, other):
        merged = VersionVector()
        all_nodes = set(self.vector.keys()) | set(other.vector.keys())
        
        for node in all_nodes:
            merged.vector[node] = max(
                self.vector.get(node, 0),
                other.vector.get(node, 0)
            )
        return merged
    
    def is_concurrent(self, other):
        # Neither causally before other = concurrent
        return not (self.happens_before(other) or other.happens_before(self))

# Example
v1 = VersionVector()
v1.increment('node1')  # {node1: 1}

v2 = VersionVector()
v2.increment('node2')  # {node2: 1}

if v1.is_concurrent(v2):
    print("Conflict! Need to resolve")
```

---

### 3. CRDTs (Conflict-Free Replicated Data Types)

**Mathematically proven to converge**

**G-Counter (Grow-only Counter):**
```python
class GCounter:
    def __init__(self, node_id, num_nodes):
        self.node_id = node_id
        self.counts = [0] * num_nodes
    
    def increment(self, amount=1):
        self.counts[self.node_id] += amount
    
    def value(self):
        return sum(self.counts)
    
    def merge(self, other):
        merged = GCounter(self.node_id, len(self.counts))
        for i in range(len(self.counts)):
            merged.counts[i] = max(self.counts[i], other.counts[i])
        return merged

# Example (concurrent increments)
node1 = GCounter(node_id=0, num_nodes=2)
node1.increment(5)  # [5, 0]

node2 = GCounter(node_id=1, num_nodes=2)
node2.increment(3)  # [0, 3]

# Merge (deterministic result)
merged = node1.merge(node2)  # [5, 3]
print(merged.value())  # 8 ✅ Both increments preserved
```

**PN-Counter (Positive-Negative Counter):**
```python
class PNCounter:
    def __init__(self, node_id, num_nodes):
        self.node_id = node_id
        self.positive = [0] * num_nodes
        self.negative = [0] * num_nodes
    
    def increment(self, amount=1):
        self.positive[self.node_id] += amount
    
    def decrement(self, amount=1):
        self.negative[self.node_id] += amount
    
    def value(self):
        return sum(self.positive) - sum(self.negative)
    
    def merge(self, other):
        merged = PNCounter(self.node_id, len(self.positive))
        for i in range(len(self.positive)):
            merged.positive[i] = max(self.positive[i], other.positive[i])
            merged.negative[i] = max(self.negative[i], other.negative[i])
        return merged
```

---

### 4. Application-Level Resolution

**Let application decide:**

```python
def resolve_user_profile_conflict(profile1, profile2):
    return {
        # Take most recent name
        'name': profile2['name'] if profile2['updated_at'] > profile1['updated_at'] else profile1['name'],
        
        # Keep original email
        'email': profile1['email'],
        
        # Merge friend lists (union)
        'friends': list(set(profile1['friends']) | set(profile2['friends'])),
        
        # Keep higher follower count
        'followers': max(profile1['followers'], profile2['followers'])
    }
```

---

## Consistency vs Performance Trade-off

```
Strong Consistency → Slow but always correct
         ↓
Read-Your-Writes → Fast for user's own data
         ↓
Causal Consistency → Fast with logical ordering
         ↓
Eventual Consistency → Very fast, temporary inconsistency
```

---

## Real-World Examples

### Amazon DynamoDB

**Default: Eventual consistency**
```python
# Eventually consistent read (fast)
response = table.get_item(Key={'id': 123})

# Strongly consistent read (slower)
response = table.get_item(
    Key={'id': 123},
    ConsistentRead=True
)
```

---

### MongoDB

**Tunable consistency:**
```javascript
// Strong consistency
db.users.find({id: 123}).readConcern("linearizable")

// Read your writes
db.users.find({id: 123}).readConcern("local")

// Majority consistency
db.users.find({id: 123}).readConcern("majority")
```

---

### Cassandra

**Per-query consistency:**
```sql
-- Strong consistency
SELECT * FROM users WHERE id = 123
  USING CONSISTENCY QUORUM;

-- Eventual consistency
SELECT * FROM users WHERE id = 123
  USING CONSISTENCY ONE;

-- All replicas
SELECT * FROM users WHERE id = 123
  USING CONSISTENCY ALL;
```

---

## Choosing Consistency Level

### Decision Matrix

| Use Case | Consistency Level | Why |
|----------|------------------|-----|
| Bank balance | Strong | Accuracy critical |
| Shopping cart | Eventual | Availability important |
| User profile | Read-your-writes | User sees own changes |
| Social feed | Eventual | Freshness not critical |
| Inventory | Strong or Causal | Prevent overselling |
| Comments | Causal | Logical order matters |
| Analytics | Eventual | Approximate okay |
| Configuration | Strong | All servers must match |

---

## Monitoring Consistency

### Key Metrics

**1. Replication Lag**
```
Current: Master at position 1000
Replica: At position 995
Lag: 5 writes behind (needs investigation if > 100)
```

**2. Conflict Rate**
```
Conflicts / Total Writes × 100%
High rate → Consider stronger consistency
```

**3. Read Consistency Violations**
```
# Detect when read returns stale data
if read_timestamp < last_write_timestamp:
    alert("Consistency violation detected!")
```

---

## Best Practices

✅ **Use strong consistency for critical data** (money, inventory)
✅ **Use eventual consistency for non-critical** (feeds, recommendations)
✅ **Implement read-your-writes** for better UX
✅ **Monitor replication lag** (alert if > 1 second)
✅ **Use CRDTs** when possible (automatic conflict resolution)
✅ **Document consistency guarantees** for each API
✅ **Test partition scenarios** (simulate network failures)
✅ **Have rollback plan** for consistency issues

---

## Common Mistakes

❌ **Assuming strong consistency everywhere** - Expensive!
❌ **Ignoring clock skew** - LWW fails with bad clocks
❌ **No conflict resolution strategy** - Loses data
❌ **Not testing eventual consistency** - Surprises in production
❌ **Mixing consistency levels** without documenting
❌ **Not monitoring replication lag**

---

## Key Takeaways

✅ Strong consistency: Always latest, but slower
✅ Eventual consistency: Fast, temporary inconsistency
✅ Read-your-writes: User sees own changes (good UX)
✅ Causal consistency: Logical order preserved
✅ Quorum (R+W>N): Guarantees consistency
✅ CRDTs: Automatic conflict resolution
✅ Choose based on data criticality and performance needs
✅ Monitor replication lag and conflicts

## Next Steps

Continue to **13_Design_Twitter.md** for real-world system design!
