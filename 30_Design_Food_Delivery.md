# Chapter 30: Design Food Delivery System (Zomato / Swiggy / DoorDash)

## Problem Statement

Design a food delivery platform where users can:
- Browse restaurants and menus
- Place orders
- Track their delivery in real time
- Pay online

**Scale:**
- 50 million users
- 500,000 restaurants
- 5 million orders per day
- 200,000 active delivery partners
- Peak: 200,000 concurrent orders

---

## Step 1: Requirements Clarification

### Functional Requirements

**Customer:**
- Search restaurants by location, cuisine, or name
- View menu with prices and availability
- Add items to cart and place order
- Real-time delivery tracking on a map
- Receive order status notifications (Placed → Confirmed → Preparing → Picked up → Delivered)
- Rate restaurant and delivery partner after delivery

**Restaurant:**
- Accept or reject incoming orders
- Update item availability (e.g., mark item as sold out)
- View order history and revenue

**Delivery Partner:**
- Receive delivery assignment
- Accept or reject delivery request
- Navigate to restaurant and customer
- Mark order as picked up / delivered

**Out of scope:**
- Loyalty programs, referral codes
- Subscription (Zomato Gold / DashPass)
- Table reservations
- Group ordering

---

### Non-Functional Requirements

- **Low latency** — Search results < 200ms, order placement < 500ms
- **High availability** — 99.99% uptime (orders = money, downtime is costly)
- **Real-time tracking** — Location updates every 5 seconds
- **Scalability** — Handle 10x traffic spikes during peak hours (dinner time)
- **Eventual consistency** — Menu updates can be slightly stale (acceptable)
- **Strong consistency** — Order placement and payment must be accurate

---

## Step 2: Capacity Estimation

### Traffic

```
Orders per day:          5,000,000
Orders per second:       5M / 86400 = ~58 orders/second
Peak (5x spike):         ~290 orders/second

Restaurant search QPS:   10x orders = ~580 QPS
Menu views:              20x orders = ~1,160 QPS
Location updates:        200,000 drivers × (1 update / 5s) = 40,000 updates/second
```

### Storage

```
Users:           50M × 500 bytes  = 25 GB
Restaurants:     500K × 2 KB      = 1 GB
Menu items:      10M × 1 KB       = 10 GB
Orders:          5M/day × 2 KB    = 10 GB/day = 3.6 TB/year
Location data:   short-lived, kept 7 days max = ~50 GB
```

### Bandwidth

```
Location updates: 40,000 updates/s × 100 bytes = 4 MB/s = ~35 GB/day
Order messages:   ~290/s × 2 KB = 580 KB/s (negligible)
```

---

## Step 3: API Design

### Customer APIs

```
# Search restaurants near user
GET /api/v1/restaurants?lat=12.97&lng=77.59&radius=5km&cuisine=Indian&sort=rating

Response: 200 OK
{
  "restaurants": [
    {
      "id": "r_001",
      "name": "Biryani House",
      "cuisine": ["Indian", "Biryani"],
      "rating": 4.5,
      "delivery_time_minutes": 35,
      "delivery_fee": 25.00,
      "is_open": true,
      "distance_km": 1.2
    }
  ],
  "total": 120,
  "page": 1
}
```

```
# Get restaurant menu
GET /api/v1/restaurants/r_001/menu

Response: 200 OK
{
  "restaurant_id": "r_001",
  "categories": [
    {
      "name": "Biryani",
      "items": [
        {
          "id": "item_101",
          "name": "Chicken Biryani",
          "price": 180.00,
          "is_available": true,
          "description": "Fragrant basmati rice with tender chicken"
        }
      ]
    }
  ]
}
```

```
# Place order
POST /api/v1/orders
{
  "restaurant_id": "r_001",
  "items": [
    { "item_id": "item_101", "quantity": 2 },
    { "item_id": "item_205", "quantity": 1 }
  ],
  "delivery_address": {
    "lat": 12.97,
    "lng": 77.59,
    "address_line": "42 MG Road, Bangalore"
  },
  "payment_method": "UPI",
  "coupon_code": "SAVE50"
}

Response: 201 Created
{
  "order_id": "ord_xyz789",
  "status": "PLACED",
  "estimated_delivery_minutes": 40,
  "total_amount": 385.00,
  "payment_status": "PENDING"
}
```

```
# Track order
GET /api/v1/orders/ord_xyz789/track

Response: 200 OK
{
  "order_id": "ord_xyz789",
  "status": "OUT_FOR_DELIVERY",
  "driver": {
    "name": "Ravi Kumar",
    "phone": "+91-XXXXXXXXXX",
    "rating": 4.7,
    "current_location": { "lat": 12.975, "lng": 77.592 }
  },
  "estimated_arrival_minutes": 8
}
```

---

## Step 4: Database Design

### Core Tables

```sql
-- Users
CREATE TABLE users (
    user_id     VARCHAR(36) PRIMARY KEY,
    name        VARCHAR(100) NOT NULL,
    phone       VARCHAR(15) UNIQUE NOT NULL,
    email       VARCHAR(100),
    created_at  TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- Restaurants
CREATE TABLE restaurants (
    restaurant_id   VARCHAR(36) PRIMARY KEY,
    name            VARCHAR(100) NOT NULL,
    owner_id        VARCHAR(36) NOT NULL,
    cuisine_tags    JSON,                          -- ["Indian", "Biryani"]
    address         TEXT NOT NULL,
    lat             DECIMAL(9,6) NOT NULL,
    lng             DECIMAL(9,6) NOT NULL,
    rating          DECIMAL(3,2) DEFAULT 0.0,
    is_active       BOOLEAN DEFAULT TRUE,
    created_at      TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_location (lat, lng),
    INDEX idx_active (is_active)
);

-- Menu Items
CREATE TABLE menu_items (
    item_id         VARCHAR(36) PRIMARY KEY,
    restaurant_id   VARCHAR(36) NOT NULL,
    category        VARCHAR(50),
    name            VARCHAR(100) NOT NULL,
    description     TEXT,
    price           DECIMAL(10,2) NOT NULL,
    is_available    BOOLEAN DEFAULT TRUE,
    updated_at      TIMESTAMP,
    FOREIGN KEY (restaurant_id) REFERENCES restaurants(restaurant_id),
    INDEX idx_restaurant (restaurant_id)
);

-- Orders
CREATE TABLE orders (
    order_id        VARCHAR(36) PRIMARY KEY,
    user_id         VARCHAR(36) NOT NULL,
    restaurant_id   VARCHAR(36) NOT NULL,
    driver_id       VARCHAR(36),
    status          ENUM('PLACED','CONFIRMED','PREPARING','READY',
                         'PICKED_UP','DELIVERED','CANCELLED') DEFAULT 'PLACED',
    delivery_address TEXT NOT NULL,
    delivery_lat    DECIMAL(9,6),
    delivery_lng    DECIMAL(9,6),
    subtotal        DECIMAL(10,2) NOT NULL,
    delivery_fee    DECIMAL(10,2) NOT NULL,
    discount        DECIMAL(10,2) DEFAULT 0,
    total_amount    DECIMAL(10,2) NOT NULL,
    placed_at       TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    delivered_at    TIMESTAMP,
    FOREIGN KEY (user_id) REFERENCES users(user_id),
    INDEX idx_user_orders (user_id, placed_at DESC),
    INDEX idx_status (status),
    INDEX idx_driver (driver_id)
);

-- Order Items (one row per item in an order)
CREATE TABLE order_items (
    id              BIGINT AUTO_INCREMENT PRIMARY KEY,
    order_id        VARCHAR(36) NOT NULL,
    item_id         VARCHAR(36) NOT NULL,
    item_name       VARCHAR(100) NOT NULL,  -- snapshot at order time
    unit_price      DECIMAL(10,2) NOT NULL, -- snapshot at order time
    quantity        INT NOT NULL,
    FOREIGN KEY (order_id) REFERENCES orders(order_id)
);

-- Delivery Partners
CREATE TABLE drivers (
    driver_id       VARCHAR(36) PRIMARY KEY,
    name            VARCHAR(100) NOT NULL,
    phone           VARCHAR(15) UNIQUE NOT NULL,
    rating          DECIMAL(3,2) DEFAULT 0.0,
    is_online       BOOLEAN DEFAULT FALSE,
    vehicle_type    ENUM('BICYCLE','MOTORCYCLE','CAR') NOT NULL,
    created_at      TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);
```

**Why snapshot item_name and unit_price?**
If the restaurant changes a menu price after an order is placed, the order record must still reflect what the customer paid. Never use a JOIN to a live price table for historical orders.

---

## Step 5: High-Level Design

```
  ┌──────────┐     ┌──────────┐     ┌──────────┐
  │ Customer │     │Restaurant│     │  Driver  │
  │   App    │     │  Portal  │     │   App    │
  └────┬─────┘     └────┬─────┘     └────┬─────┘
       │                │                │
       └────────────────┼────────────────┘
                        ↓
               ┌─────────────────┐
               │   API Gateway   │   (Auth, Rate Limiting, Routing)
               └────────┬────────┘
                        │
        ┌───────────────┼──────────────────┐
        ↓               ↓                  ↓
 ┌─────────────┐  ┌───────────┐   ┌───────────────┐
 │  Restaurant │  │   Order   │   │    Driver     │
 │   Service   │  │  Service  │   │   Service     │
 └──────┬──────┘  └─────┬─────┘   └───────┬───────┘
        │               │                 │
        ↓               ↓                 ↓
 ┌─────────────┐  ┌───────────┐   ┌───────────────┐
 │  Search     │  │ Payment   │   │  Location     │
 │  Service    │  │ Service   │   │  Service      │
 │(Elasticsearch│  └───────────┘   └───────────────┘
 └─────────────┘
        │               │                 │
        └───────────────┼─────────────────┘
                        ↓
              ┌──────────────────┐
              │  Message Queue   │   (Kafka)
              │  - order.placed  │
              │  - order.updated │
              │  - driver.moved  │
              └──────────────────┘
                        │
             ┌──────────┴──────────┐
             ↓                     ↓
      ┌────────────┐       ┌──────────────┐
      │Notification│       │  Analytics   │
      │  Service   │       │   Service    │
      └────────────┘       └──────────────┘
```

---

## Step 6: Detailed Component Design

### 6.1 Restaurant Search Service

Use **Elasticsearch** for full-text and geo-search.

```
Index: restaurants
Fields:
  - id, name, cuisine_tags, rating, delivery_fee
  - location: { lat, lng }   ← geo_point type in Elasticsearch
  - is_active: boolean

Query:
{
  "query": {
    "bool": {
      "must": [
        { "term": { "is_active": true } },
        { "match": { "cuisine_tags": "Indian" } }
      ],
      "filter": {
        "geo_distance": {
          "distance": "5km",
          "location": { "lat": 12.97, "lon": 77.59 }
        }
      }
    }
  },
  "sort": [{ "rating": "desc" }]
}
```

**MySQL is the source of truth.** Elasticsearch is updated via a Kafka consumer that listens to restaurant update events.

---

### 6.2 Order State Machine

An order moves through well-defined states. Never allow invalid transitions.

```
PLACED
  ↓  (restaurant accepts)
CONFIRMED
  ↓  (kitchen starts)
PREPARING
  ↓  (food is ready, driver assigned)
READY
  ↓  (driver picks up food)
PICKED_UP
  ↓  (driver arrives at door)
DELIVERED

Any state → CANCELLED  (within allowed window)
```

```cpp
class OrderStateMachine {
    static const std::unordered_map<OrderStatus, std::vector<OrderStatus>> VALID_TRANSITIONS;

public:
    bool canTransition(OrderStatus from, OrderStatus to) {
        auto it = VALID_TRANSITIONS.find(from);
        if (it == VALID_TRANSITIONS.end()) return false;
        auto& allowed = it->second;
        return std::find(allowed.begin(), allowed.end(), to) != allowed.end();
    }

    void transition(Order& order, OrderStatus newStatus) {
        if (!canTransition(order.status, newStatus)) {
            throw std::invalid_argument("Invalid order transition: " 
                + toString(order.status) + " → " + toString(newStatus));
        }
        order.status = newStatus;
        publishEvent(order, newStatus);  // Notify all interested parties
    }
};

const std::unordered_map<OrderStatus, std::vector<OrderStatus>>
OrderStateMachine::VALID_TRANSITIONS = {
    { PLACED,     { CONFIRMED, CANCELLED } },
    { CONFIRMED,  { PREPARING, CANCELLED } },
    { PREPARING,  { READY } },
    { READY,      { PICKED_UP } },
    { PICKED_UP,  { DELIVERED } },
    { DELIVERED,  {} },
    { CANCELLED,  {} }
};
```

---

### 6.3 Driver Matching Service

When an order is READY, the system needs to find the nearest available driver.

```cpp
struct DriverLocation {
    std::string driverId;
    double lat, lng;
    bool isAvailable;
};

class DriverMatchingService {
    RedisClient redis;

public:
    // Drivers continuously publish their location
    void updateDriverLocation(const std::string& driverId, double lat, double lng) {
        // Redis GEO commands - O(log N)
        redis.geoAdd("active_drivers", lat, lng, driverId);
        redis.expire("driver:" + driverId + ":location", 30); // expire if offline
    }

    std::optional<std::string> findNearestDriver(
            double restaurantLat, double restaurantLng, double radiusKm) {

        // Find drivers within radius, sorted by distance
        auto nearbyDrivers = redis.geoRadius(
            "active_drivers",
            restaurantLat, restaurantLng,
            radiusKm, "km",
            "ASC", 10  // limit to 10 nearest
        );

        for (const auto& driverId : nearbyDrivers) {
            // Try to claim driver atomically (prevents two orders claiming same driver)
            bool claimed = redis.setIfNotExists(
                "driver:" + driverId + ":assigned", "1", 300 // 5 min TTL
            );
            if (claimed) {
                return driverId;
            }
        }
        return std::nullopt; // No available driver nearby
    }
};
```

**Key insight:** Use **Redis GEO** commands. Don't query a SQL `lat/lng` column — it's too slow for 200K driver updates/second.

---

### 6.4 Real-Time Order Tracking

Use **WebSockets** (or Server-Sent Events) to push driver location to the customer.

```
Flow:
1. Customer opens "Track Order" screen → app opens WebSocket to Tracking Service
2. Driver app sends GPS update every 5 seconds → Location Service
3. Location Service publishes to Kafka topic: "driver.location.{orderId}"
4. Tracking Service (subscribed to that topic) pushes update to customer WebSocket

Customer App ←─── WebSocket ──── Tracking Service ←── Kafka ←── Driver App
```

**Why Kafka in the middle?**
- Decouples Driver App from Tracking Service
- Allows multiple consumers (tracking UI, ETA service, analytics)
- Absorbs spikes — during dinner rush, thousands of drivers update simultaneously

---

## Step 7: Database Optimization

### Indexes

```sql
-- Fast order lookup for a user
CREATE INDEX idx_user_recent_orders
ON orders(user_id, placed_at DESC);

-- Fast pending order lookup for a restaurant
CREATE INDEX idx_restaurant_active_orders
ON orders(restaurant_id, status)
WHERE status IN ('PLACED', 'CONFIRMED', 'PREPARING', 'READY');

-- Fast driver assignment lookup
CREATE INDEX idx_driver_active
ON drivers(is_online, driver_id)
WHERE is_online = TRUE;
```

### Caching Strategy

| What | Cache | TTL | Reason |
|------|-------|-----|--------|
| Restaurant details | Redis | 5 min | Changes rarely |
| Menu items | Redis | 2 min | Availability can change |
| Order status | Redis | 30 sec | Frequently polled |
| Driver location | Redis GEO | 30 sec | Real-time, short-lived |
| Search results | Redis | 1 min | Allow slight staleness |

### Read Replicas

```
MySQL Primary  ──→  Replica 1  (Order reads - customer history)
               ──→  Replica 2  (Restaurant reads - menu, analytics)
               ──→  Replica 3  (Reporting - aggregations)

Writes (order placement, status updates) → Primary only
Reads  (history, menu, search)           → Replicas
```

---

## Step 8: Edge Cases and Failure Handling

### Restaurant Rejects Order
- Order transitions to CANCELLED
- Payment is fully refunded immediately
- Customer notified via push notification + SMS

### No Driver Available
- Retry driver matching every 2 minutes for up to 10 minutes
- If still no driver: cancel order, full refund, alert restaurant ops team
- Implement a fallback to a wider search radius each retry

### Driver Goes Offline During Delivery
- System detects no location update for 2 minutes (heartbeat timeout)
- Trigger re-assignment: find another driver near the last known location
- Customer notified of delay

### Payment Failure on Order Placement
- Order stays in PENDING_PAYMENT state
- Restaurant not notified until payment is confirmed
- Retry payment up to 3 times with exponential backoff
- After 3 failures: CANCELLED, show error to customer

### Duplicate Order (user taps twice)
- Use an **idempotency key** in the request header
- Server stores idempotency keys in Redis for 24 hours
- Second request with same key returns the first order's response

---

## Step 9: Summary

| Aspect | Choice | Reason |
|--------|--------|--------|
| Primary DB | MySQL | ACID transactions for orders |
| Search | Elasticsearch | Geo-search + full-text on menus |
| Location | Redis GEO | Low-latency, in-memory geo queries |
| Messaging | Kafka | High-throughput event streaming |
| Real-time | WebSockets | Bidirectional, low-latency tracking |
| Notifications | Firebase/SNS | Push to mobile |
| Cache | Redis | Session, rate limiting, driver state |

### Key Takeaways

1. **State machines** prevent invalid order transitions — always model them explicitly.
2. **Snapshot prices** in the order table — never JOIN to live price data for history.
3. **Redis GEO** for real-time driver matching — SQL geo-queries don't scale.
4. **Kafka** between location updates and tracking — absorbs spikes and decouples services.
5. **Idempotency keys** prevent duplicate orders from impatient taps.
