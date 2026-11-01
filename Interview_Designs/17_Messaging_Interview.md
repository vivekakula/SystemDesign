# Messaging Platform: Interview Sheet

Detailed reference: [17_Design_WhatsApp.md](../17_Design_WhatsApp.md)
Runnable C++17 demo: [messaging.cpp](cpp_demos/messaging.cpp)

## 1. Problem

Design a real-time messaging service for one-to-one and group conversations, including offline delivery and message status.

## 2. Requirements

Send and receive messages, support groups and media, show delivery/read state, and preserve per-conversation ordering. Treat end-to-end encryption as a requirement with a separate key-management design; do not invent cryptography.

## 3. Actors

Sender, recipient, group administrator, connected client, push-notification provider, and moderation/abuse systems consistent with encryption requirements.

## 4. Use Cases

Send message; deliver to online devices; queue for offline devices; acknowledge delivery/read; add or remove group members; upload and retrieve media.

## 5. Entities

User, Device, Conversation, Membership, Message, DeliveryReceipt, and MediaObject.

## 6. Relationships

A conversation has members and ordered messages. A message has one sender and a sequence within its conversation. A recipient can have multiple devices and receipts.

## 7. UML

```mermaid
classDiagram
    Conversation "1" --> "1..*" Membership
    Conversation "1" --> "0..*" Message : ordered messages
    User "1" --> "0..*" Device
    Message "1" --> "0..*" DeliveryReceipt
    Message "0..*" --> "0..1" MediaObject
```

## 8. Responsibilities

Connection gateway handles sessions; message service validates and persists; delivery service routes to devices; receipt service tracks state; media service stores encrypted blobs. C++ sketch:

```cpp
#include <cstdint>
#include <string>

struct Message {
    std::uint64_t id;
    std::uint64_t conversationId;
    std::uint64_t senderId;
    std::uint64_t sequence;
    std::string ciphertext;
};
```

The server stores and routes ciphertext when end-to-end encryption is required; clients own message decryption and key handling.

## 9. Patterns

Use a per-conversation sequence, durable queueing for offline delivery, and the transactional outbox for publishing after persistence. Define retry and deduplication semantics.

## 10. Services

Connection gateway, conversation/membership, message persistence, delivery, receipts, media storage, push notifications, and abuse controls.

## 11. Database

Partition messages by conversation and sequence; store membership and device state separately. Store media in object storage. Keep online presence ephemeral with a TTL; it is not the source of truth for message delivery.

## 12. Concurrency

Assign an ordering sequence per conversation. Make client retries idempotent with message IDs. Handle concurrent membership changes and message sends using a defined ordering rule. Delivery is commonly at-least-once, so clients deduplicate.

## 13. Scalability

Scale connection gateways horizontally and partition message storage by conversation. Group fan-out can create hotspots; use bounded batches and durable delivery queues. Monitor delivery latency, queue age, and reconnect storms.

## 14. Extensions

Add voice/video calls, channels, stories, or payments as separate workflows with their own privacy and availability requirements.