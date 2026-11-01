# URL Shortener: Interview Sheet

Detailed reference: [14_Design_URL_Shortener.md](../14_Design_URL_Shortener.md)
Runnable C++17 demo: [url_shortener.cpp](cpp_demos/url_shortener.cpp)

## 1. Problem

Turn a long URL into a short code and redirect visitors to the original destination.

## 2. Requirements

Create unique links and resolve them quickly. Consider optional custom aliases, expiry, abuse prevention, and click analytics. Redirect reads greatly outnumber writes; links must not silently map to the wrong destination.

## 3. Actors

Link creator, visitor, service operator, and abuse-detection system.

## 4. Use Cases

Create a link; resolve a code and redirect; expire or disable a link; inspect aggregate click counts.

## 5. Entities

ShortLink(code, destination, createdAt, expiresAt, ownerId), ClickEvent, and AbuseDecision.

## 6. Relationships

Each code identifies one short link. A short link may have many click events. An owner may create many links; ownership can be omitted if accounts are out of scope.

## 7. UML

```mermaid
classDiagram
    ShortLink "1" --> "0..*" ClickEvent : records
    LinkService ..> ShortLink : creates
    RedirectService ..> ShortLink : resolves
    RedirectService ..> ClickEvent : emits
```

## 8. Responsibilities

Link service validates input and allocates codes; redirect service resolves and returns a redirect; analytics consumes click events asynchronously. C++ interface sketch:

```cpp
#include <optional>
#include <string>

struct ShortLink {
    std::string code;
    std::string destination;
};

class LinkService {
public:
    ShortLink create(const std::string& destination);
    std::optional<std::string> resolve(const std::string& code);
};
```

## 9. Patterns

Use an allocator strategy for unique codes. Cache-aside can accelerate hot redirects; asynchronous event processing keeps analytics off the redirect critical path.

## 10. Services

Create API, redirect API, code allocator, link store, cache, and analytics pipeline. Keep redirect handling stateless so it can scale horizontally.

## 11. Database

Use a unique index on `code`; store destination, expiry, and creation metadata. Keep raw click events separate from link records and aggregate them asynchronously.

## 12. Concurrency

Code allocation must handle collisions atomically. Custom aliases need uniqueness checks. Expiry and deletion must be consistent across cache and storage. Deduplicate analytics events if retries can occur.

## 13. Scalability

Expect far more redirects than link creations. Cache popular codes, partition by code, replicate reads, and protect the backing store from cache stampedes. Set retention and backup policies.

## 14. Extensions

Add custom domains, link previews, per-owner quotas, abuse detection, or detailed analytics when required.