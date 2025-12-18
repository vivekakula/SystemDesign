# Chapter 17: Design WhatsApp

## Problem Statement

Design a real-time messaging platform like WhatsApp where users can:
- Send/receive text messages instantly
- Create group chats
- Send media (images, videos, documents)
- See online status and last seen
- Message delivery indicators (sent, delivered, read)

**Scale:**
- 2 billion users
- 100 million daily active users
- 100 billion messages per day
- Average 40 messages per user per day

---

## Step 1: Requirements Clarification

### Functional Requirements

✅ **Core features:**
- One-on-one messaging
- Group chats (up to 256 members)
- Online/offline status
- Message delivery status (single tick, double tick, blue tick)
- Last seen timestamp
- Media sharing (images, videos, documents)
- End-to-end encryption

✅ **Out of scope:**
- Voice/video calls
- Status/Stories
- Payments
- Channels

---

### Non-Functional Requirements

✅ **Low latency** - Messages delivered in < 1 second
✅ **High availability** - 99.99% uptime
✅ **Consistency** - Messages delivered in order
✅ **Persistence** - Messages not lost
✅ **Security** - End-to-end encryption
✅ **Scalability** - Billions of messages daily

---

## Step 2: Capacity Estimation

### Traffic

```
Daily active users: 100M
Messages per user per day: 40
Total messages per day: 100M × 40 = 4 billion messages/day

Messages per second: 4B / 86400 = 46,000 messages/second
Peak (3x): 138,000 messages/second
```

---

### Storage

**Messages:**
```
Each message:
- Text: 100 bytes (average)
- Metadata: 100 bytes (sender, receiver, timestamp, etc.)
- Total: 200 bytes per message

Daily: 4B messages × 200 bytes = 800 GB/day
Annual: 292 TB/year
5 years: 1.5 PB
```

**Media:**
```
30% of messages contain media
Average size: 500 KB per media

Daily media: 4B × 0.3 × 500 KB = 600 TB/day
Annual: 219 PB/year
```

**Total storage (5 years): ~1 exabyte** 💰

---

### Bandwidth

**Incoming:**
```
46,000 messages/sec × 200 bytes = 9.2 MB/second
+ Media: ~200 MB/second
Total: ~210 MB/second
```

**Outgoing:**
```
Each message delivered to 1 receiver (1-on-1)
Or multiple receivers (groups)

Assuming average 1.5 recipients per message:
46K msg/sec × 1.5 × 200 bytes = 13.8 MB/second
+ Media: ~300 MB/second
Total: ~320 MB/second
```

---

## Step 3: System Interface (API Design)

### Send Message
```
POST /api/v1/messages
{
  "from_user_id": "12345",
  "to_user_id": "67890",  // or group_id
  "message_type": "text",
  "content": "Hello!",
  "timestamp": 1704110400,
  "client_message_id": "uuid-123"  // For idempotency
}

Response: 201 Created
{
  "message_id": "msg_999",
  "timestamp": 1704110400,
  "status": "sent"
}
```

---

### Receive Messages (WebSocket)
```
// Client establishes WebSocket connection
ws://chat.whatsapp.com/user/12345?token=abc

// Server pushes messages
{
  "message_id": "msg_999",
  "from_user_id": "67890",
  "message_type": "text",
  "content": "Hello!",
  "timestamp": 1704110400
}

// Client acknowledges
{
  "message_id": "msg_999",
  "status": "delivered"
}
```

---

### Get Chat History
```
GET /api/v1/messages?chat_id=67890&limit=50&before=msg_1000

Response: 200 OK
{
  "messages": [
    {
      "message_id": "msg_999",
      "from_user_id": "67890",
      "content": "Hello!",
      "timestamp": 1704110400,
      "status": "read"
    }
  ],
  "has_more": true,
  "next_cursor": "msg_900"
}
```

---

### Update Status
```
PUT /api/v1/messages/{message_id}/status
{
  "status": "read",
  "user_id": "12345"
}

Response: 200 OK
```

---

## Step 4: Database Design

### Messages Table (Cassandra - NoSQL)

**Why Cassandra?**
- Horizontal scalability
- High write throughput
- Time-series data (messages)
- No complex joins needed

```cql
CREATE TABLE messages (
    chat_id UUID,
    message_id UUID,
    sender_id UUID,
    receiver_id UUID,
    content TEXT,
    message_type TEXT,  -- text, image, video, document
    timestamp BIGINT,
    status TEXT,  -- sent, delivered, read
    PRIMARY KEY (chat_id, timestamp, message_id)
) WITH CLUSTERING ORDER BY (timestamp DESC);

-- Query: Get recent messages for a chat
SELECT * FROM messages 
WHERE chat_id = ? 
ORDER BY timestamp DESC 
LIMIT 50;
```

---

### Users Table (PostgreSQL)

```sql
CREATE TABLE users (
    user_id BIGINT PRIMARY KEY,
    phone_number VARCHAR(20) UNIQUE NOT NULL,
    name VARCHAR(100),
    status TEXT,  -- online, offline
    last_seen TIMESTAMP,
    profile_picture_url VARCHAR(500),
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    
    INDEX idx_phone_number (phone_number)
);
```

---

### Group Chats (PostgreSQL)

```sql
CREATE TABLE groups (
    group_id BIGINT PRIMARY KEY AUTO_INCREMENT,
    name VARCHAR(100),
    created_by BIGINT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    
    FOREIGN KEY (created_by) REFERENCES users(user_id)
);

CREATE TABLE group_members (
    group_id BIGINT,
    user_id BIGINT,
    role VARCHAR(20),  -- admin, member
    joined_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    
    PRIMARY KEY (group_id, user_id),
    FOREIGN KEY (group_id) REFERENCES groups(group_id),
    FOREIGN KEY (user_id) REFERENCES users(user_id)
);
```

---

### Redis (Cache & Real-time)

**Online Users:**
```
Key: user:{user_id}:online
Value: 1
TTL: 30 seconds (heartbeat)
```

**Undelivered Messages Queue:**
```
Key: user:{user_id}:pending_messages
Value: List of message_ids
```

---

## Step 5: High-Level Design

```
┌─────────────┐              ┌─────────────┐
│  User A     │              │  User B     │
│  (Mobile)   │              │  (Mobile)   │
└──────┬──────┘              └──────┬──────┘
       │                            │
       │   WebSocket Connection     │
       └────────────┬───────────────┘
                    │
                    ▼
          ┌──────────────────┐
          │  Load Balancer   │
          └─────────┬────────┘
                    │
                    ▼
          ┌──────────────────────┐
          │  Chat Servers        │
          │  (WebSocket)         │
          └──────┬───────────────┘
                 │
      ┌──────────┼──────────┐
      │          │          │
      ▼          ▼          ▼
┌──────────┐ ┌──────────┐ ┌──────────────┐
│  Redis   │ │Cassandra │ │PostgreSQL    │
│(Sessions)│ │(Messages)│ │(Users/Groups)│
└──────────┘ └──────────┘ └──────────────┘
```

---

## Step 6: Detailed Design

### 6.1 Message Delivery Flow

**Scenario: User A sends message to User B**

```
1. User A sends message via WebSocket
   ↓
2. Chat Server receives message
   ↓
3. Generate message_id
   ↓
4. Store message in Cassandra
   ↓
5. Check if User B is online (Redis)
   ↓
6. If ONLINE:
   a. Find User B's connected server
   b. Forward message to that server
   c. Server pushes to User B via WebSocket
   d. User B acknowledges receipt
   e. Update status to "delivered"
   ↓
7. If OFFLINE:
   a. Add message to User B's pending queue (Redis)
   b. Send push notification
   c. When User B comes online, deliver pending messages
   ↓
8. Acknowledge to User A (single tick → double tick)
```

**Code Example:**
```cpp
#include <string>
#include <unordered_map>
#include <nlohmann/json.hpp>
#include <sw/redis++/redis.h>
#include <future>

using json = nlohmann::json;
using namespace sw::redis;

std::future<void> send_message(const std::string& sender_id, 
                               const std::string& receiver_id, 
                               const std::string& content) {
    // Generate message ID
    std::string message_id = generate_uuid();
    
    // Store in database
    json message = {
        {"message_id", message_id},
        {"sender_id", sender_id},
        {"receiver_id", receiver_id},
        {"content", content},
        {"timestamp", std::time(nullptr)},
        {"status", "sent"}
    };
    cassandra.insert("messages", message);
    
    // Acknowledge to sender
    co_await ws_send(sender_id, {
        {"message_id", message_id},
        {"status", "sent"}  // Single tick
    });
    
    auto redis = Redis("tcp://127.0.0.1:6379");
    
    // Check if receiver is online
    bool is_online = redis.exists("user:" + receiver_id + ":online");
    
    if (is_online) {
        // Get receiver's connected server
        auto server = redis.get("user:" + receiver_id + ":server");
        
        // Forward message
        co_await forward_to_server(*server, receiver_id, message);
        
        // Update status
        cassandra.update("messages", message_id, {{"status", "delivered"}});
        
        // Notify sender (double tick)
        co_await ws_send(sender_id, {
            {"message_id", message_id},
            {"status", "delivered"}
        });
    } else {
        // Queue for later delivery
        redis.lpush("user:" + receiver_id + ":pending", message_id);
        
        // Send push notification
        push_notification(receiver_id, "New message from User");
    }
}
```

---

### 6.2 WebSocket Connection Management

**Challenge:** 100M concurrent WebSocket connections

**Solution: Distributed WebSocket Servers**

```
┌─────────────────────────────────────────┐
│        Chat Server 1 (Node 1)           │
│  - 1M active connections                │
│  - Handles User IDs: 1M - 2M            │
└─────────────────────────────────────────┘

┌─────────────────────────────────────────┐
│        Chat Server 2 (Node 2)           │
│  - 1M active connections                │
│  - Handles User IDs: 2M - 3M            │
└─────────────────────────────────────────┘

... 100 servers total
```

**Connection Routing:**

```cpp
#include <string>
#include <vector>
#include <chrono>
#include <sw/redis++/redis.h>

using namespace sw::redis;
using namespace std::chrono;

// When user connects
void handle_connection(const std::string& user_id, WebSocket& websocket) {
    auto redis = Redis("tcp://127.0.0.1:6379");
    
    // Register in Redis
    std::string server_id = get_current_server_id();
    redis.setex(
        "user:" + user_id + ":server",
        seconds(600),  // 10 minutes TTL
        server_id
    );
    
    redis.setex(
        "user:" + user_id + ":online",
        seconds(30),  // 30 seconds (heartbeat)
        "1"
    );
    
    // Deliver pending messages
    std::vector<std::string> pending;
    redis.lrange("user:" + user_id + ":pending", 0, -1, 
                 std::back_inserter(pending));
    
    for (const auto& message_id : pending) {
        auto message = cassandra.get("messages", message_id);
        websocket.send(message);
    }
    
    // Clear pending queue
    redis.del("user:" + user_id + ":pending");
}
```

**Heartbeat:**
```cpp
#include <thread>
#include <chrono>
#include <atomic>
#include <sw/redis++/redis.h>

using namespace std::chrono;
using namespace sw::redis;

// Client sends heartbeat every 30 seconds
void heartbeat(const std::string& user_id, std::atomic<bool>& connected) {
    auto redis = Redis("tcp://127.0.0.1:6379");
    
    while (connected) {
        ws_send(user_id, {{"type", "ping"}});
        std::this_thread::sleep_for(seconds(30));
        
        // Server refreshes TTL
        redis.expire("user:" + user_id + ":online", seconds(30));
    }
}
```

---

### 6.3 Group Chat Implementation

**Challenge:** Send message to 256 members efficiently

**Solution: Fan-out on Write**

```cpp
#include <string>
#include <vector>
#include <future>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

std::future<void> send_group_message(const std::string& sender_id, 
                                     const std::string& group_id, 
                                     const std::string& content) {
    // Get all group members
    auto members = postgres.query(
        "SELECT user_id FROM group_members WHERE group_id = $1",
        group_id
    );
    
    // Generate single message
    std::string message_id = generate_uuid();
    
    // Store once in Cassandra
    json message = {
        {"message_id", message_id},
        {"sender_id", sender_id},
        {"group_id", group_id},
        {"content", content},
        {"timestamp", std::time(nullptr)}
    };
    cassandra.insert("group_messages", message);
    
    // Fan-out to all members
    std::vector<std::future<void>> tasks;
    for (const auto& member : members) {
        if (member.user_id != sender_id) {
            tasks.push_back(std::async(std::launch::async,
                deliver_to_user, member.user_id, message));
        }
    }
    
    // Wait for all parallel deliveries
    for (auto& task : tasks) {
        task.wait();
    }
}
```

**Optimization for Large Groups:**
- Use pub/sub pattern (Redis/Kafka)
- Members subscribe to group channel
- Publish once, Redis distributes to all subscribers

```cpp
#include <string>
#include <sw/redis++/redis.h>

using namespace sw::redis;

// When user joins group
void join_group(const std::string& group_id, const std::string& user_id) {
    auto redis = Redis("tcp://127.0.0.1:6379");
    redis.sadd("group:" + group_id + ":subscribers", user_id);
}

// Send group message
void send_group_message(const std::string& group_id, const std::string& message) {
    auto redis = Redis("tcp://127.0.0.1:6379");
    // Publish to channel
    redis.publish("group:" + group_id + ":messages", message);
}

// Chat servers subscribe to group channels
void subscribe_to_group(const std::string& group_id) {
    auto redis = Redis("tcp://127.0.0.1:6379");
    auto subscriber = redis.subscriber();
    subscriber.subscribe("group:" + group_id + ":messages");
    
    subscriber.consume();
    while (true) {
        subscriber.consume_and_apply(
            [](const std::string& channel, const std::string& message) {
                // Deliver to all connected users in this group
                deliver_to_connected_users(message);
            }
        );
    }
}
```

---

### 6.4 Message Status Tracking

**Three States:**
1. **Sent** (single gray tick) - Delivered to server
2. **Delivered** (double gray ticks) - Delivered to recipient's device
3. **Read** (double blue ticks) - Recipient opened chat

**Implementation:**

```cpp
#include <string>
#include <unordered_map>
#include <nlohmann/json.hpp>
#include <sw/redis++/redis.h>

using json = nlohmann::json;
using namespace sw::redis;

// Status updates
void update_message_status(const std::string& message_id, 
                          const std::string& user_id, 
                          const std::string& status) {
    // Update in database
    cassandra.update("messages", message_id, {{"status", status}});
    
    // Get message sender
    auto message = cassandra.get("messages", message_id);
    std::string sender_id = message["sender_id"];
    
    auto redis = Redis("tcp://127.0.0.1:6379");
    
    // Notify sender about status change
    if (redis.exists("user:" + sender_id + ":online")) {
        auto server = redis.get("user:" + sender_id + ":server");
        forward_to_server(*server, sender_id, {
            {"type", "status_update"},
            {"message_id", message_id},
            {"status", status}
        });
    }
}
```

**Read Receipts:**
```cpp
#include <string>
#include <vector>

// When user opens chat
void mark_messages_as_read(const std::string& user_id, const std::string& chat_id) {
    // Get all unread messages
    auto messages = cassandra.query(
        "SELECT message_id FROM messages "
        "WHERE chat_id = ? AND receiver_id = ? AND status != 'read'",
        chat_id, user_id
    );
    
    // Batch update
    for (const auto& message : messages) {
        update_message_status(message["message_id"], user_id, "read");
    }
}
```

---

### 6.5 Media Handling

**Challenge:** Don't store large files in message database

**Solution: Object Storage + CDN**

```
1. User uploads image
   ↓
2. Get presigned upload URL (S3)
   ↓
3. Upload directly to S3
   ↓
4. S3 returns file URL
   ↓
5. Send message with media_url
   {
     "message_type": "image",
     "content": "https://cdn.whatsapp.com/media/xyz.jpg",
     "thumbnail": "https://cdn.whatsapp.com/media/xyz_thumb.jpg"
   }
   ↓
6. Receiver downloads from CDN
```

**Optimization:**
- Generate thumbnails (low resolution for preview)
- Compress images/videos
- Progressive loading (show thumbnail first)

```cpp
#include <string>
#include <unordered_map>
#include <aws/s3/S3Client.h>
#include <aws/s3/model/PutObjectRequest.h>

std::unordered_map<std::string, std::string> upload_media(const std::string& user_id, 
                                                           const File& file) {
    // Generate unique filename
    std::string filename = user_id + "/" + generate_uuid() + "." + file.extension;
    
    Aws::S3::S3Client s3_client;
    
    // Upload to S3
    Aws::S3::Model::PutObjectRequest request;
    request.SetBucket("whatsapp-media");
    request.SetKey(filename);
    s3_client.PutObject(request);
    
    // Generate thumbnail
    auto thumbnail = create_thumbnail(file);
    request.SetKey(filename + "_thumb");
    s3_client.PutObject(request);
    
    return {
        {"url", "https://cdn.whatsapp.com/media/" + filename},
        {"thumbnail", "https://cdn.whatsapp.com/media/" + filename + "_thumb"}
    };
}
```

---

### 6.6 End-to-End Encryption

**Challenge:** Server should not see message content

**Solution: Signal Protocol**

```
1. Each user has key pair (public key, private key)
   ↓
2. User A encrypts message with User B's public key
   ↓
3. Server forwards encrypted message
   ↓
4. User B decrypts with their private key
```

**Implementation:**
```cpp
#include <string>
#include <openssl/rsa.h>
#include <openssl/pem.h>
#include <openssl/err.h>

// User A
void send_encrypted_message(const std::string& receiver_id, const std::string& content) {
    // Get receiver's public key
    RSA* public_key = get_public_key(receiver_id);
    
    // Encrypt message (using RSA or hybrid encryption)
    std::string encrypted_content = encrypt(content, public_key);
    
    // Send encrypted message
    send_message(receiver_id, encrypted_content);
    
    RSA_free(public_key);
}

// User B
std::string receive_encrypted_message(const Message& message) {
    // Decrypt with own private key
    RSA* private_key = get_private_key(current_user_id);
    std::string decrypted_content = decrypt(message.content, private_key);
    
    RSA_free(private_key);
    return decrypted_content;
}
```

**Server Only Sees:**
- Sender ID
- Receiver ID
- Timestamp
- Encrypted content (can't read)

---

## Step 7: Scaling Strategies

### 7.1 Database Sharding

**Shard by User ID:**
```
Shard 1: user_id % 10 == 0
Shard 2: user_id % 10 == 1
...
Shard 10: user_id % 10 == 9
```

**For Chat History:**
- Shard by chat_id (for 1-on-1: hash(user1_id, user2_id))
- All messages in same chat go to same shard
- Efficient range queries

---

### 7.2 Message Queue for Reliability

```
┌─────────────┐
│ Chat Server │
└──────┬──────┘
       │
       ▼
┌─────────────────┐
│ Message Queue   │ (Kafka)
└──────┬──────────┘
       │
       ▼
┌─────────────────┐
│ Delivery Worker │
└──────┬──────────┘
       │
       ▼
┌─────────────────┐
│  Cassandra      │
└─────────────────┘
```

**Benefits:**
- Guaranteed delivery (retry on failure)
- Decouples ingestion from storage
- Can replay messages if needed

---

### 7.3 Geo-Distribution

```
┌─────────────┐    ┌─────────────┐    ┌─────────────┐
│   US-East   │    │   Europe    │    │    Asia     │
│             │    │             │    │             │
│ Chat Servers│    │ Chat Servers│    │ Chat Servers│
└──────┬──────┘    └──────┬──────┘    └──────┬──────┘
       │                  │                  │
       └──────────────────┼──────────────────┘
                          │
                          ▼
                ┌──────────────────┐
                │ Global Database  │
                │  (Replicated)    │
                └──────────────────┘
```

**Strategy:**
- Users connect to nearest server (low latency)
- Replicate data across regions
- Use global load balancer (Anycast)

---

## Step 8: Additional Features

### 8.1 Typing Indicator

```cpp
#include <string>
#include <chrono>
#include <nlohmann/json.hpp>
#include <sw/redis++/redis.h>

using json = nlohmann::json;
using namespace sw::redis;
using namespace std::chrono;

// User starts typing
void typing_indicator(const std::string& user_id, const std::string& chat_id) {
    auto redis = Redis("tcp://127.0.0.1:6379");
    
    // Publish to Redis pub/sub
    json payload = {
        {"user_id", user_id},
        {"typing", true}
    };
    redis.publish("chat:" + chat_id + ":typing", payload.dump());
    
    // Set TTL (expires after 10 seconds)
    redis.setex("chat:" + chat_id + ":typing:" + user_id, seconds(10), "1");
}

// Other user subscribes
void subscribe_typing_indicator(const std::string& chat_id) {
    auto redis = Redis("tcp://127.0.0.1:6379");
    auto subscriber = redis.subscriber();
    subscriber.subscribe("chat:" + chat_id + ":typing");
    
    subscriber.consume();
    while (true) {
        subscriber.consume_and_apply(
            [](const std::string& channel, const std::string& msg) {
                auto message = json::parse(msg);
                display_typing_indicator(message["user_id"]);
            }
        );
    }
}
```

---

### 8.2 Message Search

**Full-Text Search (Elasticsearch):**

```cpp
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
// Using Elasticsearch C++ client or REST API

using json = nlohmann::json;

// Index messages
void index_message(const Message& message) {
    json doc = {
        {"user_id", message.user_id},
        {"content", message.content},
        {"timestamp", message.timestamp},
        {"chat_id", message.chat_id}
    };
    elasticsearch.index("messages", doc);
}

// Search
std::vector<Message> search_messages(const std::string& user_id, const std::string& query) {
    json search_query = {
        {"query", {
            {"bool", {
                {"must", {
                    {{"match", {{"content", query}}}},
                    {{"term", {{"user_id", user_id}}}}
                }}
            }}
        }},
        {"sort", {{"timestamp", "desc"}}}
    };
    
    auto results = elasticsearch.search("messages", search_query);
    return parse_search_results(results);
}
```

---

### 8.3 Message Deletion

**Challenge:** Sync deletion across devices

```cpp
#include <string>
#include <vector>
#include <unordered_map>
#include <sw/redis++/redis.h>

using namespace sw::redis;

void delete_message(const std::string& message_id, const std::string& user_id) {
    // Soft delete (mark as deleted)
    std::unordered_map<std::string, std::string> updates = {
        {"deleted", "true"},
        {"deleted_at", std::to_string(std::time(nullptr))},
        {"deleted_by", user_id}
    };
    cassandra.update("messages", message_id, updates);
    
    // Notify all participants
    std::string chat_id = get_chat_id(message_id);
    auto participants = get_participants(chat_id);
    
    auto redis = Redis("tcp://127.0.0.1:6379");
    
    for (const auto& participant : participants) {
        if (redis.exists("user:" + participant + ":online")) {
            send_event(participant, {
                {"type", "message_deleted"},
                {"message_id", message_id}
            });
        }
    }
}
```

---

## Complete Architecture Diagram

```
                     ┌──────────────┐
                     │   Clients    │
                     │  (Mobile/Web)│
                     └───────┬──────┘
                             │
                             ▼
                    ┌─────────────────┐
                    │ Global LB       │
                    │ (GeoDNS)        │
                    └────────┬────────┘
                             │
              ┌──────────────┼──────────────┐
              ▼              ▼              ▼
      ┌────────────┐  ┌────────────┐  ┌────────────┐
      │Chat Server │  │Chat Server │  │Chat Server │
      │   (WS)     │  │   (WS)     │  │   (WS)     │
      └──────┬─────┘  └──────┬─────┘  └──────┬─────┘
             │               │               │
             └───────────────┼───────────────┘
                             │
          ┌──────────────────┼──────────────────┐
          │                  │                  │
          ▼                  ▼                  ▼
    ┌──────────┐      ┌───────────┐     ┌────────────┐
    │  Redis   │      │ Cassandra │     │ PostgreSQL │
    │(Sessions)│      │(Messages) │     │(Users/Grps)│
    └──────────┘      └───────────┘     └────────────┘
          │                  │
          ▼                  ▼
    ┌──────────┐      ┌───────────┐
    │  Kafka   │      │    S3     │
    │ (Queue)  │      │  (Media)  │
    └──────────┘      └───────────┘
```

---

## Key Takeaways

✅ **WebSockets** for real-time bidirectional communication
✅ **Cassandra** for scalable message storage
✅ **Redis** for online status and message queuing
✅ **Pub/Sub** for group chat scalability
✅ **Object storage (S3)** for media files
✅ **End-to-end encryption** for privacy

---

## Interview Tips

1. **Start with WebSockets** - Core to real-time messaging
2. **Discuss message delivery guarantees** - At-least-once vs exactly-once
3. **Mention encryption** - Privacy is critical
4. **Talk about offline handling** - Users aren't always online
5. **Group chat scalability** - Different from 1-on-1

---

## Practice Questions

1. How to handle message ordering in distributed system?
2. How to detect if a message was not delivered?
3. How would you implement "Delete for everyone"?
4. How to sync messages across multiple devices (phone, web, tablet)?
5. How to handle network partitions?

---

**Next:** Chapter 18 - Design Netflix (Content Recommendation)
