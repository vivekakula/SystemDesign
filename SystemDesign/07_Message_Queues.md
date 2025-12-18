# Chapter 7: Message Queues & Async Processing

## What is a Message Queue?

A **message queue** is a system that allows different parts of your application to communicate asynchronously by sending messages.

Think of it as a **to-do list** for your system:
- Producer adds tasks to the list
- Consumers pick up and complete tasks
- Tasks processed independently, in their own time

```
Producer → [Message Queue] → Consumer
(Creates    (Stores         (Processes
 tasks)      tasks)          tasks)
```

---

## Why Use Message Queues?

### 1. **Asynchronous Processing** - Don't Make Users Wait

**Without queue:**
```cpp
#include <string>

std::string register_user(const std::string& email, const std::string& password) {
    auto user = create_user(email, password);
    send_welcome_email(user);  // Takes 3 seconds 😞
    process_analytics(user);    // Takes 2 seconds 😞
    return "Registration complete";  // User waits 5 seconds!
}
```

**With queue:**
```cpp
#include <string>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

std::string register_user(const std::string& email, const std::string& password) {
    auto user = create_user(email, password);
    
    queue.push(json{{"task", "send_email"}, {"user_id", user.id}});
    queue.push(json{{"task", "process_analytics"}, {"user_id", user.id}});
    
    return "Registration complete";  // Returns in 100ms! ⚡
}
```

---

### 2. **Decouple Services** - Independence

```
Order Service → [Queue] → Inventory Service
                       → Shipping Service
                       → Email Service
```

Services don't need to know about each other, just the queue.

---

### 3. **Handle Traffic Spikes** - Buffer

**Without queue:**
```
Black Friday: 10,000 orders/second → Database crashes! 💥
```

**With queue:**
```
Black Friday: 10,000 orders/second → Queue (buffers)
Queue → Processed at 1,000/second (sustainable rate)
Takes longer, but system stays up! ✅
```

---

### 4. **Reliability** - Retry Failed Tasks

```
Task fails → Automatically retried 3 times
Still fails → Moved to dead letter queue for investigation
```

---

### 5. **Load Balancing** - Multiple Consumers

```
        [Queue: 1000 tasks]
               ↓
    Consumer 1 (250 tasks)
    Consumer 2 (250 tasks)
    Consumer 3 (250 tasks)
    Consumer 4 (250 tasks)
```

---

## Key Concepts

### 1. Producer
Creates and sends messages to the queue

```cpp
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// Producer: Order service
void create_order(const OrderData& order_data) {
    auto order = save_to_database(order_data);
    
    // Send message to queue
    queue.send(json{
        {"type", "order_created"},
        {"order_id", order.id},
        {"user_id", order.user_id}
    });
}
```

---

### 2. Consumer
Receives and processes messages from the queue

```cpp
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// Consumer: Email service
void handle_order_created(const json& message) {
    auto order = get_order(message["order_id"]);
    send_confirmation_email(order);
}

// Register consumer
queue.register_consumer("order_created", handle_order_created);
```

---

### 3. Message
Data sent through the queue

```json
{
  "id": "msg_123",
  "type": "order_created",
  "timestamp": "2025-01-01T10:00:00Z",
  "payload": {
    "order_id": 456,
    "user_id": 789,
    "total": 99.99
  }
}
```

---

### 4. Queue
Storage for messages waiting to be processed

```
[Message 1] → [Message 2] → [Message 3] → ... → [Message N]
```

First In, First Out (FIFO)

---

## Message Queue Patterns

### 1. Point-to-Point (Queue)

**One message → One consumer**

```
Producer → [Queue] → Consumer
                     (only one picks it up)
```

**Example:** Process payment
```cpp
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// Only ONE consumer should process each payment
payment_queue.send(json{{"payment_id", 123}, {"amount", 99.99}});
```

**Use case:**
- Task distribution
- Load balancing
- Job processing

---

### 2. Publish-Subscribe (Topic)

**One message → Many consumers**

```
Producer → [Topic: order_created]
              ↓
         ┌────┼────┬────┐
         ↓    ↓    ↓    ↓
    Email  Inventory  Analytics  Shipping
   Service Service    Service    Service
```

**Example:** Order created event
```cpp
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// MULTIPLE services react to one event
pubsub.publish("order_created", json{
    {"order_id", 456},
    {"user_id", 789}
});

// Subscribers
void send_email(const json& message) { /* ... */ }
void update_inventory(const json& message) { /* ... */ }
void log_analytics(const json& message) { /* ... */ }

pubsub.subscribe("order_created", send_email);
pubsub.subscribe("order_created", update_inventory);
pubsub.subscribe("order_created", log_analytics);
```

**Use case:**
- Event broadcasting
- Notifications
- Real-time updates

---

### 3. Request-Reply

**Producer waits for consumer's response**

```
Producer → [Request Queue] → Consumer
         ←[Reply Queue]←
```

**Example:** Synchronous-like behavior
```cpp
#include <nlohmann/json.hpp>
#include <chrono>

using json = nlohmann::json;
using namespace std::chrono_literals;

// Producer
auto response = queue.send_and_wait(json{
    {"task", "calculate_tax"},
    {"amount", 100}
}, 5s);  // timeout=5s

// Consumer
json calculate_tax(const json& message) {
    double tax = message["amount"].get<double>() * 0.1;
    return json{{"tax", tax}};  // Sent back to producer
}

queue.register_consumer("tax_calculation", calculate_tax);
```

---

### 4. Work Queue (Task Queue)

**Distribute tasks among multiple workers**

```
Producer → [Work Queue]
              ↓
         ┌────┼────┬────┐
    Worker1  Worker2  Worker3
    (idle)   (busy)   (busy)
```

Next task goes to idle worker

**Example:** Image processing
```cpp
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// Producer
for (const auto& image : images) {
    work_queue.send(json{{"task", "resize_image"}, {"image_id", image.id}});
}

// Workers (multiple instances)
void resize_image(const json& message) {
    auto image = load_image(message["image_id"]);
    auto resized = resize(image, 800);  // width=800
    save_image(resized);
}

work_queue.register_worker(resize_image);
```

---

## Popular Message Queue Systems

### 1. RabbitMQ

**Type:** Full-featured message broker

**Strengths:**
- ✅ Rich routing capabilities
- ✅ Multiple protocols (AMQP, MQTT, STOMP)
- ✅ Management UI
- ✅ Reliable message delivery
- ✅ Priority queues

**Weaknesses:**
- ❌ Lower throughput than Kafka
- ❌ More complex setup

**Example:**
```cpp
#include <string>
#include <iostream>
#include <amqpcpp.h>  // RabbitMQ C++ client

// Connect
AMQP::Address address("amqp://localhost");
AMQP::TcpConnection connection(handler, address);
AMQP::TcpChannel channel(&connection);

// Declare queue
channel.declareQueue("tasks");

// Produce
channel.publish("", "tasks", "Process this task");

// Consume
auto callback = [](const AMQP::Message& message, 
                   uint64_t deliveryTag, 
                   bool redelivered) {
    std::cout << "Processing: " << message.body() << std::endl;
    channel.ack(deliveryTag);
};

channel.consume("tasks").onReceived(callback);
```

**Use case:** General purpose task queues, microservices communication

---

### 2. Apache Kafka

**Type:** Distributed streaming platform

**Strengths:**
- ✅ Very high throughput (millions of messages/sec)
- ✅ Horizontal scalability
- ✅ Message replay (stored on disk)
- ✅ Stream processing
- ✅ Durable (persists messages)

**Weaknesses:**
- ❌ More complex to operate
- ❌ Overkill for simple use cases
- ❌ Higher latency than RabbitMQ

**Example:**
```cpp
#include <string>
#include <iostream>
#include <librdkafka/rdkafkacpp.h>

// Producer
RdKafka::Conf* conf = RdKafka::Conf::create(RdKafka::Conf::CONF_GLOBAL);
conf->set("bootstrap.servers", "localhost:9092", errstr);
RdKafka::Producer* producer = RdKafka::Producer::create(conf, errstr);

std::string payload = R"({"order_id": 123, "total": 99.99})";
producer->produce("orders", RdKafka::Topic::PARTITION_UA,
                 RdKafka::Producer::RK_MSG_COPY,
                 payload.data(), payload.size(),
                 nullptr, nullptr);

// Consumer
RdKafka::Conf* consumer_conf = RdKafka::Conf::create(RdKafka::Conf::CONF_GLOBAL);
consumer_conf->set("bootstrap.servers", "localhost:9092", errstr);
consumer_conf->set("group.id", "email-service", errstr);

RdKafka::KafkaConsumer* consumer = RdKafka::KafkaConsumer::create(consumer_conf, errstr);
consumer->subscribe({"orders"});

while (true) {
    auto message = consumer->consume(1000);
    if (message->err() == RdKafka::ERR_NO_ERROR) {
        std::cout << "Processing: " << std::string(static_cast<const char*>(message->payload())) << std::endl;
    }
    delete message;
}
```

**Use case:**
- Event streaming
- Log aggregation
- Real-time analytics
- High-throughput scenarios

---

### 3. Redis (Pub/Sub + Lists)

**Type:** In-memory data store with messaging

**Strengths:**
- ✅ Extremely fast (in-memory)
- ✅ Simple to setup
- ✅ Multiple data structures
- ✅ Already using Redis? Free messaging!

**Weaknesses:**
- ❌ No persistence by default
- ❌ Limited message size
- ❌ Simple features vs RabbitMQ

**Example:**
```cpp
#include <string>
#include <iostream>
#include <sw/redis++/redis++.h>

sw::redis::Redis redis("tcp://127.0.0.1:6379");

// Simple queue (List)
redis.lpush("tasks", "task1");
redis.lpush("tasks", "task2");
auto task = redis.rpop("tasks");  // FIFO

// Pub/Sub
redis.publish("orders", R"({"order_id": 123})");

// Subscriber
auto subscriber = redis.subscriber();
subscriber.on_message([](std::string channel, std::string msg) {
    std::cout << "Channel: " << channel << ", Message: " << msg << std::endl;
});

subscriber.subscribe("orders");
subscriber.consume();  // Blocking call
```

**Use case:**
- Simple task queues
- Real-time notifications
- Caching + messaging in one

---

### 4. AWS SQS (Simple Queue Service)

**Type:** Managed queue service

**Strengths:**
- ✅ Fully managed (no servers)
- ✅ Auto-scaling
- ✅ Integrated with AWS ecosystem
- ✅ Dead letter queues built-in
- ✅ Pay per use

**Weaknesses:**
- ❌ AWS vendor lock-in
- ❌ Limited throughput per queue
- ❌ Not FIFO by default (need FIFO queues)

**Example:**
```cpp
#include <aws/sqs/SQSClient.h>
#include <aws/sqs/model/SendMessageRequest.h>
#include <aws/sqs/model/ReceiveMessageRequest.h>
#include <aws/sqs/model/DeleteMessageRequest.h>
#include <iostream>

Aws::SQS::SQSClient sqs_client;
std::string queue_url = "https://sqs.us-east-1.amazonaws.com/123456789/my-queue";

// Send message
Aws::SQS::Model::SendMessageRequest send_request;
send_request.SetQueueUrl(queue_url);
send_request.SetMessageBody("Task to process");
sqs_client.SendMessage(send_request);

// Receive message
Aws::SQS::Model::ReceiveMessageRequest receive_request;
receive_request.SetQueueUrl(queue_url);
receive_request.SetMaxNumberOfMessages(10);

auto outcome = sqs_client.ReceiveMessage(receive_request);
if (outcome.IsSuccess()) {
    for (const auto& message : outcome.GetResult().GetMessages()) {
        std::cout << message.GetBody() << std::endl;
        
        // Delete after processing
        Aws::SQS::Model::DeleteMessageRequest delete_request;
        delete_request.SetQueueUrl(queue_url);
        delete_request.SetReceiptHandle(message.GetReceiptHandle());
        sqs_client.DeleteMessage(delete_request);
    }
}
```

**Use case:** AWS-based applications, serverless architectures

---

### 5. Celery (Task Queue Framework)

**Type:** Python task queue framework (uses RabbitMQ/Redis as broker)

**Strengths:**
- ✅ Easy to use in Python
- ✅ Scheduled tasks (cron-like)
- ✅ Task chaining, groups
- ✅ Monitoring tools (Flower)

**Example:**
```cpp
// Note: C++ doesn't have direct Celery equivalent
// Using Redis-based task queue pattern

#include <sw/redis++/redis++.h>
#include <nlohmann/json.hpp>
#include <thread>

using json = nlohmann::json;

sw::redis::Redis redis("tcp://127.0.0.1:6379");

// Define task
void send_email(int user_id) {
    auto user = get_user(user_id);
    send_welcome_email(user);
}

// Call task asynchronously (producer)
void enqueue_send_email(int user_id) {
    json task = {{"task", "send_email"}, {"user_id", user_id}};
    redis.lpush("tasks", task.dump());
}

// Worker process
void worker() {
    while (true) {
        auto task_str = redis.brpop("tasks", std::chrono::seconds(1));
        if (task_str) {
            auto task = json::parse(task_str->second);
            if (task["task"] == "send_email") {
                send_email(task["user_id"]);
            }
        }
    }
}

// Usage
enqueue_send_email(123)

# Scheduled task
@app.task
def cleanup_old_data():
    delete_old_records()

# Schedule
from celery.schedules import crontab
app.conf.beat_schedule = {
    'cleanup-every-midnight': {
        'task': 'tasks.cleanup_old_data',
        'schedule': crontab(hour=0, minute=0),
    },
}
```

**Use case:** Python applications, periodic tasks

---

## Message Queue Features

### 1. Message Acknowledgment (ACK)

**Problem:** Consumer crashes mid-processing

**Without ACK:**
```
Queue → Consumer receives message → Message deleted from queue
Consumer crashes → Message lost! 😞
```

**With ACK:**
```
Queue → Consumer receives message
Consumer processes message
Consumer sends ACK → Queue deletes message ✅

If consumer crashes before ACK:
Message returns to queue → Another consumer picks it up
```

**Implementation:**
```cpp
#include <amqpcpp.h>
#include <iostream>

// RabbitMQ
auto callback = [&channel](const AMQP::Message& message, 
                           uint64_t deliveryTag, 
                           bool redelivered) {
    try {
        process_message(message.body());
        channel.ack(deliveryTag);  // Success!
    } catch (const std::exception& e) {
        channel.reject(deliveryTag, true);  // Retry (requeue=true)
    }
};

channel.consume("tasks").onReceived(callback);
```

---

### 2. Dead Letter Queue (DLQ)

**For messages that fail repeatedly**

```
Main Queue → Consumer fails → Retry
          → Consumer fails → Retry
          → Consumer fails → Move to DLQ
```

**Configuration:**
```cpp
#include <amqpcpp.h>
#include <map>

// After 3 failed attempts, move to DLQ
AMQP::Table args;
args["x-max-retries"] = 3;
args["x-dead-letter-exchange"] = "";
args["x-dead-letter-routing-key"] = "tasks_dlq";

channel.declareQueue("tasks", AMQP::durable, args);
```

**Benefits:**
- Don't lose failed messages
- Investigate failures separately
- Manual retry or fix issues

---

### 3. Message Priority

**Some messages are more important**

```
Priority Queue:
High priority: [Payment processing]
Medium priority: [Send notification]
Low priority: [Analytics update]
```

**Example:**
```cpp
#include <amqpcpp.h>

// RabbitMQ
AMQP::Envelope envelope("Important task");
envelope.setPriority(10);  // High priority

channel.publish("", "tasks", envelope);
```

---

### 4. Message Expiration (TTL)

**Messages that become irrelevant**

```cpp
#include <amqpcpp.h>

// Message expires after 1 hour
AMQP::Envelope envelope("This task expires soon");
envelope.setExpiration("3600000");  // 1 hour in ms

channel.publish("", "temporary_tasks", envelope);
```

---

### 5. Message Deduplication

**Prevent processing same message twice**

```cpp
#include <aws/sqs/model/SendMessageRequest.h>
#include <functional>

// AWS SQS with content-based deduplication
std::string message_content = "Same content";
std::hash<std::string> hasher;
auto dedup_id = std::to_string(hasher(message_content));

Aws::SQS::Model::SendMessageRequest request;
request.SetQueueUrl("...");
request.SetMessageBody(message_content);
request.SetMessageDeduplicationId(dedup_id);  // Same ID = deduplicated

sqs_client.SendMessage(request);
```

---

## Error Handling & Retries

### Retry Strategy

**1. Immediate Retry**
```cpp
#include <exception>
#include <iostream>

void process_task(const Data& data, int retry_count = 0) {
    const int MAX_RETRIES = 3;
    
    try {
        risky_operation(data);
    } catch (const std::exception& e) {
        if (retry_count < MAX_RETRIES) {
            process_task(data, retry_count + 1);  // Retry immediately
        } else {
            throw;  // Max retries exceeded
        }
    }
}
```

**2. Exponential Backoff**
```cpp
#include <exception>
#include <thread>
#include <chrono>
#include <cmath>

void process_task(const Data& data, int retry_count = 0) {
    const int MAX_RETRIES = 5;
    
    try {
        api_call(data);
    } catch (const std::exception& e) {
        if (retry_count < MAX_RETRIES) {
            // Wait: 1s, 2s, 4s, 8s, 16s before each retry
            int wait_seconds = std::pow(2, retry_count);
            std::this_thread::sleep_for(std::chrono::seconds(wait_seconds));
            process_task(data, retry_count + 1);
        } else {
            throw;  // Max retries exceeded
        }
    }
}
```

**3. Dead Letter Queue**
```cpp
#include <exception>

void process_task(const Data& data, int retry_count = 0) {
    const int MAX_RETRIES = 3;
    
    try {
        risky_operation(data);
    } catch (const std::exception& e) {
        if (retry_count < MAX_RETRIES) {
            process_task(data, retry_count + 1);
        } else {
            // After 3 failures → move to DLQ
            queue.send_to_dlq("failed_tasks", data);
        }
    }
}
```

---

### Idempotency

**Same message processed twice = same result**

**Problem:**
```cpp
void process_payment(int order_id, double amount) {
    charge_credit_card(amount);  // 😞 Charged twice if message duplicated!
}
```

**Solution:**
```cpp
#include <sw/redis++/redis++.h>
#include <string>

std::string process_payment(int order_id, double amount) {
    sw::redis::Redis redis("tcp://127.0.0.1:6379");
    
    // Check if already processed
    std::string key = "processed:" + std::to_string(order_id);
    if (redis.exists(key)) {
        return "Already processed";
    }
    
    charge_credit_card(amount)
    
    # Mark as processed
    redis.set(f"processed:{order_id}", True, ex=86400)  # 24 hours
```

---

## Real-World Examples

### Example 1: E-commerce Order Processing

```python
# When order is placed
@app.route('/orders', methods=['POST'])
def create_order():
    order = save_order(request.json)
    
    # Publish order_created event
    pubsub.publish('order.created', {
        'order_id': order.id,
        'user_id': order.user_id,
        'items': order.items
    })
    
    return {"status": "Order placed!"}  # Fast response!

# Multiple services react
@pubsub.subscribe('order.created')
def send_confirmation_email(event):
    send_email(event['user_id'], "Order confirmed!")

@pubsub.subscribe('order.created')
def update_inventory(event):
    for item in event['items']:
        decrease_stock(item['product_id'], item['quantity'])

@pubsub.subscribe('order.created')
def charge_payment(event):
    charge_credit_card(event['order_id'])

@pubsub.subscribe('order.created')
def create_shipping_label(event):
    generate_label(event['order_id'])
```

---

### Example 2: Video Processing (YouTube-like)

```python
# User uploads video
@app.route('/upload', methods=['POST'])
def upload_video():
    video = save_to_storage(request.files['video'])
    
    # Queue video processing jobs
    queue.send('video.process', {
        'video_id': video.id,
        'resolutions': ['1080p', '720p', '480p', '360p']
    })
    
    return {"status": "Processing started"}

# Worker processes video
@queue.consumer('video.process')
def process_video(message):
    video_id = message['video_id']
    
    for resolution in message['resolutions']:
        # Queue each resolution as separate task
        queue.send('video.transcode', {
            'video_id': video_id,
            'resolution': resolution
        })

@queue.consumer('video.transcode')
def transcode_video(message):
    video = load_video(message['video_id'])
    transcoded = transcode(video, message['resolution'])
    save_to_cdn(transcoded)
    
    # Update database
    mark_resolution_ready(message['video_id'], message['resolution'])
```

**Benefits:**
- User gets immediate response
- Long processing happens in background
- Multiple workers process in parallel
- System handles failures gracefully

---

### Example 3: Analytics Pipeline

```python
# Real-time events
@app.route('/track', methods=['POST'])
def track_event():
    event = request.json
    
    # Send to Kafka for processing
    kafka.produce('events', {
        'user_id': event['user_id'],
        'action': event['action'],
        'timestamp': time.time()
    })
    
    return {"status": "Tracked"}

# Stream processing
@kafka.consumer('events', group_id='analytics')
def process_events(messages):
    # Batch process 1000 events
    batch = []
    for message in messages:
        batch.append(message)
        
        if len(batch) >= 1000:
            # Write batch to data warehouse
            write_to_warehouse(batch)
            batch = []
```

---

## Performance Considerations

### 1. Throughput

**RabbitMQ:** ~50,000 messages/sec
**Kafka:** ~1,000,000 messages/sec
**Redis:** ~100,000 messages/sec

### 2. Latency

**RabbitMQ:** ~1-5ms
**Kafka:** ~10-50ms (higher due to disk writes)
**Redis:** ~1ms (in-memory)

### 3. Persistence

**RabbitMQ:** Optional (can persist to disk)
**Kafka:** Always persists (disk-based)
**Redis:** Optional (in-memory, can snapshot)

### 4. Ordering

**RabbitMQ:** FIFO within queue
**Kafka:** FIFO within partition
**Redis Pub/Sub:** No guarantee

---

## Monitoring Message Queues

### Key Metrics

**1. Queue Depth**
```
Number of messages waiting in queue
> 10,000 → Consumers too slow or down
```

**2. Processing Rate**
```
Messages processed per second
Should match or exceed publish rate
```

**3. Consumer Lag**
```
How far behind consumers are
Lag = Latest message offset - Consumer offset
```

**4. Error Rate**
```
Failed messages / Total messages
> 5% → Investigate issues
```

**5. Processing Time**
```
P50, P95, P99 latencies
Spike → Performance issue
```

---

## Common Mistakes

❌ **Synchronous dependencies** - Waiting for queue responses defeats the purpose
❌ **No retries** - Transient failures will lose data
❌ **Not idempotent** - Duplicate processing causes bugs
❌ **No monitoring** - Can't see when queues back up
❌ **Large messages** - Use references (IDs), not full data
❌ **No DLQ** - Failed messages lost forever
❌ **Single consumer** - Bottleneck, no parallelism

---

## Best Practices

✅ **Keep messages small** - Pass IDs, not full objects
✅ **Make operations idempotent** - Safe to retry
✅ **Use ACKs** - Don't lose messages
✅ **Set up DLQ** - Investigate failures
✅ **Monitor queue depth** - Alert when backing up
✅ **Limit retries** - Don't retry forever
✅ **Use exponential backoff** - Give external services time to recover
✅ **One task per message** - Single responsibility

---

## Key Takeaways

✅ Message queues enable asynchronous processing (don't make users wait)
✅ Decouple services for better scalability and maintainability
✅ Handle traffic spikes by buffering requests
✅ Choose right tool: RabbitMQ (general), Kafka (streaming), Redis (simple)
✅ Always implement retries and error handling
✅ Make operations idempotent (safe to run twice)
✅ Monitor queue depth and consumer lag
✅ Use dead letter queues for failed messages

## Next Steps

Continue to **08_CDN.md** to learn about content delivery networks!
