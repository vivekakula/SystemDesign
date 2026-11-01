# Video Streaming and Recommendations: Interview Sheet

Detailed reference: [18_Design_Netflix.md](../18_Design_Netflix.md)
Runnable C++17 demo: [streaming.cpp](cpp_demos/streaming.cpp)

## 1. Problem

Design a subscription video service for browsing a catalog, playing titles, and resuming across devices with personalized recommendations.

## 2. Requirements

Support catalog search, playback with adaptive quality, profiles, watch progress, and recommendations. Prioritize playback startup and smooth delivery. Exclude live TV and offline downloads initially.

## 3. Actors

Subscriber, profile, playback device, content operator, recommendation pipeline, and CDN.

## 4. Use Cases

Browse/search titles; request playback; receive a manifest; send progress; resume on another device; request recommendations.

## 5. Entities

Subscriber, Profile, Title, Rendition, PlaybackSession, WatchProgress, and Recommendation.

## 6. Relationships

A subscriber owns profiles. A title has multiple renditions. A profile has watch progress and recommendations. A playback session references a profile and title.

## 7. UML

```mermaid
classDiagram
    Subscriber "1" --> "1..*" Profile
    Title "1" *-- "1..*" Rendition
    Profile "1" --> "0..*" WatchProgress
    PlaybackSession --> Title
    Profile --> Recommendation
```

## 8. Responsibilities

Catalog service owns metadata; playback service authorizes and returns manifests; CDN serves segments; progress service records checkpoints; recommendation service ranks candidates. C++ sketch:

```cpp
#include <string>
#include <vector>

struct Title { std::string id; std::string name; };
struct WatchProgress { std::string profileId; std::string titleId; int positionSeconds; };

class ResumeService {
public:
    WatchProgress saveProgress(const WatchProgress& progress);
};
```

## 9. Patterns

Use adaptive bitrate streaming, event-driven progress ingestion, and offline/batch recommendation computation with online ranking where needed.

## 10. Services

Catalog/search, identity/profile, playback authorization, manifest, CDN/origin, progress, recommendation, and experimentation/metrics services.

## 11. Database

Use relational or document storage for catalog metadata, key-value storage for recent progress, object storage for media, and separate analytical storage for viewing events. Recommendation features are derived data.

## 12. Concurrency

Devices can update the same profile concurrently. Use event timestamps or versioning to avoid old progress overwriting newer progress. Make playback and billing events idempotent.

## 13. Scalability

Video delivery dominates bandwidth. Cache segments near users with a CDN; pre-position popular content where justified. Keep metadata APIs separate from media delivery and autoscale based on regional traffic.

## 14. Extensions

Add offline downloads, live programming, reviews, or richer personalization only after defining licensing, privacy, and consistency requirements.