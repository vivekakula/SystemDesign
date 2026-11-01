# Parking Lot: Interview Sheet

Detailed reference: [28_Design_Parking_Lot.md](../28_Design_Parking_Lot.md)
Runnable C++17 demo: [parking_lot.cpp](cpp_demos/parking_lot.cpp)
The demo injects a `SpotAllocationStrategy`; first-fit and best-fit policies can be swapped without changing parking or ticket logic.

## 1. Problem

Design a parking system that assigns compatible spots, tracks active stays, and calculates fees at exit.

## 2. Requirements

Support multiple floors and vehicle sizes, entry/exit, tickets, payment, and availability displays. Prevent one spot from being assigned twice. Assume reservations and EV charging are out of scope initially.

## 3. Actors

Driver, entry/exit attendant or kiosk, lot operator, and payment provider.

## 4. Use Cases

Enter and receive a ticket/spot; check availability; pay at exit; release spot; operator marks a spot unavailable.

## 5. Entities

ParkingLot, Floor, ParkingSpot, Vehicle, Ticket, FeePolicy, and Payment.

## 6. Relationships

A lot contains floors; each floor contains spots. A ticket links one vehicle to one spot for a time interval. A completed ticket may have a payment.

## 7. UML

```mermaid
classDiagram
    ParkingLot "1" *-- "1..*" Floor
    Floor "1" *-- "1..*" ParkingSpot
    Ticket "1" --> "1" Vehicle
    Ticket "1" --> "1" ParkingSpot
    Ticket "1" --> "0..1" Payment
```

## 8. Responsibilities

Spot allocator chooses a compatible free spot; ticket service starts/ends a stay; fee policy prices it; payment adapter confirms settlement. C++ sketch:

```cpp
#include <optional>
#include <string>

enum class VehicleType { Motorcycle, Car, Large };
struct Vehicle { std::string plate; VehicleType type; };
struct Ticket { std::string id; std::string spotId; long entryEpochSeconds; };

class SpotAllocator {
public:
    std::optional<std::string> reserveSpot(const Vehicle& vehicle);
};
```

## 9. Patterns

Use a Strategy for spot selection and fee calculation if policies vary. Model ticket or spot status explicitly; avoid adding patterns where a simple policy interface is enough.

## 10. Services

Entry/exit API, spot inventory, ticketing, fee calculation, payment, and display updates. A single application is sufficient for one facility.

## 11. Database

Persist spot state and active tickets. Enforce one active ticket per spot and one active ticket per vehicle with transactional constraints. Store payment references, not card data.

## 12. Concurrency

Allocate a spot atomically: lock or conditionally update the chosen free spot, then create the ticket in the same transaction. Make exit/payment retries idempotent so a spot is not released twice incorrectly.

## 13. Scalability

Ten thousand spots and thousands of daily entries are modest. Index available spots by floor and compatible size. Partition by lot only when multiple locations or independent ownership require it.

## 14. Extensions

Add reservations, EV charging, accessible-space rules, license-plate recognition, or multiple payment methods as explicit requirements.