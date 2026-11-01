# Library Management: Interview Sheet

Detailed reference: [32_Design_Library_Management.md](../32_Design_Library_Management.md)
Runnable C++17 demo: [library_management.cpp](cpp_demos/library_management.cpp)

## 1. Problem

Design a single-branch library system for catalog search, lending, returns, reservations, and fines.

## 2. Requirements

Track individual copies, enforce borrowing limits and due dates, allow reservations, and record payments. A copy cannot be loaned to two members at once. Assume one branch and no e-book lending initially.

## 3. Actors

Member, librarian, scheduled overdue-notification process, and payment provider.

## 4. Use Cases

Search catalog; check out an available copy; return a copy; place/cancel a hold; calculate an overdue fine; librarian updates catalog or member status.

## 5. Entities

BookTitle, BookCopy, Member, Loan, Reservation, Fine, and Payment.

## 6. Relationships

A title has multiple physical copies. A member can have several active loans and reservations. A loan refers to one copy and one member; a reservation targets a title or copy according to policy.

## 7. UML

```mermaid
classDiagram
    BookTitle "1" *-- "1..*" BookCopy
    Member "1" --> "0..*" Loan
    BookCopy "1" --> "0..*" Loan : loan history
    Member "1" --> "0..*" Reservation
    Loan "1" --> "0..1" Fine
```

## 8. Responsibilities

Catalog service searches titles; circulation service checks copies in/out; reservation service orders holds; fine policy calculates charges; notification worker sends reminders. C++ sketch:

```cpp
#include <chrono>
#include <string>

struct BookCopy { std::string id; std::string titleId; bool available; };
struct Loan {
    std::string id;
    std::string copyId;
    std::string memberId;
    std::chrono::system_clock::time_point dueAt;
};

class CirculationService {
public:
    bool checkout(const std::string& memberId, const std::string& copyId);
};
```

## 9. Patterns

Use a policy object for loan limits and fine rules if they vary. A reservation queue is a simple ordered workflow; do not introduce distributed patterns for a single small library without need.

## 10. Services

Catalog, circulation, reservation, fines/payments, member administration, and notification modules. One application and relational database are likely sufficient.

## 11. Database

Use relational tables for titles, copies, members, loans, reservations, and payments. Enforce one active loan per copy and index catalog search fields.

## 12. Concurrency

Checkout should atomically verify and claim an available copy. Return and reservation fulfillment must not race into double allocation. Use transactions and unique constraints.

## 13. Scalability

The reference scale is modest: around 200,000 copies and 500 loans per day. A single application/database is enough; prioritize correctness, backups, and simple operations.

## 14. Extensions

Add multiple branches, interlibrary loans, e-books, self-checkout, or reports as their inventory and access rules are defined.