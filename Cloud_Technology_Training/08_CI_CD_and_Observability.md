# 8. Delivery and Observability

## The Short Version

- **CI (continuous integration):** Build and test changes automatically as they are proposed.
- **CD (continuous delivery/deployment):** Prepare changes for release, and optionally deploy them automatically.
- **Observability:** Use system outputs to understand internal behavior. The common signals are metrics, logs, and traces.

Automation makes changes repeatable. It does not make an unsafe change safe by itself; testing, permissions, rollback plans, and monitoring still matter.

## A Basic Release Pipeline

```text
Commit -> Build -> Test -> Scan -> Package -> Deploy -> Verify
```

1. **Build:** Produce a versioned artifact, such as a container image.
2. **Test:** Run unit and integration checks.
3. **Scan:** Check dependencies and images according to the team's security process.
4. **Package:** Publish an immutable artifact to a registry.
5. **Deploy:** Release to a test or production environment with controlled permissions.
6. **Verify:** Check health and service-level signals; stop or roll back if the release is unhealthy.

Promote the same tested artifact between environments where practical. Do not rebuild a different image for production without a reason.

## Release Strategies

- **Rolling deployment:** Replace instances gradually. Simple, but old and new versions may run together temporarily.
- **Blue-green:** Keep two environments and switch traffic. Fast rollback is possible, but duplicate capacity may cost more.
- **Canary:** Send a small share of traffic to the new version, observe it, then increase. Requires good metrics and traffic control.

Pick a strategy based on risk, architecture, traffic management, and rollback capability.

## Three Useful Signals

- **Metrics:** Numeric measurements over time, such as request rate, error rate, latency, queue depth, CPU, and memory.
- **Logs:** Timestamped event records with context. Include correlation IDs; avoid logging secrets or unnecessary personal data.
- **Traces:** Follow one request across services to show where time was spent or where it failed.

An alert should identify a user-impacting or operational condition and point to a useful response. Alerting on every metric creates noise.

## Operational Questions

- What is the service's latency and availability objective?
- What happens when a dependency is slow or unavailable?
- How do operators find the affected request or deployment?
- Can the service recover from a failed release?
- Are backups and restores tested?
- Who can deploy, and is that access audited?

## Practice

1. Why should a deployment verify health after the change?
2. When would you use a canary rather than a rolling deployment?
3. Which signal helps you follow one request across several services?

**Interview answer:** Connect the release process to reducing change risk, then explain how you detect impact and recover.