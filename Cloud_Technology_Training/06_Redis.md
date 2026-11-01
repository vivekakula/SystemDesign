# 6. Redis

## The Short Version

Redis is an in-memory data store with useful data structures. It is often used for caching, short-lived state, counters, queues, and leaderboards. It can persist data, but its durability and recovery behavior depend on configuration and deployment.

Do not assume Redis is only a cache or that data in Redis is automatically durable.

## Pick a Data Structure

| Need | Redis structure | Example |
|---|---|---|
| Map a key to a value | String | Session token or cached JSON |
| Store fields for one entity | Hash | User profile fields |
| Track unique members | Set | Unique tags or memberships |
| Rank members by score | Sorted set | Leaderboard |
| Process ordered items | List or Stream | Work items or event records |

The best structure depends on required operations, item size, access patterns, and memory use.

## Cache-Aside Pattern

```text
1. Application reads cache
2. If present: return cached value
3. If missing: read database
4. Store result in cache with a suitable expiry
5. Return result
```

On a write, update the source of truth and invalidate or refresh the cache according to the consistency requirements. Cache invalidation is a design decision: stale data, cache misses, and stampedes need consideration.

## Useful Commands

```text
SET product:42 '{"name":"Book"}' EX 300
GET product:42
INCR page_views:home
SADD user:7:roles reader
SISMEMBER user:7:roles reader
ZADD leaderboard 1500 player:7
ZRANGE leaderboard 0 9 REV WITHSCORES
```

`EX 300` sets a five-minute expiry. Do not put sensitive data into a cache without considering access control, encryption, and retention requirements.

## Expiration, Eviction, and Persistence

- **TTL / expiry:** How long a key should remain valid.
- **Eviction:** What Redis does when memory reaches its configured limit. Policy matters; eviction can remove data you expected to remain.
- **RDB snapshots:** Point-in-time snapshots; recent writes since the last snapshot may be lost after a failure.
- **AOF:** Records write operations for replay; durability and performance depend on the fsync policy.
- **Replication:** Copies data to replicas for read scaling or recovery, but replication is not the same as a backup.
- **Backup:** A separate recovery copy with a tested restore process.

Choose persistence based on the acceptable data-loss window and recovery-time target.

## Common Risks

- **Cache stampede:** Many requests miss the same expired key at once. Use request coalescing, staggered expiry, or controlled refresh where appropriate.
- **Hot key:** One key receives disproportionate traffic. Consider partitioning, local caching, or redesigning the access pattern.
- **Memory pressure:** Large values and unbounded keys can exhaust memory. Set limits, observe memory, and choose an eviction policy intentionally.
- **Stale data:** Set a freshness requirement and make invalidation/expiry match it.
- **Cache outage:** Decide whether the application fails, degrades, or falls back to the source of truth without overwhelming it.

## Practice

1. When is a Redis cache useful, and what remains the source of truth?
2. How do a TTL and an eviction policy differ?
3. Why is replication not a replacement for backups?

**Interview answer:** Name the access pattern, Redis structure, expiry strategy, source of truth, and behavior during cache failure.