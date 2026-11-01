# 1. Cloud Foundations

## The Short Version

Cloud computing means renting computing resources over a network instead of buying and operating all the hardware yourself. You still make design decisions; the provider operates some layers for you.

```text
Your application -> Cloud services -> Provider-operated infrastructure
```

The provider does not automatically make an application secure, reliable, or inexpensive. Those outcomes depend on configuration and operation.

## Service Models

| Model | You mainly manage | Example |
|---|---|---|
| IaaS | Operating system, runtime, application, and data | Virtual machines |
| PaaS / managed platform | Application and data; provider manages more of the runtime | Managed application or database services |
| SaaS | How you use and configure the product | Hosted email or CRM |

These are a spectrum, not strict boxes. For example, a managed container service still leaves you responsible for the container image and application behavior.

## Regions and Availability Zones

- A **region** is a separate geographic area where a provider operates cloud infrastructure.
- An **availability zone (AZ)** is an isolated location within a region. A region typically has multiple AZs.
- Using multiple AZs can reduce the impact of a single-location failure. It does not protect against every regional failure.
- A **multi-region** design can improve geographic resilience or user latency, but adds replication, routing, and operations complexity.

```text
Region
  +-- Availability Zone A
  +-- Availability Zone B
  +-- Availability Zone C
```

## Networking in Five Ideas

- **IP address:** Identifies a network interface for communication.
- **DNS:** Maps a name such as `api.example.com` to a destination.
- **Port:** Identifies a service on a host, such as HTTPS on port 443.
- **HTTP/HTTPS:** Application protocols used by web clients and services. HTTPS protects traffic with TLS.
- **Firewall rule:** Allows or blocks traffic based on rules such as source, destination, protocol, and port.

An incoming web request may follow this path:

```text
Browser -> DNS -> Load balancer -> Application -> Database
```

Each arrow is a possible place for routing, access control, latency, or failure.

## Availability and Scaling

- **Vertical scaling:** Give one machine more CPU or memory. It is simple, but has an upper limit and may leave a single failure point.
- **Horizontal scaling:** Add more instances. It can increase capacity and resilience, but requires traffic distribution and often shared or replicated state.
- **High availability:** Design to keep serving when components fail. It requires redundancy plus tested recovery behavior.
- **Elasticity:** Add or remove capacity as demand changes. Scaling is not instantaneous, so sudden spikes may need buffering or spare capacity.

## Shared Responsibility

The cloud provider secures and operates the underlying cloud infrastructure. You are still responsible for decisions such as identity permissions, data classification, network rules, application vulnerabilities, backups, and service configuration. The exact division depends on the service.

## Practice

1. Explain the difference between a region and an availability zone.
2. A web server needs to handle twice as many requests. What changes when you scale vertically versus horizontally?
3. Name three controls you still own when using a managed cloud database.

**Interview answer:** Start with the concept, describe the request or failure path, then name one benefit and one trade-off.