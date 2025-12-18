# Chapter 8: Content Delivery Networks (CDN)

## What is a CDN?

A **Content Delivery Network (CDN)** is a network of servers distributed globally that cache and deliver your content from locations closest to users.

**Think of it as:** Instead of one restaurant, having franchises worldwide. Users get served from the nearest location!

```
Without CDN:
User in Tokyo → Requests image → US Server (10,000 km away) → 500ms latency 😞

With CDN:
User in Tokyo → Requests image → Tokyo CDN (local) → 10ms latency ⚡
```

---

## Why Use a CDN?

### 1. **Reduced Latency**
```
Distance matters in networking!

New York → California: ~100ms
New York → Australia: ~300ms
New York → Tokyo: ~200ms

With CDN: User → Nearest server → <50ms globally
```

### 2. **Reduced Bandwidth Costs**
```
Your server bandwidth: $0.10/GB
CDN bandwidth: $0.02/GB (cached, cheaper)
10 TB/month → Save $800/month!
```

### 3. **Handle Traffic Spikes**
```
Black Friday: 100,000 requests/sec
Your server: Crashes 💥
CDN: Handles easily ✅
```

### 4. **DDoS Protection**
```
DDoS attack → CDN absorbs traffic
Your origin server: Protected 🛡️
```

### 5. **Improved SEO**
```
Google ranking factors:
- Page speed ✅ (CDN makes it faster)
- Mobile performance ✅
```

---

## How CDNs Work

### Basic Flow

```
1. User requests: https://example.com/cat.jpg
2. DNS resolves to nearest CDN edge server
3. CDN checks cache:
   - If cached (HIT): Return image ⚡ Fast!
   - If not cached (MISS): Fetch from origin → Cache → Return
4. Future requests: Served from cache
```

### Architecture

```
                    [Your Origin Server]
                            ↑
                    (Initial request)
                            |
        +-------------------+-------------------+
        ↓                   ↓                   ↓
    CDN Edge           CDN Edge            CDN Edge
    (New York)         (London)            (Tokyo)
        ↓                   ↓                   ↓
    US Users          EU Users            Asia Users
```

---

## CDN Cache Behavior

### Cache HIT vs MISS

**Cache HIT (90%+ of requests):**
```
User → CDN Edge Server (has file) → Return immediately ⚡
Latency: 10-50ms
Origin server: Not contacted
```

**Cache MISS (first request or expired):**
```
User → CDN Edge Server (doesn't have file) → Origin Server → Return → Cache
Latency: 200-500ms (one-time penalty)
Origin server: Contacted once
```

**Cache HIT Ratio:**
```
Cache Hit Ratio = Cache Hits / Total Requests × 100%

Good: > 90%
Okay: 70-90%
Bad: < 70% (need to optimize caching)
```

---

## Cache Control Headers

### 1. Cache-Control

**Set how long to cache:**
```http
Cache-Control: max-age=86400
(Cache for 24 hours)
```

**Common directives:**
```http
# Cache for 1 year (static assets)
Cache-Control: max-age=31536000, public

# Never cache (dynamic content)
Cache-Control: no-cache, no-store, must-revalidate

# Cache, but revalidate
Cache-Control: max-age=3600, must-revalidate
```

---

### 2. Expires

**Legacy way to set expiration:**
```http
Expires: Wed, 21 Oct 2026 07:28:00 GMT
```

**Note:** `Cache-Control` is preferred (more flexible)

---

### 3. ETag (Entity Tag)

**Validate if content changed:**
```http
# Server sends ETag
ETag: "abc123"

# Client request with If-None-Match
If-None-Match: "abc123"

# Server response
- If unchanged: 304 Not Modified (no body, save bandwidth!)
- If changed: 200 OK (new content)
```

**Example:**
```cpp
#include <string>
#include <openssl/md5.h>
#include <iomanip>
#include <sstream>

// Server side
std::string calculate_etag(const std::string& data) {
    unsigned char digest[MD5_DIGEST_LENGTH];
    MD5((unsigned char*)data.c_str(), data.size(), digest);
    
    std::ostringstream oss;
    for (int i = 0; i < MD5_DIGEST_LENGTH; i++) {
        oss << std::hex << std::setw(2) << std::setfill('0') << (int)digest[i];
    }
    return oss.str();
}

Response get_data(const Request& request) {
    std::string data = get_latest_data();
    std::string etag = calculate_etag(data);
    
    if (request.headers["If-None-Match"] == etag) {
        return Response(304);  // Not modified
    }
    
    Response response(200, data);
    response.headers["ETag"] = etag;
    return response;
}
```

---

### 4. Last-Modified

**Timestamp-based validation:**
```http
# Server
Last-Modified: Wed, 15 Nov 2024 12:00:00 GMT

# Client
If-Modified-Since: Wed, 15 Nov 2024 12:00:00 GMT

# Server response
- If not modified since: 304 Not Modified
- If modified: 200 OK (new content)
```

---

## What to Cache on CDN

### ✅ Perfect for CDN

**1. Static Assets**
```
- Images (.jpg, .png, .svg, .webp)
- CSS files (.css)
- JavaScript files (.js)
- Fonts (.woff, .woff2, .ttf)
- Videos (.mp4, .webm)
- PDFs, downloads
```

**Cache settings:**
```http
Cache-Control: max-age=31536000, immutable
```

---

**2. Versioned Files**
```
style.v1.2.3.css → Cache forever ✅
style.css → Cache short time (can change)
```

**Better naming:**
```
# With hash (best!)
style.a3f2b1c.css → Cache forever, new version = new hash

# With version
style.v2.css → Cache forever, increment version on changes
```

---

**3. API Responses (With Care)**
```
# Public data that changes infrequently
GET /api/products → Cache 5 minutes
GET /api/categories → Cache 1 hour

# User-specific data
GET /api/user/profile → Don't cache (or cache with Vary: Cookie)
```

---

### ❌ Don't Cache

**1. User-Specific Content**
```
- Dashboard data
- Shopping cart
- Private messages
- Account settings
```

**2. Frequently Changing Data**
```
- Stock prices
- Live scores
- Real-time feeds
```

**3. Sensitive Data**
```
- Credit card info
- Passwords
- Private documents
```

---

## CDN Caching Strategies

### 1. Cache-First (Default)

```
Request → Check CDN cache
         → If HIT: Return
         → If MISS: Fetch from origin → Cache → Return
```

**Use:** Static assets, rarely changing content

---

### 2. Origin-First (Bypass Cache)

```
Request → Always fetch from origin → Update cache
```

**Use:** When you need latest data but want to update cache

---

### 3. Stale-While-Revalidate

```
Request → Return cached version (even if expired)
         → Background: Fetch fresh version → Update cache
```

```http
Cache-Control: max-age=3600, stale-while-revalidate=86400
```

**Benefits:**
- Always fast (serve stale)
- Stay relatively fresh (update in background)

**Use:** Content where slight staleness is acceptable (blog posts, product listings)

---

### 4. Stale-If-Error

```
If origin server is down → Serve stale cache
Better stale data than error page!
```

```http
Cache-Control: max-age=3600, stale-if-error=86400
```

---

## Cache Invalidation (Purging)

**Problem:** You update content, but CDN still serves old version

### 1. Wait for Expiration
```
Set short TTL (Time To Live)
Cache-Control: max-age=300  (5 minutes)

Pros: Simple
Cons: Stale data for 5 minutes
```

---

### 2. Manual Purge

**Purge specific URLs:**
```bash
# Cloudflare
curl -X POST "https://api.cloudflare.com/client/v4/zones/{zone_id}/purge_cache" \
  -H "Authorization: Bearer {token}" \
  -d '{"files":["https://example.com/style.css"]}'

# AWS CloudFront
aws cloudfront create-invalidation \
  --distribution-id E1234567 \
  --paths "/style.css" "/images/*"
```

**Pros:** Immediate update
**Cons:** Costs money (per purge), complex

---

### 3. Cache Keys with Versions

**Best practice: Version your assets**

```html
<!-- Old version -->
<link rel="stylesheet" href="/style.css?v=1">

<!-- Update CSS, increment version -->
<link rel="stylesheet" href="/style.css?v=2">
```

**Even better: Hash-based:**
```html
<link rel="stylesheet" href="/style.a3f2b1c.css">
```

**Benefits:**
- No purging needed
- Cache forever (immutable)
- Users always get correct version

---

### 4. Surrogate Keys (Grouped Purging)

**Tag related content:**
```http
Surrogate-Key: product-123 category-shoes
```

**Purge by tag:**
```bash
# Purge all product-123 content
curl -X POST "api.cdn.com/purge" -d '{"tags":["product-123"]}'
```

---

## Popular CDN Providers

### 1. Cloudflare (Most Popular)

**Strengths:**
- ✅ Free tier (generous)
- ✅ 200+ edge locations
- ✅ DDoS protection
- ✅ Web Application Firewall (WAF)
- ✅ Easy setup
- ✅ Analytics dashboard

**Pricing:**
- Free: Unlimited bandwidth, basic features
- Pro: $20/month
- Business: $200/month

**Use case:** Small to large sites, best free option

---

### 2. AWS CloudFront

**Strengths:**
- ✅ 400+ edge locations
- ✅ Integrates with AWS (S3, EC2, Lambda@Edge)
- ✅ Custom SSL certificates
- ✅ Real-time logs

**Pricing:**
- Pay per GB: $0.085/GB (first 10 TB)
- Decreases with volume

**Use case:** AWS-heavy architectures

---

### 3. Fastly

**Strengths:**
- ✅ Real-time purging (instant)
- ✅ Edge computing (VCL scripting)
- ✅ Great for dynamic content
- ✅ Excellent performance

**Pricing:**
- Pay per GB + requests
- More expensive than others

**Use case:** High-performance sites, edge computing needs

---

### 4. Akamai

**Strengths:**
- ✅ Largest network (300,000+ servers)
- ✅ Enterprise-grade
- ✅ Best performance
- ✅ Advanced features

**Pricing:**
- Enterprise only (expensive)
- Custom contracts

**Use case:** Fortune 500, high-scale enterprises

---

### 5. Vercel Edge Network

**Strengths:**
- ✅ Optimized for Next.js/Vercel apps
- ✅ Automatic caching
- ✅ Serverless functions at edge
- ✅ Simple deployment

**Use case:** Next.js applications

---

## CDN Configuration Example

### Cloudflare Setup

**1. Add Site:**
```
1. Sign up at cloudflare.com
2. Add your domain (example.com)
3. Update nameservers at your registrar
4. Done! Traffic now routes through Cloudflare
```

**2. Page Rules:**
```
# Cache everything on /static/*
URL: example.com/static/*
Settings: Cache Level = Cache Everything

# Bypass cache for /api/*
URL: example.com/api/*
Settings: Cache Level = Bypass
```

**3. Cache Settings:**
```
Browser Cache TTL: 4 hours
Crawler Hints: On
Always Online: On (serve stale if origin down)
```

---

### Origin Server Configuration

**Nginx:**
```nginx
server {
    location ~* \.(jpg|jpeg|png|gif|ico|css|js)$ {
        expires 1y;
        add_header Cache-Control "public, immutable";
    }
    
    location /api/ {
        add_header Cache-Control "no-cache, no-store, must-revalidate";
    }
}
```

**Express.js:**
```javascript
const express = require('express');
const app = express();

// Static files - cache 1 year
app.use('/static', express.static('public', {
    maxAge: '1y',
    immutable: true
}));

// API - no cache
app.use('/api', (req, res, next) => {
    res.set('Cache-Control', 'no-cache, no-store, must-revalidate');
    next();
});
```

---

## Advanced CDN Features

### 1. Edge Functions (Edge Computing)

**Run code at CDN edge (close to users)**

```javascript
// Cloudflare Workers
addEventListener('fetch', event => {
    event.respondWith(handleRequest(event.request))
})

async function handleRequest(request) {
    const url = new URL(request.url)
    
    // A/B testing at edge
    const variant = Math.random() < 0.5 ? 'A' : 'B'
    url.pathname = `/variants/${variant}${url.pathname}`
    
    return fetch(url)
}
```

**Use cases:**
- A/B testing
- Authentication
- Geolocation-based content
- Request/response modification

---

### 2. Image Optimization

**Automatic image optimization:**

```html
<!-- Cloudflare Image Resizing -->
<img src="/cdn-cgi/image/width=800,quality=85/image.jpg">

<!-- AWS CloudFront + Lambda@Edge -->
<img src="https://cdn.example.com/image.jpg?w=800&q=85">
```

**Features:**
- Auto WebP/AVIF conversion
- Responsive images
- Compression
- Resizing on-the-fly

---

### 3. Video Streaming

**Adaptive bitrate streaming:**

```
CDN detects user's bandwidth:
- Fast connection: Stream 1080p
- Medium: Stream 720p
- Slow: Stream 480p
```

---

### 4. Bot Protection

```
CDN identifies bots:
- Good bots (Google): Allow ✅
- Bad bots (scrapers): Block ❌
- DDoS: Rate limit or challenge
```

---

## Performance Optimization

### 1. Compression

**Enable Gzip/Brotli compression:**

```nginx
# Nginx
gzip on;
gzip_types text/plain text/css application/json application/javascript;
gzip_min_length 1000;
```

**Savings:**
```
HTML: 100 KB → 20 KB (80% reduction)
CSS: 50 KB → 10 KB (80% reduction)
JS: 200 KB → 60 KB (70% reduction)
```

---

### 2. HTTP/2 & HTTP/3

**Multiple files in parallel:**

```
HTTP/1.1: 6 files at once (bottleneck)
HTTP/2: 100+ files at once ✅
HTTP/3: Even faster (UDP-based)
```

**Enable in CDN settings (usually automatic)**

---

### 3. Minification

**Remove whitespace, comments:**

```javascript
// Before (10 KB)
function calculateTotal(items) {
    let total = 0;
    for (let item of items) {
        total += item.price;
    }
    return total;
}

// After (2 KB)
function calculateTotal(e){let t=0;for(let l of e)t+=l.price;return t}
```

**Tools:** UglifyJS, Terser, cssnano

---

### 4. Prefetch/Preload

**Load critical resources early:**

```html
<!-- Preload critical CSS -->
<link rel="preload" href="/critical.css" as="style">

<!-- Prefetch next page -->
<link rel="prefetch" href="/next-page.html">

<!-- DNS prefetch for external domains -->
<link rel="dns-prefetch" href="https://analytics.example.com">
```

---

## Monitoring CDN Performance

### Key Metrics

**1. Cache Hit Ratio**
```
Target: > 90%
Formula: Cache Hits / Total Requests × 100%
```

**2. Bandwidth Savings**
```
Cached Bandwidth / Total Bandwidth × 100%
```

**3. Origin Load**
```
Should be < 10% of total requests (rest from cache)
```

**4. Latency by Region**
```
Check P95 latency:
North America: < 50ms
Europe: < 50ms
Asia: < 100ms
```

**5. Error Rates**
```
5xx errors from origin
4xx errors (404, etc.)
```

---

### Tools

- **Cloudflare Analytics** - Built-in dashboard
- **AWS CloudWatch** - CloudFront metrics
- **GTmetrix** - Test site speed
- **WebPageTest** - Detailed performance analysis
- **Pingdom** - Monitor uptime and speed

---

## Real-World Example: Image-Heavy Website

### Without CDN
```
Origin Server (US):
- 10,000 images
- 1 million requests/day
- Bandwidth: 10 TB/month
- Cost: $1,000/month
- Global latency: 200-500ms
```

### With CDN
```
Origin Server + CDN:
- Origin: ~1000 requests/day (99% cache hit)
- CDN: 999,000 requests/day (cached)
- Bandwidth cost: $200/month (80% reduction)
- Global latency: 20-50ms (10x faster)
- Handles traffic spikes easily
```

**Implementation:**
```html
<!-- Before -->
<img src="https://origin.example.com/images/cat.jpg">

<!-- After -->
<img src="https://cdn.example.com/images/cat.jpg">
```

**Configuration:**
```
1. Point cdn.example.com CNAME to CDN
2. Set Cache-Control: max-age=31536000
3. Use versioned URLs: /images/cat.v2.jpg
4. Enable image optimization at CDN
```

---

## CDN Security

### 1. HTTPS Everywhere

```
Always use HTTPS for CDN
- Free SSL with Let's Encrypt
- Prevent MITM attacks
```

---

### 2. Token Authentication

**Protect private content:**

```cpp
#include <string>
#include <chrono>
#include <openssl/hmac.h>
#include <iomanip>
#include <sstream>

std::string generate_cdn_url(const std::string& file_path, 
                             const std::string& secret, 
                             int expiry = 3600) {
    auto now = std::chrono::system_clock::now();
    auto epoch = std::chrono::system_clock::to_time_t(now);
    int64_t expires = epoch + expiry;
    
    // Generate HMAC-SHA256
    std::string message = file_path + std::to_string(expires);
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int digest_len;
    
    HMAC(EVP_sha256(), 
         secret.c_str(), secret.size(),
         (unsigned char*)message.c_str(), message.size(),
         digest, &digest_len);
    
    // Convert to hex
    std::ostringstream token_stream;
    for (unsigned int i = 0; i < digest_len; i++) {
        token_stream << std::hex << std::setw(2) << std::setfill('0') 
                    << (int)digest[i];
    }
    std::string token = token_stream.str();
    
    return "https://cdn.example.com" + file_path + 
           "?token=" + token + "&expires=" + std::to_string(expires);
}

// Generate: /private/video.mp4?token=abc123&expires=1672531200
// CDN validates token before serving
```

---

### 3. Hotlink Protection

**Prevent others from using your CDN:**

```nginx
# Only allow from your domain
location /images/ {
    valid_referers none blocked example.com *.example.com;
    if ($invalid_referer) {
        return 403;
    }
}
```

---

### 4. Rate Limiting

```
Limit requests per IP:
- 100 requests/minute (normal users)
- Block if exceeded
```

---

## Common Mistakes

❌ **Not versioning assets** - Old cached files persist
❌ **Caching user-specific content** - Privacy issues!
❌ **No monitoring** - Can't optimize cache hit ratio
❌ **Short TTL on static assets** - Wastes cache potential
❌ **Not enabling compression** - Slow downloads
❌ **Forgetting to purge** - Users see stale content
❌ **Not using CDN for all static assets** - Partial benefit

---

## Best Practices

✅ **Version all assets** - style.abc123.css (hash-based)
✅ **Long TTL for static files** - Cache 1 year, version on change
✅ **Enable compression** - Gzip/Brotli for text files
✅ **Use CDN for everything static** - Images, CSS, JS, fonts
✅ **Monitor cache hit ratio** - Aim for > 90%
✅ **Set proper Cache-Control headers** - Control caching behavior
✅ **Enable HTTP/2+** - Parallel loading
✅ **Use image optimization** - Auto WebP, resizing

---

## Key Takeaways

✅ CDN dramatically reduces latency (10x faster globally)
✅ Reduces bandwidth costs (50-80% savings)
✅ Handles traffic spikes effortlessly
✅ Provides DDoS protection
✅ Cache hit ratio > 90% is the goal
✅ Version assets for easy cache invalidation
✅ Cloudflare offers excellent free tier
✅ Use CDN for ALL static content (images, CSS, JS)

## Next Steps

Continue to **09_Microservices.md** to learn about breaking monoliths into services!
