# Chapter 28: Design Parking Lot System

## Problem Statement

Design a parking lot management system that can:
- Track available parking spots
- Handle multiple vehicle types (car, motorcycle, truck)
- Assign optimal parking spots
- Calculate parking fees
- Handle entry and exit operations
- Support multiple floors and levels

**Scale:**
- Large parking lot: 10,000+ spots
- Multiple vehicle types
- 24/7 operations
- Peak usage: 5,000 vehicles/day

---

## Step 1: Requirements Clarification

### Functional Requirements

✅ **Core features:**
- Check available parking spots by vehicle type
- Assign parking spot on entry
- Issue parking ticket with spot number and entry time
- Calculate fee based on duration and vehicle type
- Process payment and release spot
- Handle multiple floors and zones
- Display available spots on digital boards

✅ **Vehicle Types:**
- Motorcycle (Small)
- Car/Sedan (Compact, Medium)
- Large vehicles (SUV, Van)
- Truck/Bus (Extra Large)

✅ **Out of scope:**
- Reservation system
- Valet parking
- Electric vehicle charging
- Loyalty programs
- Mobile app integration

---

### Non-Functional Requirements

✅ **Concurrency** - Handle multiple vehicles entering/exiting simultaneously
✅ **Consistency** - No double allocation of parking spots (strong consistency)
✅ **Availability** - System should be available 24/7
✅ **Scalability** - Support 10,000+ spots across multiple locations
✅ **Low Latency** - Entry/exit operations < 2 seconds

---

## Step 2: Capacity Estimation

### Storage

**Parking Spot Data:**
```
Per spot:
- Spot ID: 8 bytes
- Type: 1 byte
- Floor: 2 bytes
- Status: 1 byte
- Total: ~100 bytes per spot

10,000 spots × 100 bytes = 1 MB
```

**Ticket/Transaction Data:**
```
Per ticket:
- Ticket ID: 8 bytes
- Vehicle number: 20 bytes
- Spot ID: 8 bytes
- Entry time: 8 bytes
- Exit time: 8 bytes
- Fee: 4 bytes
- Total: ~200 bytes per ticket

5,000 tickets/day × 200 bytes = 1 MB/day
Annual: 365 MB/year
5 years: ~2 GB
```

**Total storage: < 5 GB (very manageable)**

---

### Traffic

**Entry/Exit Operations:**
```
Peak hour: 500 vehicles/hour
= 500 / 3600 = 0.14 operations/second

But simultaneous operations at multiple gates:
10 entry gates × 1 vehicle/minute = 10 ops/second
Total peak: ~20-30 operations/second
```

**Spot Query:**
```
Users checking available spots: 100 requests/second
Display boards updating: 10 updates/second
Total reads: ~150 QPS
```

---

## Step 3: System Interface (API Design)

### Get Available Spots
```
GET /api/v1/parking/available?vehicle_type=CAR&floor=2

Response: 200 OK
{
  "available_spots": 45,
  "floors": [
    {
      "floor_number": 1,
      "available": 20,
      "total": 100
    },
    {
      "floor_number": 2,
      "available": 25,
      "total": 120
    }
  ]
}
```

---

### Issue Ticket (Entry)
```
POST /api/v1/parking/entry
{
  "vehicle_number": "ABC123",
  "vehicle_type": "CAR",
  "entry_gate": "GATE_A"
}

Response: 201 Created
{
  "ticket_id": "TKT_12345",
  "spot_id": "F2-C-045",
  "floor": 2,
  "entry_time": "2026-01-08T10:30:00Z",
  "vehicle_type": "CAR"
}
```

---

### Calculate Fee
```
GET /api/v1/parking/fee?ticket_id=TKT_12345

Response: 200 OK
{
  "ticket_id": "TKT_12345",
  "entry_time": "2026-01-08T10:30:00Z",
  "current_time": "2026-01-08T13:45:00Z",
  "duration_minutes": 195,
  "fee": 15.00,
  "currency": "USD"
}
```

---

### Process Exit
```
POST /api/v1/parking/exit
{
  "ticket_id": "TKT_12345",
  "payment_method": "CREDIT_CARD",
  "exit_gate": "GATE_B"
}

Response: 200 OK
{
  "ticket_id": "TKT_12345",
  "total_fee": 15.00,
  "duration_minutes": 195,
  "payment_status": "COMPLETED",
  "exit_time": "2026-01-08T13:45:00Z"
}
```

---

## Step 4: Database Design

### Core Tables

**ParkingSpot Table:**
```sql
CREATE TABLE parking_spots (
    spot_id VARCHAR(20) PRIMARY KEY,
    floor_number INT NOT NULL,
    zone VARCHAR(10),
    vehicle_type ENUM('MOTORCYCLE', 'COMPACT', 'MEDIUM', 'LARGE') NOT NULL,
    status ENUM('AVAILABLE', 'OCCUPIED', 'RESERVED', 'OUT_OF_SERVICE') DEFAULT 'AVAILABLE',
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_floor_type_status (floor_number, vehicle_type, status)
);
```

**Ticket Table:**
```sql
CREATE TABLE tickets (
    ticket_id VARCHAR(20) PRIMARY KEY,
    vehicle_number VARCHAR(20) NOT NULL,
    vehicle_type ENUM('MOTORCYCLE', 'COMPACT', 'MEDIUM', 'LARGE') NOT NULL,
    spot_id VARCHAR(20),
    entry_time TIMESTAMP NOT NULL,
    exit_time TIMESTAMP,
    entry_gate VARCHAR(10),
    exit_gate VARCHAR(10),
    fee DECIMAL(10, 2),
    status ENUM('ACTIVE', 'PAID', 'CANCELLED') DEFAULT 'ACTIVE',
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (spot_id) REFERENCES parking_spots(spot_id),
    INDEX idx_status (status),
    INDEX idx_vehicle (vehicle_number),
    INDEX idx_entry_time (entry_time)
);
```

**Payment Table:**
```sql
CREATE TABLE payments (
    payment_id VARCHAR(20) PRIMARY KEY,
    ticket_id VARCHAR(20) NOT NULL,
    amount DECIMAL(10, 2) NOT NULL,
    payment_method ENUM('CASH', 'CREDIT_CARD', 'DEBIT_CARD', 'MOBILE') NOT NULL,
    payment_status ENUM('PENDING', 'COMPLETED', 'FAILED') DEFAULT 'PENDING',
    transaction_id VARCHAR(50),
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (ticket_id) REFERENCES tickets(ticket_id)
);
```

**PricingConfig Table:**
```sql
CREATE TABLE pricing_config (
    id INT PRIMARY KEY AUTO_INCREMENT,
    vehicle_type ENUM('MOTORCYCLE', 'COMPACT', 'MEDIUM', 'LARGE') NOT NULL,
    base_fee DECIMAL(10, 2) NOT NULL,
    hourly_rate DECIMAL(10, 2) NOT NULL,
    daily_max DECIMAL(10, 2),
    effective_from TIMESTAMP NOT NULL,
    effective_to TIMESTAMP,
    INDEX idx_vehicle_effective (vehicle_type, effective_from)
);
```

---

## Step 5: High-Level Design

```
┌─────────────┐
│   Display   │ ← Available spots shown on digital boards
│    Board    │
└─────────────┘
       ↑
       │
┌──────┴──────────────────────────────────────────────┐
│                                                      │
│  ┌──────────┐      ┌──────────┐      ┌──────────┐  │
│  │  Entry   │      │  Parking │      │   Exit   │  │
│  │  Gate    │      │   Spot   │      │   Gate   │  │
│  │ Terminal │      │ Sensors  │      │ Terminal │  │
│  └────┬─────┘      └────┬─────┘      └────┬─────┘  │
│       │                 │                  │        │
│       └─────────────────┼──────────────────┘        │
│                         ↓                           │
│              ┌──────────────────┐                   │
│              │   API Gateway    │                   │
│              └────────┬─────────┘                   │
│                       │                             │
│         ┌─────────────┼─────────────┐               │
│         ↓             ↓             ↓               │
│  ┌─────────────┐ ┌─────────────┐ ┌──────────┐      │
│  │   Parking   │ │   Ticket    │ │ Payment  │      │
│  │   Service   │ │   Service   │ │ Service  │      │
│  └──────┬──────┘ └──────┬──────┘ └────┬─────┘      │
│         │               │              │            │
│         └───────────────┼──────────────┘            │
│                         ↓                           │
│              ┌──────────────────┐                   │
│              │  Database        │                   │
│              │  (PostgreSQL)    │                   │
│              └──────────────────┘                   │
│                         ↑                           │
│                         │                           │
│              ┌──────────────────┐                   │
│              │  Redis Cache     │                   │
│              │  (Available spots)│                  │
│              └──────────────────┘                   │
└─────────────────────────────────────────────────────┘
```

---

## Step 6: Detailed Component Design

### 6.1 Spot Assignment Algorithm

**Strategy Pattern based on vehicle type:**

```cpp
class ParkingStrategy {
public:
    virtual ~ParkingStrategy() = default;
    virtual std::optional<ParkingSpot> findSpot(
        VehicleType vehicleType, 
        std::optional<int> floorPreference = std::nullopt) = 0;
};

class NearestSpotStrategy : public ParkingStrategy {
public:
    // Assign nearest available spot to entrance
    std::optional<ParkingSpot> findSpot(
        VehicleType vehicleType, 
        std::optional<int> floorPreference = std::nullopt) override {
        
        // Find closest available spot from ground floor
        auto spots = getAvailableSpots(vehicleType, "floor ASC, zone ASC");
        
        if (!spots.empty()) {
            return spots[0];
        }
        return std::nullopt;
    }
};

class OptimalSpacingStrategy : public ParkingStrategy {
public:
    // Spread vehicles evenly across floors
    std::optional<ParkingSpot> findSpot(
        VehicleType vehicleType, 
        std::optional<int> floorPreference = std::nullopt) override {
        
        // Find floor with most available spots
        auto floorOccupancy = getFloorOccupancy();
        auto targetFloor = std::min_element(
            floorOccupancy.begin(), 
            floorOccupancy.end(),
            [](const auto& a, const auto& b) {
                return a.occupancyRate < b.occupancyRate;
            }
        );
        
        return getSpotOnFloor(*targetFloor, vehicleType);
    }
};
```

---

### 6.2 Spot Allocation (Concurrency Handling)

**Problem:** Multiple vehicles requesting spots simultaneously can cause double allocation.

**Solution: Optimistic Locking**

```cpp
std::optional<std::string> allocateSpot(VehicleType vehicleType) {
    while (true) {
        // Find available spot
        auto query = R"(
            SELECT spot_id, version 
            FROM parking_spots 
            WHERE vehicle_type = ? AND status = 'AVAILABLE'
            LIMIT 1 
            FOR UPDATE SKIP LOCKED
        )";
        
        auto spot = db->query<SpotRecord>(query, vehicleType);
        
        if (!spot) {
            return std::nullopt;
        }
        
        // Try to update with version check (optimistic lock)
        auto updateQuery = R"(
            UPDATE parking_spots 
            SET status = 'OCCUPIED', version = version + 1
            WHERE spot_id = ? AND version = ?
        )";
        
        int rowsUpdated = db->execute(updateQuery, spot->id, spot->version);
        
        if (rowsUpdated > 0) {
            return spot->id;
        }
        // If update failed, retry (spot was taken by another transaction)
    }
}
```

**Alternative: Database Row-Level Locking**

```sql
BEGIN TRANSACTION;

SELECT spot_id FROM parking_spots 
WHERE vehicle_type = 'CAR' AND status = 'AVAILABLE'
LIMIT 1
FOR UPDATE SKIP LOCKED;

UPDATE parking_spots 
SET status = 'OCCUPIED' 
WHERE spot_id = 'F1-C-023';

COMMIT;
```

---

### 6.3 Fee Calculation Service

```cpp
struct PricingConfig {
    double baseFee;
    double hourlyRate;
    std::optional<double> dailyMax;
};

class FeeCalculator {
private:
    std::unordered_map<VehicleType, PricingConfig> pricing;
    
public:
    FeeCalculator(const std::unordered_map<VehicleType, PricingConfig>& config) 
        : pricing(config) {}
    
    double calculateFee(const Ticket& ticket) {
        auto entryTime = ticket.entryTime;
        auto exitTime = std::chrono::system_clock::now();
        
        auto duration = std::chrono::duration_cast<std::chrono::minutes>(
            exitTime - entryTime
        );
        double durationMinutes = duration.count();
        
        VehicleType vehicleType = ticket.vehicleType;
        const auto& config = pricing[vehicleType];
        
        // Base fee for first hour
        if (durationMinutes <= 60) {
            return config.baseFee;
        }
        
        // Calculate additional hours
        int additionalHours = static_cast<int>(
            std::ceil((durationMinutes - 60) / 60.0)
        );
        double fee = config.baseFee + (additionalHours * config.hourlyRate);
        
        // Apply daily maximum cap
        if (config.dailyMax.has_value()) {
            int days = static_cast<int>(
                std::ceil(durationMinutes / (24.0 * 60.0))
            );
            double maxFee = days * config.dailyMax.value();
            fee = std::min(fee, maxFee);
        }
        
        return std::round(fee * 100.0) / 100.0;  // Round to 2 decimal places
    }
};
```

**Example Pricing:**
```cpp
std::unordered_map<VehicleType, PricingConfig> PRICING_CONFIG = {
    {VehicleType::MOTORCYCLE, {2.00, 1.00, 10.00}},
    {VehicleType::COMPACT,    {5.00, 2.50, 25.00}},
    {VehicleType::LARGE,      {10.00, 5.00, 50.00}}
};
```

---

### 6.4 Caching Strategy

**Redis Cache for Real-time Availability:**

```cpp
// Cache structure
// KEY: "available_spots:{floor}:{vehicle_type}"
// VALUE: Set of spot_ids

// On spot allocation
std::optional<std::string> allocateSpotCached(
    VehicleType vehicleType, 
    std::optional<int> floor = std::nullopt) {
    
    // Try to get from cache first
    std::string cacheKey = "available_spots:" + 
                          std::to_string(floor.value_or(0)) + ":" +
                          vehicleTypeToString(vehicleType);
    
    auto spotId = redis->spop(cacheKey);  // Atomic pop operation
    
    if (spotId.has_value()) {
        // Update database
        auto query = R"(
            UPDATE parking_spots 
            SET status = 'OCCUPIED' 
            WHERE spot_id = ?
        )";
        db->execute(query, spotId.value());
        return spotId;
    }
    
    // Cache miss, query database
    return allocateSpotFromDb(vehicleType, floor);
}

// On spot release
void releaseSpotCached(const std::string& spotId) {
    auto spot = db->getSpot(spotId);
    
    // Update database
    auto query = R"(
        UPDATE parking_spots 
        SET status = 'AVAILABLE' 
        WHERE spot_id = ?
    )";
    db->execute(query, spotId);
    
    // Add back to cache
    std::string cacheKey = "available_spots:" + 
                          std::to_string(spot.floor) + ":" +
                          vehicleTypeToString(spot.vehicleType);
    redis->sadd(cacheKey, spotId);
}
```

**Cache for Display Boards:**

```cpp
// Aggregate counts cached for 10 seconds
struct ParkingSummary {
    int totalAvailable;
    std::unordered_map<int, FloorStats> byFloor;
    std::unordered_map<VehicleType, int> byType;
};

struct FloorStats {
    int total;
    int available;
};

// KEY: "parking_summary"
// VALUE: JSON serialized ParkingSummary
// TTL: 10 seconds

ParkingSummary getParkingSummary() {
    const std::string cacheKey = "parking_summary";
    
    auto cached = redis->get(cacheKey);
    if (cached.has_value()) {
        return deserializeJson<ParkingSummary>(cached.value());
    }
    
    auto summary = computeParkingSummary();
    redis->setex(cacheKey, 10, serializeJson(summary));
    return summary;
}
```

---

## Step 7: Database Optimization

### Indexes

```sql
-- Fast lookup of available spots
CREATE INDEX idx_spot_availability 
ON parking_spots(vehicle_type, status, floor_number) 
WHERE status = 'AVAILABLE';

-- Fast ticket lookup
CREATE INDEX idx_ticket_active 
ON tickets(vehicle_number, status) 
WHERE status = 'ACTIVE';

-- Analytics queries
CREATE INDEX idx_ticket_entry_time 
ON tickets(entry_time, exit_time);
```

---

### Partitioning

**Tickets table by date (for historical data):**

```sql
-- Partition by month
CREATE TABLE tickets (
    -- columns
) PARTITION BY RANGE (YEAR(entry_time) * 100 + MONTH(entry_time)) (
    PARTITION p202601 VALUES LESS THAN (202602),
    PARTITION p202602 VALUES LESS THAN (202603),
    -- ...
);
```

---

## Step 8: Scalability Considerations

### Horizontal Scaling

**Database Sharding:**
```
Shard by location/parking lot ID
- Each parking lot has its own database
- No cross-lot queries needed
- Easy to scale geographically
```

**Service Replication:**
```
Multiple instances of each service behind load balancer
Stateless services for easy horizontal scaling
```

---

### Handling Peak Load

**Queue for Entry Processing:**
```
During peak hours, queue entry requests:
1. Issue temporary token at gate
2. Process in background
3. Send spot assignment via SMS/display
```

---

## Step 9: Additional Features

### 9.1 Reservation System

```
POST /api/v1/parking/reserve
{
  "vehicle_number": "ABC123",
  "vehicle_type": "CAR",
  "reserved_from": "2026-01-08T18:00:00Z",
  "reserved_until": "2026-01-08T22:00:00Z"
}

Response: 201 Created
{
  "reservation_id": "RES_123",
  "spot_id": "F2-C-045",
  "expires_at": "2026-01-08T18:15:00Z"  // Grace period
}
```

---

### 9.2 Dynamic Pricing

```cpp
class DynamicPricing {
private:
    std::unordered_map<VehicleType, PricingConfig> basePricing;
    
public:
    DynamicPricing(const std::unordered_map<VehicleType, PricingConfig>& config)
        : basePricing(config) {}
    
    PricingConfig getPricing(VehicleType vehicleType, 
                            const std::chrono::system_clock::time_point& timestamp) {
        auto timeT = std::chrono::system_clock::to_time_t(timestamp);
        auto tm = *std::localtime(&timeT);
        
        int hour = tm.tm_hour;
        int dayOfWeek = tm.tm_wday;  // 0 = Sunday, 6 = Saturday
        
        PricingConfig config = basePricing[vehicleType];
        
        // Peak hours (8-10 AM, 5-8 PM on weekdays)
        if (dayOfWeek >= 1 && dayOfWeek <= 5 && 
            ((hour >= 8 && hour < 10) || (hour >= 17 && hour < 20))) {
            config.baseFee *= 1.5;
            config.hourlyRate *= 1.5;
            return config;
        }
        
        // Weekend discount
        if (dayOfWeek == 0 || dayOfWeek == 6) {
            config.baseFee *= 0.8;
            config.hourlyRate *= 0.8;
            return config;
        }
        
        return config;
    }
};
```

---

### 9.3 Occupancy Prediction

```cpp
// ML model to predict parking demand
struct PredictionFeatures {
    int hour;
    int dayOfWeek;
    int month;
    bool isHoliday;
    std::string weather;
    double historicalAvg;
};

class OccupancyPredictor {
private:
    std::unique_ptr<MLModel> model;  // Your ML model interface
    
public:
    double predictDemand(const std::chrono::system_clock::time_point& timestamp,
                        const HistoricalData& historicalData) {
        auto timeT = std::chrono::system_clock::to_time_t(timestamp);
        auto tm = *std::localtime(&timeT);
        
        PredictionFeatures features{
            .hour = tm.tm_hour,
            .dayOfWeek = tm.tm_wday,
            .month = tm.tm_mon + 1,
            .isHoliday = checkHoliday(timestamp),
            .weather = getWeatherForecast(timestamp),
            .historicalAvg = getHistoricalAverage(timestamp, historicalData)
        };
        
        // Use trained ML model
        double predictedOccupancy = model->predict(features);
        return predictedOccupancy;
    }
};
```

---

## Step 10: Monitoring and Alerts

### Key Metrics

```
- Spot occupancy rate by floor/type
- Average parking duration
- Revenue per day/hour
- Entry/exit processing time
- System availability
- Payment success rate
```

### Alerts

```
- Critical: Payment gateway down
- Warning: Occupancy > 95%
- Info: Spot out of service > 24 hours
- Critical: Database connection failures
```

---

## Step 11: Design Patterns Used

### Factory Pattern
```cpp
class Vehicle {
public:
    virtual ~Vehicle() = default;
    virtual VehicleType getType() const = 0;
    virtual int getRequiredSpots() const = 0;
};

class Motorcycle : public Vehicle {
public:
    VehicleType getType() const override { return VehicleType::MOTORCYCLE; }
    int getRequiredSpots() const override { return 1; }
};

class Car : public Vehicle {
public:
    VehicleType getType() const override { return VehicleType::CAR; }
    int getRequiredSpots() const override { return 1; }
};

class Truck : public Vehicle {
public:
    VehicleType getType() const override { return VehicleType::TRUCK; }
    int getRequiredSpots() const override { return 2; }
};

class VehicleFactory {
public:
    static std::unique_ptr<Vehicle> createVehicle(VehicleType type) {
        switch (type) {
            case VehicleType::MOTORCYCLE:
                return std::make_unique<Motorcycle>();
            case VehicleType::CAR:
                return std::make_unique<Car>();
            case VehicleType::TRUCK:
                return std::make_unique<Truck>();
            default:
                throw std::invalid_argument("Unknown vehicle type");
        }
    }
};
```

### Strategy Pattern
```cpp
class ParkingSystem {
private:
    std::unique_ptr<ParkingStrategy> strategy;
    
public:
    void setStrategy(std::unique_ptr<ParkingStrategy> newStrategy) {
        strategy = std::move(newStrategy);
    }
    
    std::optional<ParkingSpot> findSpot(VehicleType type) {
        return strategy->findSpot(type);
    }
};

// Usage
ParkingSystem parkingSystem;
parkingSystem.setStrategy(std::make_unique<NearestSpotStrategy>());
parkingSystem.setStrategy(std::make_unique<OptimalSpacingStrategy>());
```

### Singleton Pattern
```cpp
// Parking lot instance (single parking lot)
class ParkingLot {
private:
    static std::unique_ptr<ParkingLot> instance;
    static std::mutex mutex;
    
    // Private constructor
    ParkingLot() {}
    
public:
    // Delete copy constructor and assignment operator
    ParkingLot(const ParkingLot&) = delete;
    ParkingLot& operator=(const ParkingLot&) = delete;
    
    static ParkingLot& getInstance() {
        std::lock_guard<std::mutex> lock(mutex);
        if (!instance) {
            instance = std::unique_ptr<ParkingLot>(new ParkingLot());
        }
        return *instance;
    }
};

// Initialize static members
std::unique_ptr<ParkingLot> ParkingLot::instance = nullptr;
std::mutex ParkingLot::mutex;
```

---

## Summary

### Key Design Decisions

✅ **Strong consistency** for spot allocation (no double booking)
✅ **Optimistic locking** to handle concurrent requests
✅ **Redis cache** for fast availability checks
✅ **Row-level locking** with SKIP LOCKED for database
✅ **Stateless services** for horizontal scaling
✅ **Partition by location** for geographic scaling

### Bottlenecks

⚠️ **Entry/exit gates** - Physical limitation (solved with multiple gates)
⚠️ **Database writes** - Spot allocation under heavy load (solved with caching + queue)
⚠️ **Payment processing** - Third-party API latency (solved with async processing)

---

## Interview Tips

1. **Start with clarifying questions** - Vehicle types? Multiple floors? Reservation?
2. **Focus on concurrency** - How to prevent double allocation?
3. **Discuss trade-offs** - Strong vs eventual consistency
4. **Scale gradually** - Single lot → Multiple lots → City-wide
5. **Consider edge cases** - Full parking lot, payment failures, power outage

---

## References

- Object-oriented design principles
- Database locking mechanisms
- Caching strategies
- Concurrency control patterns
