#include "demo_test.hpp"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <thread>
#include <utility>
#include <vector>

enum class VehicleType { Motorcycle, Car, Large };

// Driver is the actor requesting parking; the vehicle type remains a separate domain value.
struct Driver {
    std::string id;
};

// A spot records its capacity and the active ticket that currently owns it.
struct Spot {
    std::string id;
    VehicleType capacity;
    std::optional<std::string> activeTicketId;
};

// A ticket is the proof needed to release a spot and calculate the stay fee.
struct Ticket {
    std::string id;
    std::string driverId;
    std::string spotId;
    std::int64_t entryTimeSeconds;
};

// Centralizes compatibility rules so all allocation policies agree on fit.
bool canFit(VehicleType vehicle, VehicleType capacity) {
    switch (vehicle) {
    case VehicleType::Motorcycle:
        return true;
    case VehicleType::Car:
        return capacity == VehicleType::Car || capacity == VehicleType::Large;
    case VehicleType::Large:
        return capacity == VehicleType::Large;
    }
    return false;
}

// Strategy interface: lets the lot change allocation policy without changing reservation logic.
class SpotAllocationStrategy {
public:
    virtual ~SpotAllocationStrategy() = default;
    virtual std::optional<std::size_t> chooseSpot(const std::vector<Spot>& spots,
                                                   VehicleType vehicle) const = 0;
};

// Chooses the first compatible free spot in configured order.
class FirstFitStrategy final : public SpotAllocationStrategy {
public:
    std::optional<std::size_t> chooseSpot(const std::vector<Spot>& spots,
                                          VehicleType vehicle) const override {
        for (std::size_t index = 0; index < spots.size(); ++index) {
            if (!spots[index].activeTicketId && canFit(vehicle, spots[index].capacity)) {
                return index;
            }
        }
        return std::nullopt;
    }
};

// Preserves larger spots by choosing the smallest compatible free spot.
class BestFitStrategy final : public SpotAllocationStrategy {
public:
    std::optional<std::size_t> chooseSpot(const std::vector<Spot>& spots,
                                          VehicleType vehicle) const override {
        std::optional<std::size_t> best;
        for (std::size_t index = 0; index < spots.size(); ++index) {
            if (!spots[index].activeTicketId && canFit(vehicle, spots[index].capacity) &&
                (!best || static_cast<int>(spots[index].capacity) <
                              static_cast<int>(spots[*best].capacity))) {
                best = index;
            }
        }
        return best;
    }
};

// Owns spot and ticket state; its mutex makes selection plus reservation atomic in this process.
class ParkingLot {
public:
    // Reject invalid or duplicate spot IDs before accepting any parking requests.
    ParkingLot(std::vector<Spot> spots, const SpotAllocationStrategy& allocationStrategy)
        : spots_(std::move(spots)), allocationStrategy_(allocationStrategy) {
        std::unordered_set<std::string> ids;
        for (std::size_t index = 0; index < spots_.size(); ++index) {
            if (spots_[index].id.empty() || !ids.insert(spots_[index].id).second) {
                throw std::invalid_argument("spot IDs must be non-empty and unique");
            }
            spots_[index].activeTicketId.reset();
            spotIndexes_.emplace(spots_[index].id, index);
        }
    }

    // Returns a ticket only after the injected policy selects and reserves a compatible spot.
    std::optional<Ticket> park(const Driver& driver, VehicleType vehicle, std::int64_t nowSeconds) {
        if (driver.id.empty() || nowSeconds < 0) {
            return std::nullopt;
        }
        // Keep choosing and claiming under one lock to prevent two vehicles taking one spot.
        std::lock_guard<std::mutex> lock(mutex_);
        const auto spotIndex = allocationStrategy_.chooseSpot(spots_, vehicle);
        if (!spotIndex) {
            return std::nullopt;
        }
        auto& spot = spots_[*spotIndex];
        Ticket ticket{"ticket-" + std::to_string(nextTicketId_++), driver.id, spot.id, nowSeconds};
        spot.activeTicketId = ticket.id;
        activeTickets_.emplace(ticket.id, ticket);
        return ticket;
    }

    // Calculates a rounded-up hourly fee and releases the spot only for a valid active ticket.
    std::optional<std::int64_t> leave(const std::string& ticketId,
                                      std::int64_t nowSeconds,
                                      std::int64_t hourlyRateCents) {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto ticket = activeTickets_.find(ticketId);
        if (ticket == activeTickets_.end() || nowSeconds < ticket->second.entryTimeSeconds ||
            hourlyRateCents <= 0) {
            return std::nullopt;
        }

        const auto spotIndex = spotIndexes_.at(ticket->second.spotId);
        auto& spot = spots_[spotIndex];
        if (spot.activeTicketId != ticketId) {
            return std::nullopt;
        }

        const std::int64_t duration = nowSeconds - ticket->second.entryTimeSeconds;
        const std::int64_t hours = std::max<std::int64_t>(1, duration / 3600 + (duration % 3600 != 0));
        if (hours > std::numeric_limits<std::int64_t>::max() / hourlyRateCents) {
            return std::nullopt;
        }

        const std::int64_t fee = hours * hourlyRateCents;
        spot.activeTicketId.reset();
        activeTickets_.erase(ticket);
        return fee;
    }

private:
    std::vector<Spot> spots_;
    const SpotAllocationStrategy& allocationStrategy_;
    std::mutex mutex_;
    std::unordered_map<std::string, std::size_t> spotIndexes_;
    std::unordered_map<std::string, Ticket> activeTickets_;
    std::uint64_t nextTicketId_ = 1;
};

int main() {
    const Driver driver{"driver-1"};
    FirstFitStrategy firstFit;
    ParkingLot lot({{"A1", VehicleType::Car}, {"B1", VehicleType::Large}}, firstFit);
    const auto ticket = lot.park(driver, VehicleType::Car, 36000);
    CHECK(ticket && ticket->spotId == "A1");
    const auto largeTicket = lot.park(driver, VehicleType::Large, 36000);
    CHECK(largeTicket && largeTicket->spotId == "B1");
    CHECK(!lot.park(driver, VehicleType::Motorcycle, 36000));
    CHECK(!lot.leave(ticket->id, 35999, 500));
    CHECK(lot.leave(ticket->id, 39601, 500) == 1000);
    CHECK(!lot.leave(ticket->id, 39601, 500));
    const auto replacement = lot.park(driver, VehicleType::Car, 39601);
    CHECK(replacement && replacement->spotId == "A1");
    CHECK(!lot.leave(replacement->id, 39601, 0));

    ParkingLot contested({{"C1", VehicleType::Car}}, firstFit);
    std::optional<Ticket> firstTicket;
    std::optional<Ticket> secondTicket;
    const Driver firstDriver{"driver-2"};
    const Driver secondDriver{"driver-3"};
    std::thread first([&] { firstTicket = contested.park(firstDriver, VehicleType::Car, 50000); });
    std::thread second([&] { secondTicket = contested.park(secondDriver, VehicleType::Motorcycle, 50000); });
    first.join();
    second.join();
    CHECK(static_cast<bool>(firstTicket) != static_cast<bool>(secondTicket));

    BestFitStrategy bestFit;
    ParkingLot compactFirst({{"L1", VehicleType::Large}, {"C1", VehicleType::Car}}, bestFit);
    const auto compactTicket = compactFirst.park(driver, VehicleType::Car, 60000);
    CHECK(compactTicket && compactTicket->spotId == "C1");
}