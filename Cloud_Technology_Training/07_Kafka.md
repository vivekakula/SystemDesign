# 7. Apache Kafka

## The Short Version

Kafka is a distributed event-streaming platform. Producers append records to topics; consumers read those records, often at their own pace. Kafka retains records according to configuration, so a consumer can usually replay data still within the retention period.

Kafka is not simply a queue where each message disappears as soon as one consumer receives it.

## Core Terms

- **Record:** A key, value, timestamp, and optional headers.
- **Topic:** A named stream of records.
- **Partition:** An ordered log within a topic. Ordering is guaranteed within a partition, not across the whole topic.
- **Offset:** A record's position within a partition.
- **Producer:** Writes records to topics.
- **Consumer:** Reads records and tracks its progress.
- **Consumer group:** A set of consumers cooperating to process a topic. Within a group, a partition is assigned to at most one consumer at a time.
- **Broker:** A Kafka server that stores and serves partition data.
- **Replication:** Copies partition data to other brokers for availability.

```text
Producer -> Topic
             +-- Partition 0: record -> record -> record
             +-- Partition 1: record -> record -> record
                          |
                    Consumer group
```

## Partitions and Ordering

More partitions can allow more parallel processing, but increase operational overhead. A record key is commonly used to choose a partition; records with the same key can be ordered together when they map to the same partition.

Example: use `order_id` as a key when events for one order must be processed in order. This does not guarantee a global order across all orders.

Each consumer group tracks its own offsets. Adding consumers helps only while there are unassigned partitions; a group cannot process one partition concurrently with multiple consumers.

## Delivery and Duplicates

- A producer acknowledgement setting controls when the producer considers a write successful.
- Replication and in-sync replica settings affect durability and availability trade-offs.
- Consumers commonly commit offsets after processing. If a process fails between processing and committing, a record may be processed again.
- Make handlers idempotent where possible: processing the same event twice should not create an incorrect result.
- Kafka transactions and exactly-once features can help within supported Kafka processing flows, but do not automatically make arbitrary external database or API side effects exactly once.

For interviews, say what guarantee you need and explain producer acknowledgement, replication, offset commit timing, and duplicate handling. Avoid saying "exactly once" without defining its scope.

## Kafka or SQS?

| Need | Kafka often fits when... | SQS often fits when... |
|---|---|---|
| Work model | Multiple consumers need independent replayable streams | Workers need a managed task queue |
| Retention | Events should be retained for replay | Messages are removed after successful processing or retention expires |
| Operations | The team can operate or manage Kafka | The team prefers a managed AWS queue |
| Ordering | Ordering per partition/key is useful | FIFO ordering is needed with FIFO queue constraints |

These are tendencies, not hard rules. Confirm throughput, ordering, retention, cost, and integration requirements.

## Common Failure Modes

- A slow consumer falls behind and its lag grows.
- A hot partition limits parallelism.
- A poison record repeatedly fails processing.
- A consumer commits before a side effect succeeds, losing work; or commits after, causing possible duplicate work.
- Retention expires before a consumer recovers, making old records unavailable.

Monitor consumer lag, processing errors, throughput, broker health, and disk usage. Define a retry and dead-letter strategy appropriate to the workflow.

## Practice

1. What is the difference between a topic and a partition?
2. How would you preserve event order for one customer while processing many customers in parallel?
3. Why can a consumer process a message more than once?

**Interview answer:** Explain the event flow, partition key, consumer group, offset policy, and how retries or duplicates are handled.