# Chapter 24: Common Mistakes

## Top Mistakes in System Design Interviews

---

## 1. Not Asking Questions ❌

### The Mistake
Jumping straight into design without clarifying requirements.

```
BAD:
INTERVIEWER: "Design Twitter."
YOU: (Immediately starts drawing)
"We'll use microservices with Kubernetes, Kafka for messaging..."
```

### Why It's Bad
- Shows poor communication skills
- You might solve the wrong problem
- Misses chance to show analytical thinking

### The Fix
```
GOOD:
INTERVIEWER: "Design Twitter."
YOU: "Before I start, let me clarify a few things:
- What features should we focus on? Posting tweets, timeline, search?
- What's the scale? How many users?
- Read-heavy or write-heavy?
- Any specific constraints?"
```

**Rule:** Spend first 5 minutes on requirements

---

## 2. Overengineering 🏗️

### The Mistake
Using buzzwords and complex technologies unnecessarily.

```
BAD:
"We'll implement a microservices architecture with:
- Service mesh (Istio)
- Event sourcing with CQRS
- GraphQL federation
- Kubernetes with Helm
- Terraform for infrastructure
- Kafka Streams for processing
- Elasticsearch for all queries"

For a system with 1000 users! 🤦
```

### Why It's Bad
- Adds unnecessary complexity
- Shows lack of practical judgment
- Expensive and hard to maintain

### The Fix
```
GOOD:
"Let's start simple:
- Monolithic application
- PostgreSQL database
- Redis for caching
- Load balancer for HA

As we scale, we can break into services where needed."
```

**Rule:** Start simple, scale when necessary

---

## 3. Not Considering Trade-offs ⚖️

### The Mistake
Proposing solutions without discussing pros/cons.

```
BAD:
"We'll use NoSQL because it's scalable."
(No discussion of why or trade-offs)
```

### Why It's Bad
- Shows superficial understanding
- Real systems require balanced decisions
- Misses opportunity to demonstrate depth

### The Fix
```
GOOD:
"For the database, we have two options:

SQL (PostgreSQL):
  Pros: ACID transactions, mature, good for complex queries
  Cons: Vertical scaling limits, schema changes difficult
  
NoSQL (Cassandra):
  Pros: Horizontal scaling, high write throughput
  Cons: No joins, eventual consistency, learning curve

Given our requirements (high writes, eventual consistency okay),
I'd lean towards Cassandra, but if we need complex transactions,
SQL would be better."
```

**Rule:** Every decision has trade-offs. Discuss them.

---

## 4. Ignoring Bottlenecks 🚧

### The Mistake
Designing a system without identifying potential problems.

```
BAD:
(Draws architecture)
"And that's the design!"
(Doesn't discuss what could go wrong)
```

### Why It's Bad
- Real systems have bottlenecks
- Shows lack of production experience
- Misses chance to show problem-solving

### The Fix
```
GOOD:
"Now let's identify potential bottlenecks:

1. Database:
   - Single DB can't handle 100K QPS
   - Solution: Read replicas + caching

2. Single Point of Failure:
   - If load balancer dies, system is down
   - Solution: Multiple load balancers + health checks

3. Hot Spots:
   - Viral content could overwhelm one shard
   - Solution: Consistent hashing with virtual nodes"
```

**Rule:** Proactively identify and address bottlenecks

---

## 5. Poor Time Management ⏰

### The Mistake
Spending too long on one section.

```
BAD:
- 20 minutes on API design
- 5 minutes on high-level architecture
- Run out of time before discussing scaling
```

### Why It's Bad
- Don't cover important topics
- Shows poor prioritization
- Interview has fixed time

### The Fix
```
GOOD:
Time allocation (45-minute interview):
- Requirements: 5 min
- Capacity estimation: 5 min
- API design: 3 min
- High-level design: 10 min
- Deep dive: 17 min
- Bottlenecks/scaling: 5 min
```

**Rule:** Use timeboxes, move on if taking too long

---

## 6. Being Too Quiet 🤐

### The Mistake
Designing in silence without explaining.

```
BAD:
(Silently draws for 5 minutes)
YOU: "Done. Here's my design."
```

### Why It's Bad
- Interviewer doesn't know your thought process
- Misses chances for guidance
- Seems like poor communicator

### The Fix
```
GOOD:
"I'm thinking about two approaches for storing timelines:

Approach 1: Pre-compute timelines
  - Pros: Fast reads
  - Cons: Slow writes for celebrities

Approach 2: Compute on-demand
  - Pros: Fast writes
  - Cons: Slow reads

I'm leaning towards a hybrid approach because..."
```

**Rule:** Think out loud, narrate your thought process

---

## 7. Not Scaling the Design 📈

### The Mistake
Designing for current scale without discussing growth.

```
BAD:
"Here's the design for 100K users."
(Doesn't discuss how to handle 100M users)
```

### Why It's Bad
- Real systems grow
- Shows lack of foresight
- Misses key interview topic

### The Fix
```
GOOD:
"For 100K users, a simple setup works:
- 2 app servers
- 1 database with replica
- Redis cache

To scale to 100M users:
- Add: Database sharding (10 shards)
- Add: CDN for static content
- Add: Geographic distribution
- Add: Microservices for complex features"
```

**Rule:** Discuss current AND future scale

---

## 8. Ignoring Numbers 🔢

### The Mistake
Not doing capacity estimation.

```
BAD:
INTERVIEWER: "How much storage do you need?"
YOU: "Um... a lot? We'll use a big database."
```

### Why It's Bad
- Numbers drive design decisions
- Shows lack of technical depth
- Can't justify choices

### The Fix
```
GOOD:
"Let me calculate storage:
- 1M users
- Each user posts 10 photos/month
- Average photo: 2 MB
- Monthly: 1M × 10 × 2MB = 20 TB/month
- Annual: 240 TB
- With 3x replication: 720 TB

So we need ~1 PB of storage for first year."
```

**Rule:** Always do back-of-envelope calculations

---

## 9. Using Unfamiliar Technologies 🤷

### The Mistake
Mentioning technologies you don't understand.

```
BAD:
YOU: "We'll use Kafka for messaging."
INTERVIEWER: "Why Kafka over RabbitMQ?"
YOU: "Um... it's faster?"
INTERVIEWER: "How does Kafka ensure message ordering?"
YOU: "Uh..."
```

### Why It's Bad
- Can't defend your choices
- Interviewer will dig deeper
- Better to use simple, familiar tech

### The Fix
```
GOOD:
"For messaging, I'd use a message queue like RabbitMQ or Redis Pub/Sub.
I'm most familiar with RabbitMQ, which provides:
- Reliable delivery
- Multiple consumers
- Message persistence

(Or be honest)
I haven't used Kafka in production, so I'd stick with what I know."
```

**Rule:** Only use technologies you can explain

---

## 10. Not Drawing Diagrams 🎨

### The Mistake
Describing everything verbally without visuals.

```
BAD:
"The client sends request to load balancer which forwards to app servers
which query the cache or database and then the response goes back..."
```

### Why It's Bad
- Hard to follow
- Wastes time
- Misses opportunity for clear communication

### The Fix
```
GOOD:
(Draws on whiteboard)

┌────────┐
│ Client │
└───┬────┘
    ↓
┌────────────┐
│Load Balancer│
└───┬────────┘
    ↓
┌────────────┐
│App Servers │
└──┬─────┬───┘
   ↓     ↓
┌─────┐ ┌────┐
│Cache│ │DB  │
└─────┘ └────┘

"Let me walk through this..."
```

**Rule:** Draw diagrams, use arrows, label components

---

## 11. Forgetting About Failures 💥

### The Mistake
Designing only for happy path.

```
BAD:
(Designs system)
(Doesn't mention what happens when things fail)
```

### Why It's Bad
- Real systems fail constantly
- Production experience shows
- Reliability is critical

### The Fix
```
GOOD:
"Let's discuss failure scenarios:

1. Database failure:
   - Have replica databases
   - Automatic failover (30 seconds)
   
2. Cache failure:
   - Fallback to database
   - Higher latency but system stays up
   
3. Server crash:
   - Load balancer detects via health checks
   - Routes traffic to healthy servers
   
4. Network partition:
   - Implement circuit breakers
   - Degrade gracefully"
```

**Rule:** Always discuss failure handling

---

## 12. Not Asking for Feedback 🤔

### The Mistake
Never checking if you're on the right track.

```
BAD:
(Designs for 30 minutes straight)
YOU: "And that's my design!"
INTERVIEWER: "Actually, I wanted to focus more on X..."
```

### Why It's Bad
- Might be solving wrong problem
- Wastes time on wrong areas
- Shows poor collaboration

### The Fix
```
GOOD:
YOU: "I'm planning to focus on the data model next. 
Does that sound good, or would you like me to dive into 
something else first?"

INTERVIEWER: "Actually, let's talk more about caching strategy."

YOU: "Perfect, let me discuss that..."
```

**Rule:** Check in every 5-10 minutes

---

## 13. Premature Optimization 🚀

### The Mistake
Optimizing before understanding the problem.

```
BAD:
"We need to use consistent hashing with virtual nodes 
for optimal load distribution across the cluster..."

(For a system with 100 requests/second)
```

### Why It's Bad
- Adds complexity unnecessarily
- Shows poor judgment
- Real systems start simple

### The Fix
```
GOOD:
"For now, simple round-robin load balancing is fine.
If we notice hotspots later, we can implement 
consistent hashing."
```

**Rule:** Simple first, optimize later

---

## 14. Ignoring Existing Solutions 🔍

### The Mistake
Reinventing the wheel.

```
BAD:
"We'll build our own distributed file system..."
"We'll create our own message queue..."
"We'll implement our own load balancer..."
```

### Why It's Bad
- Wastes resources
- Existing solutions are battle-tested
- Shows lack of awareness

### The Fix
```
GOOD:
"For file storage, we can use AWS S3 or Google Cloud Storage.
These are proven, scalable, and cost-effective.

Building our own would take years and require 
significant resources to maintain."
```

**Rule:** Use existing solutions when appropriate

---

## 15. Poor Communication Skills 💬

### The Mistake
Using jargon, being unclear, or disorganized.

```
BAD:
"So like, we'll use microservices and stuff, with containers,
and like, the data goes through Kafka or whatever, and then
we have some caching, maybe Redis or Memcached, and..."
```

### Why It's Bad
- Hard to understand
- Seems unprepared
- Communication is critical for senior roles

### The Fix
```
GOOD:
"Let me structure the discussion:

First, I'll explain the high-level architecture.
Then, we'll dive into the data model.
Finally, we'll discuss scaling strategies.

For the architecture, we have three main layers:
1. Presentation layer...
2. Application layer...
3. Data layer..."
```

**Rule:** Be clear, structured, and professional

---

## Real Interview Red Flags 🚩

Interviewers watch for these:

### 1. "I'll just use Kubernetes"
Without explaining why or how.

### 2. "We don't need to worry about that"
Dismissing important concerns (security, failures, etc.)

### 3. "I've built this exact system before"
Then can't explain details when pressed.

### 4. "That's a stupid requirement"
Never criticize the problem.

### 5. Silent for long periods
Without explaining what you're thinking.

### 6. "I don't know"
Without trying to reason through it.

Better: "I haven't worked with that, but I'd approach it by..."

---

## Quick Self-Check ✅

Before submitting your design, ask:

- [ ] Did I clarify requirements?
- [ ] Did I do capacity estimation?
- [ ] Did I draw clear diagrams?
- [ ] Did I discuss trade-offs?
- [ ] Did I identify bottlenecks?
- [ ] Did I explain scaling strategy?
- [ ] Did I consider failures?
- [ ] Did I use familiar technologies?
- [ ] Did I think out loud?
- [ ] Did I manage time well?

---

## Recovery Strategies 🔧

**If you make a mistake:**

### 1. Caught an error yourself
```
GOOD: "Actually, wait. I realize this approach won't work 
because [reason]. Let me adjust..."
```

### 2. Interviewer points out issue
```
GOOD: "You're absolutely right. I missed that constraint. 
Let me think about a better approach..."
```

### 3. Stuck on a problem
```
GOOD: "I'm not immediately sure how to solve X. 
Can I think through it out loud? Or shall we move on 
and come back to it?"
```

### 4. Running out of time
```
GOOD: "I see we have 10 minutes left. Let me quickly 
summarize the key points and highlight any areas 
we should dive deeper into."
```

**Remember:** How you recover matters more than making mistakes.

---

## Key Takeaways

✅ **Clarify first** - Understand before designing
✅ **Start simple** - Don't overengineer
✅ **Discuss trade-offs** - Show depth
✅ **Think out loud** - Communicate constantly
✅ **Draw diagrams** - Visual communication
✅ **Consider failures** - Real systems fail
✅ **Manage time** - Cover all important topics
✅ **Ask for feedback** - It's collaborative

---

## Practice Exercise

**Critique this response:**

```
INTERVIEWER: "Design Instagram."

CANDIDATE: "Sure. We'll use microservices deployed on Kubernetes 
with Istio service mesh. Data stored in Cassandra and MongoDB. 
Kafka for events. React frontend. GraphQL API. That's it."
```

**What's wrong?**
1. No requirements clarification
2. Overengineered (microservices for what scale?)
3. No explanation of why specific technologies
4. No diagrams
5. No discussion of actual Instagram features
6. No capacity estimation
7. No trade-off discussion

**Better approach:**
"Before I start, let me understand the requirements..."

---

**Next:** Chapter 25 - Practice Problems
