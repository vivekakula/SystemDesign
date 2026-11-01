#include "demo_test.hpp"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

struct HoldToken {
    std::string id;
    std::string customerId;
    std::vector<std::string> seatIds;
    int expiresAt;
    std::uint64_t generation;
};

// Customer is an actor, not a seat entity; its ID is carried into the hold token for ownership checks.
struct Customer {
    std::string id;
};

// Seat state is explicit so only valid Available -> Held -> Confirmed transitions occur.
struct SeatRecord {
    enum class State { Available, Held, Confirmed } state = State::Available;
    std::string activeHoldId;
};

// Coordinates multi-seat holds and confirmations as atomic in-process state changes.
class SeatInventory {
public:
    // Creates the authoritative set of seat IDs and rejects duplicates at startup.
    explicit SeatInventory(const std::vector<std::string>& seatIds) {
        for (const auto& seatId : seatIds) {
            if (seatId.empty() || !seats_.emplace(seatId, SeatRecord{}).second) {
                throw std::invalid_argument("seat IDs must be non-empty and unique");
            }
        }
    }

    // Holds every requested seat or none; the token makes expiry and stale retries verifiable.
    std::optional<HoldToken> hold(std::vector<std::string> seatIds,
                                  const Customer& customer,
                                  int now,
                                  int ttl) {
        if (seatIds.empty() || customer.id.empty() || now < 0 || ttl <= 0 ||
            ttl > std::numeric_limits<int>::max() - now) {
            return std::nullopt;
        }
        std::sort(seatIds.begin(), seatIds.end());
        if (std::adjacent_find(seatIds.begin(), seatIds.end()) != seatIds.end()) {
            return std::nullopt;
        }

        // Check the whole request before changing any seat, avoiding partial reservations.
        std::lock_guard<std::mutex> lock(mutex_);
        for (const auto& seatId : seatIds) {
            const auto seat = seats_.find(seatId);
            if (seat == seats_.end() || seat->second.state == SeatRecord::State::Confirmed) {
                return std::nullopt;
            }
            if (seat->second.state == SeatRecord::State::Held) {
                const auto activeHold = holds_.find(seat->second.activeHoldId);
                if (activeHold != holds_.end() && activeHold->second.expiresAt > now) {
                    return std::nullopt;
                }
            }
        }

        // A new generation invalidates tokens from expired holds on these seats.
        HoldToken token{"hold-" + std::to_string(nextHoldId_++), customer.id,
                        std::move(seatIds), now + ttl, ++generation_};
        holds_.emplace(token.id, token);
        for (const auto& seatId : token.seatIds) {
            auto& seat = seats_.at(seatId);
            if (seat.state == SeatRecord::State::Held) {
                transition(seat, SeatRecord::State::Available);
            }
            transition(seat, SeatRecord::State::Held);
            seat.activeHoldId = token.id;
        }
        return token;
    }

    // Confirms only the current, unexpired hold and makes repeated payment callbacks idempotent.
    bool confirm(const HoldToken& token, int now, const std::string& paymentId) {
        if (now < 0 || paymentId.empty()) {
            return false;
        }

        std::lock_guard<std::mutex> lock(mutex_);
        const auto previousPayment = confirmedPayments_.find(paymentId);
        if (previousPayment != confirmedPayments_.end()) {
            return previousPayment->second == token.id;
        }

        const auto storedHold = holds_.find(token.id);
        if (storedHold == holds_.end() || storedHold->second.customerId != token.customerId ||
            storedHold->second.generation != token.generation ||
            storedHold->second.expiresAt != token.expiresAt || token.expiresAt <= now) {
            return false;
        }
        for (const auto& seatId : storedHold->second.seatIds) {
            const auto seat = seats_.find(seatId);
            if (seat == seats_.end() || seat->second.state != SeatRecord::State::Held ||
                seat->second.activeHoldId != token.id) {
                return false;
            }
        }
        for (const auto& seatId : storedHold->second.seatIds) {
            auto& seat = seats_.at(seatId);
            transition(seat, SeatRecord::State::Confirmed);
            seat.activeHoldId.clear();
        }
        confirmedPayments_.emplace(paymentId, token.id);
        return true;
    }

private:
    // Guards the allowed seat lifecycle instead of allowing callers to mutate state directly.
    static void transition(SeatRecord& seat, SeatRecord::State next) {
        const bool valid =
            (seat.state == SeatRecord::State::Available && next == SeatRecord::State::Held) ||
            (seat.state == SeatRecord::State::Held &&
             (next == SeatRecord::State::Available || next == SeatRecord::State::Confirmed));
        if (!valid) {
            throw std::logic_error("invalid seat state transition");
        }
        seat.state = next;
    }

    std::mutex mutex_;
    std::uint64_t generation_ = 0;
    std::uint64_t nextHoldId_ = 1;
    std::unordered_map<std::string, SeatRecord> seats_;
    std::unordered_map<std::string, HoldToken> holds_;
    std::unordered_map<std::string, std::string> confirmedPayments_;
};

int main() {
    const Customer alice{"alice"};
    const Customer bob{"bob"};
    SeatInventory inventory({"A1", "A2"});
    CHECK(!inventory.hold({"A1"}, alice, 100, 0));
    const auto aliceHold = inventory.hold({"A1", "A2"}, alice, 100, 10);
    CHECK(aliceHold);
    CHECK(!inventory.hold({"A2", "A3"}, bob, 105, 10));
    CHECK(!inventory.confirm(*aliceHold, 110, "payment-1"));
    CHECK(inventory.confirm(*aliceHold, 109, "payment-1"));
    CHECK(inventory.confirm(*aliceHold, 109, "payment-1"));
    CHECK(!inventory.confirm(*aliceHold, 109, "payment-2"));
    CHECK(!inventory.hold({"A1"}, bob, 111, 10));

    SeatInventory contested({"B1"});
    std::optional<HoldToken> firstHold;
    std::optional<HoldToken> secondHold;
    std::thread first([&] { firstHold = contested.hold({"B1"}, alice, 200, 30); });
    std::thread second([&] { secondHold = contested.hold({"B1"}, bob, 200, 30); });
    first.join();
    second.join();
    CHECK(static_cast<bool>(firstHold) != static_cast<bool>(secondHold));
}