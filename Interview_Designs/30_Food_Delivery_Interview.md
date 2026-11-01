# Food Delivery: Interview Sheet

Detailed reference: [30_Design_Food_Delivery.md](../30_Design_Food_Delivery.md)
Runnable C++17 demo: [food_delivery.cpp](cpp_demos/food_delivery.cpp)

## 1. Problem

Design a marketplace that lets customers order from restaurants and track delivery to their location.

## 2. Requirements

Support restaurant/menu discovery, cart and checkout, restaurant acceptance, courier assignment, status updates, payment, and tracking. Menu data can be briefly stale; order and payment state must be accurate.

## 3. Actors

Customer, restaurant staff, delivery partner, payment provider, and operations support.

## 4. Use Cases

Browse menu; place order; restaurant accepts/rejects; assign courier; pick up and deliver; update location; cancel or refund under policy.

## 5. Entities

Customer, Restaurant, MenuItem, Order, OrderLine, DeliveryPartner, Assignment, LocationUpdate, and Payment.

## 6. Relationships

An order has line items from one restaurant and one customer. It may have one active delivery assignment. A partner sends many time-stamped location updates.

## 7. UML

```mermaid
classDiagram
    Customer "1" --> "0..*" Order
    Restaurant "1" --> "0..*" Order
    Order "1" *-- "1..*" OrderLine
    Order "1" --> "0..1" Assignment
    Assignment "1" --> "1" DeliveryPartner
    Order "1" --> "0..1" Payment
```

## 8. Responsibilities

Order service owns the lifecycle; menu service owns item availability; dispatch matches couriers; tracking ingests locations; payment service handles authorization and refunds. C++ sketch:

```cpp
#include <cstdint>
#include <string>

enum class OrderStatus { Placed, Accepted, Preparing, PickedUp, Delivered, Cancelled };
struct Order { std::uint64_t id; std::uint64_t restaurantId; OrderStatus status; };

class OrderService {
public:
    bool transition(std::uint64_t orderId, OrderStatus expected, OrderStatus next);
};
```

## 9. Patterns

Use a state machine for order transitions and a Strategy for courier matching/ETA. Publish lifecycle events with an outbox so notifications and analytics can retry.

## 10. Services

Discovery/menu, cart/checkout, order, restaurant integration, courier dispatch, location tracking, payment, notification, and support.

## 11. Database

Use a relational store for orders, lines, and payment references; geospatial indexes for nearby couriers; cache for popular menus; short-retention storage for high-volume locations.

## 12. Concurrency

Use versioned state transitions to prevent invalid order updates. Make payment, acceptance, and cancellation idempotent. A courier must not receive overlapping active assignments unless the product explicitly supports batching.

## 13. Scalability

Location ingestion can dominate request volume. Partition by city/geographic cell, expire old positions, and scale dispatch by region. Track assignment latency, order-state age, courier supply, and location freshness.

## 14. Extensions

Add group orders, scheduled delivery, subscriptions, batching, or promotions as separate policy and workflow extensions.