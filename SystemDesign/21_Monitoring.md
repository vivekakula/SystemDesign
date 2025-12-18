# Chapter 21: Monitoring & Observability

## What is Monitoring?

Monitoring is the practice of tracking system health, performance, and behavior to detect issues before they impact users.

**Why it matters:**
- Detect problems early
- Understand system behavior
- Debug production issues
- Optimize performance
- Meet SLAs (Service Level Agreements)

---

## The Three Pillars of Observability

### 1. Metrics 📊
**Numerical measurements over time**

Examples:
- CPU usage: 75%
- Request rate: 1000 requests/second
- Error rate: 0.5%
- Response time (p95): 250ms

### 2. Logs 📝
**Event records with timestamps**

Examples:
```
2025-01-01 10:00:00 INFO User 12345 logged in
2025-01-01 10:00:05 ERROR Database connection failed
2025-01-01 10:00:10 WARN High memory usage: 85%
```

### 3. Traces 🔍
**Request journey through distributed system**

Example:
```
API Gateway (10ms)
  → Auth Service (15ms)
    → User Service (50ms)
      → Database Query (200ms)
Total: 275ms
```

---

## Key Metrics to Monitor

### Application Metrics

#### 1. Request Rate (Throughput)
```
Requests per second (RPS)
Transactions per minute (TPM)
```

#### 2. Error Rate
```
4xx errors (client errors)
5xx errors (server errors)

Calculation: (failed_requests / total_requests) × 100
```

#### 3. Latency (Response Time)
```
Average: Mean response time
Median (p50): 50% of requests faster than this
p95: 95% of requests faster than this
p99: 99% of requests faster than this

Why percentiles matter:
Average: 100ms (looks good!)
But p99: 5000ms (1% of users wait 5 seconds!)
```

**Implementation:**
```cpp
#include <vector>
#include <algorithm>
#include <numeric>
#include <chrono>
#include <mutex>

class LatencyTracker {
private:
    std::vector<double> latencies;
    size_t max_size;
    std::mutex mtx;
    
public:
    LatencyTracker(size_t window_size = 1000) : max_size(window_size) {
        latencies.reserve(window_size);
    }
    
    void record(double latency) {
        std::lock_guard<std::mutex> lock(mtx);
        if (latencies.size() >= max_size) {
            latencies.erase(latencies.begin());
        }
        latencies.push_back(latency);
    }
    
    double get_percentile(int percentile) {
        std::lock_guard<std::mutex> lock(mtx);
        if (latencies.empty()) return 0.0;
        
        std::vector<double> sorted_latencies = latencies;
        std::sort(sorted_latencies.begin(), sorted_latencies.end());
        
        size_t index = (sorted_latencies.size() * percentile) / 100;
        if (index >= sorted_latencies.size()) {
            index = sorted_latencies.size() - 1;
        }
        return sorted_latencies[index];
    }
    
    struct Stats {
        double avg;
        double p50;
        double p95;
        double p99;
    };
    
    Stats get_stats() {
        std::lock_guard<std::mutex> lock(mtx);
        double avg = latencies.empty() ? 0.0 : 
            std::accumulate(latencies.begin(), latencies.end(), 0.0) / latencies.size();
        
        return Stats{
            avg,
            get_percentile(50),
            get_percentile(95),
            get_percentile(99)
        };
    }
};

// Usage
LatencyTracker tracker;

void get_data_handler() {
    auto start = std::chrono::high_resolution_clock::now();
    
    // Process request
    auto data = fetch_data();
    
    // Record latency
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration<double, std::milli>(end - start);
    tracker.record(duration.count());  // milliseconds
    
    return data;
}
```

---

### Infrastructure Metrics

#### 1. CPU Usage
```
Ideal: < 70%
Warning: 70-90%
Critical: > 90%
```

#### 2. Memory Usage
```
Monitor:
- Used memory
- Available memory
- Swap usage (should be near 0)
```

#### 3. Disk I/O
```
- Read/write operations per second
- Disk utilization %
- Queue depth
```

#### 4. Network
```
- Bandwidth usage
- Packet loss
- Connection count
```

---

### Business Metrics

**Track what matters to business:**

```cpp
// E-commerce metrics
struct ECommerceMetrics {
    double revenue_per_hour;
    double conversion_rate;
    double cart_abandonment_rate;
    double average_order_value;
};

// Social Media metrics
struct SocialMediaMetrics {
    int daily_active_users;      // DAU
    int posts_per_day;
    double engagement_rate;
};

// SaaS metrics
struct SaaSMetrics {
    int signups_per_day;
    double churn_rate;
    double monthly_recurring_revenue;  // MRR
};
```

---

## Monitoring Stack

### 1. Metrics Collection

**Prometheus (Most Popular)**

```yaml
# prometheus.yml
global:
  scrape_interval: 15s

scrape_configs:
  - job_name: 'api-servers'
    static_configs:
      - targets: ['localhost:9090', 'localhost:9091']
```

**Application instrumentation:**
```cpp
#include <string>
#include <memory>
#include <chrono>
#include <prometheus/counter.h>
#include <prometheus/histogram.h>
#include <prometheus/gauge.h>
#include <prometheus/exposer.h>
#include <prometheus/registry.h>

using namespace prometheus;

class MetricsCollector {
private:
    std::shared_ptr<Registry> registry;
    Family<Counter>& request_counter;
    Family<Histogram>& request_duration;
    Gauge& active_users_gauge;
    
public:
    MetricsCollector() : 
        registry(std::make_shared<Registry>()),
        request_counter(BuildCounter()
            .Name("http_requests_total")
            .Help("Total requests")
            .Register(*registry)),
        request_duration(BuildHistogram()
            .Name("http_request_duration_seconds")
            .Help("Request latency")
            .Register(*registry)),
        active_users_gauge(BuildGauge()
            .Name("active_users")
            .Help("Number of active users")
            .Register(*registry))
    {}
    
    void record_request(const std::string& method, 
                       const std::string& endpoint,
                       double duration_seconds) {
        request_counter.Add({{"method", method}, {"endpoint", endpoint}}).Increment();
        request_duration.Add({}).Observe(duration_seconds);
    }
    
    void set_active_users(int count) {
        active_users_gauge.Set(count);
    }
    
    std::shared_ptr<Registry> get_registry() { return registry; }
};

// Usage
MetricsCollector metrics;

void get_users_handler() {
    auto start = std::chrono::high_resolution_clock::now();
    
    // Your code
    auto users = db.get_users();
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration<double>(end - start).count();
    
    metrics.record_request("GET", "/api/users", duration);
    
    return users;
}

// Expose metrics endpoint on port 8000
void start_metrics_server() {
    Exposer exposer{"0.0.0.0:8000"};
    exposer.RegisterCollectable(metrics.get_registry());
    // Server runs in background
}
```

---

### 2. Logging

**Structured Logging:**

```cpp
#include <iostream>
#include <string>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>  // Using spdlog for logging

class StructuredLogger {
private:
    std::shared_ptr<spdlog::logger> logger;
    
    std::string get_timestamp() {
        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }
    
public:
    StructuredLogger() {
        logger = spdlog::stdout_color_mt("structured_logger");
    }
    
    void info(const std::string& message, 
             const nlohmann::json& extra = nlohmann::json::object()) {
        nlohmann::json log_data = {
            {"timestamp", get_timestamp()},
            {"level", "INFO"},
            {"message", message}
        };
        
        // Merge extra fields
        log_data.update(extra);
        
        logger->info(log_data.dump());
    }
    
    void error(const std::string& message,
              const nlohmann::json& extra = nlohmann::json::object()) {
        nlohmann::json log_data = {
            {"timestamp", get_timestamp()},
            {"level", "ERROR"},
            {"message", message}
        };
        
        log_data.update(extra);
        logger->error(log_data.dump());
    }
};

// Usage
StructuredLogger logger;
logger.info("User logged in", {{"user_id", 12345}});

// Output:
// {"timestamp": "2025-01-01 10:00:00", "level": "INFO", 
//  "message": "User logged in", "user_id": 12345}
```

**Centralized Logging (ELK Stack):**

```
Application Logs
       ↓
   Filebeat (Log shipper)
       ↓
  Logstash (Processing)
       ↓
 Elasticsearch (Storage)
       ↓
   Kibana (Visualization)
```

---

### 3. Distributed Tracing

**OpenTelemetry / Jaeger:**

```cpp
#include <string>
#include <memory>
#include <opentelemetry/trace/provider.h>
#include <opentelemetry/sdk/trace/tracer_provider.h>
#include <opentelemetry/sdk/trace/simple_processor.h>
#include <opentelemetry/exporters/jaeger/jaeger_exporter.h>

namespace trace = opentelemetry::trace;
namespace sdk_trace = opentelemetry::sdk::trace;
namespace jaeger = opentelemetry::exporter::jaeger;

class DistributedTracer {
private:
    std::shared_ptr<trace::Tracer> tracer;
    
public:
    DistributedTracer() {
        // Setup Jaeger exporter
        jaeger::JaegerExporterOptions options;
        options.endpoint = "localhost:6831";
        auto exporter = std::make_unique<jaeger::JaegerExporter>(options);
        
        // Create span processor
        auto processor = std::make_unique<sdk_trace::SimpleSpanProcessor>(
            std::move(exporter)
        );
        
        // Create tracer provider
        auto provider = std::make_shared<sdk_trace::TracerProvider>(
            std::move(processor)
        );
        trace::Provider::SetTracerProvider(provider);
        
        tracer = provider->GetTracer("my-service", "1.0.0");
    }
    
    std::shared_ptr<trace::Tracer> get_tracer() { return tracer; }
};

DistributedTracer dist_tracer;

// Instrument code
Response get_user_handler(const std::string& user_id) {
    auto tracer = dist_tracer.get_tracer();
    auto span = tracer->StartSpan("get_user");
    auto scope = tracer->WithActiveSpan(span);
    
    User user;
    {
        auto db_span = tracer->StartSpan("fetch_from_db");
        auto db_scope = tracer->WithActiveSpan(db_span);
        user = db.get_user(user_id);
        db_span->End();
    }
    
    Permissions permissions;
    {
        auto perm_span = tracer->StartSpan("fetch_permissions");
        auto perm_scope = tracer->WithActiveSpan(perm_span);
        permissions = auth_service.get_permissions(user_id);
        perm_span->End();
    }
    
    span->End();
    return Response{user, permissions};
}
```

**Trace visualization:**
```
[get_user] ████████████████████████████ 275ms
  [fetch_from_db] ████████████████ 200ms
  [fetch_permissions] █████ 50ms
```

---

## Alerting

### Alert Conditions

**Good alerts:**
```cpp
#include <string>

void check_and_alert(const Metrics& metrics) {
    // 1. Error rate threshold
    if (metrics.error_rate > 0.01) {  // 1%
        alert("High error rate");
    }
    
    // 2. Latency threshold
    if (metrics.p95_latency > 1000.0) {  // 1 second in ms
        alert("High latency");
    }
    
    // 3. Resource exhaustion
    if (metrics.cpu_usage > 0.90) {  // 90%
        alert("High CPU usage");
    }
    
    // 4. Service down
    if (metrics.service_health_check_failed) {
        alert("Service unavailable");
    }
}
```

**Bad alerts (avoid alert fatigue):**
```cpp
// Too sensitive
if (error_rate > 0.0001) {  // 0.01% - Will fire constantly
    alert();
}

// Not actionable
alert("Something might be wrong");  // What should I do?

// False positives
if (cpu_usage > 0.50) {  // 50% - Normal during peak hours
    alert();
}
```

---

### Alert Prioritization

**Severity Levels:**

```
P0 (Critical): Service down, data loss
  → Page on-call engineer immediately
  → Example: Database crashed

P1 (High): Degraded service, high error rate
  → Alert on-call engineer
  → Example: 5% error rate

P2 (Medium): Performance issues
  → Notify team during business hours
  → Example: Slow response times

P3 (Low): Minor issues, warnings
  → Log for later review
  → Example: High memory usage (not critical yet)
```

---

### Alert Routing

**PagerDuty / Opsgenie:**

```yaml
alert_routing:
  - condition: severity == 'critical'
    action: page_on_call
    escalation: 
      - primary_on_call (immediate)
      - secondary_on_call (after 5 min)
      - manager (after 15 min)
  
  - condition: severity == 'warning'
    action: send_slack_message
    channel: '#alerts'
```

---

## Dashboards

### Key Dashboard Components

**1. System Health Overview:**
```
┌─────────────────────────────────────┐
│  System Health Dashboard            │
├─────────────────────────────────────┤
│                                     │
│  Requests/sec: 5,432 ↑ 12%         │
│  Error rate:   0.3%  ↓ 0.1%        │
│  Avg latency:  150ms ↑ 10ms        │
│  Uptime:       99.99%               │
│                                     │
│  [Graph: Request rate over time]    │
│  [Graph: Error rate over time]      │
│  [Graph: Latency percentiles]       │
│                                     │
└─────────────────────────────────────┘
```

**2. Service-Specific:**
```
┌─────────────────────────────────────┐
│  User Service Dashboard             │
├─────────────────────────────────────┤
│  Active users:     12,345           │
│  Login rate:       50/min           │
│  Failed logins:    5/min            │
│                                     │
│  Top endpoints:                     │
│  - GET /api/users      45%          │
│  - POST /api/login     30%          │
│  - GET /api/profile    25%          │
└─────────────────────────────────────┘
```

---

## Service Level Objectives (SLOs)

### Defining SLOs

**Components:**
```
SLI (Service Level Indicator): What you measure
SLO (Service Level Objective): Target value
SLA (Service Level Agreement): Contract with customers
```

**Examples:**

```yaml
Availability SLO:
  SLI: Percentage of successful requests
  SLO: 99.9% (3 nines)
  Measurement: (successful_requests / total_requests) × 100
  Error budget: 0.1% = 43 minutes downtime per month

Latency SLO:
  SLI: 95th percentile latency
  SLO: < 200ms
  Measurement: p95 of all request latencies

Throughput SLO:
  SLI: Requests processed per second
  SLO: > 10,000 RPS
  Measurement: Count of requests per second
```

---

### Error Budget

**Concept:**
```
99.9% availability SLO
= 0.1% error budget
= 43.2 minutes downtime per month

If you use up error budget:
- Freeze feature releases
- Focus on reliability
- Reduce risk
```

**Tracking:**
```cpp
#include <unordered_map>
#include <string>

struct ErrorBudgetResult {
    double availability;
    double error_budget_used;
    double remaining_budget;
};

ErrorBudgetResult calculate_error_budget(long long total_requests,
                                         long long failed_requests,
                                         double slo) {
    double actual_availability = 1.0 - 
        (static_cast<double>(failed_requests) / total_requests);
    double error_budget_used = (slo - actual_availability) / (1.0 - slo);
    
    return ErrorBudgetResult{
        actual_availability * 100.0,
        error_budget_used * 100.0,
        (1.0 - error_budget_used) * 100.0
    };
}

// Example
auto result = calculate_error_budget(
    1'000'000LL,  // total_requests
    2000LL,       // failed_requests
    0.999         // slo
);

// Output: {availability: 99.8%, error_budget_used: 200%, remaining_budget: -100%}
// Error budget exceeded! Stop deploying, fix issues.
```

---

## Common Monitoring Patterns

### 1. Health Checks

```cpp
#include <string>
#include <unordered_map>
#include <nlohmann/json.hpp>
// Using cpp-httplib or similar web framework
#include <httplib.h>

struct HealthCheckResult {
    std::string status;
    std::unordered_map<std::string, bool> checks;
    int http_code;
};

bool check_database() {
    try {
        db.execute("SELECT 1");
        return true;
    }
    catch (...) {
        return false;
    }
}

bool check_redis() {
    try {
        redis.ping();
        return true;
    }
    catch (...) {
        return false;
    }
}

bool check_external_api() {
    // Implement external API check
    return true;
}

HealthCheckResult health_check() {
    std::unordered_map<std::string, bool> checks = {
        {"database", check_database()},
        {"redis", check_redis()},
        {"external_api", check_external_api()}
    };
    
    bool all_healthy = true;
    for (const auto& [name, healthy] : checks) {
        if (!healthy) {
            all_healthy = false;
            break;
        }
    }
    
    return HealthCheckResult{
        all_healthy ? "healthy" : "unhealthy",
        checks,
        all_healthy ? 200 : 503
    };
}

// HTTP handler
void health_endpoint(const httplib::Request& req, httplib::Response& res) {
    auto result = health_check();
    
    nlohmann::json response = {
        {"status", result.status},
        {"checks", result.checks}
    };
    
    res.status = result.http_code;
    res.set_content(response.dump(), "application/json");
}
```

**Load balancer uses this to route traffic:**
```
If /health returns 503 → Remove server from pool
If /health returns 200 → Keep server in pool
```

---

### 2. Synthetic Monitoring

**Simulate user actions:**

```cpp
#include <string>
#include <chrono>
#include <httplib.h>  // cpp-httplib for HTTP requests
#include <nlohmann/json.hpp>

void synthetic_test() {
    // Test critical user journey
    httplib::Client client("https://myapp.com");
    
    // 1. Load homepage
    auto start = std::chrono::high_resolution_clock::now();
    auto response = client.Get("/");
    auto end = std::chrono::high_resolution_clock::now();
    
    auto homepage_latency = std::chrono::duration<double>(
        end - start
    ).count();
    
    if (!response || response->status != 200) {
        alert("Homepage down!");
    }
    
    // 2. Login
    start = std::chrono::high_resolution_clock::now();
    nlohmann::json login_data = {
        {"username", "test@example.com"},
        {"password", "test123"}
    };
    
    response = client.Post("/login", login_data.dump(), 
                          "application/json");
    end = std::chrono::high_resolution_clock::now();
    
    auto login_latency = std::chrono::duration<double>(
        end - start
    ).count();
    
    if (!response || response->status != 200) {
        alert("Login failed!");
    }
    
    // 3. Load dashboard
    // ... etc
    
    // Record metrics
    metrics.record("synthetic_homepage_latency", homepage_latency);
    metrics.record("synthetic_login_latency", login_latency);
}

// Use scheduler or cron to run synthetic_test() every 5 minutes
```

---

### 3. Canary Deployments

**Monitor new version before full rollout:**

```
Old version: 95% of traffic
New version: 5% of traffic (canary)

Monitor canary for 30 minutes:
- Error rate
- Latency
- Resource usage

If metrics look good → Increase to 50%
If metrics look bad → Rollback
```

```cpp
#include <thread>
#include <chrono>
#include <unordered_map>
#include <string>

void deploy_canary(const std::string& new_version) {
    // Route 5% to new version
    std::unordered_map<std::string, int> initial_weights = {
        {"v1.0", 95},
        {"v1.1", 5}
    };
    load_balancer.update_weights(initial_weights);
    
    // Monitor for 30 minutes
    std::this_thread::sleep_for(std::chrono::seconds(1800));
    
    // Check metrics
    double error_rate_v1 = get_error_rate("v1.0");
    double error_rate_v2 = get_error_rate("v1.1");
    
    if (error_rate_v2 > error_rate_v1 * 1.5) {  // 50% worse
        // Rollback
        std::unordered_map<std::string, int> rollback_weights = {
            {"v1.0", 100},
            {"v1.1", 0}
        };
        load_balancer.update_weights(rollback_weights);
        alert("Canary failed! Rolled back.");
    } else {
        // Proceed with rollout
        std::unordered_map<std::string, int> rollout_weights = {
            {"v1.0", 50},
            {"v1.1", 50}
        };
        load_balancer.update_weights(rollout_weights);
    }
}
```

---

## Monitoring Anti-Patterns

### ❌ 1. Too Many Alerts
```
Problem: 100 alerts per day → Ignored
Solution: Reduce to 5 critical alerts per week
```

### ❌ 2. Monitoring Symptoms, Not Causes
```
Problem: Alert on "CPU high"
Better: Alert on "Request latency high" (what users feel)
```

### ❌ 3. No Runbooks
```
Problem: Alert fires, but no one knows what to do
Solution: Each alert links to runbook with steps
```

### ❌ 4. Silencing Alerts
```
Problem: Annoying alert → Silence forever
Solution: Fix root cause or adjust threshold
```

---

## Tools Comparison

| Tool | Purpose | Best For |
|------|---------|----------|
| Prometheus | Metrics | Kubernetes, microservices |
| Grafana | Dashboards | Visualization |
| ELK Stack | Logging | Log analysis |
| Jaeger | Tracing | Distributed systems |
| Datadog | All-in-one | Enterprise monitoring |
| New Relic | APM | Application performance |
| PagerDuty | Alerting | On-call management |

---

## Key Takeaways

✅ **Monitor the Four Golden Signals:** Latency, Traffic, Errors, Saturation
✅ **Use percentiles (p95, p99)** - More meaningful than averages
✅ **Alert on what matters** - Reduce noise
✅ **Have runbooks** - Document response procedures
✅ **Track SLOs** - Know your error budget
✅ **Distributed tracing** - Essential for microservices

---

## Interview Tips

1. **Mention the three pillars** - Metrics, logs, traces
2. **Discuss percentiles** - Shows understanding of latency
3. **Talk about SLOs** - Industry best practice
4. **Alerting strategy** - Avoid alert fatigue
5. **Monitoring pyramid** - Application → Infrastructure → Business

---

## Practice Questions

1. How would you monitor a distributed system?
2. What's the difference between SLA, SLO, and SLI?
3. How to reduce alert fatigue?
4. Why use p95/p99 instead of average?
5. How would you implement health checks?

---

**Next:** Chapter 22 - Disaster Recovery
