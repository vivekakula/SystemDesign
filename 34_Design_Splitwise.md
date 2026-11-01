# Chapter 34: Design Splitwise (Expense Splitting App)

## Problem Statement

Design an expense-splitting application where:
- Users can create groups (trips, roommates, etc.)
- Add expenses and split them among group members
- The system keeps track of who owes whom
- Users can settle debts with a payment
- The system minimizes the number of transactions needed to settle all debts

**Scale:**
- 50 million users
- 10 million groups
- 500,000 expenses added per day
- Peak: 50,000 concurrent users

---

## Step 1: Requirements Clarification

### Functional Requirements

**Expenses:**
- Add an expense with amount, description, payer, and list of people who share it
- Split equally, by exact amounts, by percentages, or by shares
- Add expense in any currency
- Edit or delete an expense

**Groups:**
- Create a group and invite members
- View group balance (net amount owed between each pair)
- View individual balance across all groups

**Settlement:**
- Record a payment from Person A to Person B
- "Settle up" feature: simplify debts to minimize number of transactions
- View payment history

**Notifications:**
- Push/email when added to a group, when expenses are added, when settled

**Out of scope:**
- Actual bank payments (Splitwise-style: just records IOUs, not transfers)
- Recurring expenses
- Budgeting / spending analytics

---

### Non-Functional Requirements

- **Eventual consistency** acceptable for balances — slight delay is fine
- **Strong consistency** for expense creation — expense either saves fully or not at all
- **High availability** — 99.9% uptime
- **Low latency** — Balance calculation < 500ms
- **Data integrity** — Total amount paid must always equal total amount owed across all members

---

## Step 2: Capacity Estimation

```
Daily expenses added:       500,000
Expense writes/second:      500K / 86400 = ~6/s
Peak expense writes/second: ~60/s

Balance reads:              100x writes = 600 QPS
(Users check balances much more than they add expenses)

Storage per expense:        ~1 KB
Daily storage:              500K × 1 KB = 500 MB/day
Annual:                     ~180 GB/year

Groups:                     10M × 500 bytes = 5 GB
Users:                      50M × 500 bytes = 25 GB
```

---

## Step 3: How Expense Splitting Works

Before the design, make sure you understand the **core algorithm**:

```
Example: Trip to Goa — 3 people: Alice, Bob, Carol

Expense 1: Alice buys dinner for ₹900
  → Alice paid ₹900, split equally (₹300 each)
  → Bob owes Alice ₹300
  → Carol owes Alice ₹300

Expense 2: Bob pays for taxi ₹600
  → Bob paid ₹600, split equally (₹200 each)
  → Alice owes Bob ₹200
  → Carol owes Bob ₹200

Net balances:
  Alice: paid ₹900, owes ₹200         → net = +₹700 (owed to her)
  Bob:   paid ₹600, owes ₹300         → net = +₹300 (owed to him)
  Carol: paid ₹0, owes ₹300 + ₹200   → net = −₹500 (she owes others)

Simplified: Carol pays Alice ₹300, Carol pays Bob ₹200. Done (2 transactions).
```

**Key insight:** We store each person's **net balance per group**, not every individual IOU pair. This keeps calculations fast.

---

## Step 4: API Design

```
# Create group
POST /api/v1/groups
{
  "name": "Goa Trip 2026",
  "currency": "INR",
  "member_emails": ["bob@email.com", "carol@email.com"]
}

Response: 201 Created
{ "group_id": "grp_001", "name": "Goa Trip 2026" }
```

```
# Add an expense
POST /api/v1/groups/grp_001/expenses
{
  "description": "Dinner at Fisherman's Wharf",
  "total_amount": 900.00,
  "currency": "INR",
  "paid_by": "user_alice",
  "split_type": "EQUAL",               // EQUAL | EXACT | PERCENTAGE | SHARES
  "participants": ["user_alice", "user_bob", "user_carol"],

  // For EXACT split (optional):
  // "splits": [
  //   { "user_id": "user_alice", "amount": 400 },
  //   { "user_id": "user_bob",   "amount": 300 },
  //   { "user_id": "user_carol", "amount": 200 }
  // ]
}

Response: 201 Created
{
  "expense_id": "exp_101",
  "description": "Dinner at Fisherman's Wharf",
  "total_amount": 900.00,
  "splits": [
    { "user_id": "user_alice", "owed_share": 300.00, "paid": 900.00, "net": +600.00 },
    { "user_id": "user_bob",   "owed_share": 300.00, "paid": 0,      "net": -300.00 },
    { "user_id": "user_carol", "owed_share": 300.00, "paid": 0,      "net": -300.00 }
  ]
}
```

```
# View group balances
GET /api/v1/groups/grp_001/balances

Response: 200 OK
{
  "group_id": "grp_001",
  "balances": [
    { "user_id": "user_alice", "name": "Alice", "net_balance": +700.00 },
    { "user_id": "user_bob",   "name": "Bob",   "net_balance": +300.00 },
    { "user_id": "user_carol", "name": "Carol", "net_balance": -500.00 }
  ],
  "suggested_settlements": [
    { "from": "user_carol", "to": "user_alice", "amount": 300.00 },
    { "from": "user_carol", "to": "user_bob",   "amount": 200.00 }
  ]
}
```

```
# Record a settlement payment
POST /api/v1/groups/grp_001/settlements
{
  "payer_id": "user_carol",
  "payee_id": "user_alice",
  "amount": 300.00,
  "currency": "INR",
  "note": "Paid via GPay"
}

Response: 201 Created
{
  "settlement_id": "stl_201",
  "status": "RECORDED",
  "new_carol_balance": -200.00
}
```

---

## Step 5: Database Design

```sql
-- Users
CREATE TABLE users (
    user_id     VARCHAR(36) PRIMARY KEY,
    name        VARCHAR(100) NOT NULL,
    email       VARCHAR(100) UNIQUE NOT NULL,
    phone       VARCHAR(20),
    created_at  TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- Groups
CREATE TABLE groups (
    group_id    VARCHAR(36) PRIMARY KEY,
    name        VARCHAR(200) NOT NULL,
    created_by  VARCHAR(36) NOT NULL,
    currency    CHAR(3) DEFAULT 'INR',
    created_at  TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (created_by) REFERENCES users(user_id)
);

-- Group Members
CREATE TABLE group_members (
    group_id    VARCHAR(36) NOT NULL,
    user_id     VARCHAR(36) NOT NULL,
    joined_at   TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (group_id, user_id),
    FOREIGN KEY (group_id) REFERENCES groups(group_id),
    FOREIGN KEY (user_id) REFERENCES users(user_id)
);

-- Expenses
CREATE TABLE expenses (
    expense_id  VARCHAR(36) PRIMARY KEY,
    group_id    VARCHAR(36) NOT NULL,
    description VARCHAR(300) NOT NULL,
    total_amount DECIMAL(12,2) NOT NULL,
    currency    CHAR(3) NOT NULL,
    paid_by     VARCHAR(36) NOT NULL,   -- who paid
    split_type  ENUM('EQUAL','EXACT','PERCENTAGE','SHARES') NOT NULL,
    created_by  VARCHAR(36) NOT NULL,
    created_at  TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    is_deleted  BOOLEAN DEFAULT FALSE,
    FOREIGN KEY (group_id) REFERENCES groups(group_id),
    INDEX idx_group_expenses (group_id, created_at DESC)
);

-- Expense Splits (one row per person per expense)
CREATE TABLE expense_splits (
    id          BIGINT AUTO_INCREMENT PRIMARY KEY,
    expense_id  VARCHAR(36) NOT NULL,
    user_id     VARCHAR(36) NOT NULL,
    owed_share  DECIMAL(12,2) NOT NULL,  -- how much this person owes
    paid_share  DECIMAL(12,2) NOT NULL,  -- how much this person paid (0 for most)
    FOREIGN KEY (expense_id) REFERENCES expenses(expense_id),
    UNIQUE KEY uq_expense_user (expense_id, user_id)
);

-- User balances per group (pre-computed for performance)
-- This is the KEY optimization — don't recalculate from all expenses each time
CREATE TABLE user_group_balances (
    user_id     VARCHAR(36) NOT NULL,
    group_id    VARCHAR(36) NOT NULL,
    net_balance DECIMAL(12,2) NOT NULL DEFAULT 0.00,
    -- positive = others owe this user
    -- negative = this user owes others
    last_updated TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,
    PRIMARY KEY (user_id, group_id),
    FOREIGN KEY (user_id) REFERENCES users(user_id),
    FOREIGN KEY (group_id) REFERENCES groups(group_id)
);

-- Settlements (payments between users)
CREATE TABLE settlements (
    settlement_id VARCHAR(36) PRIMARY KEY,
    group_id      VARCHAR(36) NOT NULL,
    payer_id      VARCHAR(36) NOT NULL,   -- who paid
    payee_id      VARCHAR(36) NOT NULL,   -- who received
    amount        DECIMAL(12,2) NOT NULL,
    currency      CHAR(3) NOT NULL,
    note          VARCHAR(300),
    created_at    TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (group_id) REFERENCES groups(group_id),
    INDEX idx_group_settlements (group_id, created_at DESC)
);
```

---

## Step 6: High-Level Design

```
  ┌────────────┐
  │  Mobile /  │
  │  Web App   │
  └──────┬─────┘
         │
         ↓
  ┌─────────────────┐
  │   API Gateway   │  (Auth, Rate Limiting)
  └────────┬────────┘
           │
    ┌──────┼──────────────┐
    ↓      ↓              ↓
┌────────┐ ┌──────────┐ ┌──────────────┐
│ Group  │ │ Expense  │ │  Settlement  │
│Service │ │ Service  │ │   Service    │
└────┬───┘ └────┬─────┘ └──────┬───────┘
     │          │               │
     └──────────┼───────────────┘
                ↓
       ┌──────────────────┐
       │   MySQL Primary  │
       └────────┬─────────┘
                │
       ┌────────┴─────────┐
       ↓                  ↓
  Read Replica       ┌──────────┐
  (balance reads,    │  Redis   │
   history reads)    │  Cache   │
                     └──────────┘
                          │
                    ┌─────┴──────────┐
                    ↓                ↓
             ┌───────────┐   ┌────────────┐
             │Notification│  │ Analytics  │
             │  Service  │   │  Service   │
             └───────────┘   └────────────┘
```

---

## Step 7: Detailed Component Design

### 7.1 Adding an Expense (Transaction)

```cpp
ExpenseResult addExpense(const AddExpenseRequest& req) {
    // 1. Validate: splits must sum to total_amount
    double splitSum = 0;
    for (const auto& split : req.splits) {
        splitSum += split.owedShare;
    }
    if (std::abs(splitSum - req.totalAmount) > 0.01) {
        throw std::invalid_argument("Split amounts don't add up to total");
    }

    return db->transaction([&]() -> ExpenseResult {
        // 2. Insert expense
        std::string expenseId = generateId();
        db->execute(
            "INSERT INTO expenses (expense_id, group_id, description, total_amount, "
            "paid_by, split_type) VALUES (?, ?, ?, ?, ?, ?)",
            expenseId, req.groupId, req.description,
            req.totalAmount, req.paidBy, req.splitType
        );

        // 3. Insert individual splits
        for (const auto& split : req.splits) {
            db->execute(
                "INSERT INTO expense_splits (expense_id, user_id, owed_share, paid_share) "
                "VALUES (?, ?, ?, ?)",
                expenseId, split.userId, split.owedShare,
                (split.userId == req.paidBy ? req.totalAmount : 0.0)
            );

            // 4. Update pre-computed balance
            // payer gets credit (+), others get debit (-)
            double balanceDelta = (split.userId == req.paidBy)
                ? (req.totalAmount - split.owedShare)   // payer's net gain
                : (-split.owedShare);                   // others' net loss

            db->execute(
                "INSERT INTO user_group_balances (user_id, group_id, net_balance) "
                "VALUES (?, ?, ?) "
                "ON DUPLICATE KEY UPDATE net_balance = net_balance + ?",
                split.userId, req.groupId, balanceDelta, balanceDelta
            );
        }

        // 5. Invalidate group balance cache
        redis->del("group_balance:" + req.groupId);

        return buildResult(expenseId, req);
    });
}
```

**Why maintain `user_group_balances`?**
Without it, every balance request requires scanning ALL expenses and re-summing. With 500K expenses/day, that becomes slow quickly. The pre-computed table is updated in the same transaction as the expense, keeping it always in sync.

---

### 7.2 Splitting Algorithms

```cpp
std::vector<Split> calculateSplits(
        double totalAmount,
        const std::string& paidBy,
        SplitType splitType,
        const std::vector<SplitInput>& participants) {

    std::vector<Split> splits;

    switch (splitType) {

        case EQUAL: {
            double share = totalAmount / participants.size();
            // Handle rounding: add leftover cents to payer's share
            double rounded = std::floor(share * 100) / 100.0;
            double remainder = totalAmount - rounded * participants.size();

            for (const auto& p : participants) {
                double owedShare = rounded + (p.userId == paidBy ? remainder : 0);
                splits.push_back({ p.userId, owedShare });
            }
            break;
        }

        case EXACT: {
            // Participants provide exact amounts
            double total = 0;
            for (const auto& p : participants) total += p.amount;
            if (std::abs(total - totalAmount) > 0.01)
                throw std::invalid_argument("Exact amounts don't sum to total");
            for (const auto& p : participants)
                splits.push_back({ p.userId, p.amount });
            break;
        }

        case PERCENTAGE: {
            double totalPct = 0;
            for (const auto& p : participants) totalPct += p.percentage;
            if (std::abs(totalPct - 100.0) > 0.01)
                throw std::invalid_argument("Percentages must sum to 100");
            for (const auto& p : participants)
                splits.push_back({ p.userId, (p.percentage / 100.0) * totalAmount });
            break;
        }

        case SHARES: {
            int totalShares = 0;
            for (const auto& p : participants) totalShares += p.shares;
            for (const auto& p : participants)
                splits.push_back({ p.userId, (double(p.shares) / totalShares) * totalAmount });
            break;
        }
    }

    return splits;
}
```

---

### 7.3 Debt Simplification Algorithm

Given a group's balances, find the minimum number of transactions to settle all debts:

```
Example:
  Alice: +500  (owed 500)
  Bob:   +300  (owed 300)
  Carol: -400  (owes 400)
  Dave:  -400  (owes 400)

Total: +800 owed = -800 owes → sums to 0 ✓

Naïve: Carol → Alice ₹400, Dave → Bob ₹300, Dave → Alice ₹100 = 3 transactions

Algorithm:
  Put positives (creditors) and negatives (debtors) in two lists.
  Greedily match the largest debtor with the largest creditor.
```

```cpp
std::vector<SettlementSuggestion> simplifyDebts(
        const std::vector<UserBalance>& balances) {

    // Separate into creditors (positive) and debtors (negative)
    std::priority_queue<UserBalance> creditors;  // max-heap
    std::priority_queue<UserBalance, std::vector<UserBalance>,
                        std::greater<UserBalance>> debtors;  // min-heap

    for (const auto& b : balances) {
        if (b.netBalance > 0.01) creditors.push(b);
        else if (b.netBalance < -0.01) debtors.push(b);
    }

    std::vector<SettlementSuggestion> suggestions;

    while (!creditors.empty() && !debtors.empty()) {
        auto creditor = creditors.top(); creditors.pop();
        auto debtor = debtors.top(); debtors.pop();

        double amount = std::min(creditor.netBalance, -debtor.netBalance);
        suggestions.push_back({ debtor.userId, creditor.userId, amount });

        creditor.netBalance -= amount;
        debtor.netBalance += amount;

        if (creditor.netBalance > 0.01) creditors.push(creditor);
        if (debtor.netBalance < -0.01) debtors.push(debtor);
    }

    return suggestions;
}
```

**Walkthrough:**
```
Creditors: [Alice:+500, Bob:+300]
Debtors:   [Carol:-400, Dave:-400]

Round 1: Match Alice(+500) and Carol(-400)
  → Carol pays Alice ₹400
  → Alice remaining: +100, Carol: 0 (done)

Round 2: Match Alice(+100) and Dave(-400)
  → Dave pays Alice ₹100
  → Dave remaining: -300, Alice: 0 (done)

Round 3: Match Bob(+300) and Dave(-300)
  → Dave pays Bob ₹300
  → Both done

Result: 3 transactions (down from the 4 bilateral pairs possible)
```

---

### 7.4 Multi-Currency Handling

```cpp
struct ExchangeRate {
    std::string from, to;
    double rate;
    Timestamp fetchedAt;
};

class CurrencyService {
    RedisClient redis;

public:
    double convertToBase(double amount, const std::string& currency,
                          const std::string& baseCurrency) {
        if (currency == baseCurrency) return amount;

        // Cache exchange rates for 1 hour
        std::string key = "fx:" + currency + ":" + baseCurrency;
        auto cached = redis->get(key);

        double rate;
        if (cached.has_value()) {
            rate = std::stod(cached.value());
        } else {
            rate = fetchRateFromAPI(currency, baseCurrency);
            redis->setex(key, 3600, std::to_string(rate));
        }

        return amount * rate;
    }
};
```

---

## Step 8: Database Optimization

```sql
-- Fast group balance lookup (most common read)
CREATE INDEX idx_user_group_balance
ON user_group_balances(user_id, net_balance);

-- Fast expense history per group
CREATE INDEX idx_group_expense_history
ON expenses(group_id, created_at DESC)
WHERE is_deleted = FALSE;

-- Fast personal expense history across all groups
CREATE INDEX idx_user_expense_history
ON expense_splits(user_id);
```

### Caching

| Data | Cache | TTL |
|------|-------|-----|
| Group balance summary | Redis | 5 min |
| Debt simplification result | Redis | 5 min |
| Exchange rates | Redis | 1 hour |
| User's groups list | Redis | 10 min |

---

## Step 9: Edge Cases and Failure Handling

### Expense total doesn't match splits (rounding error)
- Always validate: `sum(owed_shares) == total_amount` (within ₹0.01 tolerance)
- For EQUAL splits, assign rounding remainder to the payer

### Deleting an expense
- Soft delete: set `is_deleted = TRUE` (never hard-delete — audit trail is important)
- Reverse the balance changes: apply the inverse delta to `user_group_balances`
- Record a "deletion event" for notification purposes

### User leaves group with outstanding balance
- Prevent leaving if `net_balance != 0`
- User must settle all debts first, or another member must manually clear the balance

### Group currency vs expense currency mismatch
- Store each expense in its original currency
- Convert to group base currency only for balance display
- Store the exchange rate used at the time of expense (for historical accuracy)

### Two users add an expense simultaneously
- The `expense_splits` UNIQUE KEY on `(expense_id, user_id)` prevents duplicate splits
- The `user_group_balances` update uses `ON DUPLICATE KEY UPDATE` which is atomic
- No race condition is possible due to DB-level atomicity

---

## Step 10: Summary

| Aspect | Choice | Reason |
|--------|--------|--------|
| Primary DB | MySQL | ACID, relational data, balance updates |
| Balance model | Pre-computed table | Avoid scanning all expenses on every read |
| Debt simplification | Greedy min-heap | O(n log n), minimizes transactions |
| Currency | Rate cache in Redis | Avoid external API calls on every request |
| Soft delete | `is_deleted` flag | Audit trail, ability to undo |

### Key Takeaways

1. **Pre-compute balances** in the same transaction as the expense insert — scanning all expenses on every balance read is too slow.
2. **Splits must sum to total** — always validate this, and handle rounding explicitly for EQUAL splits.
3. **Debt simplification is a greedy algorithm** — match largest creditor with largest debtor repeatedly.
4. **Soft-delete expenses** — financial records should never be hard-deleted; use an `is_deleted` flag.
5. **Cache exchange rates** — they don't change every second; 1-hour cache cuts external API calls by 3600x.
6. **Idempotency matters less here** than in ATM/payments — Splitwise records IOUs, not real money transfers.
