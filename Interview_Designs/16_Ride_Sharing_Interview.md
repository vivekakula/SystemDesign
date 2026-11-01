# Ride-Sharing Platform: Interview Sheet

Detailed reference: [16_Design_Uber.md](../16_Design_Uber.md)
Runnable C++17 demo: [ride_sharing.cpp](cpp_demos/ride_sharing.cpp)

## 1. Problem

Match riders requesting trips with available nearby drivers and track the trip through completion.

## 2. Requirements

Support quotes, requests, driver acceptance, live location, trip status, fares, and payment. Avoid assigning one driver to multiple active trips. Exclude pooling and scheduled rides in the first version. Clarify geography, service hours, pickup latency and location freshness targets, privacy/retention rules, and payment failure behavior.

## 3. Actors

Rider, driver, dispatcher/matching service, payment provider, and support operator.

## 4. Use Cases

Driver goes online; rider requests a quote; rider requests a trip; driver accepts; both track progress; trip completes and payment is settled.

## 5. Entities

Rider, Driver, Location, RideRequest, Trip, FareQuote, and Payment.

## 6. Relationships

A rider can make many requests. A trip has one rider and one assigned driver. A driver has at most one active trip. Location updates are time-stamped and expire.

## 7. UML

```mermaid
classDiagram
    Rider "1" --> "0..*" RideRequest
    RideRequest "1" --> "0..1" Trip : becomes
    Trip "1" --> "1" Driver
    Driver "1" --> "0..*" Location : reports
    Trip "1" --> "0..1" Payment
```

## 8. Responsibilities

Location service indexes active drivers; matcher finds candidates; trip service owns lifecycle; fare service estimates price; payment adapter integrates with a provider. C++ sketch:

```cpp
#include <cstdint>
#include <optional>
#include <string>

struct Coordinate { double latitude; double longitude; };
struct Driver { std::uint64_t id; Coordinate location; bool available; };
struct RideRequest { std::uint64_t id; Coordinate pickup; Coordinate dropoff; };

class MatchingService {
public:
    std::optional<std::uint64_t> chooseDriver(const RideRequest& request);
};
```

## 9. Patterns

Use explicit trip states and a matching strategy. Publish trip lifecycle events through an outbox so notifications and analytics can retry independently.

## 10. Services

Rider/driver API, location ingestion, geospatial index, matching, trip, pricing, payment, notification, and support tooling.

## 11. Database

Use a relational store for trips and payments; a geospatial or in-memory index for current driver locations; an event store or log for trip history as needed. Do not query the durable trip database for every location ping. Define the authoritative trip state separately from the ephemeral location index, and explain how the index is rebuilt after failure.

## 12. Concurrency

Atomically reserve a driver before confirming a trip. Use trip IDs as idempotency keys for acceptance and payment. Reject stale location updates and handle late driver responses. A dispatch timeout must release or renew its reservation safely; a late acceptance must not create a second active trip. Define what happens when payment authorization succeeds but trip completion is not recorded.

## 13. Scalability

Start from the reference assumptions:

```text
10M rides/day / 86,400 seconds = about 116 ride starts/second average
At a 5x peak, plan for roughly 580 ride starts/second
1M active drivers / one update every 5 seconds = 200K location updates/second
```

Confirm the peak factor, update interval, and active-driver count with the interviewer. Partition location and matching by geography, batch updates, expire inactive drivers, and isolate hot cities. Discuss shard ownership, hot-region failover, and cross-region behavior. Monitor match latency, acceptance rate, stale-location rate, queue lag, and location-ingestion loss.

## 14. Extensions

Add pooling, scheduled rides, surge pricing, multi-stop trips, or delivery only after modeling their dispatch and fairness impact. For a senior discussion, propose a canary rollout for matching-policy changes, define a rollback signal, and track cost per completed trip.