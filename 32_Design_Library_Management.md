# Chapter 32: Design Library Management System

## Problem Statement

Design a library management system that:
- Manages books, members, and borrowing
- Tracks which books are available
- Lets members borrow and return books
- Calculates late return fines
- Allows searching the book catalog
- Supports reservations (hold a book when it's currently borrowed)

**Scale:**
- 1 large library: 200,000 books (50,000 unique titles, up to 5 copies each)
- 20,000 registered members
- 500 borrow transactions per day

> This is a **beginner-friendly design** — smaller scale, but you'll learn the core patterns used in every booking/inventory system.

---

## Step 1: Requirements Clarification

### Functional Requirements

**Member:**
- Search books by title, author, or genre
- View book availability (how many copies are free)
- Borrow a book (up to 5 books at a time, 14-day limit)
- Return a book
- Reserve a book that is currently checked out
- View current borrowed books and due dates
- Pay fines for late returns

**Librarian:**
- Add, update, remove books
- Add and manage members
- View overdue books and follow up
- Generate reports (most borrowed books, active members)

**Out of scope:**
- E-book lending
- Inter-library loans
- Multi-branch management (single branch for now)
- Mobile app / self-checkout kiosks

---

### Non-Functional Requirements

- **Consistency** — A copy cannot be lent to two people at the same time (strong consistency)
- **Availability** — 99.9% uptime (library hours: 8am–10pm)
- **Low latency** — Search results < 300ms, borrow/return < 1 second
- **Scale** — Small: 200,000 books, 20,000 members (single server is fine!)

> **Learning note:** Not every system needs microservices and Kafka! This system is simple enough for a single server + single database. Over-engineering is a common interview mistake.

---

## Step 2: Capacity Estimation

### Traffic

```
Members: 20,000
Borrow transactions: 500/day = ~0.006 transactions/second
Return transactions: 500/day
Book searches:       2,000/day = ~0.02 searches/second

This is tiny! A single server handles this easily.
Estimation is important to KNOW this, and decide you DON'T need complex infra.
```

### Storage

```
Books (catalog):    50,000 titles × 2 KB         = 100 MB
Book copies:        200,000 × 200 bytes           = 40 MB
Members:            20,000 × 500 bytes            = 10 MB
Borrow records:     500/day × 365 days × 5 years  = ~1M rows × 200 bytes = 200 MB
Reservations:       max 10,000 active             = 2 MB

Total DB size: ~400 MB — fits on a laptop!
```

---

## Step 3: API Design

```
# Search books
GET /api/v1/books/search?q=Harry+Potter&genre=Fantasy&available=true

Response: 200 OK
{
  "books": [
    {
      "book_id": "book_001",
      "title": "Harry Potter and the Sorcerer's Stone",
      "author": "J.K. Rowling",
      "isbn": "978-0439708180",
      "genre": "Fantasy",
      "total_copies": 3,
      "available_copies": 1
    }
  ]
}
```

```
# Borrow a book
POST /api/v1/borrows
{
  "member_id": "mem_456",
  "book_id": "book_001"
}

Response: 201 Created
{
  "borrow_id": "brw_789",
  "book_title": "Harry Potter and the Sorcerer's Stone",
  "copy_id": "copy_013",
  "borrowed_on": "2026-04-29",
  "due_date": "2026-05-13",
  "member_name": "Arjun Singh"
}
```

```
# Return a book
POST /api/v1/returns
{
  "borrow_id": "brw_789"
}

Response: 200 OK
{
  "returned_on": "2026-05-15",
  "due_date": "2026-05-13",
  "days_late": 2,
  "fine_amount": 10.00,
  "fine_currency": "INR"
}
```

```
# Reserve a book (put on hold)
POST /api/v1/reservations
{
  "member_id": "mem_456",
  "book_id": "book_002"   // all copies currently borrowed
}

Response: 201 Created
{
  "reservation_id": "res_321",
  "queue_position": 3,    // 3rd in line
  "status": "WAITING"
}
```

```
# View member's borrowed books
GET /api/v1/members/mem_456/borrows?status=active

Response: 200 OK
{
  "active_borrows": [
    {
      "borrow_id": "brw_790",
      "title": "Clean Code",
      "due_date": "2026-05-06",
      "days_remaining": 7
    }
  ],
  "total_active": 1,
  "max_allowed": 5
}
```

---

## Step 4: Database Design

```sql
-- Books (catalog — what the library owns titles of)
CREATE TABLE books (
    book_id     VARCHAR(36) PRIMARY KEY,
    isbn        VARCHAR(20) UNIQUE NOT NULL,
    title       VARCHAR(300) NOT NULL,
    author      VARCHAR(200) NOT NULL,
    genre       VARCHAR(50),
    publisher   VARCHAR(100),
    pub_year    SMALLINT,
    description TEXT,
    added_on    DATE NOT NULL,
    INDEX idx_title (title),
    INDEX idx_author (author),
    INDEX idx_genre (genre)
);

-- Book Copies (physical copies on shelves)
-- book_001 may have 3 rows here: copy_001, copy_002, copy_003
CREATE TABLE book_copies (
    copy_id     VARCHAR(36) PRIMARY KEY,
    book_id     VARCHAR(36) NOT NULL,
    condition   ENUM('GOOD', 'FAIR', 'DAMAGED') DEFAULT 'GOOD',
    status      ENUM('AVAILABLE', 'BORROWED', 'RESERVED', 'LOST') DEFAULT 'AVAILABLE',
    added_on    DATE NOT NULL,
    FOREIGN KEY (book_id) REFERENCES books(book_id),
    INDEX idx_book_status (book_id, status)  -- critical for availability checks
);

-- Members
CREATE TABLE members (
    member_id       VARCHAR(36) PRIMARY KEY,
    name            VARCHAR(100) NOT NULL,
    email           VARCHAR(100) UNIQUE,
    phone           VARCHAR(20),
    address         TEXT,
    membership_type ENUM('STUDENT', 'FACULTY', 'PUBLIC') DEFAULT 'PUBLIC',
    status          ENUM('ACTIVE', 'SUSPENDED', 'EXPIRED') DEFAULT 'ACTIVE',
    joined_on       DATE NOT NULL,
    INDEX idx_email (email)
);

-- Borrow Records
CREATE TABLE borrows (
    borrow_id       VARCHAR(36) PRIMARY KEY,
    member_id       VARCHAR(36) NOT NULL,
    copy_id         VARCHAR(36) NOT NULL,
    book_id         VARCHAR(36) NOT NULL,  -- denormalized for reporting
    borrowed_on     DATE NOT NULL,
    due_date        DATE NOT NULL,
    returned_on     DATE,                  -- NULL means not yet returned
    fine_amount     DECIMAL(8,2) DEFAULT 0.00,
    fine_paid       BOOLEAN DEFAULT FALSE,
    status          ENUM('ACTIVE', 'RETURNED', 'OVERDUE') DEFAULT 'ACTIVE',
    FOREIGN KEY (member_id) REFERENCES members(member_id),
    FOREIGN KEY (copy_id) REFERENCES book_copies(copy_id),
    INDEX idx_member_active (member_id, status),
    INDEX idx_due_date (due_date, status),    -- for overdue detection
    INDEX idx_copy (copy_id)
);

-- Reservations (hold queue)
CREATE TABLE reservations (
    reservation_id  VARCHAR(36) PRIMARY KEY,
    member_id       VARCHAR(36) NOT NULL,
    book_id         VARCHAR(36) NOT NULL,   -- reservation is on a TITLE, not a specific copy
    reserved_on     TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    status          ENUM('WAITING', 'NOTIFIED', 'FULFILLED', 'CANCELLED', 'EXPIRED'),
    notified_on     TIMESTAMP,             -- when we told the member a copy is ready
    expires_on      TIMESTAMP,             -- member has 48h to pick up after notification
    FOREIGN KEY (member_id) REFERENCES members(member_id),
    FOREIGN KEY (book_id) REFERENCES books(book_id),
    UNIQUE KEY uq_member_book (member_id, book_id),  -- can't reserve same book twice
    INDEX idx_book_waiting (book_id, status, reserved_on)  -- for queue order
);
```

---

## Step 5: High-Level Design

```
  ┌───────────┐       ┌───────────┐
  │  Member   │       │ Librarian │
  │  Portal   │       │  Portal   │
  └─────┬─────┘       └─────┬─────┘
        │                   │
        └─────────┬──────────┘
                  ↓
         ┌─────────────────┐
         │   Web Server    │
         │  (API Gateway + │
         │   Auth)         │
         └────────┬────────┘
                  │
    ┌─────────────┼────────────────┐
    ↓             ↓                ↓
┌────────┐  ┌──────────┐   ┌────────────┐
│ Catalog│  │  Borrow  │   │Reservation │
│Service │  │  Service │   │  Service   │
└────┬───┘  └─────┬────┘   └─────┬──────┘
     │             │               │
     └─────────────┼───────────────┘
                   ↓
         ┌──────────────────┐
         │  MySQL Database  │
         └──────────────────┘
                   │
         ┌─────────┴──────────┐
         ↓                    ↓
   ┌───────────┐        ┌──────────┐
   │Search     │        │Email /   │
   │(Full-text │        │SMS       │
   │ in MySQL) │        │Notifier  │
   └───────────┘        └──────────┘
```

**Why no Kafka, no microservices?** The traffic is so low (500 transactions/day) that a single server with MySQL handles everything. Introducing complexity here would be over-engineering.

---

## Step 6: Detailed Component Design

### 6.1 Borrow a Book (Concurrency Handling)

**Problem:** Two librarians process two members borrowing the last copy at the same time.

**Solution:** Similar to Parking Lot — use `FOR UPDATE` lock on the copy row.

```cpp
std::optional<BorrowRecord> borrowBook(
        const std::string& memberId,
        const std::string& bookId) {

    return db->transaction([&]() -> std::optional<BorrowRecord> {

        // 1. Check member is active and under borrow limit
        auto member = db->queryOne<Member>(
            "SELECT * FROM members WHERE member_id = ? AND status = 'ACTIVE'",
            memberId
        );
        if (!member) throw std::runtime_error("Member not active");

        int activeBorrows = db->queryInt(
            "SELECT COUNT(*) FROM borrows WHERE member_id = ? AND status = 'ACTIVE'",
            memberId
        );
        if (activeBorrows >= 5) throw std::runtime_error("Borrow limit reached");

        // 2. Check unpaid fines (optional policy: block if fines > threshold)
        double unpaidFines = db->queryDouble(
            "SELECT COALESCE(SUM(fine_amount), 0) FROM borrows "
            "WHERE member_id = ? AND fine_paid = FALSE",
            memberId
        );
        if (unpaidFines > 100.0) throw std::runtime_error("Unpaid fines exceed limit");

        // 3. Find and LOCK an available copy (prevents race condition)
        auto copy = db->queryOne<BookCopy>(
            "SELECT * FROM book_copies "
            "WHERE book_id = ? AND status = 'AVAILABLE' "
            "LIMIT 1 FOR UPDATE SKIP LOCKED",  // SKIP LOCKED: skip copies locked by others
            bookId
        );
        if (!copy) throw std::runtime_error("No copies available");

        // 4. Mark copy as borrowed
        db->execute(
            "UPDATE book_copies SET status = 'BORROWED' WHERE copy_id = ?",
            copy->id
        );

        // 5. Create borrow record
        Date dueDate = Date::today().addDays(14);
        BorrowRecord record = createBorrowRecord(memberId, copy->id, bookId, dueDate);
        db->insert("borrows", record);

        return record;
    });
}
```

---

### 6.2 Return a Book and Calculate Fine

```cpp
struct ReturnResult {
    std::string borrowId;
    Date returnedOn;
    int daysLate;
    double fineAmount;
};

const double FINE_PER_DAY = 5.0;  // rupees per day

ReturnResult returnBook(const std::string& borrowId) {
    return db->transaction([&]() -> ReturnResult {

        // 1. Get the borrow record
        auto borrow = db->queryOne<BorrowRecord>(
            "SELECT * FROM borrows WHERE borrow_id = ? AND status = 'ACTIVE'",
            borrowId
        );
        if (!borrow) throw std::runtime_error("Active borrow not found");

        Date today = Date::today();
        int daysLate = std::max(0, (today - borrow->dueDate).days());
        double fine = daysLate * FINE_PER_DAY;

        // 2. Update borrow record
        db->execute(
            "UPDATE borrows SET status = 'RETURNED', returned_on = ?, "
            "fine_amount = ? WHERE borrow_id = ?",
            today, fine, borrowId
        );

        // 3. Mark copy as available
        db->execute(
            "UPDATE book_copies SET status = 'AVAILABLE' WHERE copy_id = ?",
            borrow->copyId
        );

        // 4. Check if anyone is waiting for this book → notify them
        notifyNextReservation(borrow->bookId);

        return { borrowId, today, daysLate, fine };
    });
}
```

---

### 6.3 Reservation Queue

When a returned book becomes available, notify the next person in the queue:

```cpp
void notifyNextReservation(const std::string& bookId) {
    // Find the oldest WAITING reservation
    auto reservation = db->queryOne<Reservation>(
        "SELECT * FROM reservations "
        "WHERE book_id = ? AND status = 'WAITING' "
        "ORDER BY reserved_on ASC "
        "LIMIT 1",
        bookId
    );

    if (!reservation) return;  // nobody waiting

    // Mark copy as RESERVED for this person
    auto copy = db->queryOne<BookCopy>(
        "SELECT copy_id FROM book_copies "
        "WHERE book_id = ? AND status = 'AVAILABLE' LIMIT 1",
        bookId
    );
    if (!copy) return;

    db->execute(
        "UPDATE book_copies SET status = 'RESERVED' WHERE copy_id = ?",
        copy->id
    );

    // Update reservation status and set 48h expiry
    Timestamp now = Timestamp::now();
    db->execute(
        "UPDATE reservations SET status = 'NOTIFIED', notified_on = ?, "
        "expires_on = DATE_ADD(?, INTERVAL 48 HOUR) "
        "WHERE reservation_id = ?",
        now, now, reservation->id
    );

    // Send email/SMS to member
    emailService->send(reservation->memberId,
        "Your book is ready! Pick it up within 48 hours.");
}
```

---

### 6.4 Overdue Detection (Background Job)

A scheduled job runs daily at midnight:

```cpp
void checkOverdueBooks() {
    // 1. Find all active borrows that are past due date
    auto overdueBorrows = db->query<BorrowRecord>(
        "SELECT * FROM borrows "
        "WHERE status = 'ACTIVE' AND due_date < CURDATE()"
    );

    for (const auto& borrow : overdueBorrows) {
        // Update status to OVERDUE
        db->execute(
            "UPDATE borrows SET status = 'OVERDUE' WHERE borrow_id = ?",
            borrow.id
        );

        // Send reminder to member
        emailService->sendOverdueReminder(borrow.memberId, borrow.dueDate);
    }

    // 2. Expire reservations not picked up in 48 hours
    db->execute(
        "UPDATE reservations SET status = 'EXPIRED' "
        "WHERE status = 'NOTIFIED' AND expires_on < NOW()"
    );

    // For each expired reservation, mark copy as AVAILABLE again
    auto expired = db->query<Reservation>(
        "SELECT * FROM reservations WHERE status = 'EXPIRED' "
        "AND notified_on >= DATE_SUB(NOW(), INTERVAL 1 DAY)"  // recently expired
    );
    for (const auto& res : expired) {
        releaseReservedCopy(res.bookId);
        notifyNextReservation(res.bookId);  // notify the next person in queue
    }
}
```

---

## Step 7: Database Optimization

```sql
-- Fast availability count per book (used in search results)
CREATE VIEW book_availability AS
SELECT
    b.book_id,
    b.title,
    b.author,
    COUNT(CASE WHEN bc.status = 'AVAILABLE' THEN 1 END) AS available_copies,
    COUNT(*) AS total_copies
FROM books b
LEFT JOIN book_copies bc ON b.book_id = bc.book_id
GROUP BY b.book_id, b.title, b.author;

-- Fast overdue query (used by daily job and librarian dashboard)
CREATE INDEX idx_overdue
ON borrows(due_date, status)
WHERE status IN ('ACTIVE', 'OVERDUE');

-- Full-text search on title and author
ALTER TABLE books
ADD FULLTEXT INDEX idx_fulltext_search (title, author, description);

-- Full-text search query:
SELECT * FROM books
WHERE MATCH(title, author, description) AGAINST ('Harry Potter' IN NATURAL LANGUAGE MODE)
AND book_id IN (
    SELECT book_id FROM book_copies WHERE status = 'AVAILABLE'
);
```

---

## Step 8: Edge Cases and Failure Handling

### Member tries to borrow a book they already have
```sql
-- Check in borrowBook() before searching for a copy
SELECT COUNT(*) FROM borrows
WHERE member_id = ? AND book_id = ? AND status IN ('ACTIVE', 'OVERDUE');
-- If count > 0, reject with "You already have this book borrowed"
```

### Database goes down mid-transaction
- SQL transaction ensures atomicity: either both `UPDATE book_copies` AND `INSERT borrows` succeed, or neither does.
- The copy never gets stuck in BORROWED state without a borrow record.

### Book is damaged and can't be returned to shelf
- Librarian marks copy as `DAMAGED` or `LOST` instead of `AVAILABLE`
- Fine is still calculated for the member
- Replacement fee may be added manually

### Member with large unpaid fines
- System blocks new borrows if total unpaid fines > configurable threshold (e.g., ₹100)
- Librarian can manually waive fines through admin portal

### Reservation never fulfilled (book lost/all copies damaged)
- Cron job monitors books with 0 available copies and active reservations > 30 days
- Alerts librarian to either acquire new copies or cancel reservations with notifications

---

## Step 9: Summary

| Aspect | Choice | Reason |
|--------|--------|--------|
| Architecture | Monolith | Scale is tiny, simplicity wins |
| Database | MySQL | ACID, relational data, joins needed |
| Search | MySQL Full-Text | Sufficient for 50K books, no Elasticsearch needed |
| Concurrency | SELECT FOR UPDATE | Prevents double-borrow of same copy |
| Scheduling | Cron job | Simple, works well for low-frequency tasks |
| Notifications | Email/SMS | No need for WebSockets — library is not real-time |

### Key Takeaways

1. **Right-size your solution:** 500 transactions/day = single server + SQL. No need for Kafka, Redis, or microservices.
2. **Copies vs Titles:** Separate `books` (title catalog) from `book_copies` (physical copies) — this is a classic data modeling challenge.
3. **Reservation queue needs ordering:** Always order by `reserved_on ASC` to be fair (FIFO).
4. **Snapshot data:** Store `book_id` in `borrows` even though you can join through `copy_id` — denormalization for reporting speed.
5. **Fine calculation is business logic, not SQL:** Keep it in application code so it's testable and changeable without DB migrations.
