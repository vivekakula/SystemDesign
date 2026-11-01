# 4. Docker

## The Short Version

Docker packages an application with its user-space dependencies into an **image**. Running an image creates a **container**, an isolated process that uses the host operating-system kernel.

```text
Dockerfile -> Image -> Container
              build    run
```

A container is not a full virtual machine. Containers on a host share its kernel, so isolation and security still require correct configuration.

## Key Terms

- **Dockerfile:** Instructions for building an image.
- **Image:** Versioned, read-only package used to start containers.
- **Container:** A running instance of an image with its own process and configuration.
- **Registry:** A service that stores and distributes images.
- **Volume:** Persistent or shared storage mounted into a container.
- **Port mapping:** Forwards traffic from a host port to a container port.
- **Compose:** A way to define and run a set of related containers for local development.

## Try a Container

With Docker installed, run:

```bash
docker run --rm -p 8080:80 nginx:alpine
```

Open `http://localhost:8080`. `--rm` removes the stopped container, `-p` maps host port 8080 to container port 80, and `nginx:alpine` is the image name and tag. Stop it with Ctrl+C.

Useful commands:

```bash
docker ps                 # Running containers
docker images             # Local images
docker logs <container>   # Container output
docker inspect <container>
```

## Build an Application Image

A typical Dockerfile for a Go application with a `main` package at the module root has separate build and runtime stages:

```dockerfile
FROM golang:1.24 AS build
WORKDIR /src
COPY . .
RUN CGO_ENABLED=0 go build -o /app .

FROM gcr.io/distroless/base-debian12
COPY --from=build /app /app
USER nonroot:nonroot
ENTRYPOINT ["/app"]
```

This example assumes a Go project. The general ideas are to pin a suitable base image, build reproducibly, keep the runtime image small, and avoid running as root where practical. In production, also scan and update base images and avoid copying secrets into an image.

## Configuration and Data

- Pass environment-specific configuration at runtime rather than baking it into the image.
- Inject secrets through a secret-management mechanism; environment variables are not automatically secret-safe.
- Store persistent data in a volume or external service. A container's writable layer is not durable storage.
- Publish only the ports the application needs.
- Use health checks to report whether the process can serve requests; a running process is not necessarily a healthy application.

## Local Multi-Service Example

Docker Compose can run an app and a local Redis service together. The application connects to the service name `redis` on the Compose network, not `localhost` inside its own container.

```yaml
services:
  redis:
    image: redis:7-alpine
    ports:
      - "6379:6379"
```

For learning, this is convenient. Production deployments need deliberate decisions about persistence, authentication, network access, upgrades, and availability.

## Common Mistakes

- Treating a container as a virtual machine with its own kernel.
- Storing important data only in the container's writable layer.
- Using `latest` in reproducible deployments without controlling which image was tested.
- Putting passwords or API keys in a Dockerfile or committed Compose file.
- Assuming that an image that builds locally will behave identically in every environment without testing it.

## Practice

1. Explain the difference between an image and a container.
2. Why should a database's data directory usually use persistent storage?
3. What is the purpose of a multi-stage build?

**Interview answer:** Describe the build artifact, runtime isolation, configuration, and how the container receives persistent data and secrets.