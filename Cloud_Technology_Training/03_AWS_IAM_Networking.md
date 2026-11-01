# 3. AWS Identity and Networking

## The Short Version

IAM answers **who can do what**. A VPC answers **which network can communicate with what**. Use both: network location is not a substitute for identity-based authorization.

## IAM Basics

- **Principal:** The identity making a request, such as a user or an assumed role.
- **Action:** The operation requested, such as reading an S3 object.
- **Resource:** The AWS object the action targets.
- **Policy:** Rules that allow or deny actions on resources, sometimes with conditions.
- **Role:** An identity with permissions that a trusted principal can assume temporarily.

```text
Principal + Action + Resource + Conditions -> Allowed or denied
```

Prefer temporary role credentials and least privilege. Avoid sharing long-lived access keys or giving broad administrator permissions to applications.

### A Permission Checklist

For an application that reads one S3 bucket, ask:

1. Which workload identity will it use?
2. Does that identity need only read access?
3. Can access be limited to the required bucket or object prefix?
4. How are credentials obtained and rotated?
5. How will denied or unexpected access be audited?

## VPC Basics

A **VPC** is a logically isolated network. You choose an IP address range and create subnets in availability zones.

- **Public subnet:** Has a route that can reach an internet gateway. A resource still needs appropriate addressing and security rules to be reachable from the internet.
- **Private subnet:** Does not directly route inbound internet traffic through an internet gateway. It may use a NAT gateway for outbound access.
- **Route table:** Determines where network traffic is sent.
- **Internet gateway:** Connects a VPC to the internet.
- **NAT gateway:** Allows private-subnet resources to initiate certain outbound internet connections; it does not make them directly reachable from the internet.
- **Security group:** Stateful traffic rules associated with network interfaces/resources. Return traffic for allowed connections is tracked.
- **Network ACL:** Stateless subnet-level traffic rules. Return traffic needs its own matching rule.

```text
Internet
   |
Internet gateway
   |
Public subnet: load balancer
   |
Private subnet: application
   |
Private subnet: database
```

The diagram is a common pattern. Exact routing and access rules depend on the application.

## Trace a Request

For a user request to reach an application in a private subnet, walk through:

1. DNS resolves the public application name.
2. The request reaches a public endpoint, often a load balancer.
3. Routes and security rules allow traffic from the load balancer to the application.
4. The application's IAM role allows only the AWS API actions it needs.
5. The application connects to the database on the required port.
6. Logs and metrics record the request and its outcome.

When debugging, check each hop rather than changing every firewall rule at once.

## Security Habits

- Deny access by default; add only required permissions and ports.
- Keep databases private unless a specific requirement justifies another design.
- Store secrets in a managed secret store, not in source code or container images.
- Separate human access from application access.
- Review audit logs and rotate credentials according to policy.
- Restrict outbound access where practical, while accounting for required updates and APIs.

## Practice

1. Why should an application use an IAM role instead of a developer's access key?
2. What is the difference between a security group and a network ACL?
3. A private application cannot download a dependency. Which routes and egress controls would you inspect?

**Interview answer:** Describe identity permissions and network reachability separately. A request must pass both checks.