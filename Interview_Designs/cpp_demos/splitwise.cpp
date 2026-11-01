#include "demo_test.hpp"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct ExpenseRecord {
    std::string currency;
    std::string payer;
    std::vector<std::string> participants;
    std::int64_t totalCents;
};

// User is the human actor; the ledger stores the user's stable ID, not the whole actor object.
struct User {
    std::string id;
};

// Strategy interface: the ledger applies validated shares but does not choose the split rule.
class SplitStrategy {
public:
    using Shares = std::map<std::string, std::int64_t>;

    virtual ~SplitStrategy() = default;
    virtual std::optional<Shares> calculate(std::int64_t totalCents,
                                            const std::vector<std::string>& participants) const = 0;
};

// Divides cents deterministically and assigns leftover cents in participant order.
class EqualSplitStrategy final : public SplitStrategy {
public:
    std::optional<Shares> calculate(std::int64_t totalCents,
                                     const std::vector<std::string>& participants) const override {
        if (totalCents < 0 || participants.empty()) {
            return std::nullopt;
        }
        const auto count = static_cast<std::int64_t>(participants.size());
        const std::int64_t baseShare = totalCents / count;
        std::int64_t remainder = totalCents % count;
        Shares shares;
        for (const auto& person : participants) {
            if (person.empty()) {
                return std::nullopt;
            }
            shares.emplace(person, baseShare + (remainder > 0 ? 1 : 0));
            if (remainder > 0) {
                --remainder;
            }
        }
        return shares;
    }
};

// Uses caller-provided amounts for workflows where participants agree on exact shares.
class ExactSplitStrategy final : public SplitStrategy {
public:
    explicit ExactSplitStrategy(Shares shares) : shares_(std::move(shares)) {}

    std::optional<Shares> calculate(std::int64_t totalCents,
                                    const std::vector<std::string>& participants) const override {
        if (totalCents < 0 || shares_.size() != participants.size()) {
            return std::nullopt;
        }
        std::int64_t allocated = 0;
        for (const auto& participant : participants) {
            const auto share = shares_.find(participant);
            if (share == shares_.end() || share->second < 0 || share->second > totalCents - allocated) {
                return std::nullopt;
            }
            allocated += share->second;
        }
        return allocated == totalCents ? std::optional<Shares>(shares_) : std::nullopt;
    }

private:
    Shares shares_;
};

// Maintains auditable expense IDs and per-currency balances as one synchronized ledger.
class ExpenseLedger {
public:
    // Validates and applies one expense once; malformed or duplicate IDs cannot mutate balances.
    bool addExpense(const std::string& expenseId,
                    const std::string& currency,
                    const User& payer,
                    const std::vector<User>& participants,
                    std::int64_t totalCents,
                    const SplitStrategy& splitStrategy) {
        if (expenseId.empty() || currency.empty() || payer.id.empty() || participants.empty() || totalCents < 0) {
            return false;
        }
        std::unordered_set<std::string> uniqueParticipants;
        std::vector<std::string> participantIds;
        participantIds.reserve(participants.size());
        for (const auto& participant : participants) {
            if (participant.id.empty() || !uniqueParticipants.insert(participant.id).second) {
                return false;
            }
            participantIds.push_back(participant.id);
        }
        std::sort(participantIds.begin(), participantIds.end());
        // Compute and validate policy output before taking the lock or changing ledger state.
        const auto shares = splitStrategy.calculate(totalCents, participantIds);
        if (!shares || shares->size() != participantIds.size()) {
            return false;
        }
        std::int64_t allocatedCents = 0;
        for (const auto& participant : participantIds) {
            const auto share = shares->find(participant);
            if (share == shares->end() || share->second < 0 ||
                share->second > totalCents - allocatedCents) {
                return false;
            }
            allocatedCents += share->second;
        }
        if (allocatedCents != totalCents) {
            return false;
        }

        // Commit the expense record and its balance projection under the same lock.
        std::lock_guard<std::mutex> lock(mutex_);
        const auto previous = expenses_.find(expenseId);
        if (previous != expenses_.end()) {
            return previous->second.currency == currency &&
                   previous->second.payer == payer.id &&
                   previous->second.participants == participantIds &&
                   previous->second.totalCents == totalCents;
        }

        auto& currentBalances = balances_[currency];
        auto updatedBalances = currentBalances;
        if (!addChecked(updatedBalances[payer.id], -totalCents)) {
            return false;
        }
        for (const auto& person : participantIds) {
            if (!addChecked(updatedBalances[person], shares->at(person))) {
                return false;
            }
        }
        const auto inserted = expenses_.emplace(
            expenseId, ExpenseRecord{currency, payer.id, participantIds, totalCents});
        if (!inserted.second) {
            return false;
        }
        currentBalances.swap(updatedBalances);
        return true;
    }

    // Reads a user's net position for one currency; currencies are never mixed implicitly.
    std::int64_t balance(const std::string& currency, const std::string& user) const {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto currencyBalances = balances_.find(currency);
        if (currencyBalances == balances_.end()) {
            return 0;
        }
        const auto found = currencyBalances->second.find(user);
        return found == currencyBalances->second.end() ? 0 : found->second;
    }

private:
    // Prevents signed overflow while accumulating many expenses.
    static bool addChecked(std::int64_t& balance, std::int64_t delta) {
        if ((delta > 0 && balance > std::numeric_limits<std::int64_t>::max() - delta) ||
            (delta < 0 && balance < std::numeric_limits<std::int64_t>::min() - delta)) {
            return false;
        }
        balance += delta;
        return true;
    }

    mutable std::mutex mutex_;
    std::map<std::string, std::map<std::string, std::int64_t>> balances_;
    std::unordered_map<std::string, ExpenseRecord> expenses_;
};

int main() {
    ExpenseLedger ledger;
    EqualSplitStrategy equalSplit;
    const User alice{"alice"};
    const User bob{"bob"};
    const User carol{"carol"};
    CHECK(!ledger.addExpense("e1", "USD", alice, {alice, bob, bob}, 1000, equalSplit));
    CHECK(ledger.addExpense("e1", "USD", alice, {carol, bob, alice}, 1000, equalSplit));
    CHECK(ledger.addExpense("e1", "USD", alice, {alice, bob, carol}, 1000, equalSplit));
    CHECK(!ledger.addExpense("e1", "EUR", alice, {alice, bob}, 1000, equalSplit));
    CHECK(ledger.balance("USD", "alice") == -666);
    CHECK(ledger.balance("USD", "bob") == 333);
    CHECK(ledger.balance("USD", "carol") == 333);
    CHECK(ledger.balance("EUR", "alice") == 0);
    CHECK(ledger.balance("USD", "alice") + ledger.balance("USD", "bob") +
            ledger.balance("USD", "carol") == 0);

    ExactSplitStrategy exactSplit({{"alice", 700}, {"bob", 300}});
    CHECK(ledger.addExpense("e2", "USD", alice, {alice, bob}, 1000, exactSplit));
    CHECK(ledger.balance("USD", "alice") == -966);
    CHECK(ledger.balance("USD", "bob") == 633);

    ExpenseLedger concurrentLedger;
    bool firstAccepted = false;
    bool secondAccepted = false;
    std::thread first([&] {
        firstAccepted = concurrentLedger.addExpense("same-id", "USD", alice, {alice, bob}, 1000, equalSplit);
    });
    std::thread second([&] {
        secondAccepted = concurrentLedger.addExpense("same-id", "USD", alice, {bob, alice}, 1000, equalSplit);
    });
    first.join();
    second.join();
    CHECK(firstAccepted && secondAccepted);
    CHECK(concurrentLedger.balance("USD", "alice") + concurrentLedger.balance("USD", "bob") == 0);
}