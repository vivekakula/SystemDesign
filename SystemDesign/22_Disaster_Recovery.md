# Chapter 22: Disaster Recovery

## What is Disaster Recovery?

Disaster Recovery (DR) is the process of resuming normal operations after a catastrophic event.

**Disasters:**
- Hardware failure (server crash, disk failure)
- Data center outage (power loss, fire, flood)
- Human error (accidental deletion, bad deployment)
- Cyber attacks (ransomware, DDoS)
- Natural disasters (earthquake, hurricane)

---

## Key Metrics

### RTO (Recovery Time Objective)

**How long can you be down?**

```
Disaster occurs → System restored
     ↓                    ↓
  12:00 PM             12:30 PM
     └───────  RTO: 30 minutes ─────┘
```

**Examples:**
- E-commerce (Black Friday): RTO = 5 minutes
- Internal tool: RTO = 4 hours
- Banking system: RTO = 1 minute

---

### RPO (Recovery Point Objective)

**How much data can you lose?**

```
Last backup → Disaster occurs
   11:00 AM      12:00 PM
      └──── RPO: 1 hour ────┘

Data between 11:00-12:00 PM is LOST
```

**Examples:**
- Financial transactions: RPO = 0 (no data loss)
- Blog posts: RPO = 24 hours
- Analytics data: RPO = 1 hour

---

### Relationship

```
┌─────────────────────────────────────┐
│ Lower RTO/RPO = Higher Cost         │
├─────────────────────────────────────┤
│ RTO: 0 sec, RPO: 0 sec              │
│ → Active-Active, Real-time sync     │
│ → Cost: $$$$$                       │
│                                     │
│ RTO: 1 hour, RPO: 1 hour            │
│ → Warm standby, Hourly backups      │
│ → Cost: $$$                         │
│                                     │
│ RTO: 24 hours, RPO: 24 hours        │
│ → Cold standby, Daily backups       │
│ → Cost: $                           │
└─────────────────────────────────────┘
```

---

## Backup Strategies

### 1. Full Backup

**Copy everything:**

```cpp
#include <string>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <cstdlib>
#include <iostream>
#include <aws/s3/S3Client.h>
#include <aws/s3/model/PutObjectRequest.h>

void full_backup(const std::string& source_db, const std::string& backup_dir) {
    // Generate timestamp
    auto now = std::time(nullptr);
    auto tm = *std::localtime(&now);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y%m%d_%H%M%S");
    std::string timestamp = oss.str();
    
    std::string backup_file = backup_dir + "/full_backup_" + timestamp + ".sql";
    
    // Dump entire database
    std::string cmd = "pg_dump " + source_db + " > " + backup_file;
    std::system(cmd.c_str());
    
    // Compress
    std::system(("gzip " + backup_file).c_str());
    
    // Upload to S3
    Aws::S3::S3Client s3_client;
    Aws::S3::Model::PutObjectRequest request;
    request.SetBucket("backups");
    request.SetKey("full_" + timestamp + ".sql.gz");
    // Set file stream...
    s3_client.PutObject(request);
    
    std::cout << "Full backup completed: " << backup_file << ".gz" << std::endl;
}
```

**Pros:**
- ✅ Simple to restore
- ✅ Complete snapshot

**Cons:**
- ❌ Slow (large datasets)
- ❌ Expensive storage

**Schedule:** Weekly

---

### 2. Incremental Backup

**Only changes since last backup:**

```
Sunday:    Full backup (100 GB)
Monday:    Incremental (5 GB) - changes since Sunday
Tuesday:   Incremental (6 GB) - changes since Monday
Wednesday: Incremental (4 GB) - changes since Tuesday
```

**Restore process:**
```
1. Restore Sunday full backup
2. Apply Monday incremental
3. Apply Tuesday incremental
4. Apply Wednesday incremental
```

**Pros:**
- ✅ Fast backups
- ✅ Less storage

**Cons:**
- ❌ Slow restore (apply all incrementals)
- ❌ Chain dependency (if one file corrupted, can't restore)

---

### 3. Differential Backup

**Changes since last FULL backup:**

```
Sunday:    Full backup (100 GB)
Monday:    Differential (5 GB) - changes since Sunday
Tuesday:   Differential (11 GB) - changes since Sunday
Wednesday: Differential (15 GB) - changes since Sunday
```

**Restore process:**
```
1. Restore Sunday full backup
2. Apply Wednesday differential
Done! (Only 2 steps)
```

**Pros:**
- ✅ Faster restore than incremental
- ✅ No chain dependency

**Cons:**
- ❌ More storage than incremental

---

### 4. Continuous Backup (WAL/Binary Log Shipping)

**Real-time backup:**

```
Primary Database
    ↓ (stream transaction logs)
Backup Server (continuously applies logs)
```

**PostgreSQL WAL Archiving:**
```sql
-- postgresql.conf
wal_level = replica
archive_mode = on
archive_command = 'cp %p /archive/%f'
```

**Benefits:**
- RPO: Near zero (seconds)
- RTO: Minutes (start replica)

---

## Backup Best Practices

### 1. 3-2-1 Rule

```
3 copies of data
2 different storage media
1 offsite copy
```

**Example:**
```
Copy 1: Production database (local SSD)
Copy 2: Backup on different server (HDD)
Copy 3: S3 Glacier (cloud, different region)
```

---

### 2. Test Restores

```cpp
#include <string>
#include <chrono>
#include <iostream>
#include <stdexcept>

void test_restore() {
    // Monthly restore drill
    
    auto start = std::chrono::steady_clock::now();
    
    // 1. Get latest backup
    std::string backup_file = get_latest_backup();
    
    // 2. Restore to test environment
    restore_database(backup_file, "test_db");
    
    // 3. Verify data integrity
    if (!verify_data_integrity("test_db")) {
        throw std::runtime_error("Data integrity check failed");
    }
    
    // 4. Test application against restored DB
    if (!run_integration_tests("test_db")) {
        throw std::runtime_error("Integration tests failed");
    }
    
    // 5. Measure restore time
    auto end = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::minutes>(end - start);
    int restore_time = duration.count();
    
    std::cout << "Restore completed in " << restore_time << " minutes" << std::endl;
    
    // If RTO exceeded, alert team
    const int RTO_MINUTES = 30;
    if (restore_time > RTO_MINUTES) {
        alert("RTO exceeded in restore test!");
    }
}
```

**Schedule:** Monthly

---

### 3. Encryption

```cpp
#include <string>
#include <vector>
#include <openssl/evp.h>
#include <openssl/aes.h>
#include <aws/s3/S3Client.h>
#include <aws/kms/KMSClient.h>

void encrypted_backup(const std::string& data, const std::vector<unsigned char>& encryption_key) {
    // Encrypt backup using AES-256
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    std::vector<unsigned char> encrypted_data(data.size() + EVP_CIPHER_block_size(EVP_aes_256_cbc()));
    
    int len;
    EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), nullptr, 
                      encryption_key.data(), nullptr);
    EVP_EncryptUpdate(ctx, encrypted_data.data(), &len, 
                     (unsigned char*)data.data(), data.size());
    
    int ciphertext_len = len;
    EVP_EncryptFinal_ex(ctx, encrypted_data.data() + len, &len);
    ciphertext_len += len;
    EVP_CIPHER_CTX_free(ctx);
    
    encrypted_data.resize(ciphertext_len);
    
    // Upload encrypted backup
    Aws::S3::S3Client s3_client;
    // Upload to S3...
    
    // Store encryption key in separate secure location (KMS)
    Aws::KMS::KMSClient kms_client;
    // Store key in KMS...
}
```

**Why:**
- Compliance (GDPR, HIPAA)
- Security (stolen backups useless without key)

---

### 4. Retention Policy

```cpp
#include <unordered_map>
#include <vector>
#include <chrono>

struct RetentionPolicy {
    int daily = 7;     // Keep 7 days
    int weekly = 4;    // Keep 4 weeks
    int monthly = 12;  // Keep 12 months
    int yearly = 5;    // Keep 5 years
};

void cleanup_old_backups() {
    static const RetentionPolicy RETENTION_POLICY;
    
    auto backups = list_all_backups();
    auto now = std::chrono::system_clock::now();
    
    for (const auto& backup : backups) {
        auto duration = std::chrono::duration_cast<std::chrono::hours>(
            now - backup.date
        );
        int age_days = duration.count() / 24;
        
        bool keep = false;
        
        // Determine which bucket backup falls into
        if (age_days <= 7) {
            keep = true;  // Daily
        } else if (age_days <= 28 && backup.is_weekly) {
            keep = true;  // Weekly
        } else if (age_days <= 365 && backup.is_monthly) {
            keep = true;  // Monthly
        } else if (backup.is_yearly) {
            keep = true;  // Yearly
        }
        
        if (!keep) {
            delete_backup(backup);
        }
    }
}
```

---

## High Availability Patterns

### 1. Active-Passive (Hot Standby)

```
┌──────────────┐          ┌──────────────┐
│   Primary    │  ─────→  │   Standby    │
│  (Active)    │   Sync   │  (Passive)   │
└──────┬───────┘          └──────────────┘
       │
       ▼
   All traffic

If Primary fails → Failover to Standby
```

**Implementation (PostgreSQL):**
```
# Primary
wal_level = replica
max_wal_senders = 3

# Standby
hot_standby = on
primary_conninfo = 'host=primary_ip'
```

**Characteristics:**
- RTO: 1-5 minutes (automatic failover)
- RPO: Seconds (synchronous replication)
- Cost: Medium (standby server idle)

---

### 2. Active-Active (Multi-Master)

```
┌──────────────┐          ┌──────────────┐
│  Primary A   │  ←────→  │  Primary B   │
│  (Active)    │   Sync   │  (Active)    │
└──────┬───────┘          └──────┬───────┘
       │                         │
       ▼                         ▼
   50% traffic             50% traffic
```

**Characteristics:**
- RTO: 0 (no downtime)
- RPO: 0 (both active)
- Cost: High (2x infrastructure)
- Complexity: High (conflict resolution)

---

### 3. Multi-Region Replication

```
┌─────────────────┐        ┌─────────────────┐
│   US-East       │        │   Europe        │
│   Primary       │  ────→ │   Replica       │
└─────────────────┘  Async └─────────────────┘
        │                          │
        ▼                          ▼
    US users                  Europe users
```

**Benefits:**
- Survives entire region outage
- Low latency (serve from nearest region)

**Challenges:**
- Data consistency (async replication)
- Conflict resolution

---

## Disaster Recovery Strategies

### 1. Backup and Restore (Cold Standby)

```
Regular backups → Store offsite → Restore when needed
```

**Characteristics:**
- RTO: Hours to days
- RPO: Hours (last backup)
- Cost: Low
- Use case: Non-critical systems

---

### 2. Pilot Light

```
Minimal infrastructure running → Scale up during disaster
```

**Example:**
```
Normal: Just database replica running (no app servers)

Disaster:
1. Spin up app servers (5-10 minutes)
2. Update DNS
3. Ready to serve traffic

RTO: 10-30 minutes
```

---

### 3. Warm Standby

```
Scaled-down version running → Scale up during disaster
```

**Example:**
```
Normal: 
  Primary: 10 app servers + database
  DR Site: 2 app servers + database replica

Disaster:
1. Scale DR site to 10 servers (5 minutes)
2. Update DNS
3. Ready for full load

RTO: 5-15 minutes
```

---

### 4. Hot Site (Active-Active)

```
Full environment running in both locations
```

**Example:**
```
Site A: 10 servers, serving 50% traffic
Site B: 10 servers, serving 50% traffic

Disaster at Site A:
→ Site B immediately handles 100% traffic

RTO: 0 seconds
RPO: 0 seconds
```

---

## Failover Mechanisms

### 1. DNS Failover

```cpp
#include <string>
#include <curl/curl.h>
#include <aws/route53/Route53Client.h>
#include <aws/route53/model/ChangeResourceRecordSetsRequest.h>

// Monitor primary
bool health_check_primary() {
    CURL* curl = curl_easy_init();
    if (!curl) return false;
    
    curl_easy_setopt(curl, CURLOPT_URL, "https://primary.example.com/health");
    curl_easy_setopt(curl, CURLOPT_NOBODY, 1L);
    
    CURLcode res = curl_easy_perform(curl);
    long response_code = 0;
    
    if (res == CURLE_OK) {
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response_code);
    }
    
    curl_easy_cleanup(curl);
    return (response_code == 200);
}

// Failover
void perform_dns_failover() {
    if (!health_check_primary()) {
        // Update DNS to point to secondary
        Aws::Route53::Route53Client route53_client;
        Aws::Route53::Model::ChangeResourceRecordSetsRequest request;
        
        request.SetHostedZoneId("Z123");
        
        Aws::Route53::Model::Change change;
        change.SetAction(Aws::Route53::Model::ChangeAction::UPSERT);
        
        Aws::Route53::Model::ResourceRecordSet recordSet;
        recordSet.SetName("api.example.com");
        recordSet.SetType(Aws::Route53::Model::RRType::A);
        recordSet.SetTTL(60);
        
        Aws::Route53::Model::ResourceRecord record;
        record.SetValue("secondary_ip");
        recordSet.AddResourceRecords(record);
        
        change.SetResourceRecordSet(recordSet);
        request.AddChanges(change);
        
        route53_client.ChangeResourceRecordSets(request);
    }
}
```

**Issue: DNS TTL**
- TTL = 300 seconds
- Users may cache old DNS for 5 minutes
- RTO includes DNS propagation time

---

### 2. Load Balancer Failover

```
┌─────────────┐
│    Client   │
└──────┬──────┘
       │
       ▼
┌─────────────┐
│     ELB     │ ← Health checks
└─────┬───────┘
      │
      ├──→ Primary (healthy)
      └──→ Secondary (backup)

If Primary fails → ELB automatically routes to Secondary
```

**Faster than DNS** (seconds instead of minutes)

---

### 3. Database Failover

**Automatic:**
```
# PostgreSQL Patroni (automatic failover)
patroni:
  ttl: 30
  loop_wait: 10
  retry_timeout: 30
  
If primary down for 30 seconds:
→ Promote standby to primary
→ Update connection strings
```

**Manual:**
```sql
-- Promote standby to primary
pg_ctl promote -D /data/postgres
```

---

## Data Loss Scenarios

### Scenario 1: Accidental Deletion

```sql
-- Oops!
DELETE FROM users WHERE id = 12345;
-- Actually deleted all users! (forgot WHERE clause)
```

**Recovery:**
```python
1. Stop application (prevent more damage)
2. Restore from last backup
3. Replay transaction logs up to moment before deletion
4. Compare with production (what was lost?)
5. Manually restore recent data from logs/backups
```

**Prevention:**
- Soft deletes (mark deleted instead of actually deleting)
- Confirmation for bulk operations
- Database triggers (prevent DELETE without WHERE)

---

### Scenario 2: Ransomware

```
Attacker encrypts all data
→ Demands payment for decryption key
```

**Recovery:**
```python
1. Isolate affected systems
2. Restore from clean backup (before infection)
3. Apply security patches
4. Update all passwords
5. Monitor for reinfection
```

**Prevention:**
- Immutable backups (can't be encrypted)
- Offline backups
- Network segmentation
- Regular security audits

---

### Scenario 3: Data Center Outage

```
Fire at data center → All servers destroyed
```

**Recovery:**
```python
1. Activate DR site
2. Update DNS to DR site
3. Restore from offsite backups (if needed)
4. Monitor application
5. Communicate with users
```

**Prevention:**
- Multi-region deployment
- Geographic diversity
- Regular DR drills

---

## Disaster Recovery Plan

### 1. Document Everything

```markdown
# DR Plan for MyApp

## Emergency Contacts
- On-call engineer: +1-555-0100
- Manager: +1-555-0101
- AWS Support: +1-555-0102

## RTO/RPO Targets
- RTO: 30 minutes
- RPO: 5 minutes

## Failover Procedure
1. Verify primary site is down
   ```
   curl https://primary.example.com/health
   ```
2. Promote DR database
   ```
   pg_ctl promote -D /data/postgres
   ```
3. Update load balancer
   ```
   aws elb register-instances --load-balancer-name my-lb --instances i-dr123
   ```
4. Update DNS
   ```
   aws route53 change-resource-record-sets --hosted-zone-id Z123 ...
   ```
5. Notify stakeholders
6. Monitor metrics

## Rollback Procedure
...
```

---

### 2. Regular Drills

```cpp
#include <string>
#include <unordered_map>
#include <vector>
#include <chrono>
#include <iostream>

// Quarterly DR drill schedule
std::unordered_map<std::string, std::string> DRILL_SCHEDULE = {
    {"Q1", "Database failover"},
    {"Q2", "Full DR site activation"},
    {"Q3", "Backup restore"},
    {"Q4", "Simulated data center outage"}
};

struct DrillReport {
    std::string drill_type;
    double duration;
    bool rto_met;
    std::vector<std::string> issues;
    std::vector<std::string> action_items;
};

void run_dr_drill(const std::string& drill_type) {
    std::cout << "Starting DR drill: " << drill_type << std::endl;
    
    // 1. Announce drill
    slack.post("🚨 DR DRILL STARTING - This is a test");
    
    // 2. Execute drill
    auto start_time = std::chrono::steady_clock::now();
    execute_drill(drill_type);
    auto end_time = std::chrono::steady_clock::now();
    
    double duration = std::chrono::duration<double>(end_time - start_time).count();
    
    // 3. Measure success
    const double RTO_SECONDS = 1800.0;  // 30 minutes
    bool success = duration < RTO_SECONDS;
    
    // 4. Document results
    DrillReport report{
        drill_type,
        duration,
        success,
        {},  // issues
        {}   // action_items
    };
    
    // 5. Review with team
    schedule_postmortem(report);
}
```

---

## Cost Optimization

### 1. Tiered Storage

```cpp
#include <vector>
#include <chrono>
#include <aws/s3/S3Client.h>
#include <aws/s3/model/CopyObjectRequest.h>

// Move old backups to cheaper storage
void optimize_backup_storage() {
    auto backups = list_backups();
    Aws::S3::S3Client s3_client;
    auto now = std::chrono::system_clock::now();
    
    for (const auto& backup : backups) {
        auto duration = std::chrono::duration_cast<std::chrono::hours>(
            now - backup.date
        );
        int age_days = duration.count() / 24;
        
        Aws::S3::Model::CopyObjectRequest request;
        request.SetCopySource("backups/" + backup.key);
        request.SetBucket("backups");
        request.SetKey(backup.key);
        
        if (age_days > 90) {
            // Move to Glacier (very cheap, slow retrieval)
            request.SetStorageClass(Aws::S3::Model::StorageClass::GLACIER);
            s3_client.CopyObject(request);
        } else if (age_days > 30) {
            // Move to Infrequent Access (cheaper, slower)
            request.SetStorageClass(Aws::S3::Model::StorageClass::STANDARD_IA);
            s3_client.CopyObject(request);
        }
    }
}
```

---

### 2. Right-Sizing DR

```
Production: 10 × c5.2xlarge = $3,000/month

DR options:
1. Hot site: 10 × c5.2xlarge = $3,000/month → Total: $6,000/month
2. Warm standby: 2 × c5.2xlarge = $600/month → Total: $3,600/month
3. Pilot light: 0 servers (just database) = $100/month → Total: $3,100/month

Balance cost vs RTO requirement
```

---

## Key Takeaways

✅ **Define RTO/RPO** - Drives all DR decisions
✅ **Test restores** - Untested backups = no backups
✅ **3-2-1 rule** - Multiple copies in multiple locations
✅ **Automate failover** - Manual = slow and error-prone
✅ **Document procedures** - DR plan is critical
✅ **Regular drills** - Practice makes perfect

---

## Interview Tips

1. **Start with RTO/RPO** - Defines the solution
2. **Discuss trade-offs** - Cost vs availability
3. **Mention different strategies** - Hot/warm/cold standby
4. **Talk about testing** - Untested backups don't count
5. **Multi-region** - For highest availability

---

## Practice Questions

1. How would you achieve zero RPO?
2. What's the difference between backup and replication?
3. How to test DR plan without impacting production?
4. How would you recover from accidental data deletion?
5. What's the most cost-effective DR strategy for non-critical system?

---

**Next:** Chapter 23 - Interview Framework
