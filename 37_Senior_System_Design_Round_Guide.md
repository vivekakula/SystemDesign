# Senior System Design Interview Guide

Use this guide with the [14-step object-oriented design workbook](36_Interview_Prep_Workbook.md) and [7-step interview framework](23_Interview_Framework.md). The 14-step flow helps model domain objects; this guide adds the architecture, operations, and trade-off depth expected in senior system-design rounds.

## What Senior Rounds Evaluate

- Turning ambiguous goals into measurable requirements and explicit assumptions.
- Estimating load and using those estimates to justify architecture.
- Choosing data ownership, consistency, partitioning, and APIs deliberately.
- Finding bottlenecks and explaining failure, recovery, and degraded behavior.
- Covering security, privacy, cost, observability, and operational ownership.
- Communicating trade-offs, alternatives, rollout plans, and what you would validate next.

Senior-level answers are not defined by the number of services or technologies named. A simple design with clear constraints and failure behavior is stronger than an elaborate design with unjustified components.

## A 50-Minute Shape

Treat this as a pacing aid, not a script. Follow the interviewer when they redirect the discussion.

| Time | Focus | Evidence to produce |
|---|---|---|
| 0-5 min | Problem and requirements | Scope, users, critical user journey, quality goals, exclusions |
| 5-10 min | Scale and SLOs | Back-of-envelope estimates, peak assumptions, latency/availability target to confirm |
| 10-15 min | Interfaces and data | Main APIs/events, entities, source of truth, consistency needs |
| 15-25 min | High-level design | Architecture diagram and one request/data flow |
| 25-38 min | Critical deep dive | Bottleneck, partition/consistency choice, concurrency or failure handling |
| 38-46 min | Production readiness | Security, observability, recovery, rollout, and cost |
| 46-50 min | Recap | Decision summary, trade-offs, open risks, next validation step |

## Senior Review Checklist

### Requirements and SLOs

- Who are the primary users and what is the most important end-to-end journey?
- Which requirements are hard guarantees and which are targets?
- What are the latency percentiles, availability objective, freshness, and recovery targets? Ask for numbers; do not invent universal targets.
- What is explicitly out of scope for the first version?

### Capacity and Growth

- Estimate average and peak reads/writes, concurrent sessions, storage growth, and bandwidth.
- State assumptions and show the arithmetic.
- Identify which estimate changes the architecture and which can be refined later.
- Consider skew, hot keys, regional traffic, and growth rather than only uniform averages.

### Data and Consistency

- Identify the source of truth for each important entity.
- State where strong consistency is required and where stale or eventual data is acceptable.
- Explain partition keys, indexes, retention, deletion, and rebuild/backfill behavior.
- Describe schema/API evolution and how old and new versions coexist during rollout.

### Failure and Recovery

For the critical path, walk through at least three failures: a dependency timeout, a duplicate/retried request, and a regional or worker outage.

- What does the user see during failure: retry, wait, degraded response, or rejection?
- How do you prevent duplicate side effects?
- What is queued, dropped, retried, or dead-lettered?
- How are state and projections reconciled after recovery?
- What are the RPO/RTO assumptions, and how are backups/restores tested?

### Security and Privacy

- Authenticate actors and authorize each operation at the resource boundary.
- Identify sensitive data, encryption needs, retention/deletion rules, and audit events.
- Protect service-to-service credentials and limit permissions.
- Include abuse cases such as scraping, spam, account takeover, or denial-of-service where relevant.

### Operations, Rollout, and Cost

- Name the key metrics, logs, traces, and actionable alerts.
- Explain who owns the service and how on-call staff diagnose a failed request.
- Roll out changes with a canary or gradual migration; define rollback conditions.
- Estimate major cost drivers and discuss the cost/reliability/latency trade-off.
- Explain how capacity is added and what triggers scaling.

## Reusable Senior Answer Notes

**Problem and scope:**

____________________________________________________________________

**Assumptions and SLOs to confirm:**

____________________________________________________________________

**Capacity estimates and peak factor:**

____________________________________________________________________

**Source of truth and consistency choices:**

____________________________________________________________________

**Critical path and architecture:**

____________________________________________________________________

**Three failure cases and recovery behavior:**

____________________________________________________________________

**Security, privacy, and abuse risks:**

____________________________________________________________________

**Observability, rollout, and rollback:**

____________________________________________________________________

**Largest cost drivers and trade-offs:**

____________________________________________________________________

**Open risks and next validation step:**

____________________________________________________________________

## Ride-Sharing Drill

The [ride-sharing interview sheet](Interview_Designs/16_Ride_Sharing_Interview.md) gives an example scale estimate. For a senior deep dive, explain how you would:

1. Partition driver-location updates and matching by geography without making a hot city a global bottleneck.
2. Reserve a driver so concurrent matchers cannot create two active trips.
3. Handle a driver accepting after the request timed out or was offered to another driver.
4. Degrade safely when location data is stale or a regional matcher is unavailable.
5. Protect precise location data and define retention/access controls.
6. Canary a new matching policy and detect regressions in pickup time, cancellation, fairness, and cost per trip.

There is no single correct design. State the consistency boundary, failure behavior, and metrics that would tell you whether the design meets its goals.

## Self-Review

Score each area from 0 to 2: **0** = missing, **1** = mentioned without justification, **2** = tied to requirements with trade-offs and failure behavior.

| Area | Score |
|---|---:|
| Requirements, assumptions, and SLOs | /2 |
| Capacity estimates and skew | /2 |
| Architecture and data ownership | /2 |
| Consistency and concurrency boundaries | /2 |
| Failure recovery and resilience | /2 |
| Security and privacy | /2 |
| Observability and operations | /2 |
| Rollout, cost, and trade-offs | /2 |
| Clear communication and prioritization | /2 |
| **Total** | **/18** |

Use the score to choose the next practice area, not as a hiring prediction.
