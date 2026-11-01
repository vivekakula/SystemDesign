# Interview Preparation Workbook

Use this worksheet to practice detailed object-oriented design examples as interview answers. The case studies are references; do not memorize them. Derive a design from the prompt, explain your assumptions, and discuss trade-offs.

For interview pacing and communication, see [23_Interview_Framework.md](23_Interview_Framework.md). Use the ordered design flow below to organize the solution. An interviewer may redirect the discussion; explain why you move between steps rather than racing through a checklist.

For senior architecture rounds, pair this workbook with the [Senior System Design Round Guide](37_Senior_System_Design_Round_Guide.md), which adds capacity, SLO, reliability, security, operations, and cost checks.

## The 14-Step Object-Oriented Design Flow

1. **Problem:** Restate what you are asked to design.
2. **Requirements:** Clarify functionality, constraints, quality goals, and scope.
3. **Actors:** Identify users, external systems, and operators.
4. **Use Cases:** Describe the important interactions and outcomes.
5. **Entities:** Identify the main domain objects and their key attributes.
6. **Relationships:** Define how entities connect and their multiplicities.
7. **UML:** Draw a focused class, sequence, or state diagram as appropriate.
8. **Responsibilities:** Assign each behavior to a clear owner.
9. **Patterns:** Apply only patterns that address a real design need.
10. **Services:** Group responsibilities into modules or services and show their interactions.
11. **Database:** Choose storage and sketch the data model around access and consistency needs.
12. **Concurrency:** Address simultaneous actions, ordering, idempotency, and shared state.
13. **Scalability:** Explain load, bottlenecks, growth, and operational limits.
14. **Extensions:** Add optional features only after the core design works.

## Practice Modes

### Learning Mode

1. Read only the problem statement in a case study.
2. Work through all 14 steps, writing assumptions where information is missing.
3. Draw UML only for the key classes, interactions, or state transitions.
4. Read the case study and compare its decisions with yours.
5. Record one missed requirement and one trade-off to improve next time.

### Timed Mode

Set a 45- to 60-minute timer. Keep the early steps brief, then spend most of the time on responsibilities, interactions, concurrency, and trade-offs. Use the sequence to keep your answer organized, not as 14 equal-length speeches.

## Reusable Worksheet

### 1. Problem

What is the system or object being designed? What is the key challenge?

**My problem statement:** __________________________________________

### 2. Requirements

List core behavior, quality goals, constraints, out-of-scope items, and assumptions to confirm.

**My requirements and assumptions:** ________________________________

### 3. Actors

Who or what initiates actions or receives results? Include external systems and operators.

**My actors:** _____________________________________________________

### 4. Use Cases

Write the most important actor-to-system interactions and their outcomes.

**My use cases:** __________________________________________________

### 5. Entities

Name the core domain objects and the attributes needed for the use cases.

**My entities:** ___________________________________________________

### 6. Relationships

Describe ownership, associations, cardinality, and lifecycle.

**My relationships:** ______________________________________________

### 7. UML

Draw a focused class, sequence, or state diagram. Show only details that clarify the design.

**My diagram:** ____________________________________________________

### 8. Responsibilities

Assign each key operation to a class, module, or component. Check for unclear ownership.

**My responsibility split:** ________________________________________

### 9. Patterns

Which pattern solves a concrete problem here? What simpler option did you consider?

**My pattern and reason:** __________________________________________

### 10. Services

Group related responsibilities. Explain which components are modules and which need separate services.

**My services and interactions:** ___________________________________

### 11. Database

Choose storage, sketch tables or documents, and note the source of truth and access patterns.

**My data model:** __________________________________________________

### 12. Concurrency

Identify simultaneous actions, race conditions, ordering requirements, and duplicate requests.

**My concurrency rules:** ___________________________________________

### 13. Scalability

Estimate workload where useful. Identify the first bottleneck and how the design changes as load grows.

**My scale assumptions and bottleneck:** ____________________________

### 14. Extensions

Add optional features and state what new complexity each introduces.

**My extensions:** __________________________________________________

## Self-Review Rubric

Score each area from 0 to 2: **0** = missing or incorrect, **1** = vague, **2** = clear and justified.

| Area | Score |
|---|---:|
| Problem and requirements are clear | /2 |
| Actors, use cases, entities, and relationships are coherent | /2 |
| UML and responsibility boundaries clarify the design | /2 |
| Patterns and service boundaries solve stated needs | /2 |
| Database and concurrency choices are justified | /2 |
| Scalability and extensions account for trade-offs | /2 |
| Communication is structured and responsive | /2 |
| **Total** | **/14** |

Repeat the same problem after a few days and compare your reasoning. A score is a practice aid, not a hiring prediction.

## Suggested Practice Order

1. [Design URL Shortener](14_Design_URL_Shortener.md): entities, APIs, persistence, and read-heavy traffic.
2. [Design Twitter](13_Design_Twitter.md): relationships, service boundaries, and scale.
3. [Design BookMyShow](29_Design_BookMyShow.md): use cases, concurrency, and payment boundaries.
4. [Design Elevator System](35_Design_Elevator_System.md): UML, responsibilities, patterns, state, and concurrency.