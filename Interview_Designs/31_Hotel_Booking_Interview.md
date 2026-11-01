# Hotel Booking: Interview Sheet

Detailed reference: [31_Design_Hotel_Booking.md](../31_Design_Hotel_Booking.md)
Runnable C++17 demo: [hotel_booking.cpp](cpp_demos/hotel_booking.cpp)

## 1. Problem

Design a platform to search hotel inventory by location and dates, reserve rooms, collect payment, and manage cancellation.

## 2. Requirements

Support date-range search, filters, room availability, temporary holds, booking, cancellation, and hotel inventory/pricing management. Prevent selling the same room-night twice. Descriptions may be eventually consistent; booking inventory may not.

## 3. Actors

Guest, hotel manager, booking platform, payment provider, and notification service.

## 4. Use Cases

Search hotels; inspect room options; hold inventory; pay and confirm; cancel under policy; hotel manager updates inventory and rates.

## 5. Entities

Hotel, RoomType, Room, InventoryDay, RatePlan, Reservation, Guest, and Payment.

## 6. Relationships

A hotel offers room types and dated inventory. A reservation covers a date range and guests. Inventory is consumed for every night in the stay, not just once per reservation.

## 7. UML

```mermaid
classDiagram
    Hotel "1" *-- "1..*" RoomType
    RoomType "1" --> "1..*" InventoryDay
    RoomType "1" --> "0..*" RatePlan
    Guest "1" --> "0..*" Reservation
    Reservation "1" --> "0..1" Payment
```

## 8. Responsibilities

Search service finds candidate inventory; inventory service holds room-nights; booking service confirms reservations; pricing applies rates/policies; payment adapter handles payment. C++ sketch:

```cpp
#include <string>
#include <vector>

struct Stay { std::string checkIn; std::string checkOut; };
struct Reservation { std::string id; std::string roomTypeId; Stay stay; };

class InventoryService {
public:
    bool tryHold(const Reservation& reservation);
};
```

## 9. Patterns

Use a reservation/hold state machine with expiry and a Policy/Strategy for cancellation and pricing rules. Keep search projections separate from authoritative booking inventory.

## 10. Services

Search/catalog, inventory, pricing, reservation/booking, payment, hotel administration, notification, and analytics.

## 11. Database

Represent availability by room type and date or by individual room, depending on allocation needs. Store one inventory claim per night and enforce transactional capacity constraints. Search indexes are derived views.

## 12. Concurrency

Reserve every night in the date range atomically, or compensate if a multi-step hold partially fails. Expiry and payment confirmation race; use conditional state transitions and idempotency keys.

## 13. Scalability

Search is read-heavy and can use regional indexes and caches. Booking writes need authoritative inventory by property/date. Partition by property or region and watch popular properties for hot inventory rows.

## 14. Extensions

Add loyalty, bundles, reviews, dynamic pricing, or room assignment after defining their effect on inventory and cancellation rules.