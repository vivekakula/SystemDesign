# Chapter 20: Security

## Security in System Design

Security is not an afterthought - it must be built into the system from day one. This chapter covers essential security concepts for large-scale systems.

---

## Table of Contents

1. Authentication & Authorization
2. Encryption
3. Network Security
4. Application Security
5. Data Security
6. DDoS Protection
7. Security Best Practices

---

## 1. Authentication & Authorization

### Authentication (Who are you?)

**Methods:**

#### A) Password-Based
```
User submits: username + password
Server validates against stored hash
```

**Best Practices:**
```cpp
#include <string>
#include <bcrypt/BCrypt.hpp>  // Using bcrypt C++ library

// NEVER store plain passwords
std::string hash_password(const std::string& password) {
    // Generate salt and hash password
    std::string hashed = BCrypt::generateHash(password);
    return hashed;
}

bool verify_password(const std::string& password, 
                     const std::string& hashed) {
    return BCrypt::validatePassword(password, hashed);
}

// Usage
std::string hashed_password = hash_password("user_password123");
db.store(user_id, hashed_password);

// Later, verify
if (verify_password(entered_password, stored_hash)) {
    // Login successful
}
```

**Password Requirements:**
- Minimum 8 characters
- Mix of uppercase, lowercase, numbers, symbols
- Not in common password list
- bcrypt/argon2 for hashing (NOT MD5 or SHA1)

---

#### B) Multi-Factor Authentication (MFA)

**Something you know + Something you have:**

```
1. User enters password
2. Server sends SMS/Email with 6-digit code
3. User enters code
4. If valid → Login successful
```

**TOTP (Time-based One-Time Password):**
```cpp
#include <string>
#include <cpptotp/totp.h>  // Using cpptotp library or similar
// Note: Use OpenSSL for HMAC-SHA1

// Generate secret (once, store in DB)
std::string generate_secret() {
    // Generate random base32 secret
    std::string secret = CppTotp::Base32::encode(
        CppTotp::Bytes::random(20)
    );
    return secret;
}

// Generate QR code URI for user to scan with authenticator app
std::string get_provisioning_uri(const std::string& secret,
                                 const std::string& account_name) {
    std::string uri = "otpauth://totp/MyApp:" + account_name +
                     "?secret=" + secret +
                     "&issuer=MyApp";
    return uri;
}

// Verify code
bool verify_totp(const std::string& secret, 
                 const std::string& user_entered_code) {
    CppTotp::Totp totp(secret);
    return totp.verify(user_entered_code, std::time(nullptr));
}
```

---

#### C) OAuth 2.0 / OpenID Connect

**"Login with Google/Facebook":**

```
┌──────┐                              ┌─────────┐
│Client│                              │  OAuth  │
│      │                              │Provider │
└──┬───┘                              └────┬────┘
   │                                       │
   │ 1. Redirect to provider               │
   │─────────────────────────────────────→ │
   │                                       │
   │ 2. User logs in & approves            │
   │                                       │
   │ 3. Redirect back with auth code       │
   │ ←─────────────────────────────────────│
   │                                       │
   │ 4. Exchange code for access token     │
   │─────────────────────────────────────→ │
   │                                       │
   │ 5. Access token                       │
   │ ←─────────────────────────────────────│
   │                                       │
   │ 6. Use token to access API            │
   │─────────────────────────────────────→ │
```

**Benefits:**
- No password management
- Trusted providers (Google, Facebook)
- Single Sign-On (SSO)

---

#### D) JWT (JSON Web Tokens)

**Stateless authentication:**

```
JWT = Header.Payload.Signature

Header: {"alg": "HS256", "typ": "JWT"}
Payload: {"user_id": 12345, "exp": 1704110400}
Signature: HMACSHA256(header + payload, secret)
```

**Implementation:**
```cpp
#include <string>
#include <chrono>
#include <optional>
#include <jwt-cpp/jwt.h>  // Using jwt-cpp library
// Using cpp-httplib or similar web framework
#include <httplib.h>

const std::string SECRET_KEY = "your-secret-key";

std::string generate_token(int user_id) {
    auto now = std::chrono::system_clock::now();
    auto exp = now + std::chrono::hours(24);
    
    auto token = jwt::create()
        .set_issuer("MyApp")
        .set_type("JWT")
        .set_payload_claim("user_id", jwt::claim(std::to_string(user_id)))
        .set_issued_at(now)
        .set_expires_at(exp)
        .sign(jwt::algorithm::hs256{SECRET_KEY});
    
    return token;
}

std::optional<int> verify_token(const std::string& token) {
    try {
        auto verifier = jwt::verify()
            .allow_algorithm(jwt::algorithm::hs256{SECRET_KEY})
            .with_issuer("MyApp");
        
        auto decoded = jwt::decode(token);
        verifier.verify(decoded);
        
        auto user_id = decoded.get_payload_claim("user_id").as_string();
        return std::stoi(user_id);
    }
    catch (const jwt::token_expired_exception& e) {
        return std::nullopt;  // Token expired
    }
    catch (const std::exception& e) {
        return std::nullopt;  // Invalid token
    }
}

// Usage with web framework
void protected_route(const httplib::Request& req, httplib::Response& res) {
    std::string token = req.get_header_value("Authorization");
    auto user_id = verify_token(token);
    
    if (!user_id) {
        res.status = 401;
        res.set_content("{\"error\": \"Unauthorized\"}", "application/json");
        return;
    }
    
    // User authenticated
    res.set_content("{\"data\": \"protected content\"}", "application/json");
}
```

**JWT vs Session:**

| Aspect | JWT | Session |
|--------|-----|---------|
| Storage | Client-side | Server-side |
| Scalability | High (stateless) | Lower (sticky sessions) |
| Revocation | Hard | Easy |
| Size | Larger | Smaller (just ID) |

---

### Authorization (What can you do?)

#### A) Role-Based Access Control (RBAC)

```
Roles: Admin, Editor, Viewer

Permissions:
- Admin: read, write, delete, manage_users
- Editor: read, write
- Viewer: read
```

**Implementation:**
```cpp
#include <unordered_map>
#include <vector>
#include <string>
#include <algorithm>

std::unordered_map<std::string, std::vector<std::string>> ROLES = {
    {"admin", {"read", "write", "delete", "manage_users"}},
    {"editor", {"read", "write"}},
    {"viewer", {"read"}}
};

bool check_permission(const User& user, const std::string& action) {
    std::string user_role = get_user_role(user.id);
    
    auto it = ROLES.find(user_role);
    if (it == ROLES.end()) {
        return false;
    }
    
    const auto& permissions = it->second;
    return std::find(permissions.begin(), permissions.end(), action) 
           != permissions.end();
}

// Middleware function for permission checking
template<typename Func>
auto require_permission(const std::string& permission, Func&& func) {
    return [permission, func](const User& current_user, auto&&... args) {
        if (!check_permission(current_user, permission)) {
            return error_response(403, "Forbidden");
        }
        return func(std::forward<decltype(args)>(args)...);
    };
}

// Usage
void delete_resource_handler(const User& user) {
    auto protected_handler = require_permission("delete", 
        [](const User& u) {
            // Only users with 'delete' permission can access
            return success_response();
        });
    
    return protected_handler(user);
}
```

---

#### B) Attribute-Based Access Control (ABAC)

**More granular - based on attributes:**

```cpp
#include <vector>
#include <algorithm>

struct User {
    int id;
    std::string department;
    int level;
};

struct Document {
    std::string department;
    int required_level;
    std::vector<int> shared_with;
};

bool can_access_document(const User& user, const Document& document) {
    // Check multiple attributes
    if (user.department == document.department) {
        return true;
    }
    
    if (user.level >= document.required_level) {
        return true;
    }
    
    if (std::find(document.shared_with.begin(), 
                  document.shared_with.end(), 
                  user.id) != document.shared_with.end()) {
        return true;
    }
    
    return false;
}
```

---

## 2. Encryption

### A) Data at Rest

**Encrypt stored data (database, files):**

```cpp
#include <string>
#include <vector>
#include <openssl/evp.h>
#include <openssl/aes.h>
#include <openssl/rand.h>
// Using Crypto++ or OpenSSL for encryption

class DataEncryptor {
private:
    std::vector<unsigned char> key;
    
public:
    DataEncryptor() {
        // Generate key (store securely, e.g., AWS KMS)
        key.resize(32);  // 256-bit key for AES
        RAND_bytes(key.data(), key.size());
    }
    
    std::vector<unsigned char> encrypt(const std::string& plaintext) {
        // Use AES-256-GCM for authenticated encryption
        EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
        
        std::vector<unsigned char> iv(12);  // 96-bit IV for GCM
        RAND_bytes(iv.data(), iv.size());
        
        std::vector<unsigned char> ciphertext(plaintext.size() + 16);  // +tag
        int len;
        
        EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, 
                          key.data(), iv.data());
        EVP_EncryptUpdate(ctx, ciphertext.data(), &len, 
                         (unsigned char*)plaintext.data(), plaintext.size());
        
        // Finalize and get auth tag
        EVP_EncryptFinal_ex(ctx, ciphertext.data() + len, &len);
        EVP_CIPHER_CTX_free(ctx);
        
        return ciphertext;
    }
    
    std::string decrypt(const std::vector<unsigned char>& ciphertext) {
        // Decrypt using stored key
        // Implementation similar to encrypt
        // Return decrypted plaintext
        return "decrypted_data";
    }
};

// Usage
DataEncryptor encryptor;
std::string sensitive_data = "user@example.com";
auto encrypted = encryptor.encrypt(sensitive_data);
db.store(encrypted);  // Store encrypted

// Later, retrieve and decrypt
auto decrypted = encryptor.decrypt(db.retrieve());
```

**Database encryption:**
- Transparent Data Encryption (TDE)
- Field-level encryption
- Full-disk encryption

---

### B) Data in Transit

**HTTPS/TLS - Encrypt data between client and server:**

```
┌────────┐                    ┌────────┐
│ Client │  ←──── TLS ─────→  │ Server │
└────────┘                    └────────┘
    ↑                              ↑
    └── Encrypted communication ───┘
```

**Enforce HTTPS:**
```cpp
#include <string>
// Using cpp-httplib or similar web framework
#include <httplib.h>

// Middleware to redirect HTTP to HTTPS
void redirect_to_https_middleware(const httplib::Request& req, 
                                  httplib::Response& res,
                                  std::function<void()> next) {
    if (req.get_header_value("X-Forwarded-Proto") != "https") {
        std::string url = "https://" + req.get_header_value("Host") + req.path;
        res.status = 301;
        res.set_header("Location", url);
        return;
    }
    next();  // Continue to next handler
}
```

**Certificate management:**
- Use Let's Encrypt (free SSL certificates)
- Auto-renewal
- Strong ciphers (TLS 1.2+)

---

### C) End-to-End Encryption

**Client encrypts → Server can't see → Client decrypts:**

```
WhatsApp, Signal model:
- Each user has public/private key pair
- Messages encrypted with recipient's public key
- Only recipient can decrypt with their private key
- Server only sees encrypted data
```

---

## 3. Network Security

### A) Firewalls

**Control traffic in/out:**

```
┌─────────────────────────────────┐
│        Firewall Rules           │
├─────────────────────────────────┤
│ Allow: Port 443 (HTTPS)         │
│ Allow: Port 80 (HTTP)           │
│ Deny: Port 22 (SSH) from public│
│ Allow: Port 22 from office IP   │
│ Deny: All other ports           │
└─────────────────────────────────┘
```

**AWS Security Groups:**
```yaml
Inbound Rules:
  - Type: HTTPS
    Protocol: TCP
    Port: 443
    Source: 0.0.0.0/0
  
  - Type: SSH
    Protocol: TCP
    Port: 22
    Source: 10.0.0.0/8  # Internal only
```

---

### B) VPC (Virtual Private Cloud)

**Isolate resources:**

```
┌────────────────────────────────────┐
│           VPC                      │
│  ┌──────────────┐  ┌────────────┐ │
│  │Public Subnet │  │Private Sub.││
│  │              │  │            ││
│  │ Load Balancer│  │ Database   ││
│  │ (Public IP)  │  │(No public  ││
│  │              │  │  IP)       ││
│  └──────┬───────┘  └─────┬──────┘ │
│         │                 │        │
└─────────┼─────────────────┼────────┘
          │                 │
   Internet Gateway    NAT Gateway
```

---

### C) DDoS Protection

**Distributed Denial of Service - Overwhelm system with traffic:**

**Mitigation strategies:**

1. **CDN (CloudFlare, AWS CloudFront)**
   - Absorb attack traffic
   - Caching reduces origin load

2. **Rate Limiting**
   - Limit requests per IP
   - Challenge suspicious traffic (CAPTCHA)

3. **Autoscaling**
   - Scale up to handle load
   - Expensive but buys time

4. **IP Blacklisting**
   - Block known malicious IPs
   - Geo-blocking (block countries)

5. **WAF (Web Application Firewall)**
   - Filter malicious requests
   - Block SQL injection, XSS

---

## 4. Application Security

### A) Input Validation

**NEVER trust user input:**

```python
# SQL Injection Prevention
# BAD:
query = f"SELECT * FROM users WHERE email = '{user_input}'"
# Attacker: ' OR '1'='1

# GOOD: Use parameterized queries
query = "SELECT * FROM users WHERE email = ?"
cursor.execute(query, (user_input,))
```

```python
# XSS Prevention
import html

# BAD:
output = f"<div>{user_input}</div>"
# Attacker: <script>alert('XSS')</script>

# GOOD: Escape HTML
output = f"<div>{html.escape(user_input)}</div>"
```

---

### B) CSRF Protection

**Cross-Site Request Forgery:**

**Attack:**
```html
<!-- Malicious site -->
<img src="https://bank.com/transfer?to=attacker&amount=1000">
<!-- User's browser automatically sends cookies! -->
```

**Prevention: CSRF Tokens:**
```python
from flask_wtf.csrf import CSRFProtect

csrf = CSRFProtect(app)

# Include token in forms
<form method="POST">
    <input type="hidden" name="csrf_token" value="{{ csrf_token }}">
</form>

# Server validates token
@app.route('/transfer', methods=['POST'])
@csrf.protect
def transfer():
    # Process transfer
    pass
```

---

### C) API Security

**Best practices:**

1. **API Keys:**
```python
@app.route('/api/data')
def get_data():
    api_key = request.headers.get('X-API-Key')
    
    if not validate_api_key(api_key):
        return {"error": "Invalid API key"}, 401
    
    return {"data": "..."}
```

2. **Rate Limiting** (Chapter 19)

3. **CORS (Cross-Origin Resource Sharing):**
```python
from flask_cors import CORS

# Allow specific origins
CORS(app, origins=['https://trusted-site.com'])

# Response headers:
Access-Control-Allow-Origin: https://trusted-site.com
Access-Control-Allow-Methods: GET, POST
```

4. **Input validation:**
```cpp
#include <string>
#include <regex>
#include <optional>
#include <nlohmann/json.hpp>

struct ValidationError {
    std::string field;
    std::string message;
};

class UserSchema {
public:
    static std::optional<ValidationError> validate(const nlohmann::json& data) {
        // Validate email
        if (!data.contains("email")) {
            return ValidationError{"email", "Email is required"};
        }
        
        std::string email = data["email"];
        std::regex email_pattern(R"([a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,})");
        if (!std::regex_match(email, email_pattern)) {
            return ValidationError{"email", "Invalid email format"};
        }
        
        // Validate age
        if (data.contains("age")) {
            int age = data["age"];
            if (age <= 0 || age >= 150) {
                return ValidationError{"age", "Age must be between 0 and 150"};
            }
        }
        
        return std::nullopt;  // No errors
    }
};

// Usage
auto error = UserSchema::validate(request_json);
if (error) {
    return error_response(400, error->message);
}
```

---

## 5. Data Security

### A) PII (Personally Identifiable Information)

**Sensitive data: Names, emails, SSN, credit cards**

**Handling:**
- Encrypt at rest
- Minimize storage (delete when not needed)
- Mask in logs: `user@example.com` → `u***@e***.com`
- GDPR/CCPA compliance

```cpp
#include <string>
#include <sstream>

std::string mask_email(const std::string& email) {
    size_t at_pos = email.find('@');
    if (at_pos == std::string::npos) return email;
    
    std::string username = email.substr(0, at_pos);
    std::string domain = email.substr(at_pos + 1);
    
    std::string masked_username = std::string(1, username[0]) + 
                                 "***" + 
                                 std::string(1, username.back());
    
    std::string masked_domain = std::string(1, domain[0]) + 
                               "***" + 
                               domain.substr(domain.length() - 3);
    
    return masked_username + "@" + masked_domain;
}

// Log safely
logger.info("User logged in: " + mask_email(user.email));
```

---

### B) Secrets Management

**NEVER hardcode secrets:**

```cpp
#include <string>
#include <cstdlib>
#include <aws/core/Aws.h>
#include <aws/secretsmanager/SecretsManagerClient.h>
#include <aws/secretsmanager/model/GetSecretValueRequest.h>

// BAD:
// const std::string api_key = "sk-12345abcdef";

// GOOD: Environment variables
std::string get_api_key_from_env() {
    const char* api_key = std::getenv("API_KEY");
    return api_key ? std::string(api_key) : "";
}

// BETTER: Secrets manager (AWS Secrets Manager)
std::string get_secret(const std::string& secret_name) {
    Aws::SDKOptions options;
    Aws::InitAPI(options);
    
    Aws::SecretsManager::SecretsManagerClient client;
    Aws::SecretsManager::Model::GetSecretValueRequest request;
    request.SetSecretId(secret_name);
    
    auto outcome = client.GetSecretValue(request);
    if (outcome.IsSuccess()) {
        return outcome.GetResult().GetSecretString();
    }
    
    Aws::ShutdownAPI(options);
    return "";
}
```

---

### C) Data Backup & Recovery

**3-2-1 Rule:**
- 3 copies of data
- 2 different storage types
- 1 offsite backup

```cpp
#include <string>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <cstdlib>
#include <aws/s3/S3Client.h>
#include <aws/s3/model/PutObjectRequest.h>

// Automated backups
void backup_database() {
    // Get timestamp
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t_now), "%Y%m%d_%H%M%S");
    std::string timestamp = ss.str();
    
    std::string backup_file = "backup_" + timestamp + ".sql";
    
    // Dump database (using system call or libpq)
    std::string cmd = "pg_dump mydb > " + backup_file;
    std::system(cmd.c_str());
    
    // Upload to S3
    Aws::S3::S3Client s3_client;
    Aws::S3::Model::PutObjectRequest request;
    request.SetBucket("backups-bucket");
    request.SetKey(backup_file);
    
    // Set body from file
    auto input_data = Aws::MakeShared<Aws::FStream>(
        "BackupStream", backup_file.c_str(), 
        std::ios_base::in | std::ios_base::binary
    );
    request.SetBody(input_data);
    
    auto outcome = s3_client.PutObject(request);
    
    // Encrypt
    encrypt_file(backup_file);
}

// Use cron or scheduler library to run backup_database() daily at 02:00
```

---

## 6. Monitoring & Incident Response

### A) Security Monitoring

**Track:**
- Failed login attempts
- Unusual traffic patterns
- Database access
- Admin actions

```cpp
#include <string>
#include <chrono>
#include <sw/redis++/redis.h>

using namespace sw::redis;

// Alert on suspicious activity
void detect_brute_force(int user_id) {
    auto redis = Redis("tcp://127.0.0.1:6379");
    std::string key = "failed_login:" + std::to_string(user_id);
    
    long long attempts = redis.incr(key);
    redis.expire(key, std::chrono::seconds(300));  // 5 minutes
    
    if (attempts >= 5) {
        // Alert security team
        send_alert("Potential brute force: " + std::to_string(user_id));
        
        // Lock account
        lock_account(user_id, std::chrono::seconds(900));  // 15 minutes
    }
}
```

---

### B) Audit Logs

**Record all important actions:**

```cpp
#include <string>
#include <chrono>
#include <nlohmann/json.hpp>

void log_action(int user_id, 
                const std::string& action,
                const std::string& resource,
                const nlohmann::json& details,
                const httplib::Request& request) {
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::system_clock::to_time_t(now);
    
    nlohmann::json log_entry = {
        {"timestamp", timestamp},
        {"user_id", user_id},
        {"action", action},
        {"resource", resource},
        {"ip_address", request.remote_addr},
        {"user_agent", request.get_header_value("User-Agent")},
        {"details", details}
    };
    
    audit_log.insert(log_entry);
}

// Usage with web framework
void delete_user_handler(const httplib::Request& req, 
                        httplib::Response& res,
                        int user_id) {
    nlohmann::json request_body = nlohmann::json::parse(req.body);
    
    log_action(
        current_user.id,
        "DELETE_USER",
        "user:" + std::to_string(user_id),
        {{"reason", request_body["reason"]}},
        req
    );
    
    // Perform deletion
    db.delete_user(user_id);
}
```

---

### C) Incident Response Plan

**When breach happens:**

1. **Detect** - Monitoring alerts
2. **Contain** - Isolate affected systems
3. **Eradicate** - Remove threat
4. **Recover** - Restore services
5. **Review** - Post-mortem

---

## 7. Security Checklist

### Application Level
- [ ] Use HTTPS everywhere
- [ ] Implement authentication (JWT/OAuth)
- [ ] Validate all inputs
- [ ] Use parameterized queries (prevent SQL injection)
- [ ] Escape output (prevent XSS)
- [ ] CSRF protection
- [ ] Rate limiting
- [ ] Strong password policy
- [ ] MFA for admin accounts

### Network Level
- [ ] Firewall rules configured
- [ ] VPC/Private subnets for databases
- [ ] DDoS protection (CloudFlare/AWS Shield)
- [ ] WAF rules
- [ ] Security groups restrict access

### Data Level
- [ ] Encrypt data at rest
- [ ] Encrypt data in transit (TLS)
- [ ] Secrets in vault (not code)
- [ ] PII minimization
- [ ] Regular backups
- [ ] Access logging

### Infrastructure Level
- [ ] Keep software updated
- [ ] Least privilege principle
- [ ] Multi-factor authentication
- [ ] Regular security audits
- [ ] Vulnerability scanning
- [ ] Penetration testing

---

## Key Takeaways

✅ **Defense in depth** - Multiple layers of security
✅ **Least privilege** - Give minimum necessary access
✅ **Assume breach** - Plan for when (not if) you're breached
✅ **Encrypt everything** - At rest and in transit
✅ **Never trust user input** - Validate, sanitize, escape
✅ **Monitor & log** - Detect attacks early

---

## Interview Tips

1. **Start with authentication/authorization** - Fundamental
2. **Mention HTTPS/TLS** - Always encrypt in transit
3. **Discuss SQL injection/XSS** - Common vulnerabilities
4. **Talk about DDoS protection** - Scalability + security
5. **Least privilege principle** - Shows security mindset

---

## Practice Questions

1. How would you secure an API?
2. How to prevent SQL injection?
3. What's the difference between authentication and authorization?
4. How would you handle a security breach?
5. How to store passwords securely?

---

**Next:** Chapter 21 - Monitoring & Observability
