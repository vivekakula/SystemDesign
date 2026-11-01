# Elevator System: Interview Sheet

Detailed reference: [35_Design_Elevator_System.md](../35_Design_Elevator_System.md)
Runnable C++17 demo: [elevator.cpp](cpp_demos/elevator.cpp)
The demo injects a `DispatchStrategy`; balanced and nearest-car policies use the same synchronized assignment lifecycle.

## 1. Problem

Coordinate elevator cars to serve hall calls and in-car destination requests.

## 2. Requirements

Avoid duplicate assignments and excessive waits; report car state; support taking a car out of service. Certified physical safety controls are out of scope and must remain authoritative.

## 3. Actors

Passenger, building operator, car controller, and certified safety system.

## 4. Use Cases

Request a car; select a floor; assign a car; report arrival/state; mark car available or out of service.

## 5. Entities

Building, Floor, ElevatorCar, HallCall, StopRequest, and CarStop.

## 6. Relationships

A building contains cars and floors. A hall call is assigned to at most one car at a time. A car has an ordered set of stops.

## 7. UML

```mermaid
classDiagram
    Building "1" *-- "1..*" ElevatorCar
    ElevatorCar "1" --> "0..*" StopRequest
    HallCall "0..*" --> "0..1" ElevatorCar : assigned to
    Dispatcher ..> HallCall : assigns
```

## 8. Responsibilities

Dispatcher selects cars; car model owns logical state/stops; controller reports physical state; safety controller independently permits or blocks physical actions. C++ sketch:

```cpp
#include <cstdint>
#include <vector>

enum class Direction { Up, Down, Idle };
struct CarState { std::uint64_t id; int floor; Direction direction; bool available; };

class Dispatcher {
public:
    std::uint64_t chooseCar(const std::vector<CarState>& cars, int floor, Direction direction);
};
```

## 9. Patterns

State models car modes; Strategy supports alternate scheduling policies; events update dispatch and status views.

## 10. Services

Panel/request handling, dispatch, per-car coordination, state store, and telemetry. A small building can keep these as modules in one application.

## 11. Database

Persist request/assignment history for recovery and audit. The controller is authoritative for current physical position; stored position may be stale.

## 12. Concurrency

Atomically transition a hall call from waiting to assigned. Serialize stop updates per car, deduplicate retried events, and reconcile stale state after network failures.

## 13. Scalability

Six cars and 20 floors produce modest event volume; wait time is dominated by travel, stops, and load. Larger buildings can partition dispatch by elevator bank and use traffic simulation.

## 14. Extensions

Add destination dispatch, traffic-aware policies, accessibility workflows, or emergency integrations through certified safety systems.