# 2. AWS Core Services

## The Short Version

AWS is a cloud provider with services for compute, storage, databases, networking, identity, and operations. Choose a service based on the workload and operating needs, not because it is the most familiar name.

## A Simple Service Map

| Need | Common AWS choice | Mental model |
|---|---|---|
| Virtual machine | EC2 | A server you configure and operate |
| Run a function on demand | Lambda | Managed execution for event-triggered code |
| Store objects such as images or backups | S3 | Durable object storage accessed through APIs |
| Managed relational database | RDS or Aurora | Provider-operated relational database service |
| Managed key-value / document database | DynamoDB | Managed database accessed through keys and defined access patterns |
| Queue work for later processing | SQS | Durable message buffer between producers and workers |
| Notify multiple subscribers | SNS | Publish a notification to subscribed endpoints |
| Metrics, logs, alarms | CloudWatch | AWS monitoring and telemetry services |
| Identity and permissions | IAM | Users, roles, and policies controlling AWS access |
| Isolated network | VPC | Your logically isolated network in AWS |

Names and features evolve; use AWS documentation when implementing a real system.

## Compute Choices

### EC2

Use EC2 when you need control over the operating system, runtime, or instance configuration. You are responsible for patching, scaling configuration, and much of the host management.

### Lambda

Use Lambda for event-driven tasks where managed, on-demand execution is useful. Consider execution limits, cold-start behavior, concurrency, observability, and how the function connects to other services.

### Containers

Containers package an application and its runtime dependencies. AWS offers services to run containers, such as ECS and EKS. The container image is portable, but networking, identity, storage, and deployment still need configuration.

## Storage and Databases

- **S3:** Object storage for files and blobs. It is not a mounted relational database; applications access objects by key and API.
- **RDS/Aurora:** Relational data, SQL, joins, and transactions. Choose based on database engine, workload, availability, and operational needs.
- **DynamoDB:** A managed NoSQL database. Design tables and indexes around known access patterns; it is not a drop-in replacement for arbitrary SQL queries.
- **EBS:** Block storage commonly attached to EC2 instances. Think of it like a persistent disk for a virtual machine.
- **EFS:** Managed shared file storage for use cases needing a shared filesystem.

Do not treat storage products as interchangeable. Ask whether data is an object, file, block, relational record, or key-value item.

## A Common Web Application

```text
Users
  -> Route 53 (DNS)
  -> CloudFront (optional edge delivery)
  -> Application load balancer
  -> ECS / EC2 application
      -> RDS for relational data
      -> S3 for uploaded files
      -> SQS for background work
  -> CloudWatch for logs, metrics, and alarms
```

This is one possible design, not a required AWS blueprint. Start with requirements, then add components only when they solve a stated problem.

## Cost and Reliability Basics

- Set a budget and billing alert before experimenting.
- Prefer managed services when reduced operational work is worth their cost and constraints.
- Check the failure behavior: backups, retries, multi-AZ configuration, quotas, and recovery time.
- Estimate cost from the actual billing dimensions, such as runtime, requests, storage, data transfer, and provisioned capacity.
- Delete temporary resources after labs. Stopping a resource does not always stop every charge.

## Practice

1. Pick a service for storing user-uploaded photos. Explain why a relational database may not be the best place for the image bytes.
2. When might EC2 be a better fit than Lambda?
3. In the example architecture, what problem does SQS solve?

**Interview answer:** State the requirement first, name the service, then explain the operational responsibility and one alternative.