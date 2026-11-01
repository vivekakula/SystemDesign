# Expense Splitting: Interview Sheet

Detailed reference: [34_Design_Splitwise.md](../34_Design_Splitwise.md)
Runnable C++17 demo: [splitwise.cpp](cpp_demos/splitwise.cpp)
The demo injects a `SplitStrategy`; the ledger validates the resulting shares and applies them atomically.

## 1. Problem

Design a group expense tracker that records who paid, calculates each person's share, and shows who owes whom.

## 2. Requirements

Support groups, members, equal/exact/percentage/share splits, expense edits, settlements, and history. Expense writes must be atomic and totals must balance. The app records IOUs; actual bank transfers are out of scope.

## 3. Actors

Group member, group owner, notification service, and external payment provider only if settlement integration is later added.

## 4. Use Cases

Create group; add expense; view balances; edit or delete expense; record repayment; simplify suggested repayments; view history.

## 5. Entities

User, Group, Membership, Expense, Split, Balance, and Settlement.

## 6. Relationships

A group has members and expenses. An expense has one payer and one or more splits. Settlements reduce the net balance between two members but do not erase the expense history.

## 7. UML

```mermaid
classDiagram
    Group "1" --> "1..*" Membership
    Group "1" --> "0..*" Expense
    Expense "1" *-- "1..*" Split
    Expense "1" --> "1" User : payer
    Group "1" --> "0..*" Settlement
```

## 8. Responsibilities

Expense service validates and records splits; balance service derives net positions; settlement service records repayments; notification worker informs members. C++ sketch uses integer minor currency units:

```cpp
#include <cstdint>
#include <string>
#include <vector>

struct Split { std::string userId; std::int64_t amountMinorUnits; };
struct Expense {
    std::string id;
    std::string payerId;
    std::string currency;
    std::vector<Split> splits;
};
```

## 9. Patterns

Use a Strategy for split calculation (equal, exact, percentage, shares). Treat balances as derived projections so expense history remains the source of truth.

## 10. Services

Group/membership, expense/split, balance projection, settlement, notification, and reporting modules. Begin as a modular application unless independent scale or ownership requires separate services.

## 11. Database

Store expenses, payer, splits, currency, and settlements transactionally. Use integer minor units or a decimal type; never use binary floating point for money. Keep an auditable history for edits.

## 12. Concurrency

Use optimistic versioning or transactions when editing the same group/expense. Ensure split totals equal the expense amount after rounding. Make settlement requests idempotent and reject duplicate settlement IDs.

## 13. Scalability

The reference workload has hundreds of thousands of expense writes per day. Partition by group if needed, cache balance reads, and rebuild projections from the ledger after errors.

## 14. Extensions

Add multi-currency conversion, recurring expenses, budgets, or real payment execution only after defining exchange-rate timing and reconciliation semantics.