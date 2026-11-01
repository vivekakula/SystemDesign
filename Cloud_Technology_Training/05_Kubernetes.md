# 5. Kubernetes

## The Short Version

Kubernetes is a container orchestration platform. You declare the desired state of an application, and Kubernetes works to keep the cluster close to that state.

```text
Desired state: 3 application replicas
Kubernetes: schedule and maintain 3 replicas when possible
```

Kubernetes helps manage deployment and recovery, but it does not remove the need to design the application, secure it, or monitor it.

## The Main Objects

- **Cluster:** Control plane plus worker machines that run workloads.
- **Pod:** Smallest schedulable unit; usually contains one application container, sometimes tightly coupled containers.
- **Deployment:** Declares and updates a set of interchangeable Pod replicas.
- **Service:** Stable network name and virtual endpoint for a set of Pods.
- **Ingress / Gateway:** Rules for routing external HTTP traffic into services; a controller or implementation is also required.
- **ConfigMap:** Non-secret configuration data.
- **Secret:** Sensitive configuration object. Protect access and configure encryption at rest as appropriate; do not assume a Secret is secure merely because it has this name.
- **Namespace:** Logical grouping and access boundary within a cluster; it is not a complete security boundary by itself.

## How a Deployment Works

```text
Deployment -> creates ReplicaSet -> creates Pods
Service -> routes traffic to ready Pods
Scheduler -> assigns Pods to worker nodes
```

When a Pod fails, a controller can create a replacement. A replacement is a new Pod, not necessarily the same process or machine.

## Health Checks and Scaling

- **Readiness probe:** Is this instance ready to receive traffic?
- **Liveness probe:** Is the process stuck and should it be restarted?
- **Startup probe:** Has a slow-starting application finished initialization?
- **Horizontal Pod Autoscaler (HPA):** Adjusts replica count based on configured metrics and limits. It needs metrics and cannot instantly handle every traffic spike.
- **Resource requests and limits:** Influence scheduling and resource constraints. Poor settings can cause scheduling failures or throttling.

Use probes that reflect application behavior. A liveness check that depends on a temporary downstream outage can cause needless restart loops.

## When to Use It

Kubernetes can be useful when an organization needs standardized deployment, service discovery, scaling, and recovery across many containerized workloads. It adds operational complexity: cluster upgrades, networking, access control, resource planning, and troubleshooting.

For a small application, a simpler managed container or platform service may be easier to operate. Choose based on team capability and requirements, not on popularity.

## Practice

1. What is the difference between a Pod, a Deployment, and a Service?
2. A Pod is running but receives no traffic. Which readiness and Service configuration would you check?
3. Why might Kubernetes be the wrong choice for a small team with one service?

**Interview answer:** Explain desired state, how traffic finds healthy replicas, and the operations cost of running the platform.