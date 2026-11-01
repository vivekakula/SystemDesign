#include "demo_test.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <mutex>
#include <optional>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

enum class Direction { Up, Down, Idle };

struct ElevatorCar {
    int id;
    int floor;
    Direction direction;
    bool available;
};

// Passenger is the actor that initiates a hall call.
struct Passenger {
    int id;
};

// BuildingOperator represents the actor allowed to change car availability.
struct BuildingOperator {
    int id;
};

struct HallCall {
    int requestId;
    int passengerId;
    int floor;
    Direction direction;
};

struct CarCandidate {
    ElevatorCar car;
    std::size_t pendingCalls;
};

// Strategy interface lets scheduling policy vary independently of assignment lifecycle.
class DispatchStrategy {
public:
    virtual ~DispatchStrategy() = default;
    virtual std::optional<int> chooseCar(const HallCall& call,
                                          const std::vector<CarCandidate>& cars) const = 0;
};

// Balances distance, direction, and queued calls to avoid overloading the nearest car.
class BalancedDispatchStrategy final : public DispatchStrategy {
public:
    std::optional<int> chooseCar(const HallCall& call,
                                 const std::vector<CarCandidate>& cars) const override {
        const CarCandidate* best = nullptr;
        std::int64_t bestCost = 0;
        for (const auto& candidate : cars) {
            const auto& car = candidate.car;
            if (!car.available) {
                continue;
            }
            std::int64_t cost = std::llabs(static_cast<long long>(car.floor) - call.floor);
            cost += static_cast<std::int64_t>(candidate.pendingCalls) * 5;
            if (car.direction != Direction::Idle && car.direction != call.direction) {
                cost += 20;
            }
            if (best == nullptr || cost < bestCost ||
                (cost == bestCost && car.id < best->car.id)) {
                best = &candidate;
                bestCost = cost;
            }
        }
        return best == nullptr ? std::nullopt : std::optional<int>(best->car.id);
    }
};

// Baseline policy used to compare a simple distance-only choice with balanced dispatch.
class NearestCarStrategy final : public DispatchStrategy {
public:
    std::optional<int> chooseCar(const HallCall& call,
                                 const std::vector<CarCandidate>& cars) const override {
        const CarCandidate* best = nullptr;
        long long bestDistance = 0;
        for (const auto& candidate : cars) {
            if (!candidate.car.available) {
                continue;
            }
            const auto distance = std::llabs(static_cast<long long>(candidate.car.floor) - call.floor);
            if (best == nullptr || distance < bestDistance ||
                (distance == bestDistance && candidate.car.id < best->car.id)) {
                best = &candidate;
                bestDistance = distance;
            }
        }
        return best == nullptr ? std::nullopt : std::optional<int>(best->car.id);
    }
};

// Owns car and call state; the mutex protects idempotent assignment and completion.
class Dispatcher {
public:
    // Injects policy while keeping request validation and state changes in the dispatcher.
    explicit Dispatcher(const DispatchStrategy& strategy) : strategy_(strategy) {}

    // Registers a unique car ID and its initial state.
    bool addCar(ElevatorCar car) {
        if (car.id <= 0 || car.floor < 0) {
            return false;
        }
        std::lock_guard<std::mutex> lock(mutex_);
        return cars_.emplace(car.id, CarRecord{car, 0}).second;
    }

    // Only a valid operator can enable or disable a known car for new assignments.
    bool setCarAvailability(const BuildingOperator& operatorActor, int carId, bool available) {
        if (operatorActor.id <= 0) {
            return false;
        }
        std::lock_guard<std::mutex> lock(mutex_);
        const auto car = cars_.find(carId);
        if (car == cars_.end()) {
            return false;
        }
        car->second.car.available = available;
        return true;
    }

    // Assigns one eligible car per request ID; identical retries return the existing assignment.
    std::optional<int> assign(const HallCall& call) {
        if (call.requestId <= 0 || call.passengerId <= 0 || call.floor < 0 ||
            call.direction == Direction::Idle) {
            return std::nullopt;
        }
        std::lock_guard<std::mutex> lock(mutex_);
        if (completedRequestIds_.count(call.requestId) != 0) {
            return std::nullopt;
        }
        const auto previous = assignments_.find(call.requestId);
        if (previous != assignments_.end()) {
            if (previous->second.floor == call.floor && previous->second.direction == call.direction) {
                return previous->second.carId;
            }
            return std::nullopt;
        }

        // Score a stable snapshot under the same lock used to record the winning assignment.
        std::vector<CarCandidate> candidates;
        candidates.reserve(cars_.size());
        for (const auto& [id, record] : cars_) {
            static_cast<void>(id);
            candidates.push_back({record.car, record.pendingCalls});
        }
        const auto selectedCarId = strategy_.chooseCar(call, candidates);
        if (!selectedCarId) {
            return std::nullopt;
        }
        const auto selectedCar = cars_.find(*selectedCarId);
        if (selectedCar == cars_.end() || !selectedCar->second.car.available) {
            return std::nullopt;
        }
        assignments_.emplace(call.requestId,
                             AssignmentRecord{*selectedCarId, call.floor, call.direction});
        ++selectedCar->second.pendingCalls;
        return *selectedCarId;
    }

    // Marks a call complete once and releases its pending-load contribution.
    bool completeCall(int requestId) {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto assignment = assignments_.find(requestId);
        if (assignment == assignments_.end()) {
            return false;
        }
        completedRequestIds_.insert(requestId);
        auto& car = cars_.at(assignment->second.carId);
        --car.pendingCalls;
        assignments_.erase(assignment);
        return true;
    }

    // Supports tests and observability without exposing the mutable assignment map.
    std::size_t assignmentCount() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return assignments_.size();
    }

private:
    struct CarRecord {
        ElevatorCar car;
        std::size_t pendingCalls;
    };

    struct AssignmentRecord {
        int carId;
        int floor;
        Direction direction;
    };

    mutable std::mutex mutex_;
    const DispatchStrategy& strategy_;
    std::unordered_map<int, CarRecord> cars_;
    std::unordered_map<int, AssignmentRecord> assignments_;
    std::unordered_set<int> completedRequestIds_;
};

int main() {
    const Passenger passenger{101};
    const BuildingOperator operatorActor{7};
    BalancedDispatchStrategy balancedStrategy;
    Dispatcher dispatcher(balancedStrategy);
    CHECK(dispatcher.addCar({1, 2, Direction::Up, true}));
    CHECK(dispatcher.addCar({2, 8, Direction::Down, true}));
    CHECK(dispatcher.addCar({3, 5, Direction::Idle, false}));
    CHECK(dispatcher.setCarAvailability(operatorActor, 3, false));
    CHECK(!dispatcher.setCarAvailability(operatorActor, 99, true));
    CHECK(!dispatcher.addCar({1, 10, Direction::Idle, true}));
    const HallCall call{6, passenger.id, 6, Direction::Up};
    const auto assigned = dispatcher.assign(call);
    CHECK(assigned && *assigned == 1);
    CHECK(dispatcher.assign(call) == assigned);
    CHECK(!dispatcher.assign({6, passenger.id, 7, Direction::Up}));
    CHECK(dispatcher.assignmentCount() == 1);
    CHECK(dispatcher.completeCall(6));
    CHECK(!dispatcher.completeCall(6));
    CHECK(!dispatcher.assign(call));

    Dispatcher concurrent(balancedStrategy);
    CHECK(concurrent.addCar({10, 4, Direction::Idle, true}));
    CHECK(concurrent.addCar({11, 5, Direction::Idle, true}));
    std::optional<int> firstAssignment;
    std::optional<int> secondAssignment;
    std::thread first([&] { firstAssignment = concurrent.assign({50, passenger.id, 5, Direction::Up}); });
    std::thread second([&] { secondAssignment = concurrent.assign({50, passenger.id, 5, Direction::Up}); });
    first.join();
    second.join();
    CHECK(firstAssignment && secondAssignment && firstAssignment == secondAssignment);
    CHECK(concurrent.assignmentCount() == 1);

    NearestCarStrategy nearestStrategy;
    Dispatcher nearest(nearestStrategy);
    CHECK(nearest.addCar({20, 2, Direction::Up, true}));
    CHECK(nearest.addCar({21, 5, Direction::Down, true}));
    CHECK(nearest.assign({60, passenger.id, 6, Direction::Up}) == 21);
}