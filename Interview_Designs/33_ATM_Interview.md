# ATM: Interview Sheet

Detailed reference: [33_Design_ATM.md](../33_Design_ATM.md)
Runnable C++17 demo: [atm.cpp](cpp_demos/atm.cpp)
The demo injects a `CashDispensingStrategy`, keeping note selection separate from account and transaction coordination.

The demo plans exact denominations before committing cash and balance, supports idempotent retries, and tests concurrent withdrawals. It keeps the account ledger and dispenser in one in-memory process; a real bank integration needs a durable transaction protocol and reconciliation for ambiguous device outcomes.

## 1. Problem

Design the software flow for an ATM session, including authentication, cash withdrawal, balance inquiry, and safe transaction recovery.

## 2. Requirements

Support card/PIN authentication, withdrawal, balance inquiry, PIN change, receipt/mini statement, and session timeout. Prevent duplicate debit on retries. Never store or transmit a raw PIN in application logs or ordinary records.

## 3. Actors

Cardholder, ATM device, bank authorization service, cash dispenser controller, and operations/support staff.

## 4. Use Cases

Authenticate; withdraw; query balance; change PIN; eject card; handle timeout, dispenser failure, or bank unavailability.

## 5. Entities

AtmSession, CardToken, AccountReference, WithdrawalRequest, Authorization, CashInventory, and TransactionRecord.

## 6. Relationships

A session references a tokenized card/account context and contains actions. A withdrawal has one idempotency key and authorization outcome. Cash dispense result is linked to the withdrawal record.

## 7. UML

```mermaid
classDiagram
    AtmSession --> CardToken : references
    AtmSession --> WithdrawalRequest : starts
    WithdrawalRequest --> Authorization : requests
    WithdrawalRequest --> CashInventory : reserves notes
    WithdrawalRequest --> TransactionRecord : records outcome
```

## 8. Responsibilities

Session state machine controls the interaction; authentication adapter talks to the bank; cash planner chooses available denominations; device adapter commands hardware; ledger service records outcomes. C++ sketch:

```cpp
#include <cstdint>
#include <string>

enum class SessionState { Idle, Authenticated, Processing, Complete, Cancelled };
struct WithdrawalRequest { std::string idempotencyKey; std::int64_t amountCents; };

class WithdrawalService {
public:
    bool execute(const WithdrawalRequest& request);
};
```

The example deliberately contains no PIN field; real authentication must follow approved payment/security controls.

## 9. Patterns

Use a State pattern for session transitions and an Adapter for bank/device integrations. Use a transaction/saga boundary for authorization, dispensing, and final accounting; define recovery for partial outcomes.

## 10. Services

ATM UI/session, secure authentication, bank authorization, cash dispenser adapter, transaction journal, and monitoring. Keep device control isolated from general business logic.

## 11. Database

The bank ledger is authoritative for account balances. Persist transaction IDs, status, timestamps, and reconciliation references. Protect sensitive data and follow payment-card and banking requirements.

## 12. Concurrency

Use idempotency keys to prevent duplicate withdrawals. Define state transitions for authorization approved but cash not dispensed, and cash dispensed but acknowledgement lost. Reconcile from durable journal/device events; never assume timeout means failure.

## 13. Scalability

The reference peak is about 500 transactions per second across 100,000 ATMs. Partition transaction processing by account or region while preserving account-level serialization and auditability.

## 14. Extensions

Add deposits, transfers, cardless access, additional languages, or offline modes only with explicit security, reconciliation, and regulatory requirements.