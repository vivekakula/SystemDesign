# Interview Design Companion Sheets

These short companion sheets turn the full design chapters into a repeatable interview walkthrough. The original chapters remain the detailed references; use these sheets to practice explaining each design in a consistent order.

## The Shared Flow

Every companion uses these headings in this order:

1. Problem
2. Requirements
3. Actors
4. Use Cases
5. Entities
6. Relationships
7. UML
8. Responsibilities
9. Patterns
10. Services
11. Database
12. Concurrency
13. Scalability
14. Extensions

Each sheet includes a concise C++ sketch to illustrate domain types and responsibility boundaries. The snippets are interview sketches, not complete production systems or necessarily standalone compilable programs.

## Large-Scale Designs

For senior architecture rounds, pair these examples with the [Senior System Design Round Guide](../37_Senior_System_Design_Round_Guide.md) for SLOs, failure recovery, security, operations, and cost.

| Interview sheet | Detailed reference |
|---|---|
| [13_Twitter_Interview.md](13_Twitter_Interview.md) | [13_Design_Twitter.md](../13_Design_Twitter.md) |
| [14_URL_Shortener_Interview.md](14_URL_Shortener_Interview.md) | [14_Design_URL_Shortener.md](../14_Design_URL_Shortener.md) |
| [15_YouTube_Interview.md](15_YouTube_Interview.md) | [15_Design_YouTube.md](../15_Design_YouTube.md) |
| [16_Ride_Sharing_Interview.md](16_Ride_Sharing_Interview.md) | [16_Design_Uber.md](../16_Design_Uber.md) |
| [17_Messaging_Interview.md](17_Messaging_Interview.md) | [17_Design_WhatsApp.md](../17_Design_WhatsApp.md) |
| [18_Streaming_Interview.md](18_Streaming_Interview.md) | [18_Design_Netflix.md](../18_Design_Netflix.md) |

## Object-Oriented Designs

| Interview sheet | Detailed reference |
|---|---|
| [28_Parking_Lot_Interview.md](28_Parking_Lot_Interview.md) | [28_Design_Parking_Lot.md](../28_Design_Parking_Lot.md) |
| [29_Ticket_Booking_Interview.md](29_Ticket_Booking_Interview.md) | [29_Design_BookMyShow.md](../29_Design_BookMyShow.md) |
| [30_Food_Delivery_Interview.md](30_Food_Delivery_Interview.md) | [30_Design_Food_Delivery.md](../30_Design_Food_Delivery.md) |
| [31_Hotel_Booking_Interview.md](31_Hotel_Booking_Interview.md) | [31_Design_Hotel_Booking.md](../31_Design_Hotel_Booking.md) |
| [32_Library_Management_Interview.md](32_Library_Management_Interview.md) | [32_Design_Library_Management.md](../32_Design_Library_Management.md) |
| [33_ATM_Interview.md](33_ATM_Interview.md) | [33_Design_ATM.md](../33_Design_ATM.md) |
| [34_Splitwise_Interview.md](34_Splitwise_Interview.md) | [34_Design_Splitwise.md](../34_Design_Splitwise.md) |
| [35_Elevator_Interview.md](35_Elevator_Interview.md) | [35_Design_Elevator_System.md](../35_Design_Elevator_System.md) |

## Runnable C++17 Demos

Each demo is a separate, standard-library-only C++17 program with a `main()` and always-on checks for its core workflow and important failure cases. They are single-process, in-memory machine-coding exercises, not production implementations of distributed services: explain which guarantees would need transactions, durable storage, or coordination in a real deployment.

The deeper machine-coding exercises are ticket booking, parking lot, ATM, Splitwise, and elevator dispatch. They include synchronized state changes and competing-thread checks. The remaining programs demonstrate a narrower domain workflow; do not treat all 14 as equally complete senior-level implementations.

## Patterns Visible in Code

| Demo | Pattern or model | Where to look |
|---|---|---|
| Parking lot | Strategy | `SpotAllocationStrategy`, `FirstFitStrategy`, `BestFitStrategy` |
| Ticket booking | State machine | `SeatRecord::State` and guarded `transition` |
| ATM | Strategy | `CashDispensingStrategy` and `ExactDenominationStrategy` |
| Splitwise | Strategy | `SplitStrategy`, `EqualSplitStrategy`, `ExactSplitStrategy` |
| Elevator | Strategy | `DispatchStrategy`, `BalancedDispatchStrategy`, `NearestCarStrategy` |

## Actors Visible in Code

Actor types are used when identity or role affects a domain operation; they are passed to methods rather than represented as anonymous strings.

| Demo | Actor types |
|---|---|
| Twitter-style feed | `User` |
| Video platform | `Creator`, `Viewer` |
| Ride sharing | `Rider`, `Driver` |
| Messaging | `User` |
| Video streaming | `Subscriber`, `Profile` |
| Parking lot | `Driver` |
| Ticket booking | `Customer` |
| Food delivery | `Customer`, `Restaurant`, `Courier` |
| Hotel booking | `Guest`, `HotelManager` |
| Library management | `Member`, `Librarian` |
| ATM | `Cardholder` |
| Splitwise | `User` |
| Elevator | `Passenger`, `BuildingOperator` |

The URL shortener intentionally has no creator/visitor class: accounts and authentication are out of scope, so those actors remain at the API boundary. External providers are represented by service interfaces when their behavior needs modeling, not as human actor classes.

The thread tests verify coordination inside one process only. They do not prove safety across multiple application instances, crashes, or persistent storage. In an interview, state how a database transaction, unique constraint, durable idempotency record, or external-device reconciliation would extend the prototype.

Compile and run one demo with a C++17 compiler:

```bash
cmake -S cpp_demos -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

To compile only one demo with a C++17 compiler:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic cpp_demos/twitter.cpp -o twitter
./twitter
```

On Windows with MSVC, use the Developer Command Prompt:

```bat
cl /std:c++17 /EHsc /W4 cpp_demos\twitter.cpp
twitter.exe
```

| Design | Demo |
|---|---|
| Twitter-style feed | [twitter.cpp](cpp_demos/twitter.cpp) |
| URL shortener | [url_shortener.cpp](cpp_demos/url_shortener.cpp) |
| Video platform | [video_platform.cpp](cpp_demos/video_platform.cpp) |
| Ride sharing | [ride_sharing.cpp](cpp_demos/ride_sharing.cpp) |
| Messaging | [messaging.cpp](cpp_demos/messaging.cpp) |
| Video streaming | [streaming.cpp](cpp_demos/streaming.cpp) |
| Parking lot | [parking_lot.cpp](cpp_demos/parking_lot.cpp) |
| Movie ticket booking | [ticket_booking.cpp](cpp_demos/ticket_booking.cpp) |
| Food delivery | [food_delivery.cpp](cpp_demos/food_delivery.cpp) |
| Hotel booking | [hotel_booking.cpp](cpp_demos/hotel_booking.cpp) |
| Library management | [library_management.cpp](cpp_demos/library_management.cpp) |
| ATM | [atm.cpp](cpp_demos/atm.cpp) |
| Expense splitting | [splitwise.cpp](cpp_demos/splitwise.cpp) |
| Elevator system | [elevator.cpp](cpp_demos/elevator.cpp) |