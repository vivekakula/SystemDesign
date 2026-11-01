# Chapter 35: Design an Elevator System

Use this as an object-oriented design interview exercise. It focuses on coordinating elevator cars and requests. Real elevators require certified hardware and safety systems; this design does not specify or replace those controls.

## 1. Problem

Design the software that accepts elevator requests, assigns cars, and serves destinations in a building.

## 2. Requirements

Assume one building has 20 floors and 6 elevator cars, each with a capacity of 12 people. These are example assumptions, not universal requirements.

**Functional:** Passengers call a car, select destinations, and receive service; operators can mark cars out of service; the system reports car status.

**Quality:** Avoid duplicate assignments, limit excessive waits, keep dispatch diagnosable, and continue safe local operation if central dispatch communication fails.

**Out of scope:** Designing motors, brakes, doors, sensors, or emergency hardware; replacing code-compliant fire, emergency, or accessibility controls.

Clarify elevator banks, destination panels, accessibility needs, traffic patterns, and required behavior during power or network failures.

## 3. Actors

- **Passenger:** Calls a car and selects a destination.
- **Building operator:** Views status and takes a car out of service.
- **Car controller:** Reports position, direction, load, and controller events.
- **Safety system:** Enforces certified physical and emergency constraints; its internal design is out of scope.

## 4. Use Cases

1. Passenger requests a car by floor and direction.
2. Dispatcher assigns an available car to a hall call.
3. Passenger selects a destination floor inside the car.
4. Car controller reports arrival and state changes.
5. Operator marks a car available or out of service.
6. System reports building and car status.

## 5. Entities

```text
Building(buildingId, floorCount)
ElevatorCar(carId, currentFloor, direction, load, status)
HallCall(requestId, floor, direction, state, assignedCarId, createdAt)
StopRequest(requestId, carId, destinationFloor, state)
CarStop(carId, floor, stopType, sequence)
```

Treat the car controller as authoritative for actual position and physical status; a stored copy can be stale.

## 6. Relationships

- A building contains one or more elevator cars and floors.
- A floor can receive many hall calls.
- A hall call is assigned to zero or one car at a time.
- A car can serve many stop requests and has an ordered list of stops.
- A passenger action creates a hall call or a stop request, depending on where it originates.

## 7. UML

This class diagram shows the main domain objects and their relationships. Keep interview diagrams focused on the design decisions being discussed.

```mermaid
classDiagram
    class Building {
        +buildingId
        +floorCount
    }
    class ElevatorCar {
        +carId
        +currentFloor
        +direction
        +load
        +status
    }
    class HallCall {
        +requestId
        +floor
        +direction
        +state
    }
    class StopRequest {
        +requestId
        +destinationFloor
        +state
    }
    class Dispatcher {
        +assignCall()
        +chooseCar()
    }
    class CarController {
        +reportState()
        +reportArrival()
    }
    Building "1" *-- "1..*" ElevatorCar
    ElevatorCar "1" --> "0..*" StopRequest
    HallCall "0..*" --> "0..1" ElevatorCar : assigned to
    Dispatcher ..> HallCall : assigns
    Dispatcher ..> ElevatorCar : evaluates
    CarController ..> ElevatorCar : reports state
```

## 8. Responsibilities

- **Hall panel:** Captures floor and direction.
- **Car panel:** Captures destination selections.
- **Dispatcher:** Assigns hall calls and coordinates service.
- **Elevator car model:** Tracks logical car state and ordered stops.
- **Car controller:** Reports observed state and executes permitted commands.
- **Safety system:** Independently enforces physical safety rules; dispatch cannot override it.
- **Building status view:** Presents car and request information to operators.

## 9. Patterns

- **State:** Represent modes such as Idle, MovingUp, MovingDown, DoorOpen, and OutOfService; validate transitions.
- **Strategy:** Allow the dispatcher to compare policies such as nearest-car and collective control.
- **Observer or event-driven updates:** Let panels, dispatch, and status views react to call and car-state events.

Use a pattern only when it clarifies a changing behavior or dependency.

## 10. Services

For one building, these can be modules in one application rather than separate network services:

- **Request handling:** Validates and records hall and car calls.
- **Dispatch:** Selects cars and updates assignments.
- **Car coordination:** Tracks state events and ordered stops per car.
- **Status and telemetry:** Exposes status and records wait times, failures, and dispatch decisions.

```text
Panels -> Request handling -> Dispatch -> Car coordination -> Car controllers
                                  |                |
                                  +-> State store <-+
Safety controls operate independently and retain authority over physical actions.
```

## 11. Database

Persist request and assignment state only to the level needed for recovery, auditing, and operations. A small building may use a reliable local controller; a distributed database is not automatically needed.

```text
ElevatorCar(carId, status, lastReportedAt)
HallCall(requestId, floor, direction, state, assignedCarId, createdAt)
StopRequest(requestId, carId, destinationFloor, state, createdAt)
DispatchEvent(eventId, requestId, carId, eventType, occurredAt)
```

Use unique request IDs to prevent duplicate calls. Do not treat stored position as more authoritative than current controller reports.

## 12. Concurrency

- Make assignment an atomic transition from waiting to assigned so simultaneous dispatch decisions cannot claim one call twice.
- Serialize or coordinate stop-list updates per car.
- Make event handling idempotent because panels and controllers may retry messages.
- Reject or reconcile stale state updates using sequence numbers or timestamps.
- If a car becomes unavailable, release or reassign its waiting calls by an explicit policy.
- On network failure, preserve safe local behavior and reconcile dispatch state when communication returns.

## 13. Scalability

Example workload assumptions:

```text
Elevator cars: 6
Floors: 20
Peak hall calls: 120 per minute = 2 calls per second
```

This is a modest software event rate. Passenger wait time depends more on travel, door dwell time, stops, load, and request distribution than dispatch CPU. Ask for traffic data before promising a wait-time target.

For larger buildings, partition dispatch by elevator bank, isolate car-state processing, and use realistic traffic simulations. Monitor wait-time percentiles, time to pickup, missed or duplicate calls, car availability, and controller communication failures.

## 14. Extensions

- Add destination dispatch if the building has destination panels and the requirements justify it.
- Tune scheduling for morning, lunch, and evening traffic patterns.
- Add simulation and event replay to evaluate policy changes before rollout.
- Add accessibility and maintenance workflows based on explicit requirements.
- Integrate emergency modes only through certified safety systems and applicable building requirements.
- Retain enough telemetry to investigate service quality without collecting unnecessary personal data.

## Interview Wrap-Up

"I would separate dispatch optimization from certified local safety controls. Hall calls and car status feed a dispatcher that assigns each request atomically. A collective-control baseline considers direction, stops, load, distance, and wait time rather than choosing only the nearest car. I would test it with realistic traffic simulations and monitor wait-time percentiles, assignment failures, and car availability."

## Follow-Up Questions

1. How would the design change for separate elevator banks in a skyscraper?
2. How would you prevent a low-traffic floor from waiting indefinitely?
3. What behavior should occur if a car loses connection to central dispatch?
4. What information would you need before optimizing morning peak traffic?