#include "demo_test.hpp"
#include <algorithm>
#include <cstdint>
#include <map>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

struct WithdrawalResult {
    std::string cardholderId;
    std::int64_t amountCents;
    std::map<std::int64_t, int> notes;
};

// Cardholder is the human actor; account state and authentication credentials are not stored here.
struct Cardholder {
    std::string id;
};

// Strategy interface separates cash-selection rules from withdrawal transaction handling.
class CashDispensingStrategy {
public:
    using NoteCounts = std::map<std::int64_t, int>;

    virtual ~CashDispensingStrategy() = default;
    virtual std::optional<NoteCounts> plan(std::int64_t amountCents,
                                           const NoteCounts& availableNotes) const = 0;
};

// Finds an exact bounded note combination; backtracking avoids greedy false negatives.
class ExactDenominationStrategy final : public CashDispensingStrategy {
public:
    std::optional<NoteCounts> plan(std::int64_t amountCents,
                                   const NoteCounts& availableNotes) const override {
        std::vector<std::pair<std::int64_t, int>> denominations;
        for (auto note = availableNotes.rbegin(); note != availableNotes.rend(); ++note) {
            denominations.push_back(*note);
        }
        NoteCounts selected;
        if (!findPlan(denominations, 0, amountCents, selected)) {
            return std::nullopt;
        }
        return selected;
    }

private:
    // Tries larger denominations first, backtracking when remaining notes cannot make the amount.
    static bool findPlan(const std::vector<std::pair<std::int64_t, int>>& denominations,
                         std::size_t index,
                         std::int64_t remaining,
                         NoteCounts& selected) {
        if (remaining == 0) {
            return true;
        }
        if (index == denominations.size()) {
            return false;
        }
        const auto [value, available] = denominations[index];
        const auto maxNotes = static_cast<int>(std::min<std::int64_t>(available, remaining / value));
        for (int count = maxNotes; count >= 0; --count) {
            if (count > 0) {
                selected[value] = count;
            }
            if (findPlan(denominations, index + 1, remaining - value * count, selected)) {
                return true;
            }
            selected.erase(value);
        }
        return false;
    }
};

// In-memory ATM boundary: balances, note inventory, and successful transaction IDs share one lock.
class AtmAccount {
public:
    // Validates the opening balance and physical note inventory before serving withdrawals.
    AtmAccount(std::int64_t initialBalanceCents,
               std::map<std::int64_t, int> cashNotes,
               const CashDispensingStrategy& dispensingStrategy)
        : balanceCents_(initialBalanceCents), cashNotes_(std::move(cashNotes)),
          dispensingStrategy_(dispensingStrategy) {
        if (initialBalanceCents < 0) {
            throw std::invalid_argument("account balance cannot be negative");
        }
        for (const auto& [denomination, count] : cashNotes_) {
            if (denomination <= 0 || count < 0) {
                throw std::invalid_argument("cash denominations and counts must be non-negative");
            }
        }
    }

    // Returns the same receipt for an identical retry and changes no state when dispensing fails.
    std::optional<WithdrawalResult> withdraw(const Cardholder& cardholder,
                                             const std::string& transactionId,
                                             std::int64_t amountCents,
                                             bool dispenserAvailable = true) {
        if (cardholder.id.empty() || transactionId.empty() || amountCents <= 0) {
            return std::nullopt;
        }
        // Serialize account and cash updates so concurrent requests cannot spend either twice.
        std::lock_guard<std::mutex> lock(mutex_);
        const auto previous = completed_.find(transactionId);
        if (previous != completed_.end()) {
            return previous->second.cardholderId == cardholder.id &&
                           previous->second.amountCents == amountCents
                       ? std::optional<WithdrawalResult>(previous->second)
                       : std::nullopt;
        }
        if (amountCents > balanceCents_) {
            return std::nullopt;
        }
        auto notePlan = dispensingStrategy_.plan(amountCents, cashNotes_);
        if (!notePlan || !dispenserAvailable) {
            return std::nullopt;
        }

        const WithdrawalResult result{cardholder.id, amountCents, *notePlan};
        const auto stored = completed_.emplace(transactionId, result);
        if (!stored.second) {
            return std::nullopt;
        }
        for (const auto& [denomination, count] : result.notes) {
            cashNotes_.at(denomination) -= count;
        }
        balanceCents_ -= amountCents;
        return result;
    }

    // Returns the current account balance in integer minor currency units.
    std::int64_t balanceCents() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return balanceCents_;
    }

    // Exposes inventory for tests and diagnostics without allowing callers to mutate it.
    int noteCount(std::int64_t denomination) const {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto found = cashNotes_.find(denomination);
        return found == cashNotes_.end() ? 0 : found->second;
    }

private:
    mutable std::mutex mutex_;
    std::int64_t balanceCents_;
    CashDispensingStrategy::NoteCounts cashNotes_;
    const CashDispensingStrategy& dispensingStrategy_;
    std::unordered_map<std::string, WithdrawalResult> completed_;
};

int main() {
    ExactDenominationStrategy dispensingStrategy;
    const Cardholder alice{"cardholder-1"};
    AtmAccount account(10000, {{5000, 1}, {2000, 2}, {1000, 3}}, dispensingStrategy);
    const auto withdrawal = account.withdraw(alice, "txn-1", 7000);
    CHECK(withdrawal);
    CHECK(withdrawal->notes.at(5000) == 1 && withdrawal->notes.at(2000) == 1);
    CHECK(account.balanceCents() == 3000);
    const auto retry = account.withdraw(alice, "txn-1", 7000);
    CHECK(retry && retry->amountCents == withdrawal->amountCents && retry->notes == withdrawal->notes);
    CHECK(account.balanceCents() == 3000);
    CHECK(!account.withdraw(alice, "txn-1", 1000));
    CHECK(!account.withdraw(alice, "", 1000));
    CHECK(!account.withdraw(alice, "txn-2", 4000));
    CHECK(!account.withdraw(alice, "txn-3", 3000, false));
    CHECK(account.balanceCents() == 3000);
    CHECK(account.noteCount(1000) == 3);
    const auto exactCash = account.withdraw(alice, "txn-4", 3000);
    CHECK(exactCash && account.balanceCents() == 0);
    CHECK(exactCash->notes.at(2000) == 1 && exactCash->notes.at(1000) == 1);

    AtmAccount cashLimited(3000, {{2000, 1}, {5000, 1}}, dispensingStrategy);
    CHECK(!cashLimited.withdraw(alice, "txn-5", 1000));
    CHECK(cashLimited.balanceCents() == 3000);
    CHECK(cashLimited.noteCount(5000) == 1);

    AtmAccount contested(10000, {{8000, 2}}, dispensingStrategy);
    const Cardholder bob{"cardholder-2"};
    bool firstApproved = false;
    bool secondApproved = false;
    std::thread first([&] { firstApproved = static_cast<bool>(contested.withdraw(alice, "txn-a", 8000)); });
    std::thread second([&] { secondApproved = static_cast<bool>(contested.withdraw(bob, "txn-b", 8000)); });
    first.join();
    second.join();
    CHECK(firstApproved != secondApproved);
    CHECK(contested.balanceCents() == 2000);
}