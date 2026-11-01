# Chapter 29: Design BookMyShow (Movie Ticket Booking)

## Problem Statement

Design a movie ticket booking platform like BookMyShow where users can:
- Browse movies and showtimes
- Select seats from a seat map
- Book tickets with payment
- Prevent double booking of seats
- Handle high concurrency during blockbuster releases

**Scale:**
- 50 million users
- 10 million daily active users
- 5,000 theaters
- 100,000 shows per day
- Peak: 50,000 concurrent users booking tickets

---

## Step 1: Requirements Clarification

### Functional Requirements

✅ **Core features:**
- Browse movies by city, theater, and time
- View available seats in seat map
- Select and hold seats temporarily (10 minutes)
- Book and pay for tickets
- Cancel bookings (before showtime)
- Send booking confirmation via email/SMS
- View booking history

✅ **User roles:**
- Customers (book tickets)
- Theater admins (manage shows, pricing)
- System admin (manage theaters, movies)

✅ **Out of scope:**
- Food and beverage ordering
- Loyalty programs and offers
- Reviews and ratings
- Trailer streaming
- Social features

---

### Non-Functional Requirements

✅ **High availability** - System should be available 24/7
✅ **Strong consistency** - No double booking of seats (CRITICAL)
✅ **Low latency** - Seat selection and booking < 2 seconds
✅ **Scalability** - Handle 50K concurrent bookings
✅ **Fairness** - First-come-first-served seat allocation
✅ **Security** - Secure payment processing

---

## Step 2: Capacity Estimation

### Traffic

**Daily Stats:**
```
Daily active users: 10M
Booking rate: 10% of active users book tickets
Bookings per day: 1M bookings
Average tickets per booking: 2.5 tickets
Total tickets: 2.5M tickets/day
```

**Requests per second:**
```
Browse movies/shows: 10M users × 10 views = 100M views/day
= 100M / 86400 = ~1,200 QPS

Seat map views: 10M × 3 views = 30M views/day
= 350 QPS

Booking attempts: 1M bookings/day = 12 bookings/second
Peak (Friday evening): 10x = 120 bookings/second
Peak concurrent users selecting seats: 50,000
```

---

### Storage

**Movies Data:**
```
10,000 active movies × 5 KB = 50 MB
(title, description, genre, cast, images)
```

**Shows Data:**
```
100,000 shows/day
Show info: 500 bytes
Daily: 50 MB/day
Annual: 18 GB/year
```

**Bookings Data:**
```
1M bookings/day × 1 KB = 1 GB/day
Annual: 365 GB/year
5 years: ~2 TB
```

**Seat Lock Data (Temporary):**
```
50,000 concurrent seat selections × 500 bytes = 25 MB
(Kept in Redis, not persistent storage)
```

**Total storage (5 years): ~5 TB**

---

### Bandwidth

**Incoming:**
```
Booking requests: 120 req/sec × 1 KB = 120 KB/sec
Seat selections: 1000 req/sec × 500 bytes = 500 KB/sec
Total: < 1 MB/sec
```

**Outgoing:**
```
Movie/show listings: 1200 QPS × 5 KB = 6 MB/sec
Seat maps: 350 QPS × 10 KB = 3.5 MB/sec
Total: ~10 MB/sec
```

---

## Step 3: System Interface (API Design)

### Search Movies
```
GET /api/v1/movies?city=San_Francisco&date=2026-01-10

Response: 200 OK
{
  "movies": [
    {
      "movie_id": "movie_123",
      "title": "Inception",
      "genre": ["Sci-Fi", "Thriller"],
      "duration": 148,
      "rating": "PG-13",
      "language": "English",
      "poster_url": "https://cdn.example.com/inception.jpg"
    }
  ]
}
```

---

### Get Shows for Movie
```
GET /api/v1/movies/movie_123/shows?city=San_Francisco&date=2026-01-10

Response: 200 OK
{
  "shows": [
    {
      "show_id": "show_456",
      "theater_id": "theater_789",
      "theater_name": "AMC Metreon 16",
      "screen_name": "Screen 5",
      "show_time": "2026-01-10T19:30:00Z",
      "available_seats": 142,
      "total_seats": 200,
      "price_range": {
        "min": 12.00,
        "max": 25.00
      }
    }
  ]
}
```

---

### Get Seat Map
```
GET /api/v1/shows/show_456/seats

Response: 200 OK
{
  "show_id": "show_456",
  "layout": {
    "rows": 15,
    "columns": 20
  },
  "seats": [
    {
      "seat_id": "A1",
      "row": "A",
      "number": 1,
      "type": "REGULAR",
      "price": 12.00,
      "status": "AVAILABLE"
    },
    {
      "seat_id": "A2",
      "row": "A",
      "number": 2,
      "type": "REGULAR",
      "price": 12.00,
      "status": "BOOKED"
    },
    {
      "seat_id": "D10",
      "row": "D",
      "number": 10,
      "type": "PREMIUM",
      "price": 18.00,
      "status": "LOCKED"  // Temporarily held by another user
    }
  ]
}
```

---

### Lock Seats (Temporary Hold)
```
POST /api/v1/shows/show_456/seats/lock
{
  "seat_ids": ["D10", "D11"],
  "user_id": "user_123"
}

Response: 200 OK
{
  "lock_id": "lock_789",
  "seat_ids": ["D10", "D11"],
  "expires_at": "2026-01-10T19:15:00Z",  // 10 minutes from now
  "total_price": 36.00
}

Response: 409 Conflict (if seats already locked/booked)
{
  "error": "SEATS_NOT_AVAILABLE",
  "unavailable_seats": ["D10"],
  "message": "Some seats are no longer available"
}
```

---

### Book Tickets (Payment)
```
POST /api/v1/bookings
{
  "lock_id": "lock_789",
  "user_id": "user_123",
  "payment": {
    "method": "CREDIT_CARD",
    "card_token": "tok_xyz..."
  },
  "email": "user@example.com",
  "phone": "+1234567890"
}

Response: 201 Created
{
  "booking_id": "booking_999",
  "show_id": "show_456",
  "seat_ids": ["D10", "D11"],
  "total_amount": 36.00,
  "booking_time": "2026-01-10T19:08:00Z",
  "status": "CONFIRMED",
  "qr_code": "https://cdn.example.com/qr/booking_999.png"
}
```

---

### Cancel Booking
```
DELETE /api/v1/bookings/booking_999
{
  "user_id": "user_123",
  "reason": "CHANGE_OF_PLANS"
}

Response: 200 OK
{
  "booking_id": "booking_999",
  "refund_amount": 36.00,
  "refund_status": "PROCESSING",
  "cancelled_at": "2026-01-10T19:20:00Z"
}
```

---

## Step 4: Database Design

### Core Tables

**Movies Table:**
```sql
CREATE TABLE movies (
    movie_id VARCHAR(36) PRIMARY KEY,
    title VARCHAR(255) NOT NULL,
    description TEXT,
    duration_minutes INT NOT NULL,
    genre VARCHAR(100),
    language VARCHAR(50),
    rating VARCHAR(10),
    release_date DATE,
    poster_url VARCHAR(500),
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_release_date (release_date)
);
```

**Theaters Table:**
```sql
CREATE TABLE theaters (
    theater_id VARCHAR(36) PRIMARY KEY,
    name VARCHAR(255) NOT NULL,
    city VARCHAR(100) NOT NULL,
    address TEXT,
    latitude DECIMAL(10, 8),
    longitude DECIMAL(11, 8),
    total_screens INT NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_city (city)
);
```

**Screens Table:**
```sql
CREATE TABLE screens (
    screen_id VARCHAR(36) PRIMARY KEY,
    theater_id VARCHAR(36) NOT NULL,
    screen_name VARCHAR(50) NOT NULL,
    total_seats INT NOT NULL,
    FOREIGN KEY (theater_id) REFERENCES theaters(theater_id),
    INDEX idx_theater (theater_id)
);
```

**Shows Table:**
```sql
CREATE TABLE shows (
    show_id VARCHAR(36) PRIMARY KEY,
    movie_id VARCHAR(36) NOT NULL,
    screen_id VARCHAR(36) NOT NULL,
    show_time TIMESTAMP NOT NULL,
    end_time TIMESTAMP NOT NULL,
    base_price DECIMAL(10, 2) NOT NULL,
    status ENUM('SCHEDULED', 'SELLING', 'SOLD_OUT', 'COMPLETED', 'CANCELLED') DEFAULT 'SCHEDULED',
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (movie_id) REFERENCES movies(movie_id),
    FOREIGN KEY (screen_id) REFERENCES screens(screen_id),
    INDEX idx_movie_time (movie_id, show_time),
    INDEX idx_screen_time (screen_id, show_time)
);
```

**Seats Table (Template):**
```sql
CREATE TABLE seats (
    seat_id VARCHAR(36) PRIMARY KEY,
    screen_id VARCHAR(36) NOT NULL,
    row_name VARCHAR(5) NOT NULL,
    seat_number INT NOT NULL,
    seat_type ENUM('REGULAR', 'PREMIUM', 'VIP', 'WHEELCHAIR') NOT NULL,
    price_multiplier DECIMAL(3, 2) DEFAULT 1.00,
    FOREIGN KEY (screen_id) REFERENCES screens(screen_id),
    INDEX idx_screen (screen_id),
    UNIQUE KEY unique_seat (screen_id, row_name, seat_number)
);
```

**Show_Seats Table (Instance per show):**
```sql
CREATE TABLE show_seats (
    show_seat_id VARCHAR(36) PRIMARY KEY,
    show_id VARCHAR(36) NOT NULL,
    seat_id VARCHAR(36) NOT NULL,
    status ENUM('AVAILABLE', 'LOCKED', 'BOOKED') DEFAULT 'AVAILABLE',
    price DECIMAL(10, 2) NOT NULL,
    locked_by VARCHAR(36),
    locked_at TIMESTAMP,
    booking_id VARCHAR(36),
    version INT DEFAULT 0,  -- For optimistic locking
    FOREIGN KEY (show_id) REFERENCES shows(show_id),
    FOREIGN KEY (seat_id) REFERENCES seats(seat_id),
    INDEX idx_show_status (show_id, status),
    INDEX idx_show_seat (show_id, seat_id),
    UNIQUE KEY unique_show_seat (show_id, seat_id)
);
```

**Bookings Table:**
```sql
CREATE TABLE bookings (
    booking_id VARCHAR(36) PRIMARY KEY,
    user_id VARCHAR(36) NOT NULL,
    show_id VARCHAR(36) NOT NULL,
    num_seats INT NOT NULL,
    total_amount DECIMAL(10, 2) NOT NULL,
    booking_time TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    status ENUM('PENDING', 'CONFIRMED', 'CANCELLED', 'REFUNDED') DEFAULT 'PENDING',
    payment_id VARCHAR(36),
    email VARCHAR(255),
    phone VARCHAR(20),
    FOREIGN KEY (show_id) REFERENCES shows(show_id),
    INDEX idx_user (user_id),
    INDEX idx_show (show_id),
    INDEX idx_status (status)
);
```

**Booking_Seats Table:**
```sql
CREATE TABLE booking_seats (
    booking_seat_id VARCHAR(36) PRIMARY KEY,
    booking_id VARCHAR(36) NOT NULL,
    show_seat_id VARCHAR(36) NOT NULL,
    seat_id VARCHAR(36) NOT NULL,
    price DECIMAL(10, 2) NOT NULL,
    FOREIGN KEY (booking_id) REFERENCES bookings(booking_id),
    FOREIGN KEY (show_seat_id) REFERENCES show_seats(show_seat_id),
    INDEX idx_booking (booking_id)
);
```

**Payments Table:**
```sql
CREATE TABLE payments (
    payment_id VARCHAR(36) PRIMARY KEY,
    booking_id VARCHAR(36) NOT NULL,
    amount DECIMAL(10, 2) NOT NULL,
    payment_method ENUM('CREDIT_CARD', 'DEBIT_CARD', 'UPI', 'WALLET') NOT NULL,
    payment_status ENUM('PENDING', 'COMPLETED', 'FAILED', 'REFUNDED') DEFAULT 'PENDING',
    transaction_id VARCHAR(100),
    payment_gateway VARCHAR(50),
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (booking_id) REFERENCES bookings(booking_id),
    INDEX idx_booking (booking_id)
);
```

---

## Step 5: High-Level Design

```
┌─────────────────────────────────────────────────────────────┐
│                        Client Apps                          │
│              (Web, iOS, Android)                            │
└────────────────────────┬────────────────────────────────────┘
                         │
                         ↓
              ┌──────────────────┐
              │   CDN (Images)   │
              │   (CloudFront)   │
              └──────────────────┘
                         │
                         ↓
              ┌──────────────────┐
              │  Load Balancer   │
              └────────┬─────────┘
                       │
        ┌──────────────┼──────────────┐
        ↓              ↓              ↓
  ┌──────────┐  ┌──────────┐  ┌──────────┐
  │   API    │  │   API    │  │   API    │
  │ Server 1 │  │ Server 2 │  │ Server 3 │
  └────┬─────┘  └────┬─────┘  └────┬─────┘
       │             │              │
       └─────────────┼──────────────┘
                     │
       ┌─────────────┼─────────────┬──────────────┐
       ↓             ↓             ↓              ↓
┌────────────┐ ┌──────────┐ ┌──────────┐  ┌────────────┐
│   Movie    │ │  Booking │ │  Payment │  │  Theater   │
│  Service   │ │  Service │ │  Service │  │  Service   │
└─────┬──────┘ └────┬─────┘ └────┬─────┘  └─────┬──────┘
      │             │            │               │
      └─────────────┼────────────┼───────────────┘
                    ↓            ↓
         ┌──────────────────────────────┐
         │   Primary Database           │
         │   (PostgreSQL - Master)      │
         └───────────┬──────────────────┘
                     │
         ┌───────────┴──────────────┐
         ↓                          ↓
  ┌──────────────┐         ┌──────────────┐
  │   Read       │         │   Read       │
  │  Replica 1   │         │  Replica 2   │
  └──────────────┘         └──────────────┘
                     
                     ↓
         ┌──────────────────────┐
         │   Redis Cache        │
         │   - Seat locks       │
         │   - Show availability│
         │   - Movie metadata   │
         └──────────────────────┘
                     
                     ↓
         ┌──────────────────────┐
         │   Message Queue      │
         │   (Kafka/RabbitMQ)   │
         │   - Booking events   │
         │   - Notifications    │
         └──────────────────────┘
                     
                     ↓
         ┌──────────────────────┐
         │  Notification        │
         │  Service             │
         │  (Email/SMS)         │
         └──────────────────────┘
```

---

## Step 6: Detailed Component Design

### 6.1 Seat Locking Mechanism (CRITICAL)

**Problem:** Preventing double booking with high concurrency.

**Solution: Two-Phase Locking with Redis**

**Phase 1: Temporary Lock (Redis)**
```cpp
struct LockResult {
    bool success;
    std::optional<std::string> lockId;
    std::optional<std::chrono::system_clock::time_point> expiresAt;
    std::vector<std::string> unavailableSeats;
};

LockResult lockSeats(const std::string& showId, 
                     const std::vector<std::string>& seatIds,
                     const std::string& userId) {
    
    std::string lockKey = "seat_lock:" + showId;
    int lockDuration = 600;  // 10 minutes in seconds
    
    // Use Redis transaction for atomicity
    auto pipeline = redis->pipeline();
    
    std::vector<std::string> lockedSeats;
    std::vector<std::string> failedSeats;
    
    for (const auto& seatId : seatIds) {
        std::string seatKey = lockKey + ":" + seatId;
        
        // Try to set lock with NX (only if not exists)
        bool success = redis->setNX(seatKey, userId, lockDuration);
        
        if (success) {
            lockedSeats.push_back(seatId);
        } else {
            failedSeats.push_back(seatId);
        }
    }
    
    if (!failedSeats.empty()) {
        // Rollback: release successfully locked seats
        for (const auto& seatId : lockedSeats) {
            redis->del(lockKey + ":" + seatId);
        }
        return {false, std::nullopt, std::nullopt, failedSeats};
    }
    
    // Update database status to LOCKED
    auto query = R"(
        UPDATE show_seats 
        SET status = 'LOCKED', locked_by = ?, locked_at = NOW()
        WHERE show_id = ? AND seat_id IN (?) AND status = 'AVAILABLE'
    )";
    
    db->execute(query, userId, showId, seatIds);
    
    auto expiresAt = std::chrono::system_clock::now() + std::chrono::minutes(10);
    
    return {
        true, 
        generateLockId(), 
        expiresAt, 
        {}
    };
}
```

**Phase 2: Permanent Booking (Database)**
```cpp
struct BookingResult {
    bool success;
    std::optional<std::string> bookingId;
    std::optional<std::string> error;
};

BookingResult bookSeats(const std::string& lockId, 
                        const std::string& userId,
                        const PaymentInfo& paymentInfo) {
    
    // Verify lock is still valid
    auto lockData = getLockData(lockId);
    
    if (!lockData || lockData->userId != userId) {
        return {false, std::nullopt, "INVALID_LOCK"};
    }
    
    auto now = std::chrono::system_clock::now();
    if (now > lockData->expiresAt) {
        return {false, std::nullopt, "LOCK_EXPIRED"};
    }
    
    // Start database transaction
    auto transaction = db->beginTransaction();
    
    try {
        // Double-check seats are still locked by this user
        auto query = R"(
            SELECT show_seat_id, seat_id, price 
            FROM show_seats 
            WHERE show_id = ? AND seat_id IN (?) 
            AND status = 'LOCKED' AND locked_by = ?
            FOR UPDATE
        )";
        
        auto seats = db->query<SeatRecord>(query, 
            lockData->showId, lockData->seatIds, userId);
        
        if (seats.size() != lockData->seatIds.size()) {
            transaction->rollback();
            return {false, std::nullopt, "SEATS_NO_LONGER_AVAILABLE"};
        }
        
        // Process payment
        auto paymentResult = processPayment(paymentInfo);
        
        if (!paymentResult.success) {
            transaction->rollback();
            return {false, std::nullopt, "PAYMENT_FAILED"};
        }
        
        // Create booking
        auto bookingId = createBooking(userId, *lockData, paymentResult);
        
        // Update seats to BOOKED
        std::vector<std::string> showSeatIds;
        for (const auto& seat : seats) {
            showSeatIds.push_back(seat.showSeatId);
        }
        
        auto updateQuery = R"(
            UPDATE show_seats 
            SET status = 'BOOKED', booking_id = ? 
            WHERE show_seat_id IN (?)
        )";
        
        db->execute(updateQuery, bookingId, showSeatIds);
        
        // Release Redis locks
        for (const auto& seatId : lockData->seatIds) {
            redis->del("seat_lock:" + lockData->showId + ":" + seatId);
        }
        
        // Commit transaction
        transaction->commit();
        
        // Send confirmation (async)
        sendBookingConfirmationAsync(bookingId);
        
        return {true, bookingId, std::nullopt};
        
    } catch (const std::exception& e) {
        transaction->rollback();
        return {false, std::nullopt, e.what()};
    }
}
```

---

### 6.2 Lock Expiration Handler

**Background Job to Release Expired Locks:**

```cpp
void cleanupExpiredLocks() {
    // Runs every minute to clean up expired locks
    auto query = R"(
        SELECT show_id, seat_id, locked_by, locked_at 
        FROM show_seats 
        WHERE status = 'LOCKED' 
        AND locked_at < NOW() - INTERVAL 10 MINUTE
    )";
    
    auto expiredLocks = db->query<ExpiredLock>(query);
    
    for (const auto& lock : expiredLocks) {
        // Release database lock
        auto updateQuery = R"(
            UPDATE show_seats 
            SET status = 'AVAILABLE', locked_by = NULL, locked_at = NULL 
            WHERE show_id = ? AND seat_id = ? AND status = 'LOCKED'
        )";
        
        db->execute(updateQuery, lock.showId, lock.seatId);
        
        // Release Redis lock (if still exists)
        std::string redisKey = "seat_lock:" + lock.showId + ":" + lock.seatId;
        redis->del(redisKey);
        
        logger->info("Released expired lock: show={}, seat={}", 
                    lock.showId, lock.seatId);
    }
}
```

---

### 6.3 Optimistic Locking (Alternative Approach)

**Using version field to prevent race conditions:**

```sql
-- Initial state
UPDATE show_seats 
SET status = 'LOCKED', locked_by = 'user_123', version = version + 1
WHERE show_id = 'show_456' 
AND seat_id = 'A1' 
AND status = 'AVAILABLE' 
AND version = 5;

-- If rows_affected = 0, seat was taken by another user
```

**In application code:**
```cpp
struct LockSeatResult {
    bool success;
    std::optional<std::string> error;
};

LockSeatResult lockSeatOptimistic(const std::string& showId,
                                  const std::string& seatId,
                                  const std::string& userId) {
    const int maxRetries = 3;
    
    for (int attempt = 0; attempt < maxRetries; ++attempt) {
        // Read current version
        auto query = R"(
            SELECT version, status 
            FROM show_seats 
            WHERE show_id = ? AND seat_id = ?
        )";
        
        auto seat = db->queryOne<SeatVersion>(query, showId, seatId);
        
        if (seat.status != "AVAILABLE") {
            return {false, "SEAT_NOT_AVAILABLE"};
        }
        
        // Try to update with version check
        auto updateQuery = R"(
            UPDATE show_seats 
            SET status = 'LOCKED', locked_by = ?, version = version + 1
            WHERE show_id = ? AND seat_id = ? AND version = ?
        )";
        
        int rowsUpdated = db->execute(updateQuery, 
            userId, showId, seatId, seat.version);
        
        if (rowsUpdated > 0) {
            return {true, std::nullopt};
        }
        
        // Version mismatch, retry with exponential backoff
        std::this_thread::sleep_for(
            std::chrono::milliseconds(100 * (attempt + 1))
        );
    }
    
    return {false, "LOCK_FAILED_RETRY"};
}
```

---

### 6.4 Caching Strategy

**Redis Cache Structure:**

```cpp
class CacheManager {
private:
    std::shared_ptr<RedisClient> redis;
    
public:
    // Cache movie listings (1 hour TTL)
    void cacheMovies(const std::string& city, const std::vector<Movie>& movies) {
        std::string key = "movies:" + city;
        std::string value = serializeJson(movies);
        redis->setex(key, 3600, value);
    }
    
    // Cache show availability (30 seconds TTL)
    void cacheShowAvailability(const std::string& showId, 
                              const ShowAvailability& availability) {
        std::string key = "show_availability:" + showId;
        std::string value = serializeJson(availability);
        redis->setex(key, 30, value);
    }
    
    // Cache seat map (5 minutes TTL, invalidate on booking)
    void cacheSeatMap(const std::string& showId, const SeatMap& seatMap) {
        std::string key = "seat_map:" + showId;
        std::string value = serializeJson(seatMap);
        redis->setex(key, 300, value);
    }
    
    // Seat locks (10 minutes TTL)
    bool lockSeat(const std::string& showId, 
                  const std::string& seatId,
                  const std::string& userId) {
        std::string key = "seat_lock:" + showId + ":" + seatId;
        return redis->setNX(key, userId, 600);
    }
};
```

**Cache Invalidation:**
```cpp
void onBookingConfirmed(const std::string& showId, 
                       const std::vector<std::string>& seatIds) {
    // Invalidate seat map cache
    redis->del("seat_map:" + showId);
    
    // Update availability count
    std::string availKey = "show_availability:" + showId;
    redis->decrby(availKey, seatIds.size());
    
    // Remove seat locks
    for (const auto& seatId : seatIds) {
        redis->del("seat_lock:" + showId + ":" + seatId);
    }
}
```

---

## Step 7: Handling High Concurrency

### 7.1 Database Optimization

**Connection Pooling:**
```python
DATABASE_POOL_CONFIG = {
    'min_connections': 10,
    'max_connections': 100,
    'connection_timeout': 30,
    'idle_timeout': 600
}
```

**Indexes for Fast Queries:**
```sql
-- Fast lookup of available seats
CREATE INDEX idx_show_seats_available 
ON show_seats(show_id, status) 
WHERE status = 'AVAILABLE';

-- Fast lookup for booking validation
CREATE INDEX idx_show_seats_locked_by 
ON show_seats(show_id, locked_by, locked_at) 
WHERE status = 'LOCKED';

-- Composite index for show queries
CREATE INDEX idx_shows_movie_time 
ON shows(movie_id, show_time, status);
```

---

### 7.2 Rate Limiting

**Prevent abuse during high-demand shows:**

```cpp
class RateLimitExceeded : public std::runtime_error {
public:
    RateLimitExceeded(const std::string& msg) : std::runtime_error(msg) {}
};

class RateLimiter {
private:
    std::shared_ptr<RedisClient> redis;
    
public:
    RateLimiter(std::shared_ptr<RedisClient> redisClient) 
        : redis(redisClient) {}
    
    // Allow 'limit' actions per 'window' seconds per user
    bool checkRateLimit(const std::string& userId, 
                       const std::string& action,
                       int limit = 10, 
                       int window = 60) {
        std::string key = "rate_limit:" + action + ":" + userId;
        
        // Increment counter
        long long count = redis->incr(key);
        
        if (count == 1) {
            // First request, set expiration
            redis->expire(key, window);
        }
        
        if (count > limit) {
            int ttl = redis->ttl(key);
            throw RateLimitExceeded(
                "Too many " + action + " attempts. Try again in " + 
                std::to_string(ttl) + " seconds"
            );
        }
        
        return true;
    }
};

// Usage
RateLimiter rateLimiter(redisClient);
rateLimiter.checkRateLimit(userId, "seat_lock", 10, 60);
```

---

### 7.3 Queue System for Fairness

**During blockbuster releases with 100K+ concurrent users:**

```cpp
struct QueuePosition {
    long long position;
    int estimatedWait;  // in seconds
};

class BookingQueue {
private:
    std::shared_ptr<RedisClient> redis;
    
public:
    BookingQueue(std::shared_ptr<RedisClient> redisClient) 
        : redis(redisClient) {}
    
    // Add user to waiting queue
    QueuePosition addToQueue(const std::string& userId, 
                            const std::string& showId) {
        std::string queueKey = "queue:" + showId;
        long long position = redis->rpush(queueKey, userId);
        
        return {
            position,
            static_cast<int>(position * 2)  // estimated wait in seconds
        };
    }
    
    // Process queue in background worker
    void processQueue(const std::string& showId) {
        std::string queueKey = "queue:" + showId;
        
        while (true) {
            auto userId = redis->lpop(queueKey);
            
            if (!userId.has_value()) {
                break;
            }
            
            // Notify user their turn
            sendNotification(userId.value(), "Your turn to select seats!");
            
            // Give user 2 minutes to select
            std::string turnKey = "user_turn:" + showId + ":" + userId.value();
            redis->setex(turnKey, 120, "1");
            
            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
    }
};
```

---

## Step 8: Payment Processing

### 8.1 Payment Flow

```cpp
struct PaymentResult {
    bool success;
    std::optional<std::string> error;
    std::optional<std::string> transactionId;
};

struct AuthorizationResult {
    bool success;
    std::optional<std::string> authId;
    std::optional<std::string> error;
};

PaymentResult processPayment(const std::string& bookingId, 
                            const PaymentInfo& paymentInfo,
                            const BookingInfo& bookingInfo) {
    // Two-phase payment: Authorization + Capture
    
    // Phase 1: Authorize payment (hold funds)
    auto authResult = paymentGateway->authorize(
        bookingInfo.totalAmount,
        paymentInfo.cardToken,
        "Booking " + bookingId
    );
    
    if (!authResult.success) {
        return {false, authResult.error, std::nullopt};
    }
    
    // Phase 2: Capture payment (after seat confirmation)
    try {
        auto captureResult = paymentGateway->capture(
            authResult.authId.value()
        );
        
        if (captureResult.success) {
            // Update payment record
            updatePaymentStatus(bookingId, "COMPLETED", 
                              captureResult.transactionId);
            return {true, std::nullopt, captureResult.transactionId};
        } else {
            // Capture failed, void authorization
            paymentGateway->voidAuth(authResult.authId.value());
            return {false, "CAPTURE_FAILED", std::nullopt};
        }
        
    } catch (const std::exception& e) {
        // Handle errors, retry, or void
        logger->error("Payment error: {}", e.what());
        paymentGateway->voidAuth(authResult.authId.value());
        return {false, e.what(), std::nullopt};
    }
}
```

---

### 8.2 Idempotency

**Prevent duplicate bookings on retry:**

```cpp
struct BookingResponse {
    std::string bookingId;
};

class BookingService {
private:
    std::shared_ptr<Database> db;
    std::unordered_map<std::string, std::string> idempotencyCache;
    std::mutex cacheMutex;
    
    std::string generateIdempotencyKey(const std::string& userId,
                                       const std::string& showId,
                                       const std::vector<std::string>& seatIds) {
        std::string key = "booking:" + userId + ":" + showId + ":";
        for (const auto& seatId : seatIds) {
            key += seatId + ",";
        }
        return key;
    }
    
public:
    // Idempotent booking creation
    BookingResponse createBooking(const std::string& userId,
                                 const std::string& showId,
                                 const std::vector<std::string>& seatIds,
                                 const PaymentInfo& paymentInfo) {
        
        std::string idempotencyKey = generateIdempotencyKey(userId, showId, seatIds);
        
        // Check cache first
        {
            std::lock_guard<std::mutex> lock(cacheMutex);
            auto it = idempotencyCache.find(idempotencyKey);
            if (it != idempotencyCache.end()) {
                return {it->second};
            }
        }
        
        // Check if booking already exists in database
        auto query = R"(
            SELECT booking_id FROM bookings 
            WHERE user_id = ? AND show_id = ? 
            AND status IN ('CONFIRMED', 'PENDING')
            AND created_at > NOW() - INTERVAL 5 MINUTE
        )";
        
        auto existingBooking = db->queryOne<BookingRecord>(query, userId, showId);
        
        if (existingBooking) {
            std::lock_guard<std::mutex> lock(cacheMutex);
            idempotencyCache[idempotencyKey] = existingBooking->bookingId;
            return {existingBooking->bookingId};
        }
        
        // Create new booking
        auto bookingId = createNewBooking(userId, showId, seatIds, paymentInfo);
        
        // Cache the result
        {
            std::lock_guard<std::mutex> lock(cacheMutex);
            idempotencyCache[idempotencyKey] = bookingId;
        }
        
        return {bookingId};
    }
};
```

---

## Step 9: Scalability Considerations

### 9.1 Database Sharding

**Shard by show_id (or theater_id):**

```
Shard 1: Shows in Theater 1-1000
Shard 2: Shows in Theater 1001-2000
Shard 3: Shows in Theater 2001-3000
...

Benefits:
- No cross-shard transactions for seat booking
- Each show's seats are on same shard
- Easy to scale geographically
```

---

### 9.2 Read Replicas

```
Master: All writes (bookings, seat updates)
Replica 1: Movie/show listings
Replica 2: Booking history queries
Replica 3: Analytics and reporting

Route reads to replicas based on query type
```

---

### 9.3 CDN for Static Content

```
CloudFront/Akamai CDN:
- Movie posters and images
- Theater information
- Static seat maps (templates)

Benefits:
- Reduce latency for users worldwide
- Offload traffic from API servers
- Cache movie metadata
```

---

## Step 10: Monitoring and Alerts

### Key Metrics

```
- Booking success rate
- Seat lock failures (concurrency issues)
- Average booking time (end-to-end)
- Payment success rate
- Database query latency
- Redis cache hit rate
- Queue length during peak times
- Available seats per show
```

### Alerts

```
- Critical: Payment gateway down
- Critical: Database connection failures
- Warning: High seat lock contention (>10% failure rate)
- Warning: Queue length > 10,000 users
- Info: Show sold out
- Critical: Booking success rate < 90%
```

---

## Step 11: Edge Cases and Considerations

### 11.1 Show Sold Out

```cpp
void handleSoldOut(const std::string& showId) {
    // Update show status
    auto query = R"(
        UPDATE shows 
        SET status = 'SOLD_OUT' 
        WHERE show_id = ?
    )";
    
    db->execute(query, showId);
    
    // Clear cache
    redis->del("show_availability:" + showId);
    
    // Notify waitlisted users (if cancellations happen)
    notifyWaitlist(showId);
}
```

---

### 11.2 Cancellation and Refunds

```cpp
struct CancellationResult {
    bool success;
    std::optional<double> refundAmount;
    std::optional<std::string> error;
};

CancellationResult cancelBooking(const std::string& bookingId,
                                const std::string& userId) {
    auto booking = getBooking(bookingId);
    
    // Check if cancellation is allowed (e.g., 2 hours before show)
    auto now = std::chrono::system_clock::now();
    auto cutoffTime = booking.showTime - std::chrono::hours(2);
    
    if (now > cutoffTime) {
        return {false, std::nullopt, "CANCELLATION_NOT_ALLOWED"};
    }
    
    auto transaction = db->beginTransaction();
    
    try {
        // Update booking status
        auto updateBookingQuery = R"(
            UPDATE bookings 
            SET status = 'CANCELLED' 
            WHERE booking_id = ?
        )";
        
        db->execute(updateBookingQuery, bookingId);
        
        // Release seats
        auto updateSeatsQuery = R"(
            UPDATE show_seats 
            SET status = 'AVAILABLE', booking_id = NULL 
            WHERE booking_id = ?
        )";
        
        db->execute(updateSeatsQuery, bookingId);
        
        // Process refund
        double refundAmount = calculateRefund(booking);
        processRefund(booking.paymentId, refundAmount);
        
        // Invalidate cache
        redis->del("seat_map:" + booking.showId);
        
        transaction->commit();
        
        return {true, refundAmount, std::nullopt};
        
    } catch (const std::exception& e) {
        transaction->rollback();
        return {false, std::nullopt, e.what()};
    }
}
```

---

### 11.3 Partial Bookings

**What if user tries to book 4 seats but only 3 are available?**

```cpp
struct AlternativeSeatsResult {
    bool success;
    std::optional<std::string> error;
    std::optional<int> availableCount;
    std::vector<std::vector<std::string>> suggestedGroups;
    std::optional<std::vector<std::string>> seats;
};

AlternativeSeatsResult suggestAlternativeSeats(const std::string& showId,
                                               int requestedCount) {
    auto availableSeats = getAvailableSeats(showId);
    
    if (static_cast<int>(availableSeats.size()) < requestedCount) {
        // Find best alternative
        auto alternatives = findSeatGroups(availableSeats, requestedCount);
        
        return {
            false,
            "REQUESTED_SEATS_UNAVAILABLE",
            static_cast<int>(availableSeats.size()),
            alternatives,
            std::nullopt
        };
    }
    
    std::vector<std::string> selectedSeats(
        availableSeats.begin(), 
        availableSeats.begin() + requestedCount
    );
    
    return {
        true,
        std::nullopt,
        std::nullopt,
        {},
        selectedSeats
    };
}
```

---

## Step 12: Advanced Features

### 12.1 Dynamic Pricing

```cpp
class DynamicPricing {
public:
    double calculatePrice(const std::string& showId,
                         const std::string& seatType,
                         double basePrice) {
        auto show = getShowDetails(showId);
        double occupancyRate = calculateOccupancy(showId);
        
        auto now = std::chrono::system_clock::now();
        auto timeToShow = std::chrono::duration_cast<std::chrono::seconds>(
            show.showTime - now
        ).count();
        
        double multiplier = 1.0;
        
        // High demand pricing
        if (occupancyRate > 0.8) {
            multiplier *= 1.2;
        }
        
        // Last-minute booking discount
        if (timeToShow < 3600) {  // Less than 1 hour
            multiplier *= 0.9;
        }
        
        // Weekend premium
        auto timeT = std::chrono::system_clock::to_time_t(show.showTime);
        auto tm = *std::localtime(&timeT);
        if (tm.tm_wday >= 5) {  // Saturday or Sunday
            multiplier *= 1.15;
        }
        
        // Prime time (7-10 PM)
        if (tm.tm_hour >= 19 && tm.tm_hour < 22) {
            multiplier *= 1.1;
        }
        
        return std::round(basePrice * multiplier * 100.0) / 100.0;
    }
};
```

---

### 12.2 Recommendation Engine

```cpp
struct ShowRecommendation {
    std::string movieId;
    std::string title;
    std::string showId;
    std::chrono::system_clock::time_point showTime;
};

class RecommendationEngine {
private:
    std::shared_ptr<Database> db;
    
    std::vector<std::string> extractGenres(const std::vector<BookingHistory>& history) {
        // Extract preferred genres from history
        std::unordered_map<std::string, int> genreCounts;
        for (const auto& booking : history) {
            for (const auto& genre : booking.genres) {
                genreCounts[genre]++;
            }
        }
        
        std::vector<std::string> preferredGenres;
        for (const auto& [genre, count] : genreCounts) {
            if (count > 2) {
                preferredGenres.push_back(genre);
            }
        }
        return preferredGenres;
    }
    
public:
    std::vector<ShowRecommendation> recommendShows(const std::string& userId) {
        // Get user's booking history
        auto history = getUserBookings(userId);
        
        // Extract preferences
        auto preferredGenres = extractGenres(history);
        auto preferredTheaters = extractTheaters(history);
        auto preferredTimes = extractShowTimes(history);
        
        // Find similar users (collaborative filtering)
        auto similarUsers = findSimilarUsers(userId, history);
        
        // Recommend based on preferences
        auto query = R"(
            SELECT DISTINCT m.movie_id, m.title, s.show_id, s.show_time
            FROM movies m
            JOIN shows s ON m.movie_id = s.movie_id
            WHERE m.genre IN (?)
            AND s.theater_id IN (?)
            AND s.show_time > NOW()
            AND HOUR(s.show_time) IN (?)
            ORDER BY s.show_time
            LIMIT 10
        )";
        
        auto recommendations = db->query<ShowRecommendation>(
            query, preferredGenres, preferredTheaters, preferredTimes
        );
        
        return recommendations;
    }
};
```

---

## Summary

### Key Design Decisions

✅ **Two-phase locking** (Redis + Database) for seat reservation
✅ **Strong consistency** for seat booking (no overbooking)
✅ **Optimistic locking** with version field as alternative
✅ **Rate limiting** to prevent abuse during high demand
✅ **Queue system** for fairness during blockbuster releases
✅ **Idempotency** for payment and booking operations
✅ **Sharding** by theater/show for horizontal scaling

### Critical Challenges

⚠️ **Concurrency** - Multiple users selecting same seats
⚠️ **Race conditions** - Prevented with Redis locks + DB transactions
⚠️ **Lock expiration** - Background job to clean up expired locks
⚠️ **Payment failures** - Authorization + Capture pattern
⚠️ **High traffic** - Queue system, caching, read replicas

---

## Interview Tips

1. **Focus on seat booking** - This is the most critical and complex part
2. **Discuss concurrency** - How to prevent double booking?
3. **Payment flow** - Authorization vs Capture
4. **Explain trade-offs** - Strong consistency vs performance
5. **Scale considerations** - Sharding, caching, replication
6. **Edge cases** - Lock expiration, payment failure, cancellations

---

## References

- Distributed locking patterns (Redis Redlock)
- Two-phase commit for payments
- Database isolation levels
- Optimistic vs Pessimistic locking
- Rate limiting algorithms (Token bucket, Leaky bucket)
