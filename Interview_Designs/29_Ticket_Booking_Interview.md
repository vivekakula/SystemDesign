# Movie Ticket Booking: Interview Sheet

Detailed reference: [29_Design_BookMyShow.md](../29_Design_BookMyShow.md)
Runnable C++17 demo: [ticket_booking.cpp](cpp_demos/ticket_booking.cpp)
The demo models each seat as Available, Held, or Confirmed and validates transitions under one inventory lock; multi-seat holds are all-or-nothing.

## 1. Problem

Design a service where customers browse showtimes, temporarily hold seats, pay, and receive confirmed tickets.

## 2. Requirements

Support catalog/search, seat maps, expiring holds, booking, payment, cancellation, and confirmation. A seat for a show must not be sold twice. Handle traffic spikes for popular releases.

## 3. Actors

Customer, theater administrator, booking service, payment provider, and notification service.

## 4. Use Cases

Browse show; view seat availability; hold selected seats; pay before hold expiry; confirm booking; release expired holds or cancel within policy.

## 5. Entities

Movie, Theater, Screen, Show, Seat, SeatHold, Booking, and Payment.

## 6. Relationships

A show belongs to a screen; a screen has seats. A hold reserves seats for one show and customer until expiry. A booking confirms held seats and has a payment attempt.

## 7. UML

```mermaid
classDiagram
    Theater "1" *-- "1..*" Screen
    Screen "1" *-- "1..*" Seat
    Screen "1" --> "0..*" Show
    Show "1" --> "0..*" SeatHold
    SeatHold "1" --> "1" Booking
    Booking "1" --> "0..*" Payment
```

## 8. Responsibilities

Inventory service owns seat state; booking service manages holds and confirmation; payment adapter handles provider callbacks; notification service sends receipts. C++ sketch:

```cpp
#include <chrono>
#include <string>
#include <vector>

struct SeatHold {
    std::string showId;
    std::vector<std::string> seatIds;
    std::string customerId;
    std::chrono::system_clock::time_point expiresAt;
};

class SeatInventory {
public:
    bool tryHold(const SeatHold& hold);
};
```

## 9. Patterns

Use explicit hold/booking state transitions. Treat payment and booking as a saga: payment callbacks can be delayed or duplicated, so define compensation and idempotency.

## 10. Services

Catalog/search, show scheduling, seat inventory, booking, payment, notifications, and an expiry worker.

## 11. Database

Use a unique constraint for `(showId, seatId)` among active holds/bookings or an equivalent conditional write. Store hold expiry and booking state. Keep payment provider tokens outside ordinary booking records.

## 12. Concurrency

Reserve all requested seats atomically or reserve none. The expiry worker and payment callback can race; conditional state transitions must decide the winner. Use idempotency keys for booking and payment retries.

## 13. Scalability

Browse traffic is broad; booking contention concentrates on a show. Partition inventory by show, cache read-only catalog data, rate-limit abusive clients, and use a queue or waiting room during exceptional spikes.

## 14. Extensions

Add dynamic pricing, refunds, food orders, loyalty, or resale only after defining consistency and policy behavior.