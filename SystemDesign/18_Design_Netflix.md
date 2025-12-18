# Chapter 18: Design Netflix

## Problem Statement

Design a video streaming and recommendation platform like Netflix where users can:
- Browse catalog of movies and TV shows
- Stream videos with adaptive quality
- Get personalized recommendations
- Resume watching from where they left off
- Rate and review content

**Scale:**
- 230 million subscribers worldwide
- 1 billion hours watched per week
- 100,000 titles in catalog
- Terabytes of new content added monthly

---

## Step 1: Requirements Clarification

### Functional Requirements

✅ **Core features:**
- Browse content catalog (search, filter, categories)
- Stream videos (adaptive bitrate)
- Personalized recommendations
- User profiles and watch history
- Continue watching / bookmarks
- Ratings and reviews
- Multiple quality options (HD, 4K)

✅ **Out of scope:**
- Content creation tools
- Live TV
- Gaming
- Downloads for offline viewing

---

### Non-Functional Requirements

✅ **High availability** - 99.99% uptime
✅ **Low latency** - Fast video start (< 2 seconds)
✅ **Smooth playback** - No buffering
✅ **Scalability** - Millions of concurrent streams
✅ **Personalization** - Accurate recommendations
✅ **Cost efficiency** - CDN and storage costs

---

## Step 2: Capacity Estimation

### Traffic

```
Active subscribers: 230M
Daily active users: 40% = 92M
Average watch time: 2 hours/day

Concurrent streams (peak evening):
- 20% watching simultaneously = 18.4M concurrent streams
- Peak hour bandwidth needed
```

---

### Storage

**Content Library:**
```
100,000 titles
Average movie: 2 hours
Average bitrate: 5 Mbps (1080p)

Per movie: 2 hours × 5 Mbps = 10 Mb/sec × 7200 sec = 72,000 Mb = 9 GB

Multiple qualities:
- 4K: 25 Mbps = 22.5 GB
- 1080p: 8 Mbps = 7.2 GB
- 720p: 5 Mbps = 4.5 GB
- 480p: 2.5 Mbps = 2.25 GB
- Total per title: ~36 GB

Total library: 100,000 × 36 GB = 3.6 PB

With 3 replicas: ~11 PB
```

---

### Bandwidth

```
18.4M concurrent streams × 5 Mbps (average) = 92,000 Gbps = 92 Tbps

Cost optimization:
- Use CDN (edge caching)
- Pre-fetch popular content
- P2P streaming for some regions
```

---

## Step 3: System Interface (API Design)

### Browse Content
```
GET /api/v1/browse?category=action&limit=20&offset=0

Response: 200 OK
{
  "content": [
    {
      "content_id": "movie_123",
      "title": "Action Movie",
      "thumbnail": "https://cdn.netflix.com/thumbnails/123.jpg",
      "rating": 4.5,
      "duration": 7200,
      "genres": ["action", "thriller"]
    }
  ]
}
```

---

### Get Recommendations
```
GET /api/v1/recommendations?user_id=12345&limit=20

Response: 200 OK
{
  "recommendations": [
    {
      "content_id": "movie_456",
      "title": "Recommended Movie",
      "match_score": 95,  // % match
      "reason": "Because you watched: Similar Movie"
    }
  ]
}
```

---

### Stream Video
```
GET /api/v1/stream/{content_id}/manifest.m3u8

Response: 200 OK (HLS Manifest)
#EXTM3U
#EXT-X-STREAM-INF:BANDWIDTH=8000000,RESOLUTION=1920x1080
1080p/playlist.m3u8
#EXT-X-STREAM-INF:BANDWIDTH=5000000,RESOLUTION=1280x720
720p/playlist.m3u8
```

---

### Update Watch Progress
```
POST /api/v1/watch-progress
{
  "user_id": "12345",
  "content_id": "movie_123",
  "timestamp": 3600,  // seconds
  "completed": false
}

Response: 200 OK
```

---

## Step 4: Database Design

### PostgreSQL (Relational)

**Content Table:**
```sql
CREATE TABLE content (
    content_id VARCHAR(50) PRIMARY KEY,
    title VARCHAR(200) NOT NULL,
    description TEXT,
    release_year INT,
    duration INT,  -- seconds
    content_type VARCHAR(20),  -- movie, series
    rating DECIMAL(2,1),
    thumbnail_url VARCHAR(500),
    video_url VARCHAR(500),
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    
    INDEX idx_title (title),
    INDEX idx_release_year (release_year)
);
```

**Genres/Tags (Many-to-Many):**
```sql
CREATE TABLE genres (
    genre_id INT PRIMARY KEY AUTO_INCREMENT,
    name VARCHAR(50) UNIQUE
);

CREATE TABLE content_genres (
    content_id VARCHAR(50),
    genre_id INT,
    PRIMARY KEY (content_id, genre_id),
    FOREIGN KEY (content_id) REFERENCES content(content_id),
    FOREIGN KEY (genre_id) REFERENCES genres(genre_id)
);
```

---

### Cassandra (NoSQL - User Activity)

**Watch History:**
```cql
CREATE TABLE watch_history (
    user_id UUID,
    content_id VARCHAR,
    watched_at TIMESTAMP,
    progress INT,  -- seconds watched
    completed BOOLEAN,
    PRIMARY KEY (user_id, watched_at)
) WITH CLUSTERING ORDER BY (watched_at DESC);
```

**Ratings:**
```cql
CREATE TABLE ratings (
    user_id UUID,
    content_id VARCHAR,
    rating INT,  -- 1-5 stars
    rated_at TIMESTAMP,
    PRIMARY KEY (content_id, user_id)
);
```

---

### Redis (Cache)

**Popular Content:**
```
Key: trending:movies
Value: [content_id1, content_id2, ...]
TTL: 1 hour
```

**User Session:**
```
Key: session:{user_id}
Value: {profile_id, device_type, active}
TTL: 24 hours
```

---

## Step 5: High-Level Design

```
┌─────────────┐
│   Client    │
└──────┬──────┘
       │
       ▼
┌─────────────────┐
│      CDN        │ ← Video streaming (90% of traffic)
└─────────────────┘
       │
       ▼
┌─────────────────┐
│ Load Balancer   │
└────────┬────────┘
         │
         ▼
┌─────────────────────────┐
│   API Servers           │
└────┬─────────────┬──────┘
     │             │
     ▼             ▼
┌──────────┐  ┌─────────────┐
│PostgreSQL│  │  Cassandra  │
│(Metadata)│  │ (User Data) │
└──────────┘  └─────────────┘
     │
     ▼
┌─────────────────────────┐
│  ML/Recommendation      │
│  Service (Spark)        │
└─────────────────────────┘
```

---

## Step 6: Detailed Design

### 6.1 Content Delivery (CDN Strategy)

**Netflix Open Connect:**

```
        ┌──────────────┐
        │    Origin    │
        │   Servers    │
        └───────┬──────┘
                │
     ┌──────────┼──────────┐
     │          │          │
     ▼          ▼          ▼
┌─────────┐ ┌─────────┐ ┌─────────┐
│ CDN Pop │ │ CDN Pop │ │ CDN Pop │
│ (US)    │ │ (EU)    │ │ (Asia)  │
└─────────┘ └─────────┘ └─────────┘
     │
     ▼
┌─────────┐
│  ISP    │
│ Cache   │  ← Netflix appliances inside ISPs
└─────────┘
     │
     ▼
┌─────────┐
│  User   │
└─────────┘
```

**Strategy:**
1. **Pre-populate CDN edges** with popular content
2. **ISP partnerships** - Place Netflix cache servers inside ISPs
3. **Predictive caching** - Upload new season to CDN before release
4. **Regional variations** - Different content popular in different regions

---

### 6.2 Adaptive Streaming

**How Netflix Adjusts Quality:**

```cpp
#include <string>
#include <unordered_map>
#include <vector>
#include <algorithm>

class AdaptiveStreaming {
private:
    std::unordered_map<std::string, long long> qualities;
    
public:
    AdaptiveStreaming() {
        qualities = {
            {"4K", 25'000'000},     // 25 Mbps
            {"1080p", 8'000'000},   // 8 Mbps
            {"720p", 5'000'000},    // 5 Mbps
            {"480p", 2'500'000},    // 2.5 Mbps
            {"360p", 1'000'000}     // 1 Mbps
        };
    }
    
    std::string select_quality(long long bandwidth, int buffer_length) {
        /*
         * bandwidth: Current measured bandwidth (bps)
         * buffer_length: Seconds of video buffered
         */
        // If buffer is low, reduce quality
        if (buffer_length < 10) {
            return get_quality_for_bandwidth(bandwidth * 0.8);
        }
        
        // If buffer is healthy, try to increase quality
        else if (buffer_length > 30) {
            return get_quality_for_bandwidth(bandwidth * 1.2);
        }
        
        // Stable - maintain current quality
        else {
            return get_quality_for_bandwidth(bandwidth);
        }
    }
    
    std::string get_quality_for_bandwidth(long long bandwidth) {
        // Check qualities in order (highest to lowest)
        std::vector<std::pair<std::string, long long>> sorted_qualities = {
            {"4K", 25'000'000},
            {"1080p", 8'000'000},
            {"720p", 5'000'000},
            {"480p", 2'500'000},
            {"360p", 1'000'000}
        };
        
        for (const auto& [quality, required_bandwidth] : sorted_qualities) {
            if (bandwidth >= required_bandwidth) {
                return quality;
            }
        }
        return "360p";  // Fallback
    }
};
```

**Metrics Tracked:**
- Available bandwidth
- Buffer length
- Dropped frames
- Startup time

---

### 6.3 Recommendation Engine

**Multi-faceted Approach:**

```
┌──────────────────────────────────┐
│     Recommendation Engine        │
├──────────────────────────────────┤
│                                  │
│  1. Collaborative Filtering      │
│     - Users similar to you       │
│       watched these              │
│                                  │
│  2. Content-Based Filtering      │
│     - Similar genres, actors     │
│       directors                  │
│                                  │
│  3. Trending/Popular             │
│     - What's popular right now   │
│                                  │
│  4. Personalized Ranking         │
│     - ML model scores each item  │
│                                  │
│  5. Context-Aware               │
│     - Time of day, device type   │
└──────────────────────────────────┘
```

**Collaborative Filtering:**
```cpp
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>

struct SimilarUser {
    std::string user_id;
    double similarity_score;
};

std::vector<std::string> collaborative_filtering(const std::string& user_id) {
    // Get user's watch history
    auto user_history = get_watch_history(user_id);
    std::unordered_set<std::string> user_history_set(user_history.begin(), user_history.end());
    
    // Find similar users (cosine similarity)
    auto similar_users = find_similar_users(user_id, 100);
    
    // Get what similar users watched
    std::unordered_map<std::string, double> recommendations;
    
    for (const auto& similar_user : similar_users) {
        auto their_history = get_watch_history(similar_user.user_id);
        
        // Items they watched but target user hasn't
        for (const auto& item : their_history) {
            if (user_history_set.find(item) == user_history_set.end()) {
                // Weight by user similarity
                recommendations[item] += similar_user.similarity_score;
            }
        }
    }
    
    // Sort by score
    std::vector<std::pair<std::string, double>> sorted_recs(
        recommendations.begin(), recommendations.end()
    );
    
    std::sort(sorted_recs.begin(), sorted_recs.end(),
              [](const auto& a, const auto& b) {
                  return a.second > b.second;
              });
    
    // Return top 20
    std::vector<std::string> result;
    for (size_t i = 0; i < std::min(size_t(20), sorted_recs.size()); ++i) {
        result.push_back(sorted_recs[i].first);
    }
    return result;
}
```

**Content-Based Filtering:**
```cpp
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>

std::vector<std::string> content_based_filtering(const std::string& user_id) {
    // Get user's favorite genres
    auto user_profile = build_user_profile(user_id);
    // user_profile = {"action": 0.8, "comedy": 0.6, "drama": 0.3}
    
    // Find content matching profile
    auto all_content = get_catalog();
    auto user_watched = get_watched_content(user_id);
    
    std::vector<std::pair<std::string, double>> scores;
    
    for (const auto& content : all_content) {
        // Already watched?
        if (user_watched.find(content.id) != user_watched.end()) {
            continue;
        }
        
        // Calculate match score
        double score = 0.0;
        for (const auto& genre : content.genres) {
            auto it = user_profile.find(genre);
            if (it != user_profile.end()) {
                score += it->second;
            }
        }
        
        scores.push_back({content.id, score});
    }
    
    // Return top matches
    std::sort(scores.begin(), scores.end(),
              [](const auto& a, const auto& b) {
                  return a.second > b.second;
              });
    
    std::vector<std::string> result;
    for (size_t i = 0; i < std::min(size_t(20), scores.size()); ++i) {
        result.push_back(scores[i].first);
    }
    return result;
}
```

**ML-Based Personalization (Matrix Factorization):**
```cpp
#include <vector>
#include <string>
#include <algorithm>
#include <Eigen/Dense>  // Using Eigen for matrix operations

using Eigen::VectorXd;
using Eigen::MatrixXd;

// Train model
class MatrixFactorizationModel {
public:
    std::unordered_map<std::string, VectorXd> user_factors;
    std::unordered_map<std::string, VectorXd> item_factors;
    
    MatrixFactorizationModel(const MatrixXd& user_item_matrix, 
                            int factors = 50, 
                            int iterations = 20) {
        // Train using SGD or ALS
        train(user_item_matrix, factors, iterations);
    }
    
private:
    void train(const MatrixXd& user_item_matrix, int factors, int iterations) {
        // Implementation of matrix factorization training
    }
};

// Predict rating for user-item pair
double predict_rating(const MatrixFactorizationModel& model,
                     const std::string& user_id, 
                     const std::string& content_id) {
    const auto& user_vector = model.user_factors.at(user_id);
    const auto& item_vector = model.item_factors.at(content_id);
    
    double predicted_rating = user_vector.dot(item_vector);
    return predicted_rating;
}

// Get recommendations
std::vector<std::string> get_ml_recommendations(const MatrixFactorizationModel& model,
                                                const std::string& user_id) {
    auto all_content = get_unwatched_content(user_id);
    
    std::vector<std::pair<std::string, double>> predictions;
    for (const auto& content : all_content) {
        double rating = predict_rating(model, user_id, content.id);
        predictions.push_back({content.id, rating});
    }
    
    std::sort(predictions.begin(), predictions.end(),
              [](const auto& a, const auto& b) {
                  return a.second > b.second;
              });
    
    std::vector<std::string> result;
    for (size_t i = 0; i < std::min(size_t(20), predictions.size()); ++i) {
        result.push_back(predictions[i].first);
    }
    return result;
}
```

---

### 6.4 Personalized Thumbnails

**Netflix's Innovation: Different users see different thumbnails**

```cpp
#include <string>
#include <vector>
#include <unordered_set>
#include <algorithm>

struct Thumbnail {
    std::string url;
    std::string type;
    std::vector<std::string> actors_visible;
};

std::string select_thumbnail(const std::string& user_id, const std::string& content_id) {
    // Get user preferences
    auto user_profile = get_user_profile(user_id);
    
    // Get available thumbnails (5-10 per content)
    auto thumbnails = get_thumbnails(content_id);
    // Each thumbnail highlights different aspect:
    // - Action scene
    // - Romantic scene
    // - Comedian's face
    // - Dramatic moment
    
    // Score each thumbnail based on user preferences
    std::vector<std::pair<std::string, int>> scores;
    
    for (const auto& thumb : thumbnails) {
        int score = 0;
        
        // If user likes action, prefer action thumbnails
        if (user_profile.favorite_genres.find("action") != 
            user_profile.favorite_genres.end()) {
            if (thumb.type == "action_scene") {
                score += 10;
            }
        }
        
        // If user likes certain actors
        for (const auto& actor : thumb.actors_visible) {
            if (user_profile.favorite_actors.find(actor) != 
                user_profile.favorite_actors.end()) {
                score += 5;
            }
        }
        
        scores.push_back({thumb.url, score});
    }
    
    // Return best thumbnail
    std::sort(scores.begin(), scores.end(),
              [](const auto& a, const auto& b) {
                  return a.second > b.second;
              });
    
    return scores[0].first;
}
```

**A/B Testing:**
- Test different thumbnails
- Measure click-through rate
- Select winner for each user segment

---

### 6.5 Continue Watching / Resume

**Track Progress:**
```cpp
#include <string>
#include <unordered_map>
#include <ctime>
#include <sw/redis++/redis.h>

using namespace sw::redis;

void update_watch_progress(const std::string& user_id, 
                          const std::string& content_id, 
                          int timestamp) {
    // Store in Cassandra
    std::unordered_map<std::string, std::string> record = {
        {"user_id", user_id},
        {"content_id", content_id},
        {"progress", std::to_string(timestamp)},
        {"watched_at", std::to_string(std::time(nullptr))},
        {"completed", "false"}
    };
    cassandra.insert("watch_history", record);
    
    auto redis = Redis("tcp://127.0.0.1:6379");
    
    // Also cache in Redis for fast access
    redis.hset(
        "user:" + user_id + ":continue_watching",
        content_id,
        std::to_string(timestamp)
    );
    
    // If watched > 90%, mark as completed
    auto content = get_content(content_id);
    if (timestamp > content.duration * 0.9) {
        mark_as_completed(user_id, content_id);
    }
}
```

**Resume Playback:**
```cpp
#include <string>
#include <optional>
#include <sw/redis++/redis.h>

using namespace sw::redis;

int get_resume_position(const std::string& user_id, const std::string& content_id) {
    auto redis = Redis("tcp://127.0.0.1:6379");
    
    // Check cache first
    auto position = redis.hget(
        "user:" + user_id + ":continue_watching",
        content_id
    );
    
    if (position) {
        return std::stoi(*position);
    }
    
    // Fallback to database
    auto history = cassandra.query(
        "SELECT progress FROM watch_history "
        "WHERE user_id = ? AND content_id = ? "
        "ORDER BY watched_at DESC LIMIT 1",
        user_id, content_id
    );
    
    return history.empty() ? 0 : history[0].progress;
}
```

---

### 6.6 Search

**Elasticsearch Integration:**

```cpp
#include <string>
#include <vector>
#include <algorithm>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

struct SearchResult {
    std::string id;
    std::string title;
    std::vector<std::string> genres;
    double score;
};

// Index content
void index_content(const Content& content) {
    json doc = {
        {"id", content.id},
        {"title", content.title},
        {"description", content.description},
        {"actors", content.actors},
        {"director", content.director},
        {"genres", content.genres},
        {"release_year", content.release_year}
    };
    elasticsearch.index(doc);
}

// Search
std::vector<SearchResult> search_content(const std::string& query, 
                                         const std::string& user_id) {
    // Basic search
    json search_query = {
        {"query", {
            {"multi_match", {
                {"query", query},
                {"fields", {"title^3", "description", "actors^2", "director^2"}}
                // ^3 = boost title matches 3x
            }}
        }}
    };
    
    auto results = elasticsearch.search(search_query);
    
    // Personalize ranking
    auto user_profile = get_user_profile(user_id);
    for (auto& result : results) {
        // Boost based on user preferences
        for (const auto& genre : result.genres) {
            if (user_profile.favorite_genres.find(genre) != 
                user_profile.favorite_genres.end()) {
                result.score *= 1.5;
                break;
            }
        }
    }
    
    std::sort(results.begin(), results.end(),
              [](const SearchResult& a, const SearchResult& b) {
                  return a.score > b.score;
              });
    
    return results;
}
```

---

## Step 7: Scaling Strategies

### 7.1 Database Sharding

**Content Database:**
- Shard by content_id (hash-based)
- Replicate read-heavy data
- Cache popular content metadata

**User Data:**
- Shard by user_id
- User's watch history stays in one shard
- Cassandra handles this naturally

---

### 7.2 Caching Layers

```
┌──────────────┐
│ Application  │
└──────┬───────┘
       │
       ▼
┌──────────────┐
│ L1: Local    │ (In-memory, 1ms)
│     Cache    │
└──────┬───────┘
       │
       ▼
┌──────────────┐
│ L2: Redis    │ (5ms)
│     Cluster  │
└──────┬───────┘
       │
       ▼
┌──────────────┐
│ L3: Database │ (50ms)
└──────────────┘
```

---

### 7.3 Video Encoding Pipeline

**Parallel Processing:**
```
Original Upload (4K)
        │
        ├──→ Worker 1: Encode 4K
        ├──→ Worker 2: Encode 1080p
        ├──→ Worker 3: Encode 720p
        ├──→ Worker 4: Encode 480p
        └──→ Worker 5: Encode 360p
        
Each worker uploads to CDN
```

**Optimization:**
- Use GPU encoding (NVENC)
- Per-title encoding (optimize bitrate per content)
- Chunk encoding (parallel chunks of same video)

---

## Step 8: Additional Features

### 8.1 Profiles & Parental Controls

```sql
CREATE TABLE profiles (
    profile_id BIGINT PRIMARY KEY,
    account_id BIGINT NOT NULL,
    name VARCHAR(50),
    avatar VARCHAR(100),
    kids_profile BOOLEAN DEFAULT FALSE,
    age_restriction INT,  -- 13, 16, 18
    
    FOREIGN KEY (account_id) REFERENCES accounts(account_id)
);
```

**Content Filtering:**
```cpp
#include <string>
#include <vector>

std::vector<Content> get_content_for_profile(const std::string& profile_id) {
    auto profile = get_profile(profile_id);
    
    // Filter by age rating
    auto content = query(
        "SELECT * FROM content "
        "WHERE age_rating <= $1",
        profile.age_restriction
    );
    
    return content;
}
```

---

### 8.2 Download for Offline

**Encryption:**
- DRM (Digital Rights Management)
- Encrypted downloads
- License expires after certain period

```cpp
#include <string>
#include <stdexcept>
#include <unordered_map>

class SubscriptionRequired : public std::runtime_error {
public:
    SubscriptionRequired() : std::runtime_error("Active subscription required") {}
};

std::unordered_map<std::string, std::string> download_content(const std::string& user_id, 
                                                                const std::string& content_id) {
    // Check if user has active subscription
    if (!has_active_subscription(user_id)) {
        throw SubscriptionRequired();
    }
    
    // Get encrypted video
    std::string video_url = get_encrypted_video_url(content_id);
    
    // Generate license
    std::string license = generate_drm_license(
        user_id,
        content_id,
        30 * 86400  // expires_in: 30 days
    );
    
    return {
        {"video_url", video_url},
        {"license", license}
    };
}
```

---

## Complete Architecture Diagram

```
                    ┌────────────┐
                    │   Users    │
                    └──────┬─────┘
                           │
                    ┌──────┴──────┐
                    │             │
                    ▼             ▼
            ┌───────────┐   ┌──────────┐
            │    CDN    │   │   API    │
            │  (Video)  │   │ Gateway  │
            └───────────┘   └────┬─────┘
                                 │
                ┌────────────────┼────────────────┐
                │                │                │
                ▼                ▼                ▼
        ┌─────────────┐  ┌─────────────┐  ┌────────────┐
        │ Catalog     │  │ User        │  │ Streaming  │
        │ Service     │  │ Service     │  │ Service    │
        └──────┬──────┘  └──────┬──────┘  └──────┬─────┘
               │                │                │
        ┌──────┴──────┐  ┌──────┴──────┐  ┌──────┴─────┐
        ▼             ▼  ▼             ▼  ▼            ▼
   ┌─────────┐  ┌────────┐  ┌────────┐  ┌──────────────┐
   │PostgreSQL│  │Cassandra│  │ Redis  │  │ S3/CDN       │
   │(Content)│  │(Users)  │  │(Cache) │  │(Video Files) │
   └─────────┘  └────────┘  └────────┘  └──────────────┘
        │
        ▼
   ┌─────────────────────┐
   │ ML/Recommendation   │
   │ Service (Spark)     │
   └─────────────────────┘
```

---

## Key Takeaways

✅ **CDN is critical** - 90% of traffic is video streaming
✅ **ISP partnerships** - Netflix Open Connect reduces costs
✅ **Adaptive streaming** - Smooth playback across network conditions
✅ **Personalization** - Recommendations, thumbnails, rankings
✅ **Multi-layer caching** - Reduces database load
✅ **Offline encoding** - Pre-encode all quality versions

---

## Interview Tips

1. **Emphasize CDN early** - Video delivery is 90% of the system
2. **Discuss recommendations** - Shows ML/data awareness
3. **Mention costs** - Bandwidth is expensive at this scale
4. **Adaptive streaming** - Critical for user experience
5. **Personalization** - Netflix's competitive advantage

---

## Practice Questions

1. How would you handle a new season release (millions watching simultaneously)?
2. How to implement "Skip Intro" feature?
3. How to prevent account sharing?
4. How to optimize encoding costs?
5. How would you implement Netflix Party (watch together)?

---

**Next:** Chapter 19 - Rate Limiting
