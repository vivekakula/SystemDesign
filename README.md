# System Design Learning Path

Welcome to your complete system design learning journey! This guide is structured to take you from beginner to interview-ready.

---

## How to Use This Guide

1. **Follow the phases in order** — Each phase builds on the previous one.
2. **Read actively** — After each file, ask "How would I use this concept?"
3. **Draw diagrams** — Sketch every system before reading the solution.
4. **Practice daily** — 1-2 hours/day is better than 8 hours once a week.
5. **Revisit** — After finishing Phase 4, go back and re-read Phase 1-2 with fresh eyes.

---

## Learning Roadmap

```
PHASE 1          PHASE 2          PHASE 3          PHASE 4
Fundamentals  →  Core Concepts →  Architecture  →  Case Studies
(Week 1-2)       (Week 3-4)       (Week 5-6)        (Week 7-10)
     ↓                                                   ↓
PHASE 5: Advanced Topics (Week 11-12)
     ↓
PHASE 6: Practice Designs (Week 13-15)  ← YOU ARE HERE
     ↓
PHASE 7: Interview Prep (Week 16)
```

---

## Phase 1: Fundamentals

> Goal: Understand WHY distributed systems are hard and the basic building blocks.

| File | Topic | Key Concept |
|------|-------|-------------|
| [01_Introduction.md](01_Introduction.md) | What is System Design | Requirements → Design → Trade-offs |
| [02_Scalability.md](02_Scalability.md) | Scaling Systems | Vertical vs Horizontal scaling |
| [03_Load_Balancing.md](03_Load_Balancing.md) | Distributing Traffic | Round-robin, Consistent hashing |
| [04_Caching.md](04_Caching.md) | Speed Up with Cache | Cache-aside, Write-through, Eviction |

**After Phase 1 you should know:** Why we can't just use one big server, and the 4 tools that fix that.

---

## Phase 2: Core Components

> Goal: Know each storage/messaging technology and when to pick it.

| File | Topic | Key Concept |
|------|-------|-------------|
| [05_Databases.md](05_Databases.md) | SQL vs NoSQL | ACID, BASE, when to use which |
| [06_Database_Advanced.md](06_Database_Advanced.md) | Sharding & Replication | Read replicas, partition keys |
| [07_Message_Queues.md](07_Message_Queues.md) | Async Processing | Producer-Consumer, Kafka, RabbitMQ |
| [08_CDN.md](08_CDN.md) | Content Delivery | Edge caching, geo-distribution |

**After Phase 2 you should know:** How to store data at scale and decouple services.

---

## Phase 3: Architecture Patterns

> Goal: Learn the patterns that make large systems manageable.

| File | Topic | Key Concept |
|------|-------|-------------|
| [09_Microservices.md](09_Microservices.md) | Service decomposition | Bounded contexts, service mesh |
| [10_API_Design.md](10_API_Design.md) | API Contracts | REST, GraphQL, gRPC trade-offs |
| [11_CAP_Theorem.md](11_CAP_Theorem.md) | The Core Trade-off | CP vs AP systems |
| [12_Consistency_Patterns.md](12_Consistency_Patterns.md) | Consistency Models | Strong, eventual, causal |

**After Phase 3 you should know:** How to make deliberate consistency vs availability choices.

---

## Phase 4: Large-Scale Real-World Designs

> Goal: See how the concepts combine in well-known systems.

| File | Topic | Key Challenges |
|------|-------|----------------|
| [13_Design_Twitter.md](13_Design_Twitter.md) | Social Feed | Fan-out on write vs read |
| [14_Design_URL_Shortener.md](14_Design_URL_Shortener.md) | High-Volume Service | Hash collision, redirects |
| [15_Design_YouTube.md](15_Design_YouTube.md) | Video Streaming | Chunking, transcoding, CDN |
| [16_Design_Uber.md](16_Design_Uber.md) | Real-Time Location | Geo-indexing, WebSockets |
| [17_Design_WhatsApp.md](17_Design_WhatsApp.md) | Messaging at Scale | Delivery receipts, offline sync |
| [18_Design_Netflix.md](18_Design_Netflix.md) | Content Recommendation | Personalization, A/B testing |

---

## Phase 5: Advanced Topics

> Goal: Production-grade concerns every senior engineer must know.

| File | Topic | Key Concept |
|------|-------|-------------|
| [19_Rate_Limiting.md](19_Rate_Limiting.md) | Protecting APIs | Token bucket, sliding window |
| [20_Security.md](20_Security.md) | Auth & Encryption | OAuth2, JWT, TLS, OWASP |
| [21_Monitoring.md](21_Monitoring.md) | Observability | Metrics, logs, traces (M-L-T) |
| [22_Disaster_Recovery.md](22_Disaster_Recovery.md) | Resilience | RPO, RTO, failover, backups |
| [26_Metrics_Calculations.md](26_Metrics_Calculations.md) | Back-of-Envelope Math | QPS, storage, bandwidth formulas |
| [27_CPP_Unit_Testing.md](27_CPP_Unit_Testing.md) | Optional adjacent topic | C++ unit and integration testing |

---

## Phase 6: Hands-On Design Problems

> Goal: Learn by doing. Case studies share a core design flow, with extra deep dives for each system. Try each problem before reading its solution.

### Beginner — Start Here

| File | System | What You'll Learn |
|------|--------|-------------------|
| [28_Design_Parking_Lot.md](28_Design_Parking_Lot.md) | Parking Lot | Concurrency, OOP design, fee calculation |
| [33_Design_ATM.md](33_Design_ATM.md) | ATM | State machine, transactions, security |
| [32_Design_Library_Management.md](32_Design_Library_Management.md) | Library | Reservations, due dates, fine calculation |
| [35_Design_Elevator_System.md](35_Design_Elevator_System.md) | Elevator System | Scheduling, state machines, concurrency, safety |

### Intermediate

| File | System | What You'll Learn |
|------|--------|-------------------|
| [29_Design_BookMyShow.md](29_Design_BookMyShow.md) | Ticket Booking | Seat locking, payment, concurrency |
| [31_Design_Hotel_Booking.md](31_Design_Hotel_Booking.md) | Hotel Booking | Inventory, date-range queries, overbooking |
| [34_Design_Splitwise.md](34_Design_Splitwise.md) | Expense Splitting | Graph algorithms, currency, settlement |

### Advanced

| File | System | What You'll Learn |
|------|--------|-------------------|
| [30_Design_Food_Delivery.md](30_Design_Food_Delivery.md) | Food Delivery | Real-time tracking, matching, ETA |

---

## Phase 7: Interview Preparation

| File | Topic |
|------|-------|
| [23_Interview_Framework.md](23_Interview_Framework.md) | 7-step framework for large-scale system design interviews |
| [24_Common_Mistakes.md](24_Common_Mistakes.md) | What NOT to do |
| [25_Practice_Problems.md](25_Practice_Problems.md) | 50+ problems with hints |
| [36_Interview_Prep_Workbook.md](36_Interview_Prep_Workbook.md) | Worksheet for the 14-step object-oriented design flow |
| [37_Senior_System_Design_Round_Guide.md](37_Senior_System_Design_Round_Guide.md) | Senior system-design deep dives and readiness checklist |

---

## Object-Oriented Design Flow

Use this sequence for detailed object-oriented design questions. For large-scale architecture interviews, use the framework in [23_Interview_Framework.md](23_Interview_Framework.md). The interviewer may change the order or spend longer on a step; explain your reasoning rather than racing through a checklist.

Interview versions of all design examples, with C++ sketches, are collected in [Interview_Designs/README.md](Interview_Designs/README.md).

```
1. Problem
2. Requirements
3. Actors
4. Use Cases
5. Entities
6. Relationships
7. UML
8. Responsibilities
9. Patterns
10. Services
11. Database
12. Concurrency
13. Scalability
14. Extensions
```

---

## Progress Checklist

### Phase 1: Fundamentals
- [ ] 01 Introduction
- [ ] 02 Scalability
- [ ] 03 Load Balancing
- [ ] 04 Caching

### Phase 2: Core Components
- [ ] 05 Databases
- [ ] 06 Database Advanced
- [ ] 07 Message Queues
- [ ] 08 CDN

### Phase 3: Architecture Patterns
- [ ] 09 Microservices
- [ ] 10 API Design
- [ ] 11 CAP Theorem
- [ ] 12 Consistency Patterns

### Phase 4: Large-Scale Designs
- [ ] 13 Twitter
- [ ] 14 URL Shortener
- [ ] 15 YouTube
- [ ] 16 Uber
- [ ] 17 WhatsApp
- [ ] 18 Netflix

### Phase 5: Advanced Topics
- [ ] 19 Rate Limiting
- [ ] 20 Security
- [ ] 21 Monitoring
- [ ] 22 Disaster Recovery
- [ ] 26 Metrics Calculations
- [ ] 27 C++ Unit Testing

### Phase 6: Practice Designs
- [ ] 28 Parking Lot
- [ ] 29 BookMyShow
- [ ] 30 Food Delivery
- [ ] 31 Hotel Booking
- [ ] 32 Library Management
- [ ] 33 ATM
- [ ] 34 Splitwise

### Phase 7: Interview Prep
- [ ] 23 Interview Framework
- [ ] 24 Common Mistakes
- [ ] 25 Practice Problems

---

## Additional Resources

- **Book**: Designing Data-Intensive Applications — Martin Kleppmann
- **YouTube**: ByteByteGo, Gaurav Sen, Tech Dummies Narendra
- **Practice**: LeetCode System Design, Educative.io
- **GitHub**: github.com/donnemartin/system-design-primer

Start with `01_Introduction.md`. Good luck!

## Technology Training

For hands-on learning about cloud and platform tools, see the [Cloud Technology Training](Cloud_Technology_Training/README.md) path. It covers AWS, Docker, Kubernetes, Redis, Kafka, delivery pipelines, and interview practice.
