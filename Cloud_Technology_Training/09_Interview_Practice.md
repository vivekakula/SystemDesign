# 9. Interview Practice

## A Clear Answer Structure

When asked how you would use a technology, answer in this order:

1. **Requirement:** State the workload need or constraint.
2. **Choice:** Name the technology and the role it plays.
3. **Flow:** Explain how a request or record moves through it.
4. **Trade-off:** Name a limitation, cost, or operational responsibility.
5. **Failure plan:** Explain monitoring, retries, recovery, or fallback.

Keep the first answer short. Add detail when the interviewer asks or when a trade-off changes the design.

## Example: Redis Cache

**Question:** How would you use Redis to speed up product reads?

**Answer:** "I would keep the database as the source of truth and use Redis as a cache for frequently read product records. The application checks Redis first, loads from the database on a miss, then caches the result with an expiry. I would choose the expiry based on how stale product data can be, and invalidate or refresh entries when products change. If Redis is unavailable, the application can fall back to the database, with protection against a sudden surge of misses. I would monitor cache hit rate, latency, memory, and database load."

This answer works because it covers the data flow, consistency, failure behavior, and operations rather than only naming Redis.

## Example: Kafka Events

**Question:** How would you process order events asynchronously?

**Answer:** "The order service would publish an event after the order is committed. I would key records by order ID if events for one order must stay ordered. Consumer groups can let inventory, analytics, and notifications process the stream independently. Consumers should tolerate retries and duplicates, and I would monitor lag and define how poison records are handled. Kafka fits if replay and multiple independent consumers are important; a managed queue may be simpler for one task-processing workflow."

## Common Questions

### Cloud and AWS

1. What responsibility remains yours when using a managed AWS service?
2. When might you choose EC2, Lambda, or a container service?
3. How do a region and an availability zone differ?
4. How would you give an application access to one S3 bucket without embedding credentials?

### Docker and Kubernetes

1. What is the difference between a Docker image and a container?
2. How do you keep application data when a container is replaced?
3. What do a Kubernetes Deployment and Service each do?
4. What operational cost comes with adopting Kubernetes?

### Redis and Kafka

1. What is the source of truth when Redis is used as a cache?
2. What happens when a Redis key expires or memory is full?
3. What is a Kafka partition, and how does the key affect ordering?
4. How do you handle duplicate event processing?

### Delivery and Operations

1. What checks belong in a release pipeline?
2. How would you detect that a new release increased errors?
3. What is the difference between a metric, log, and trace?

## Scenario Drill: Image Upload Service

Design a simple service that accepts images and processes thumbnails asynchronously. Explain your choices aloud.

Consider:

- Where the original image is stored and how the client uploads it.
- How the API verifies that the upload is allowed.
- How a background worker learns about the new image.
- Whether Kafka, SQS, or another mechanism fits the processing workflow.
- How the worker handles retries and duplicate notifications.
- Where thumbnails are stored and delivered from.
- How containers are deployed and monitored.
- Which AWS permissions the API and worker need.
- What happens if processing is delayed or fails.

There is no single correct architecture. State assumptions, then explain the trade-offs.

## Final Checklist

- Did I connect each technology to a requirement?
- Did I explain the data or request flow?
- Did I name the source of truth?
- Did I consider permissions, failure, retries, and recovery?
- Did I mention cost and operational complexity?
- Did I avoid claiming guarantees that depend on configuration?