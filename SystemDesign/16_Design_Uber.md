# Chapter 16: Design Uber

## Problem Statement

Design a ride-sharing platform like Uber where:
- Riders can request rides
- Drivers can accept ride requests
- Real-time location tracking
- Fare calculation and payments
- ETA estimation

**Scale:**
- 100 million users (riders + drivers)
- 10 million daily active riders
- 1 million active drivers
- 10 million rides per day

---

## Step 1: Requirements Clarification

### Functional Requirements

✅ **For Riders:**
- Request a ride with pickup and destination
- See nearby drivers on map
- Track driver location in real-time
- Get ETA and fare estimate
- Rate drivers

✅ **For Drivers:**
- Go online/offline
- Accept/reject ride requests
- Navigate to pickup and destination
- Update status (en route, arrived, completed)
- Rate riders

✅ **Out of scope:**
- Ride pooling (UberPool)
- Food delivery (Uber Eats)
- Multiple stops
- Scheduled rides

---

### Non-Functional Requirements

✅ **Low latency** - Location updates in < 5 seconds
✅ **High availability** - Riders should always find drivers
✅ **Consistency** - No double booking of drivers
✅ **Scalability** - Handle millions of concurrent users
✅ **Accuracy** - Correct ETA and fare calculations

---

## Step 2: Capacity Estimation

### Active Users

```
Daily active riders: 10M
Daily active drivers: 1M
Peak hour (6-9 PM): 30% of daily rides
Peak rides/hour: 10M × 0.3 = 3M rides/hour
Peak rides/second: 3M / 3600 = 833 rides/second
```

---

### Location Updates

```
Active drivers constantly send location updates:
1M drivers × 1 update every 5 seconds
= 1M / 5 = 200,000 updates/second

Active riders track driver location:
2M active rides × 1 request every 5 seconds
= 400,000 requests/second

Total location traffic: 600,000 QPS
```

---

### Storage

**Trip Data:**
```
10M rides/day
Each ride: 1 KB (pickup, destination, fare, timestamps, driver/rider IDs)
Daily: 10M × 1 KB = 10 GB/day
Annual: 3.6 TB/year
5 years: 18 TB
```

**Location History:**
```
1M drivers × 200K updates/second × 100 bytes
= 20 MB/second = 1.7 TB/day
Keep for 30 days: 51 TB
```

---

## Step 3: System Interface (API Design)

### Request Ride
```
POST /api/v1/rides/request
{
  "rider_id": "12345",
  "pickup_location": {
    "latitude": 37.7749,
    "longitude": -122.4194
  },
  "destination": {
    "latitude": 37.8044,
    "longitude": -122.2712
  },
  "ride_type": "uber_x"
}

Response: 201 Created
{
  "ride_id": "ride_789",
  "status": "searching",
  "estimated_fare": 25.50,
  "estimated_time": 300 // seconds
}
```

---

### Update Driver Location
```
POST /api/v1/drivers/{driver_id}/location
{
  "latitude": 37.7750,
  "longitude": -122.4195,
  "timestamp": 1704110400
}

Response: 200 OK
```

---

### Get Nearby Drivers
```
GET /api/v1/drivers/nearby?lat=37.7749&lng=-122.4194&radius=5

Response: 200 OK
{
  "drivers": [
    {
      "driver_id": "driver_123",
      "location": {
        "latitude": 37.7750,
        "longitude": -122.4195
      },
      "eta": 120, // seconds
      "rating": 4.8
    }
  ]
}
```

---

### Accept Ride
```
POST /api/v1/rides/{ride_id}/accept
{
  "driver_id": "driver_123"
}

Response: 200 OK
{
  "ride_id": "ride_789",
  "rider": {
    "name": "John Doe",
    "phone": "+1234567890",
    "pickup_location": {...}
  }
}
```

---

## Step 4: Database Design

### Relational Database (PostgreSQL)

**Riders Table:**
```sql
CREATE TABLE riders (
    rider_id BIGINT PRIMARY KEY AUTO_INCREMENT,
    name VARCHAR(100) NOT NULL,
    phone VARCHAR(20) UNIQUE NOT NULL,
    email VARCHAR(100),
    rating DECIMAL(3,2) DEFAULT 5.0,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);
```

**Drivers Table:**
```sql
CREATE TABLE drivers (
    driver_id BIGINT PRIMARY KEY AUTO_INCREMENT,
    name VARCHAR(100) NOT NULL,
    phone VARCHAR(20) UNIQUE NOT NULL,
    vehicle_type VARCHAR(20),
    license_plate VARCHAR(20),
    rating DECIMAL(3,2) DEFAULT 5.0,
    status VARCHAR(20), -- online, offline, on_trip
    current_location POINT, -- PostGIS for geo queries
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    
    INDEX idx_status (status),
    SPATIAL INDEX idx_location (current_location)
);
```

**Rides Table:**
```sql
CREATE TABLE rides (
    ride_id BIGINT PRIMARY KEY AUTO_INCREMENT,
    rider_id BIGINT NOT NULL,
    driver_id BIGINT,
    status VARCHAR(20), -- requested, accepted, in_progress, completed, cancelled
    pickup_location POINT NOT NULL,
    destination POINT NOT NULL,
    pickup_time TIMESTAMP,
    dropoff_time TIMESTAMP,
    fare DECIMAL(10,2),
    distance DECIMAL(10,2), -- km
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    
    INDEX idx_rider_id (rider_id),
    INDEX idx_driver_id (driver_id),
    INDEX idx_status (status),
    INDEX idx_created_at (created_at),
    FOREIGN KEY (rider_id) REFERENCES riders(rider_id),
    FOREIGN KEY (driver_id) REFERENCES drivers(driver_id)
);
```

---

### Redis (For Real-Time Data)

**Driver Locations (Geospatial):**
```
GEOADD drivers:locations -122.4194 37.7749 driver_123
GEOADD drivers:locations -122.4195 37.7750 driver_456

# Find drivers within 5 km
GEORADIUS drivers:locations -122.4194 37.7749 5 km
```

**Active Rides:**
```
Key: ride:{ride_id}
Value: {
  "rider_id": "12345",
  "driver_id": "driver_123",
  "status": "in_progress",
  "pickup": {"lat": 37.7749, "lng": -122.4194},
  "destination": {"lat": 37.8044, "lng": -122.2712}
}
TTL: 24 hours (expires after ride completes)
```

---

## Step 5: High-Level Design

```
┌──────────────┐          ┌──────────────┐
│ Rider App    │          │ Driver App   │
└───────┬──────┘          └───────┬──────┘
        │                         │
        │                         │
        ▼                         ▼
┌─────────────────────────────────────────┐
│          Load Balancer                  │
└────────────┬────────────────────────────┘
             │
             ▼
┌─────────────────────────────────────────┐
│         API Servers (Stateless)         │
└─────┬──────────────────┬────────────────┘
      │                  │
      ▼                  ▼
┌────────────┐    ┌──────────────────┐
│  Redis     │    │  PostgreSQL      │
│ (Real-time)│    │  (Persistent)    │
└────────────┘    └──────────────────┘
      │
      ▼
┌──────────────────────┐
│  Matching Service    │
│ (Assign driver)      │
└──────────────────────┘
      │
      ▼
┌──────────────────────┐
│  Notification        │
│  Service (Push)      │
└──────────────────────┘
```

---

## Step 6: Detailed Design

### 6.1 Real-Time Location Tracking

**Challenge:** 200,000 location updates/second from drivers

**Solution: WebSockets + Redis Geospatial**

```
Driver App (WebSocket connection)
   │
   ├─→ Every 5 seconds: Send location
   │
   ▼
Location Service
   │
   ├─→ Update Redis: GEOADD drivers:locations
   ├─→ Publish to PubSub: driver:{driver_id}:location
   │
   ▼
Rider App (Subscribed to matched driver)
   │
   └─→ Receives real-time updates
```

**WebSocket Server:**
```cpp
#include <sw/redis++/redis.h>
#include <nlohmann/json.hpp>
#include <websocketpp/server.hpp>

using namespace sw::redis;
using json = nlohmann::json;

// Driver sends location
void handle_location(const std::string& driver_id, double lat, double lng) {
    auto redis = Redis("tcp://127.0.0.1:6379");
    
    // Update Redis geospatial index
    redis.geoadd("drivers:locations", driver_id, lng, lat);
    
    // If driver is on trip, notify rider
    auto ride = redis.get("driver:" + driver_id + ":active_ride");
    if (ride) {
        json location_data = {
            {"lat", lat},
            {"lng", lng},
            {"timestamp", std::time(nullptr)}
        };
        redis.publish("ride:" + *ride + ":driver_location", location_data.dump());
    }
}

// Rider listens for updates
void subscribe_ride(const std::string& ride_id) {
    auto redis = Redis("tcp://127.0.0.1:6379");
    redis.subscribe("ride:" + ride_id + ":driver_location");
}
```

**Why WebSockets?**
- Persistent connection (no polling overhead)
- Real-time updates (< 1 second latency)
- Bidirectional communication

---

### 6.2 Driver Matching Algorithm

**Step 1: Find Nearby Drivers**

```cpp
#include <vector>
#include <string>
#include <unordered_map>
#include <sw/redis++/redis.h>

using namespace sw::redis;

struct Driver {
    std::string driver_id;
    double distance;
};

std::vector<Driver> find_nearby_drivers(double pickup_lat, double pickup_lng, double radius_km = 5.0) {
    auto redis = Redis("tcp://127.0.0.1:6379");
    
    // Redis Geospatial query with distance
    std::vector<std::pair<std::string, double>> drivers;
    redis.georadius("drivers:locations",
                    std::make_pair(pickup_lng, pickup_lat),
                    radius_km,
                    GeoUnit::KM,
                    std::back_inserter(drivers),
                    true);  // Include distance
    
    // Filter: only available drivers
    std::vector<Driver> available_drivers;
    for (const auto& [driver_id, distance] : drivers) {
        auto status = redis.get("driver:" + driver_id + ":status");
        if (status && *status == "online") {
            available_drivers.push_back({driver_id, distance});
        }
    }
    
    return available_drivers;
}
```

**Step 2: Rank Drivers**

```cpp
#include <algorithm>
#include <vector>

struct ScoredDriver {
    Driver driver;
    double score;
};

std::vector<Driver> rank_drivers(const std::vector<Driver>& drivers) {
    std::vector<ScoredDriver> scored_drivers;
    
    for (const auto& driver : drivers) {
        double score = 0.0;
        
        // Distance (most important)
        score += (10.0 - driver.distance) * 10.0;  // Closer = higher score
        
        // Rating
        double rating = get_driver_rating(driver.driver_id);
        score += rating * 5.0;
        
        // Acceptance rate
        double acceptance_rate = get_acceptance_rate(driver.driver_id);
        score += acceptance_rate * 3.0;
        
        scored_drivers.push_back({driver, score});
    }
    
    // Sort by score (descending)
    std::sort(scored_drivers.begin(), scored_drivers.end(),
              [](const ScoredDriver& a, const ScoredDriver& b) {
                  return a.score > b.score;
              });
    
    // Extract drivers
    std::vector<Driver> result;
    for (const auto& sd : scored_drivers) {
        result.push_back(sd.driver);
    }
    return result;
}
```

**Step 3: Send Ride Requests**

```cpp
#include <string>
#include <vector>
#include <chrono>

void match_ride(const std::string& ride_id, const Location& pickup_location) {
    // Get top 5 drivers
    auto nearby_drivers = find_nearby_drivers(
        pickup_location.lat,
        pickup_location.lng
    );
    auto top_drivers = rank_drivers(nearby_drivers);
    
    // Take first 5
    if (top_drivers.size() > 5) {
        top_drivers.resize(5);
    }
    
    auto redis = Redis("tcp://127.0.0.1:6379");
    
    // Send request to drivers (sequential or parallel)
    for (const auto& driver : top_drivers) {
        // Send push notification
        notification_service.send(
            driver.driver_id,
            "New ride request",
            ride_details
        );
        
        // Set timeout: 15 seconds to accept
        std::string key = "ride:" + ride_id + ":pending:" + driver.driver_id;
        redis.setex(key, std::chrono::seconds(15), "1");
        
        // Wait for acceptance or timeout
        // If timeout, try next driver
    }
}
```

**Strategy Options:**

1. **Sequential (Current Uber):**
   - Send to best driver first
   - Wait 15 seconds
   - If no response, try next driver
   - Cons: Slower matching

2. **Parallel Broadcast:**
   - Send to top 5 drivers simultaneously
   - First to accept gets the ride
   - Cons: Other drivers wasted effort

**Hybrid Approach:**
```
Send to #1 driver → Wait 10 seconds
If no response:
  Send to #2, #3 simultaneously → Wait 10 seconds
If no response:
  Send to #4, #5 simultaneously
```

---

### 6.3 ETA Calculation

**Components:**
1. Distance (Google Maps API / OpenStreetMap)
2. Current traffic
3. Historical data
4. Time of day

**Implementation:**
```cpp
#include <unordered_map>
#include <string>
#include <chrono>

struct ETAResult {
    double distance_km;
    double eta_seconds;
};

ETAResult calculate_eta(const Location& current_location, const Location& destination) {
    // Get route from Maps API
    auto route = maps_api.get_route(current_location, destination);
    
    double distance_km = route["distance"];
    double base_time = route["duration"];  // Without traffic
    
    // Adjust for current traffic
    double traffic_factor = get_traffic_factor(route, std::chrono::system_clock::now());
    double adjusted_time = base_time * traffic_factor;
    
    // Add buffer (Uber typically adds 10-20%)
    double eta = adjusted_time * 1.15;
    
    return {distance_km, eta};
}
```

**Traffic Factor:**
```cpp
#include <chrono>
#include <ctime>

double get_traffic_factor(const Route& route, std::chrono::system_clock::time_point time) {
    // Morning rush (7-9 AM): 1.5x
    // Evening rush (5-7 PM): 1.7x
    // Night (11 PM - 6 AM): 0.8x
    // Normal: 1.0x
    
    auto time_t = std::chrono::system_clock::to_time_t(time);
    auto tm = *std::localtime(&time_t);
    int hour = tm.tm_hour;
    
    if (hour >= 7 && hour <= 9) {
        return 1.5;
    } else if (hour >= 17 && hour <= 19) {
        return 1.7;
    } else if (hour >= 23 || hour <= 6) {
        return 0.8;
    } else {
        return 1.0;
    }
}
```

---

### 6.4 Fare Calculation

**Formula:**
```
Fare = Base Fare + (Distance × Price per km) + (Time × Price per minute) + Surge
```

**Example:**
```cpp
#include <unordered_map>
#include <string>
#include <cmath>
#include <algorithm>

struct Pricing {
    double base;
    double per_km;
    double per_min;
};

double calculate_fare(double distance_km, double duration_minutes, 
                     const std::string& ride_type, double surge_multiplier) {
    // Base pricing
    static const std::unordered_map<std::string, Pricing> pricing = {
        {"uber_x", {2.50, 1.50, 0.30}},
        {"uber_xl", {5.00, 2.50, 0.50}},
        {"uber_black", {8.00, 3.50, 0.70}}
    };
    
    const auto& p = pricing.at(ride_type);
    double base = p.base;
    double distance_cost = distance_km * p.per_km;
    double time_cost = duration_minutes * p.per_min;
    
    double subtotal = base + distance_cost + time_cost;
    
    // Apply surge pricing
    double total = subtotal * surge_multiplier;
    
    // Minimum fare
    total = std::max(total, 5.00);
    
    return std::round(total * 100.0) / 100.0;  // Round to 2 decimal places
}
```

**Surge Pricing:**
```cpp
#include <algorithm>

double calculate_surge(const Location& location, std::chrono::system_clock::time_point time) {
    // Get supply and demand
    int riders_waiting = count_pending_rides(location);
    int available_drivers = count_online_drivers(location);
    
    double demand_supply_ratio = static_cast<double>(riders_waiting) / 
                                 std::max(available_drivers, 1);
    
    // Surge multiplier
    if (demand_supply_ratio > 3.0) {
        return 2.0;  // 2x surge
    } else if (demand_supply_ratio > 2.0) {
        return 1.5;  // 1.5x surge
    } else if (demand_supply_ratio > 1.5) {
        return 1.3;
    } else {
        return 1.0;  // No surge
    }
}
```

---

### 6.5 Ride State Machine

```
REQUESTED → ACCEPTED → ARRIVED_AT_PICKUP → IN_PROGRESS → COMPLETED
    │
    └→ CANCELLED (can happen before IN_PROGRESS)
```

**State Transitions:**

```cpp
#include <string>
#include <stdexcept>
#include <chrono>

class InvalidTransition : public std::runtime_error {
public:
    InvalidTransition() : std::runtime_error("Invalid state transition") {}
};

class RideStateMachine {
private:
    std::string ride_id;
    std::string state;
    std::string driver_id;
    std::string rider_id;
    std::chrono::system_clock::time_point start_time;
    std::chrono::system_clock::time_point end_time;

public:
    RideStateMachine(const std::string& rid) 
        : ride_id(rid), state("REQUESTED") {}
    
    void accept(const std::string& did) {
        if (state != "REQUESTED") {
            throw InvalidTransition();
        }
        
        state = "ACCEPTED";
        driver_id = did;
        
        // Notify rider
        notify_rider(ride_id, "Driver accepted");
    }
    
    void arrive_at_pickup() {
        if (state != "ACCEPTED") {
            throw InvalidTransition();
        }
        
        state = "ARRIVED_AT_PICKUP";
        notify_rider(ride_id, "Driver arrived");
    }
    
    void start_trip() {
        if (state != "ARRIVED_AT_PICKUP") {
            throw InvalidTransition();
        }
        
        state = "IN_PROGRESS";
        start_time = std::chrono::system_clock::now();
    }
    
    void complete_trip() {
        if (state != "IN_PROGRESS") {
            throw InvalidTransition();
        }
        
        state = "COMPLETED";
        end_time = std::chrono::system_clock::now();
        
        // Calculate fare
        double fare = calculate_final_fare(ride_id);
        charge_rider(rider_id, fare);
        pay_driver(driver_id, fare * 0.75);  // 75% to driver
    }
};
```

---

### 6.6 Handling Edge Cases

**1. Driver Cancels After Accepting**
```cpp
void handle_driver_cancellation(const std::string& ride_id, const std::string& driver_id) {
    // Penalize driver (lower acceptance rate)
    penalize_driver(driver_id);
    
    // Reset ride to REQUESTED
    auto ride = get_ride(ride_id);
    ride->state = "REQUESTED";
    update_ride(ride);
    
    // Find new driver
    match_ride(ride_id, ride->pickup_location);
}
```

**2. Rider No-Show**
```cpp
void handle_rider_no_show(const std::string& ride_id) {
    auto ride = get_ride(ride_id);
    
    // Wait 5 minutes at pickup
    if (time_at_pickup() > 300) {
        // Charge cancellation fee
        charge_rider(ride->rider_id, 5.00);  // cancellation_fee
        
        // Complete ride with $0 fare
        ride->state = "CANCELLED";
        update_ride(ride);
    }
}
```

**3. Driver Goes Offline During Trip**
```cpp
void handle_driver_offline(const std::string& driver_id) {
    // Check if on active trip
    auto ride = get_active_ride(driver_id);
    
    if (ride) {
        // Send urgent notification
        push_notification(driver_id, "Complete your trip!");
        
        // Alert support team
        alert_support(ride->ride_id, "Driver offline during trip");
    }
}
```

---

## Step 7: Scaling Strategies

### 7.1 Geographic Sharding

**Divide by City/Region:**

```
┌─────────────┐  ┌─────────────┐  ┌─────────────┐
│ US-West     │  │ US-East     │  │   Europe    │
│ Shard       │  │ Shard       │  │   Shard     │
│             │  │             │  │             │
│ SF, LA, SEA │  │ NYC, BOS    │  │ LON, PAR    │
└─────────────┘  └─────────────┘  └─────────────┘
```

**Benefits:**
- Queries within city are localized
- Reduced cross-region latency
- Can scale each region independently

**Routing:**
```cpp
#include <unordered_map>
#include <string>

std::string get_shard_for_location(double lat, double lng) {
    // Geohash or city lookup
    std::string city = reverse_geocode(lat, lng);
    
    // Global shard map
    static const std::unordered_map<std::string, std::string> shard_map = {
        {"SF", "us-west-1"},
        {"NYC", "us-east-1"},
        {"LON", "eu-west-1"}
        // ... more cities
    };
    
    return shard_map.at(city);
}
```

---

### 7.2 Read Replicas

```
┌──────────────┐
│   Primary    │ (Writes: new rides, updates)
└──────┬───────┘
       │
  ┌────┴────┐
  ▼         ▼
┌─────┐   ┌─────┐
│Replica│ │Replica│ (Reads: ride history, stats)
└─────┘   └─────┘
```

---

### 7.3 Caching Strategy

**What to cache:**
- Driver locations (Redis Geospatial)
- Active rides (Redis)
- Surge multipliers (Redis, TTL 1 minute)
- Historical routes (for ETA calculation)

**Don't cache:**
- Payment information
- Personal data (GDPR compliance)

---

## Step 8: Additional Features

### 8.1 Driver Heat Maps

Show drivers where demand is high:

```cpp
#include <vector>
#include <unordered_map>
#include <algorithm>

struct LocationDemand {
    std::string location;
    int count;
};

std::vector<LocationDemand> generate_heat_map() {
    // Get all pending rides
    auto pending_rides = get_pending_rides();
    
    // Group by location
    std::unordered_map<std::string, int> demand_by_location;
    for (const auto& ride : pending_rides) {
        std::string location = round_to_grid(ride.pickup_location);
        demand_by_location[location]++;
    }
    
    // Convert to vector for sorting
    std::vector<LocationDemand> result;
    for (const auto& [location, count] : demand_by_location) {
        result.push_back({location, count});
    }
    
    // Sort by count (descending)
    std::sort(result.begin(), result.end(),
              [](const LocationDemand& a, const LocationDemand& b) {
                  return a.count > b.count;
              });
    
    return result;
}
```

---

### 8.2 Ride Sharing (UberPool)

**Challenge:** Match riders going same direction

```cpp
#include <cmath>

bool match_pool_riders(const Rider& rider1, const Rider& rider2) {
    // Check if destinations are similar
    if (distance(rider1.destination, rider2.destination) < 2.0) {  // 2 km
        // Check if routes overlap
        double overlap = calculate_route_overlap(rider1, rider2);
        if (overlap > 0.7) {  // 70% overlap
            return true;
        }
    }
    return false;
}
```

---

## Complete Architecture Diagram

```
┌─────────────┐              ┌─────────────┐
│ Rider App   │              │ Driver App  │
└──────┬──────┘              └──────┬──────┘
       │                            │
       │  (WebSocket for real-time) │
       └────────────┬───────────────┘
                    │
                    ▼
          ┌──────────────────┐
          │  Load Balancer   │
          └─────────┬────────┘
                    │
                    ▼
          ┌──────────────────┐
          │  API Gateway     │
          └─────────┬────────┘
                    │
       ┌────────────┼────────────┐
       │            │            │
       ▼            ▼            ▼
┌───────────┐ ┌──────────┐ ┌──────────────┐
│Location   │ │ Ride     │ │ Payment      │
│Service    │ │ Service  │ │ Service      │
└─────┬─────┘ └────┬─────┘ └──────┬───────┘
      │            │               │
      ▼            ▼               ▼
┌─────────────────────────────────────────┐
│           Redis (Geospatial)            │
│  - Driver locations                     │
│  - Active rides                         │
│  - Surge pricing                        │
└─────────────────────────────────────────┘
      │
      ▼
┌─────────────────────────────────────────┐
│         PostgreSQL (Sharded)            │
│  - Riders, Drivers, Rides               │
│  - Historical data                      │
└─────────────────────────────────────────┘
      │
      ▼
┌─────────────────────────────────────────┐
│      Message Queue (Kafka)              │
│  - Async notifications                  │
│  - Analytics events                     │
└─────────────────────────────────────────┘
```

---

## Key Takeaways

✅ **Use Redis Geospatial** for efficient nearby driver queries
✅ **WebSockets** for real-time location tracking
✅ **Geographic sharding** for scalability
✅ **State machine** for ride lifecycle management
✅ **Surge pricing** balances supply and demand
✅ **Idempotency** prevents double-charging

---

## Interview Tips

1. **Start with geospatial queries** - Core to ride-sharing
2. **Discuss matching algorithm** - Shows problem-solving
3. **Mention WebSockets early** - Real-time is critical
4. **Talk about surge pricing** - Business logic awareness
5. **Edge cases** - Driver cancels, rider no-show

---

## Practice Questions

1. How would you prevent a driver from accepting multiple rides?
2. How to handle GPS inaccuracy?
3. How to optimize matching algorithm for faster pickups?
4. How to detect and prevent fraud?
5. How would you implement ride scheduling?

---

**Next:** Chapter 17 - Design WhatsApp (Messaging at Scale)
