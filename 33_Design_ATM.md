# Chapter 33: Design ATM System

## Problem Statement

Design an ATM (Automated Teller Machine) system that:
- Authenticates users with a card and PIN
- Supports cash withdrawal, balance inquiry, PIN change, and mini-statement
- Dispenses exact cash using available denominations
- Handles concurrent access across multiple ATMs
- Keeps accounts consistent (no overdraft, no double withdrawal)

**Scale:**
- 100,000 ATMs across the country
- 10 million transactions per day
- Peak: 500 transactions/second

> This is a great design for learning **state machines**, **distributed transactions**, and **security**. It is also a very common **OOP low-level design** interview question.

---

## Step 1: Requirements Clarification

### Functional Requirements

- Insert card → enter PIN → authenticate
- Withdraw cash (check balance, dispense notes, update account)
- Check balance
- Change PIN
- Mini statement (last 5 transactions)
- Eject card and end session
- Block card after 3 wrong PINs

**Out of scope:**
- Cardless withdrawals (UPI ATM)
- Deposits
- Fund transfers
- Cheque printing

---

### Non-Functional Requirements

- **Strong consistency** — A withdrawal must debit exactly once, even if network fails midway
- **High availability** — ATMs must work even with intermittent bank server connectivity (offline mode for balance checks)
- **Security** — PIN never stored or transmitted in plain text, card data encrypted
- **Low latency** — Transaction must complete in < 3 seconds
- **Idempotency** — Retrying a failed transaction must not cause double debit

---

## Step 2: Capacity Estimation

```
ATMs:                    100,000
Transactions/day:        10,000,000
Transactions/second:     10M / 86400 = ~116 TPS
Peak TPS:                ~500 TPS

Per ATM: 100 transactions/day = ~1 transaction every 15 minutes (reasonable)

Storage per transaction:  500 bytes
Daily storage:            10M × 500 bytes = 5 GB/day
Annual:                   ~1.8 TB/year
```

---

## Step 3: ATM Session Flow (State Machine)

The ATM interaction is a **state machine**. This is the most important concept in this design.

```
                        ┌─────────────┐
         (start)        │    IDLE     │ ← waiting for card
                        └──────┬──────┘
                               │ card inserted
                               ↓
                        ┌─────────────┐
                        │  CARD_READ  │ ← reading card data
                        └──────┬──────┘
                               │ card valid
                               ↓
                        ┌─────────────┐
                        │ PIN_ENTRY   │ ← waiting for user to type PIN
                        └──────┬──────┘
                               │ PIN correct
                               ↓
                        ┌─────────────┐
                        │ MENU_SELECT │ ← showing transaction options
                        └──────┬──────┘
                               │ user picks action
                    ┌──────────┼──────────────┐
                    ↓          ↓              ↓
             ┌────────┐  ┌──────────┐  ┌───────────┐
             │WITHDRAW│  │ BALANCE  │  │CHANGE_PIN │
             │ _AMOUNT│  │ _INQUIRY │  │           │
             └────┬───┘  └────┬─────┘  └─────┬─────┘
                  │           │               │
                  └───────────┼───────────────┘
                              ↓
                        ┌─────────────┐
                        │  COMPLETE   │ ← show receipt / result
                        └──────┬──────┘
                               │
                               ↓
                        ┌─────────────┐
                        │    IDLE     │ ← card ejected
                        └─────────────┘

Any state → CARD_BLOCKED  (if 3 wrong PINs)
Any state → IDLE           (timeout after 30 seconds of inactivity)
```

---

## Step 4: API Design

The ATM communicates with the **Bank Server** (not the end user directly). The ATM hardware handles card reading and PIN pad, but sends API requests to the bank.

```
# Authenticate card and PIN
POST /api/v1/atm/authenticate
{
  "atm_id": "ATM_BLR_001",
  "card_number_hash": "sha256_of_card_number",  // NEVER send plain card number
  "pin_hash": "sha256_of_pin",                  // NEVER send plain PIN
  "session_token": "fresh_token_per_session"
}

Response: 200 OK
{
  "auth_token": "eyJhbGciOiJIUzI1NiJ9...",   // Short-lived JWT (5 minutes)
  "account_id": "acc_789",
  "account_holder": "Rahul Verma",
  "cards_remaining_attempts": 3
}
```

```
# Check balance
GET /api/v1/accounts/acc_789/balance
Headers: Authorization: Bearer <auth_token>

Response: 200 OK
{
  "account_id": "acc_789",
  "available_balance": 15430.00,
  "currency": "INR"
}
```

```
# Withdraw cash
POST /api/v1/transactions/withdraw
Headers: Authorization: Bearer <auth_token>
         Idempotency-Key: ATM_BLR_001_sess_20260429_001   // Unique per attempt

{
  "atm_id": "ATM_BLR_001",
  "account_id": "acc_789",
  "amount": 5000.00,
  "currency": "INR"
}

Response: 200 OK
{
  "transaction_id": "txn_abc123",
  "amount_debited": 5000.00,
  "new_balance": 10430.00,
  "denominations": [
    { "note": 2000, "count": 2 },
    { "note": 500, "count": 2 }
  ]
}
```

---

## Step 5: Database Design

```sql
-- Accounts (held at bank server, not in ATM)
CREATE TABLE accounts (
    account_id      VARCHAR(36) PRIMARY KEY,
    account_number  VARCHAR(20) UNIQUE NOT NULL,
    holder_name     VARCHAR(100) NOT NULL,
    balance         DECIMAL(15,2) NOT NULL DEFAULT 0.00,
    currency        CHAR(3) DEFAULT 'INR',
    status          ENUM('ACTIVE', 'BLOCKED', 'CLOSED') DEFAULT 'ACTIVE',
    created_at      TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- Cards linked to accounts
CREATE TABLE cards (
    card_id         VARCHAR(36) PRIMARY KEY,
    account_id      VARCHAR(36) NOT NULL,
    card_number_hash VARCHAR(64) NOT NULL UNIQUE, -- SHA-256 hash of card number
    expiry_date     DATE NOT NULL,
    pin_hash        VARCHAR(64) NOT NULL,          -- bcrypt hash of PIN (never plain)
    failed_attempts TINYINT DEFAULT 0,
    is_blocked      BOOLEAN DEFAULT FALSE,
    FOREIGN KEY (account_id) REFERENCES accounts(account_id)
);

-- ATM Machines
CREATE TABLE atm_machines (
    atm_id          VARCHAR(36) PRIMARY KEY,
    location        VARCHAR(200),
    bank_name       VARCHAR(100),
    cash_available  DECIMAL(12,2) DEFAULT 0,     -- current cash loaded
    status          ENUM('ACTIVE', 'OUT_OF_CASH', 'MAINTENANCE') DEFAULT 'ACTIVE',
    last_serviced   TIMESTAMP
);

-- Denominations available in each ATM
CREATE TABLE atm_cash_inventory (
    atm_id          VARCHAR(36) NOT NULL,
    denomination    INT NOT NULL,          -- e.g., 500, 2000
    count           INT NOT NULL DEFAULT 0,
    PRIMARY KEY (atm_id, denomination),
    FOREIGN KEY (atm_id) REFERENCES atm_machines(atm_id)
);

-- Transactions (immutable log — never UPDATE or DELETE these!)
CREATE TABLE transactions (
    transaction_id  VARCHAR(36) PRIMARY KEY,
    account_id      VARCHAR(36) NOT NULL,
    atm_id          VARCHAR(36),
    type            ENUM('WITHDRAWAL','BALANCE_INQUIRY','PIN_CHANGE','MINI_STATEMENT'),
    amount          DECIMAL(12,2),                -- NULL for non-cash transactions
    balance_before  DECIMAL(12,2),
    balance_after   DECIMAL(12,2),
    status          ENUM('SUCCESS','FAILED','REVERSED') DEFAULT 'SUCCESS',
    idempotency_key VARCHAR(100) UNIQUE,          -- prevents double processing
    created_at      TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (account_id) REFERENCES accounts(account_id),
    INDEX idx_account_recent (account_id, created_at DESC)
);
```

**Important DB rules:**
1. `transactions` is an **append-only ledger**. Never UPDATE or DELETE rows.
2. `balance` on `accounts` is the single source of truth — computed from transactions is too slow.
3. PIN is stored as **bcrypt hash**, not SHA-256 — bcrypt is slow by design, making brute force expensive.

---

## Step 6: High-Level Design

```
┌─────────────────────────────────────────────────────────┐
│                      ATM MACHINE                        │
│                                                         │
│  ┌────────────┐  ┌──────────┐  ┌────────────────────┐  │
│  │Card Reader │  │ PIN Pad  │  │  Cash Dispenser    │  │
│  │(Chip + Mag)│  │(Encrypted│  │  (Note Counter)    │  │
│  └──────┬─────┘  │ keypad)  │  └─────────┬──────────┘  │
│         │        └────┬─────┘            │             │
│         └─────────────┼──────────────────┘             │
│                       ↓                                │
│              ┌─────────────────┐                       │
│              │  ATM Controller │  (state machine logic)│
│              └────────┬────────┘                       │
└───────────────────────┼─────────────────────────────────┘
                        │ HTTPS
                        ↓
               ┌─────────────────┐
               │   API Gateway   │
               └────────┬────────┘
                        │
          ┌─────────────┼──────────────┐
          ↓             ↓              ↓
   ┌──────────┐  ┌────────────┐  ┌──────────┐
   │   Auth   │  │Transaction │  │ Account  │
   │ Service  │  │  Service   │  │ Service  │
   └──────────┘  └─────┬──────┘  └──────────┘
                        │
               ┌────────┴─────────┐
               ↓                  ↓
        ┌────────────┐    ┌──────────────┐
        │ MySQL DB   │    │ Idempotency  │
        │(Accounts + │    │ Cache(Redis) │
        │Transactions│    └──────────────┘
        └────────────┘
```

---

## Step 7: Detailed Component Design

### 7.1 ATM Controller (State Machine in C++)

```cpp
enum class ATMState {
    IDLE,
    CARD_READ,
    PIN_ENTRY,
    MENU_SELECT,
    WITHDRAW_AMOUNT,
    BALANCE_INQUIRY,
    CHANGE_PIN,
    COMPLETE,
    CARD_BLOCKED
};

class ATMController {
    ATMState currentState = ATMState::IDLE;
    std::string sessionToken;
    std::string accountId;
    std::string authToken;
    int pinAttempts = 0;
    const int MAX_PIN_ATTEMPTS = 3;

    BankAPIClient bankAPI;
    CashDispenser dispenser;

public:
    void insertCard(const std::string& cardData) {
        assertState(ATMState::IDLE);
        sessionToken = generateSessionToken();
        transition(ATMState::CARD_READ);
        processCardRead(cardData);
    }

    void enterPin(const std::string& pin) {
        assertState(ATMState::PIN_ENTRY);
        std::string pinHash = hashPin(pin);

        try {
            auto response = bankAPI.authenticate(sessionToken, pinHash);
            accountId = response.accountId;
            authToken = response.authToken;
            pinAttempts = 0;
            transition(ATMState::MENU_SELECT);
            showMenu(response.holderName);

        } catch (const AuthError&) {
            pinAttempts++;
            if (pinAttempts >= MAX_PIN_ATTEMPTS) {
                bankAPI.blockCard(sessionToken);
                transition(ATMState::CARD_BLOCKED);
                showMessage("Card blocked after 3 incorrect PINs. Contact your bank.");
                ejectCard();
            } else {
                showMessage("Wrong PIN. " + std::to_string(MAX_PIN_ATTEMPTS - pinAttempts)
                    + " attempts remaining.");
            }
        }
    }

    void withdraw(double amount) {
        assertState(ATMState::MENU_SELECT);
        transition(ATMState::WITHDRAW_AMOUNT);

        // 1. Check if ATM has enough cash
        auto denominations = dispenser.calculateDispensing(amount);
        if (!denominations.has_value()) {
            showMessage("ATM cannot dispense this amount. Try a multiple of 500.");
            transition(ATMState::MENU_SELECT);
            return;
        }

        // 2. Reserve the cash physically (before contacting bank)
        // so we don't debit the account and then fail to dispense
        dispenser.reserve(denominations.value());

        try {
            // 3. Debit the account (idempotency key ensures single debit)
            std::string idempotencyKey = "ATM_" + atmId + "_sess_" + sessionToken;
            auto txn = bankAPI.withdraw(authToken, accountId, amount, idempotencyKey);

            // 4. Dispense — no going back now
            dispenser.dispense(denominations.value());

            showReceipt(txn);
            transition(ATMState::COMPLETE);

        } catch (const InsufficientFundsError&) {
            dispenser.releaseReserved(denominations.value());
            showMessage("Insufficient balance.");
            transition(ATMState::MENU_SELECT);

        } catch (const NetworkError&) {
            // CRITICAL: We don't know if the bank debited or not.
            // Do NOT dispense. The idempotency key will handle retries.
            dispenser.releaseReserved(denominations.value());
            showMessage("Network error. Transaction not processed. Please try again.");
            transition(ATMState::MENU_SELECT);
        }
    }

private:
    void assertState(ATMState expected) {
        if (currentState != expected)
            throw std::logic_error("Invalid operation for current ATM state");
    }

    void transition(ATMState newState) {
        currentState = newState;
    }
};
```

---

### 7.2 Cash Dispensing Algorithm

Given an amount, determine how many notes of each denomination to dispense. This is the classic **greedy coin change** algorithm.

```cpp
struct DenominationCount {
    int denomination;
    int count;
};

class CashDispenser {
    // sorted largest to smallest
    std::map<int, int, std::greater<int>> inventory;  // denomination → count available

public:
    CashDispenser() {
        inventory = { {2000, 50}, {500, 100}, {200, 50}, {100, 100} };
    }

    // Returns how to dispense 'amount' using available notes
    // Returns nullopt if impossible with current inventory
    std::optional<std::vector<DenominationCount>> calculateDispensing(int amount) {
        std::vector<DenominationCount> result;
        int remaining = amount;

        for (auto& [denom, available] : inventory) {
            if (remaining == 0) break;

            int needed = remaining / denom;
            int toDispense = std::min(needed, available);

            if (toDispense > 0) {
                result.push_back({ denom, toDispense });
                remaining -= toDispense * denom;
            }
        }

        if (remaining != 0) {
            return std::nullopt;  // Can't make exact change
        }
        return result;
    }

    void dispense(const std::vector<DenominationCount>& notes) {
        for (const auto& n : notes) {
            inventory[n.denomination] -= n.count;
        }
        // Physically move notes to output tray (hardware call)
        hardware->dispenseCash(notes);
    }
};
```

**Example:**
```
Withdraw ₹4700 with inventory: {2000: 5, 500: 10, 200: 5, 100: 10}

Step 1: 4700 / 2000 = 2 notes → remaining = 700
Step 2: 700 / 500 = 1 note   → remaining = 200
Step 3: 200 / 200 = 1 note   → remaining = 0

Result: 2×₹2000 + 1×₹500 + 1×₹200 = ₹4700 ✓
```

---

### 7.3 Withdrawal Transaction with Idempotency

```cpp
// Bank server — transaction service
TransactionResult processWithdrawal(
        const std::string& authToken,
        const std::string& accountId,
        double amount,
        const std::string& idempotencyKey) {

    // 1. Check idempotency: already processed this request?
    auto existing = redis->get("idempotency:" + idempotencyKey);
    if (existing.has_value()) {
        return deserialize<TransactionResult>(existing.value());
    }

    return db->transaction([&]() -> TransactionResult {
        // 2. Lock the account row to prevent concurrent withdrawals
        auto account = db->queryOne<Account>(
            "SELECT * FROM accounts WHERE account_id = ? FOR UPDATE",
            accountId
        );

        if (account->status != "ACTIVE")
            throw AccountBlockedError();

        if (account->balance < amount)
            throw InsufficientFundsError();

        // 3. Deduct balance
        db->execute(
            "UPDATE accounts SET balance = balance - ? WHERE account_id = ?",
            amount, accountId
        );

        // 4. Record transaction (append-only)
        TransactionResult result = {
            generateTransactionId(),
            accountId,
            amount,
            account->balance,               // balance_before
            account->balance - amount,      // balance_after
            "SUCCESS"
        };
        db->insert("transactions", result);

        // 5. Store in idempotency cache (expires after 24h)
        redis->setex("idempotency:" + idempotencyKey, 86400, serialize(result));

        return result;
    });
}
```

**Why idempotency matters here:**
If the network drops AFTER the bank debits the account but BEFORE the ATM receives the success response, the ATM must retry. Without idempotency, the account gets debited twice. With idempotency, the second request returns the same result as the first.

---

## Step 8: Security Considerations

| Threat | Mitigation |
|--------|-----------|
| Card skimming | EMV chip (not mag stripe), encrypted card reader |
| PIN interception | Hardware security module (HSM) encrypts PIN at keypad, never in plain text in software |
| Man-in-the-middle | All ATM↔Bank communication over TLS 1.3 |
| PIN brute force | 3-attempt lockout with exponential backoff and card block |
| Session hijacking | Short-lived auth token (5 min TTL) |
| Double withdrawal | Database row lock + idempotency key |
| SQL injection | Parameterized queries ONLY — never string concatenation |
| Replay attack | Nonce / timestamp in every request, reject if > 60 seconds old |

---

## Step 9: Edge Cases and Failure Handling

### Cash dispensed but transaction not recorded
- ATM has a local log of all dispensed cash
- Upon reconnection, ATM sends its local log for reconciliation
- Bank reconciliation job runs nightly to detect and investigate discrepancies

### ATM runs out of cash mid-dispense
- Physical note jam detected by hardware sensor
- Transaction is reversed on bank side
- "Take your card" message shown, no cash dispensed
- ATM status set to `OUT_OF_CASH`, alert sent to cash management team

### Bank server unreachable
- For **balance inquiries**: ATM shows last cached balance (clearly labeled as "as of [time]")
- For **withdrawals**: ATM shows "Service Unavailable" — no attempt, no risk of double debit
- This is a deliberate CP trade-off: prefer consistency over availability for cash

### Power failure during transaction
- ATM has a UPS for battery backup
- Local transaction log is written to disk before bank call
- On restart, ATM checks incomplete transactions and sends to bank for finalization

---

## Step 10: Summary

| Aspect | Choice | Reason |
|--------|--------|--------|
| Primary DB | MySQL | ACID transactions for account debit |
| Cache | Redis | Idempotency keys, session tokens |
| Transaction log | Append-only table | Audit trail, reconciliation |
| PIN storage | bcrypt | Slow by design — brute force resistant |
| Concurrency | Row-level DB locks | Sequential debits — account can't go negative |
| Cash dispensing | Greedy algorithm | Simple, optimal for standard denominations |

### Key Takeaways

1. **State machines** are perfect for step-by-step user interactions like ATM flows.
2. **Idempotency keys** are critical when retries can cause double debit.
3. **Append-only transaction logs** give you a perfect audit trail and reconciliation capability.
4. **Never store PIN in plain text** — bcrypt is the right choice, not SHA-256.
5. **Reserve cash before debiting account** — you can always release a reservation; you can't undispense cash.
6. **CP over AP for money** — when the bank server is down, refuse withdrawals rather than risk inconsistency.
