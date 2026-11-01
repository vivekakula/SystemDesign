# Cloud and Platform Technology Training

A practical learning path for understanding common cloud and platform technologies, using them in system designs, and explaining their trade-offs in interviews.

## Start Here

Follow the lessons in order if these topics are new to you. Each lesson includes a short mental model, when to use the technology, common trade-offs, and a small practice activity.

| Lesson | Topic | You should be able to... |
|---|---|---|
| [01_Cloud_Foundations.md](01_Cloud_Foundations.md) | Cloud and networking basics | Explain regions, availability zones, DNS, HTTP, and private networks |
| [02_AWS_Core_Services.md](02_AWS_Core_Services.md) | AWS building blocks | Choose compute, storage, database, and messaging services for a use case |
| [03_AWS_IAM_Networking.md](03_AWS_IAM_Networking.md) | AWS access and networking | Explain IAM, VPCs, subnets, security groups, and request paths |
| [04_Docker.md](04_Docker.md) | Docker | Build, run, configure, and inspect a container |
| [05_Kubernetes.md](05_Kubernetes.md) | Kubernetes | Explain how Kubernetes keeps containerized applications running |
| [06_Redis.md](06_Redis.md) | Redis | Choose data structures and discuss caching, expiration, and persistence |
| [07_Kafka.md](07_Kafka.md) | Apache Kafka | Explain topics, partitions, consumer groups, and delivery guarantees |
| [08_CI_CD_and_Observability.md](08_CI_CD_and_Observability.md) | Delivery and operations | Describe a safe release pipeline and useful production signals |
| [09_Interview_Practice.md](09_Interview_Practice.md) | Interview practice | Give clear, structured answers and reason about trade-offs |

## A Fast Study Plan

- **Session 1:** Cloud foundations and AWS services
- **Session 2:** AWS identity and networking
- **Session 3:** Docker, then Kubernetes
- **Session 4:** Redis and Kafka
- **Session 5:** Delivery, observability, and interview practice

For each lesson, learn the problem first, explain the core idea aloud, then answer the practice questions without looking. You do not need an AWS account to study the concepts. If you do create cloud resources, use a training account, set a budget alert first, and delete resources when finished.

## How to Explain a Technology

Use this short template in interviews:

1. **Problem:** What does the technology help solve?
2. **Model:** What are its main parts and how does data flow?
3. **Choice:** Why is it a fit for this workload?
4. **Trade-off:** What does it make harder or more expensive?
5. **Operations:** How will you monitor failures, capacity, and recovery?

Avoid listing product names without connecting them to requirements. A sound answer explains why the tool fits and what you would do if its limits are reached.