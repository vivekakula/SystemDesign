# Chapter 31: Design Hotel Booking System (OYO / Booking.com / Airbnb)

## Problem Statement

Design a hotel booking platform where users can:
- Search for available hotels by location and date range
- View room types, prices, and amenities
- Book a room and pay
- Cancel bookings within a policy window
- Manage upcoming stays

**Scale:**
- 20 million users
- 500,000 hotels with 30 million rooms globally
- 2 million bookings per day
- Peak: 100,000 concurrent users (holidays, festivals)

---

## Step 1: Requirements Clarification

### Functional Requirements

**Customer:**
- Search hotels by city, check-in date, check-out date, number of guests
- Filter by price, star rating, amenities, distance from landmark
- View room details, photos, policies
- Book a room and pay
- Cancel booking (subject to policy)
- View booking history and upcoming stays

**Hotel Manager:**
- Add / update hotel and room information
- Set pricing per room type per date (dynamic pricing)
- Set cancellation policy
- View occupancy and upcoming check-ins

**Out of scope:**
- Loyalty points, travel packages
- Flight + hotel bundles
- Reviews (can be added later)
- Concierge requests (room service, taxi)

---

### Non-Functional Requirements

- **Strong consistency** — No double booking of the same room for the same date (CRITICAL)
- **High availability** — 99.99% uptime, booking failures = direct revenue loss
- **Low latency** — Search results < 500ms even with date-range filtering
- **Scalability** — 30M rooms × 365 dates = ~11 billion inventory records
- **Eventual consistency acceptable for** — Hotel descriptions, photos, reviews

---

## Step 2: Capacity Estimation

### Traffic

```
Daily bookings:             2,000,000
Bookings per second:        2M / 86400 = ~23/s
Peak bookings/second:       ~230/s (10x spike)

Search requests:            50x bookings = 1,150 QPS (searches don't all lead to bookings)
Room availability checks:   100x bookings = 2,300 QPS
```

### Storage

```
Hotels:          500K × 2 KB          = 1 GB
Rooms:           30M × 500 bytes      = 15 GB
Inventory:       30M rooms × 365 days = 10.95B rows
                 Per row: 50 bytes    = ~500 GB (just inventory!)
Bookings:        2M/day × 1 KB        = 2 GB/day = 730 GB/year
Photos:          Object storage (S3), not in DB
```

**Key challenge:** 11 billion inventory rows. We'll discuss how to handle this.

---

## Step 3: API Design

```
# Search available hotels
GET /api/v1/hotels/search
  ?city=Bangalore
  &checkin=2026-05-10
  &checkout=2026-05-13
  &guests=2
  &min_price=1000
  &max_price=5000
  &sort=price_asc

Response: 200 OK
{
  "hotels": [
    {
      "hotel_id": "h_001",
      "name": "Grand Hyatt",
      "star_rating": 5,
      "distance_from_center_km": 2.1,
      "starting_price_per_night": 3500.00,
      "available_room_types": ["DELUXE", "SUITE"],
      "thumbnail_url": "https://cdn.example.com/h_001/thumb.jpg"
    }
  ]
}
```

```
# Get hotel details with available room types
GET /api/v1/hotels/h_001/availability
  ?checkin=2026-05-10
  &checkout=2026-05-13
  &guests=2

Response: 200 OK
{
  "hotel_id": "h_001",
  "room_types": [
    {
      "room_type_id": "rt_deluxe",
      "name": "Deluxe Room",
      "max_guests": 2,
      "amenities": ["WiFi", "AC", "TV", "Minibar"],
      "price_per_night": 3500.00,
      "total_price": 10500.00,    // 3 nights
      "available_count": 5,
      "cancellation_policy": "FREE_BEFORE_48H"
    }
  ]
}
```

```
# Create booking
POST /api/v1/bookings
{
  "hotel_id": "h_001",
  "room_type_id": "rt_deluxe",
  "checkin_date": "2026-05-10",
  "checkout_date": "2026-05-13",
  "guest_count": 2,
  "primary_guest": {
    "name": "Priya Sharma",
    "email": "priya@example.com",
    "phone": "+91-9876543210"
  },
  "payment_method": "CREDIT_CARD",
  "card_token": "tok_visa_xxxx"
}

Response: 201 Created
{
  "booking_id": "bk_abc123",
  "confirmation_number": "GH-78901",
  "status": "CONFIRMED",
  "total_amount": 10500.00,
  "checkin_date": "2026-05-10",
  "checkout_date": "2026-05-13"
}
```

```
# Cancel booking
DELETE /api/v1/bookings/bk_abc123

Response: 200 OK
{
  "booking_id": "bk_abc123",
  "status": "CANCELLED",
  "refund_amount": 10500.00,   // Full refund if > 48h before check-in
  "refund_timeline": "3-5 business days"
}
```

---

## Step 4: Database Design

### Core Tables

```sql
-- Hotels
CREATE TABLE hotels (
    hotel_id        VARCHAR(36) PRIMARY KEY,
    name            VARCHAR(200) NOT NULL,
    city            VARCHAR(100) NOT NULL,
    address         TEXT,
    lat             DECIMAL(9,6),
    lng             DECIMAL(9,6),
    star_rating     TINYINT CHECK (star_rating BETWEEN 1 AND 5),
    description     TEXT,
    is_active       BOOLEAN DEFAULT TRUE,
    INDEX idx_city (city),
    INDEX idx_location (lat, lng)
);

-- Room Types (DELUXE, SUITE, etc.) — categories, not individual rooms
CREATE TABLE room_types (
    room_type_id        VARCHAR(36) PRIMARY KEY,
    hotel_id            VARCHAR(36) NOT NULL,
    name                VARCHAR(100) NOT NULL,  -- "Deluxe King"
    max_guests          TINYINT NOT NULL,
    total_rooms         INT NOT NULL,           -- How many rooms of this type exist
    base_price_per_night DECIMAL(10,2) NOT NULL,
    amenities           JSON,
    FOREIGN KEY (hotel_id) REFERENCES hotels(hotel_id),
    INDEX idx_hotel (hotel_id)
);

-- Inventory: availability and price per room_type per date
-- This is the KEY table — every date needs a row
CREATE TABLE room_inventory (
    room_type_id    VARCHAR(36) NOT NULL,
    date            DATE NOT NULL,
    total_rooms     INT NOT NULL,       -- copy from room_types for performance
    booked_rooms    INT NOT NULL DEFAULT 0,
    price_per_night DECIMAL(10,2) NOT NULL,  -- dynamic pricing overrides base
    PRIMARY KEY (room_type_id, date),        -- composite PK: no duplicates per date
    FOREIGN KEY (room_type_id) REFERENCES room_types(room_type_id)
);

-- Bookings
CREATE TABLE bookings (
    booking_id          VARCHAR(36) PRIMARY KEY,
    user_id             VARCHAR(36) NOT NULL,
    hotel_id            VARCHAR(36) NOT NULL,
    room_type_id        VARCHAR(36) NOT NULL,
    checkin_date        DATE NOT NULL,
    checkout_date       DATE NOT NULL,
    guest_count         TINYINT NOT NULL,
    total_amount        DECIMAL(10,2) NOT NULL,
    status  ENUM('PENDING','CONFIRMED','CANCELLED','COMPLETED') DEFAULT 'PENDING',
    cancellation_policy ENUM('NON_REFUNDABLE','FREE_BEFORE_24H','FREE_BEFORE_48H'),
    booked_at           TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    cancelled_at        TIMESTAMP,
    FOREIGN KEY (user_id) REFERENCES users(user_id),
    INDEX idx_user (user_id, booked_at DESC),
    INDEX idx_hotel_checkin (hotel_id, checkin_date)
);

-- Guest Info (separate for privacy / PII isolation)
CREATE TABLE booking_guests (
    booking_id  VARCHAR(36) PRIMARY KEY,
    name        VARCHAR(100) NOT NULL,
    email       VARCHAR(100),
    phone       VARCHAR(20),
    FOREIGN KEY (booking_id) REFERENCES bookings(booking_id)
);
```

---

## Step 5: High-Level Design

```
  ┌─────────────┐          ┌─────────────┐
  │  Customer   │          │Hotel Manager│
  │    App      │          │   Portal    │
  └──────┬──────┘          └──────┬──────┘
         │                        │
         └────────────┬───────────┘
                      ↓
             ┌─────────────────┐
             │   API Gateway   │  (Auth, Rate Limit)
             └────────┬────────┘
                      │
      ┌───────────────┼──────────────────┐
      ↓               ↓                  ↓
┌───────────┐  ┌────────────┐  ┌──────────────────┐
│  Search   │  │  Booking   │  │  Hotel/Inventory  │
│  Service  │  │  Service   │  │     Service       │
└─────┬─────┘  └─────┬──────┘  └────────┬──────────┘
      │               │                  │
      ↓               ↓                  ↓
┌───────────┐  ┌────────────┐  ┌──────────────────┐
│   Search  │  │  Payment   │  │  MySQL Primary   │
│  Index    │  │  Service   │  │  (Inventory +    │
│(Elastic.) │  └────────────┘  │   Bookings)      │
└───────────┘                  └──────────────────┘
                                         │
                               ┌─────────┴─────────┐
                               ↓                   ↓
                          Read Replica 1      Read Replica 2
                          (Search reads)      (History reads)
```

---

## Step 6: Detailed Component Design

### 6.1 The Inventory Problem

**Challenge:** A hotel with 500K room types × 365 days = 180M+ rows just for one year. For 30M rooms globally this becomes billions of rows.

**Solution: Pre-generate inventory rows on demand**

When a hotel adds a room type, generate inventory rows for the next 2 years:

```cpp
void generateInventory(const std::string& roomTypeId,
                        const Date& startDate, int daysAhead) {
    std::vector<InventoryRow> rows;
    for (int i = 0; i < daysAhead; i++) {
        Date date = startDate.addDays(i);
        rows.push_back({
            roomTypeId,
            date,
            getRoomTypeCapacity(roomTypeId),
            0,                     // booked_rooms = 0
            getBasePrice(roomTypeId, date)  // can apply weekend pricing
        });
    }
    db->batchInsert("room_inventory", rows);  // bulk insert
}
```

**Partitioning:** Partition `room_inventory` by year to keep each partition manageable:

```sql
PARTITION BY RANGE (YEAR(date)) (
    PARTITION p2025 VALUES LESS THAN (2026),
    PARTITION p2026 VALUES LESS THAN (2027),
    PARTITION p2027 VALUES LESS THAN (2028)
);
```

---

### 6.2 Preventing Double Booking (Critical!)

**Problem:** Two users book the last room simultaneously.

**Solution: Atomic decrement with a floor check**

```sql
-- Single atomic UPDATE — no SELECT needed
-- This is the booking transaction:

BEGIN TRANSACTION;

-- 1. Decrement booked_rooms for EVERY night of the stay
--    Fails (0 rows updated) if any night is already full
UPDATE room_inventory
SET booked_rooms = booked_rooms + 1
WHERE room_type_id = 'rt_deluxe'
  AND date BETWEEN '2026-05-10' AND '2026-05-12'  -- 3 nights
  AND (total_rooms - booked_rooms) >= 1;           -- room still available

-- 2. Check that ALL nights were updated (not just some)
-- rowsAffected must equal number of nights
IF rowsAffected != 3 THEN
    ROLLBACK;
    RAISE 'Room not available for all requested nights';
END IF;

-- 3. Create the booking record
INSERT INTO bookings (...) VALUES (...);

COMMIT;
```

**Why this works:**
- `UPDATE ... WHERE ... AND available >= 1` is atomic at the row level in MySQL (InnoDB).
- `FOR UPDATE SKIP LOCKED` isn't needed — the WHERE condition itself acts as the lock.
- If Night 2 gets booked by someone else between the time we check Night 1 and Night 2, the UPDATE for Night 2 simply won't update any rows, rowsAffected drops below expected, and we ROLLBACK.

---

### 6.3 Search Service

**Why not MySQL for search?**

Searching "available hotels in Bangalore, check-in May 10, checkout May 13, price < 5000" requires:
- Full-text on hotel names and descriptions
- Geo-distance filtering
- A JOIN across hotel_inventory for 3 dates
- Multiple filter conditions

MySQL JOIN across billion-row tables for every search = too slow.

**Architecture:**

```
MySQL (source of truth)
    ↓ (Kafka CDC stream on changes)
Inventory Sync Service
    ↓
Elasticsearch (search index)

Index document per room_type: {
  hotel_id, name, city, lat, lng, star_rating,
  room_type_id, price_per_night,
  available_dates: [array of dates with availability > 0]
}
```

**Search query:**

```json
{
  "query": {
    "bool": {
      "must": [
        { "term": { "city": "bangalore" } },
        {
          "terms": {
            "available_dates": ["2026-05-10", "2026-05-11", "2026-05-12"]
          }
        }
      ],
      "filter": [
        { "range": { "price_per_night": { "lte": 5000 } } },
        {
          "geo_distance": {
            "distance": "20km",
            "location": { "lat": 12.97, "lon": 77.59 }
          }
        }
      ]
    }
  }
}
```

**Note:** Elasticsearch shows "approximate" availability (may be 2-5 seconds stale). The actual availability check and booking still happens in MySQL to ensure correctness.

---

### 6.4 Cancellation and Refund Policy

```cpp
struct CancellationResult {
    double refundAmount;
    std::string reason;
};

CancellationResult calculateRefund(const Booking& booking) {
    auto now = std::chrono::system_clock::now();
    auto checkinTime = booking.checkinDate.toSystemTime();
    auto hoursUntilCheckin = std::chrono::duration_cast<std::chrono::hours>(
        checkinTime - now).count();

    switch (booking.cancellationPolicy) {
        case NON_REFUNDABLE:
            return { 0.0, "Non-refundable booking" };

        case FREE_BEFORE_24H:
            if (hoursUntilCheckin >= 24)
                return { booking.totalAmount, "Full refund" };
            else
                return { 0.0, "Cancellation window passed" };

        case FREE_BEFORE_48H:
            if (hoursUntilCheckin >= 48)
                return { booking.totalAmount, "Full refund" };
            else if (hoursUntilCheckin >= 24)
                return { booking.totalAmount * 0.5, "50% refund" };
            else
                return { 0.0, "No refund" };
    }
}
```

When a booking is cancelled, release the inventory:

```sql
UPDATE room_inventory
SET booked_rooms = booked_rooms - 1
WHERE room_type_id = 'rt_deluxe'
  AND date BETWEEN '2026-05-10' AND '2026-05-12';
```

---

## Step 7: Database Optimization

```sql
-- Fast availability check for a date range
CREATE INDEX idx_inventory_lookup
ON room_inventory(room_type_id, date, booked_rooms, total_rooms);

-- Fast search by city + availability
CREATE INDEX idx_hotel_city_active
ON hotels(city, is_active);

-- Fast upcoming stays lookup
CREATE INDEX idx_booking_checkin
ON bookings(user_id, checkin_date)
WHERE status = 'CONFIRMED';
```

### Caching Strategy

| What | Cache | TTL |
|------|-------|-----|
| Hotel static info | Redis | 1 hour |
| Search results | Redis | 2 min |
| Room type details | Redis | 10 min |
| Pricing (dynamic) | Redis | 5 min |

---

## Step 8: Edge Cases and Failure Handling

### Payment Succeeds but Booking Insert Fails
- Use a **two-phase commit** or **saga pattern**:
  1. Deduct inventory (SQL transaction)
  2. Charge payment (external API)
  3. Create booking record
  - If step 3 fails: refund payment, release inventory
  - Use an idempotency key to prevent double charge on retry

### Hotel Overbooks (Bug or Manual Override)
- Overbooking detection cron job: daily scan for `booked_rooms > total_rooms`
- Alert hotel manager and ops team
- Offer affected customers a free upgrade or full refund + compensation credit

### User Books Same Room Twice
- Unique constraint: prevent same user booking same room_type for overlapping dates
- Or: check at booking time if user already has an active booking for that hotel + dates

### Database Failover
- MySQL primary goes down → automatic failover to read replica (promoted to primary)
- Booking writes queued in Kafka during failover window (< 30 seconds typically)
- Re-attempt queued bookings once new primary is up

---

## Step 9: Summary

| Aspect | Choice | Reason |
|--------|--------|--------|
| Primary DB | MySQL | ACID, date-range queries, inventory decrement |
| Search | Elasticsearch | Geo-search + multi-filter on 500K hotels |
| Cache | Redis | Search results, pricing, session |
| Availability Check | Atomic SQL UPDATE | Prevents double booking without SELECT |
| Inventory | Pre-generated rows + partitioning | Fast date-range queries |

### Key Takeaways

1. **Inventory as rows:** One row per (room_type, date) is the correct model for availability.
2. **Atomic UPDATE beats SELECT + UPDATE:** Never read-then-write for concurrent inventory — use `UPDATE WHERE available >= 1`.
3. **Search ≠ Booking:** Use Elasticsearch for fast fuzzy search but MySQL for the actual booking transaction.
4. **Partition by time:** Billion-row inventory tables need range partitioning on date.
5. **Cancellation policy as enum:** Model clearly upfront — financial rules must be explicit in code.
