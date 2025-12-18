# Chapter 26: Metrics & Back-of-Envelope Calculations

## Why Numbers Matter

In system design interviews, you need to:
- Estimate storage requirements
- Calculate bandwidth needs
- Determine server capacity
- Justify architectural decisions

**Remember:** Approximate is fine. Interviewers want to see your thinking process.

---

## Essential Numbers to Know

### Powers of Two
```
2^10 = 1,024 ≈ 1 Thousand (1 KB)
2^20 = 1,048,576 ≈ 1 Million (1 MB)
2^30 = 1,073,741,824 ≈ 1 Billion (1 GB)
2^40 ≈ 1 Trillion (1 TB)
2^50 ≈ 1 Quadrillion (1 PB)
```

### Storage Units
```
1 Byte = 8 bits
1 KB = 1,000 bytes (technically 1,024)
1 MB = 1,000 KB = 1,000,000 bytes
1 GB = 1,000 MB = 1,000,000,000 bytes
1 TB = 1,000 GB
1 PB = 1,000 TB
```

**Pro tip:** Round to 1,000 instead of 1,024 for faster calculation

---

### Latency Numbers

```
┌────────────────────────────────────┐
│ Operation               │ Time     │
├────────────────────────────────────┤
│ L1 cache reference      │ 0.5 ns   │
│ L2 cache reference      │ 7 ns     │
│ Main memory reference   │ 100 ns   │
│ SSD random read         │ 150 µs   │
│ HDD seek                │ 10 ms    │
│ Read 1 MB from SSD      │ 1 ms     │
│ Read 1 MB from HDD      │ 20 ms    │
│ Network: same datacenter│ 0.5 ms   │
│ Network: CA to NY       │ 40 ms    │
│ Network: CA to Europe   │ 150 ms   │
└────────────────────────────────────┘

ns = nanosecond  (10^-9 seconds)
µs = microsecond (10^-6 seconds)
ms = millisecond (10^-3 seconds)
```

**Key Insights:**
- Memory is fast (100 ns)
- Disk is slow (10 ms = 100,000x slower than memory)
- Network within datacenter is fast (0.5 ms)
- Cross-continent is slow (150 ms)

---

### Time Conversions

```
1 second = 1,000 milliseconds (ms)
1 minute = 60 seconds = 60,000 ms
1 hour = 60 minutes = 3,600 seconds
1 day = 24 hours = 86,400 seconds ≈ 100,000 seconds
1 month ≈ 30 days ≈ 2.5 million seconds
1 year = 365 days = 31,536,000 seconds ≈ 32 million seconds
```

**Easy to remember:**
- 1 day ≈ 100K seconds
- 1 month ≈ 2.5M seconds
- 1 year ≈ 30M seconds

---

## Common Calculation Patterns

### Pattern 1: Requests Per Second (QPS)

**Formula:**
```
QPS = Total Requests per Day / Seconds in a Day
QPS = Daily Requests / 86,400
```

**Example 1: Twitter**
```
1 billion tweets read per day
= 1,000,000,000 / 86,400
= 11,574 requests/second
≈ 12,000 requests/second

Peak traffic (3x): 36,000 requests/second
```

**Example 2: URL Shortener**
```
100 million URLs created per month
= 100,000,000 / (30 × 86,400)
= 100,000,000 / 2,592,000
≈ 40 URLs/second

Read/Write ratio: 100:1
Reads: 40 × 100 = 4,000 requests/second
```

---

### Pattern 2: Storage Calculation

**Formula:**
```
Total Storage = Items × Size per Item
```

**Example 1: Photo Storage**
```
Given:
- 10 million photos uploaded per day
- Average photo size: 2 MB

Daily storage:
10,000,000 × 2 MB = 20,000,000 MB = 20 TB/day

Annual storage:
20 TB × 365 = 7,300 TB ≈ 7.3 PB/year

With 3x replication:
7.3 PB × 3 = 21.9 PB/year
```

**Example 2: Text Messages**
```
Given:
- 100 billion messages per day (WhatsApp scale)
- Average message: 100 bytes

Daily storage:
100,000,000,000 × 100 bytes = 10,000,000,000,000 bytes
= 10 TB/day

Annual:
10 TB × 365 = 3.65 PB/year
```

---

### Pattern 3: Bandwidth Calculation

**Formula:**
```
Bandwidth = Data Size × Frequency
```

**Example 1: Video Streaming**
```
Given:
- 1 million concurrent users
- Average bitrate: 5 Mbps (720p)

Total bandwidth:
1,000,000 × 5 Mbps = 5,000,000 Mbps = 5,000 Gbps = 5 Tbps
```

**Example 2: File Upload**
```
Given:
- 1,000 file uploads per second
- Average file size: 10 MB

Upload bandwidth:
1,000 × 10 MB = 10,000 MB/second = 10 GB/second = 80 Gbps
```

---

### Pattern 4: Cache Size Estimation

**80/20 Rule:** 20% of data accounts for 80% of traffic

**Example: Video Cache**
```
Given:
- 1 million videos in catalog
- Average video: 1 GB
- Total: 1 PB

Cache 20% most popular:
1 PB × 0.2 = 200 TB

This handles 80% of requests!
```

---

### Pattern 5: Database Sizing

**Example: User Database**
```
Given:
- 100 million users
- User record: 1 KB (name, email, etc.)
- Activity log: 100 KB per user per year

User data:
100,000,000 × 1 KB = 100 GB

Activity logs (5 years):
100,000,000 × 100 KB × 5 = 50 TB

Total: ~50 TB
```

---

## Step-by-Step Calculation Process

### Step 1: Identify What You're Calculating
```
✓ Storage?
✓ Bandwidth?
✓ QPS?
✓ Cache size?
```

### Step 2: List Given Information
```
Write down:
- Number of users
- Activity per user
- Size of data
- Time period
```

### Step 3: Break Down the Problem
```
Don't calculate everything at once
Calculate each component separately
```

### Step 4: Round Generously
```
86,400 seconds/day → 100,000 seconds/day
2,592,000 seconds/month → 2.5M seconds/month
```

### Step 5: Show Your Work
```
Don't just say "50 TB"
Show: "100M users × 500 bytes = 50 TB"
```

---

## Common Interview Questions

### Q1: "How much storage does Twitter need?"

**Approach:**
```
1. Daily tweets:
   - 500M users
   - Assume 10% active daily = 50M
   - Average 2 tweets per active user
   - Total: 100M tweets/day

2. Tweet size:
   - Text: 280 chars × 2 bytes = 560 bytes
   - Metadata: 200 bytes
   - Total: ~1 KB per tweet

3. Daily storage:
   - 100M × 1 KB = 100 GB/day

4. Media (images/videos):
   - 30% of tweets have media
   - Average size: 500 KB
   - 100M × 0.3 × 500 KB = 15 TB/day

5. Total:
   - Text: 100 GB/day ≈ 36 TB/year
   - Media: 15 TB/day ≈ 5.5 PB/year
   - Total: ~5.5 PB/year

6. With replication (3x):
   - 5.5 PB × 3 = 16.5 PB/year
```

---

### Q2: "Can one server handle the load?"

**Approach:**
```
1. QPS calculation:
   - From above: 12,000 requests/second

2. Server capacity:
   - Modern server: 10,000 - 50,000 QPS (depends on query complexity)
   - Simple queries (cache): 50,000 QPS
   - Complex queries (DB): 1,000 QPS

3. Conclusion:
   - For simple reads (cached): 1 server might work
   - For DB queries: Need 12-15 servers
   - Best practice: Use multiple servers for HA
```

---

### Q3: "How many servers needed?"

**Example: API Servers**
```
Given:
- 100,000 requests/second
- Each server: 10,000 QPS

Calculation:
Servers needed = 100,000 / 10,000 = 10 servers

Add buffer (2x for peak traffic):
10 × 2 = 20 servers

Add redundancy (for failures):
20 × 1.5 = 30 servers
```

---

### Q4: "How much bandwidth needed?"

**Example: Image Service**
```
Given:
- 1 million image requests per second
- Average image: 200 KB

Calculation:
Bandwidth = 1,000,000 × 200 KB = 200 GB/second = 1,600 Gbps

That's huge! Solution:
- Use CDN (caches 90% at edge)
- Origin needs: 1,600 Gbps × 0.1 = 160 Gbps
- Much more reasonable
```

---

## Quick Reference Table

### Traffic Estimation

| Daily Active Users | Requests/User/Day | Total Requests/Day | QPS | Peak QPS (3x) |
|-------------------|-------------------|-------------------|-----|---------------|
| 1M | 10 | 10M | 115 | 345 |
| 10M | 10 | 100M | 1,150 | 3,450 |
| 100M | 10 | 1B | 11,500 | 34,500 |
| 1B | 10 | 10B | 115,000 | 345,000 |

---

### Storage Estimation

| Items | Size per Item | Total Storage |
|-------|---------------|---------------|
| 1M | 1 KB | 1 GB |
| 10M | 1 KB | 10 GB |
| 100M | 1 KB | 100 GB |
| 1B | 1 KB | 1 TB |
| 10B | 1 KB | 10 TB |
| 1M | 1 MB | 1 TB |
| 10M | 1 MB | 10 TB |
| 100M | 1 MB | 100 TB |

---

### Server Capacity Rules of Thumb

```
Single Server Limits:
- QPS: 10,000 - 50,000 (depends on complexity)
- Concurrent connections: 10,000 - 100,000
- CPU: 16-64 cores typical
- RAM: 64-512 GB typical
- Disk: 1-10 TB typical
```

---

## Practice Problems

### Problem 1: YouTube Storage

**Given:**
- 500 hours of video uploaded every minute
- Average bitrate: 5 Mbps

**Calculate annual storage:**

<details>
<summary>Click for solution</summary>

```
1. Convert to daily uploads:
   500 hours/min × 60 min/hour = 30,000 hours/day

2. Storage per hour:
   5 Mbps × 3,600 seconds = 18,000 Mb = 2,250 MB ≈ 2.25 GB

3. Daily storage:
   30,000 × 2.25 GB = 67,500 GB ≈ 67.5 TB/day

4. Annual storage:
   67.5 TB × 365 = 24,637 TB ≈ 24.6 PB/year

5. Multiple qualities (×7):
   24.6 PB × 7 = 172 PB/year

6. With replication (×3):
   172 PB × 3 = 516 PB/year
```
</details>

---

### Problem 2: Twitter QPS

**Given:**
- 500M users
- 100M daily active users
- Each user views 50 tweets per day

**Calculate peak QPS:**

<details>
<summary>Click for solution</summary>

```
1. Daily tweet views:
   100M × 50 = 5 billion views/day

2. Average QPS:
   5,000,000,000 / 86,400 = 57,870 ≈ 58,000 QPS

3. Peak QPS (3x):
   58,000 × 3 = 174,000 QPS
```
</details>

---

### Problem 3: WhatsApp Bandwidth

**Given:**
- 100M active users
- Each sends 40 messages/day
- Average message: 100 bytes
- 10% have images (200 KB each)

**Calculate bandwidth:**

<details>
<summary>Click for solution</summary>

```
1. Text messages:
   100M × 40 × 100 bytes = 400 GB/day
   400 GB / 86,400 seconds = 4.6 MB/second

2. Images:
   100M × 40 × 0.1 × 200 KB = 80 TB/day
   80 TB / 86,400 seconds = 925 MB/second

3. Total:
   4.6 MB/s + 925 MB/s ≈ 930 MB/second ≈ 7.4 Gbps
```
</details>

---

## Common Mistakes to Avoid

### ❌ 1. Forgetting Units
```
BAD: "We need 500 storage"
GOOD: "We need 500 TB storage"
```

### ❌ 2. Unrealistic Precision
```
BAD: "We need 23,847.3 servers"
GOOD: "We need approximately 24,000 servers"
```

### ❌ 3. Not Showing Work
```
BAD: "Storage is 50 TB" (no explanation)
GOOD: "100M users × 500 bytes = 50 TB"
```

### ❌ 4. Wrong Order of Magnitude
```
BAD: Calculating 1 GB instead of 1 TB
(Off by 1000x!)
```

### ❌ 5. Forgetting Replication
```
BAD: "We need 10 TB storage"
GOOD: "We need 10 TB × 3 (replication) = 30 TB storage"
```

---

## Quick Mental Math Tricks

### Multiply by Powers of 10
```
123 × 1,000 = 123,000
123 × 1 million = 123,000,000
```

### Divide by 100K (for daily QPS)
```
10M requests/day ÷ 100K = 100 requests/second
1B requests/day ÷ 100K = 10,000 requests/second
```

### Approximate Percentages
```
10% of 123M ≈ 12M
20% of 500 ≈ 100
80% of 1000 ≈ 800
```

### Round Aggressively
```
86,400 → 100,000
2.5M → 2M or 3M
1,024 → 1,000
```

---

## Interview Tips

### ✅ DO:
- Show your work
- Use round numbers
- State assumptions
- Check if numbers make sense
- Ask if you're on the right track

### ❌ DON'T:
- Spend more than 5 minutes on calculations
- Aim for exact numbers
- Skip steps
- Be afraid to approximate
- Stay silent while calculating

---

## Final Checklist

Before finishing calculations, verify:

- [ ] Did I use the right units? (KB vs GB vs TB)
- [ ] Did I account for peak traffic? (usually 3x)
- [ ] Did I include replication? (usually 3x)
- [ ] Are my numbers reasonable? (sanity check)
- [ ] Did I show my work?
- [ ] Did I state assumptions?

---

## Key Takeaways

✅ **Memorize key numbers** - Latencies, time conversions, powers of 2
✅ **Round generously** - 86,400 → 100K
✅ **Show your work** - Interviewer wants to see thinking
✅ **State assumptions** - "Assuming 10% active daily..."
✅ **Sanity check** - Does 1 PB/day make sense?
✅ **Don't aim for perfect** - Ballpark is fine

---

## Practice Daily

**Week 1-2:** Memorize key numbers
**Week 3-4:** Practice basic calculations (QPS, storage)
**Week 5-6:** Practice complex scenarios
**Week 7-8:** Speed practice (30 seconds per calculation)

---

**Congratulations!** 🎉 

You've completed all 26 chapters of the System Design learning path. You now have the knowledge to:
- Design large-scale systems
- Ace system design interviews
- Make informed architectural decisions
- Communicate technical ideas effectively

**Next Steps:**
1. Review chapters you found challenging
2. Practice mock interviews
3. Build a real system
4. Interview with confidence!

Good luck! 🚀
