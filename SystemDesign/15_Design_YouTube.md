# Chapter 15: Design YouTube

## Problem Statement

Design a video streaming platform like YouTube where users can:
- Upload videos
- Watch videos
- Search videos
- Like, comment, subscribe
- Recommendations

**Scale:**
- 2 billion users
- 500 hours of video uploaded every minute
- 1 billion hours watched daily
- Videos stored permanently

---

## Step 1: Requirements Clarification

### Functional Requirements

✅ **Core features:**
- Upload videos (multiple formats, sizes)
- Stream/watch videos
- Search videos
- View count tracking
- Like/dislike, comments
- Subscribe to channels
- Recommendations

✅ **Out of scope:**
- Live streaming
- Video editing
- Direct messaging
- Analytics dashboard

---

### Non-Functional Requirements

✅ **High availability** - Videos should always be accessible
✅ **Low latency** - Fast video start (< 1 second)
✅ **Smooth playback** - No buffering, adaptive quality
✅ **Scalability** - Handle billions of users
✅ **Durability** - Videos never lost
✅ **Cost optimization** - Storage is expensive at this scale

---

## Step 2: Capacity Estimation

### Storage

**Video uploads:**
```
500 hours/minute = 30,000 hours/day
Average video bitrate: 5 Mbps (720p)

Per minute of video: 5 Mb × 60 = 300 Mb = 37.5 MB
Per hour: 37.5 MB × 60 = 2.25 GB

Daily uploads: 30,000 hours × 2.25 GB = 67,500 GB = 67.5 TB/day
Annual: 67.5 TB × 365 = 24.6 PB/year
```

**Multiple quality versions:**
```
For each video, store:
- 4K: 20 Mbps
- 1080p: 8 Mbps
- 720p: 5 Mbps
- 480p: 2.5 Mbps
- 360p: 1 Mbps

Total: ~6-7x original size
Annual storage: 24.6 PB × 7 = ~170 PB/year
```

**With replicas (3x): ~500 PB/year** 💰

---

### Traffic

**Video views:**
```
1 billion hours watched daily
Average video length: 10 minutes

Views per day: 1B hours / (10/60) hours = 6 billion views/day
Views per second: 6B / 86400 = 70,000 views/second

Peak (3x): 210,000 concurrent video streams
```

**Video uploads:**
```
30,000 hours/day = 180,000 videos/day (assuming 10 min avg)
Uploads per second: 180,000 / 86400 = 2 uploads/second
```

**Read/Write ratio: 35,000:1** (extremely read-heavy)

---

### Bandwidth

**Outgoing (streaming):**
```
70,000 videos/sec × 5 Mbps (720p average) = 350,000 Mbps = 350 Gbps
Peak: 1,050 Gbps
```

**Incoming (uploads):**
```
2 uploads/sec × 5 Mbps = 10 Mbps
```

---

## Step 3: System Interface (API Design)

### Upload Video
```
POST /api/v1/videos/upload

Headers:
  Content-Type: multipart/form-data
  Authorization: Bearer <token>

Body:
  video_file: <binary>
  title: "My Video"
  description: "Video description"
  tags: ["tutorial", "coding"]
  thumbnail: <binary>
  visibility: "public" | "private" | "unlisted"

Response: 202 Accepted
{
  "video_id": "dQw4w9WgXcQ",
  "status": "processing",
  "upload_url": "https://upload.youtube.com/..."
}
```

---

### Stream Video
```
GET /api/v1/videos/{video_id}/stream?quality=720p

Response: 206 Partial Content
Headers:
  Content-Type: video/mp4
  Accept-Ranges: bytes
  Content-Range: bytes 0-1048576/524288000

Body: <video binary stream>
```

---

### Get Video Metadata
```
GET /api/v1/videos/{video_id}

Response: 200 OK
{
  "video_id": "dQw4w9WgXcQ",
  "title": "My Video",
  "description": "...",
  "channel": {
    "id": "UCxxx",
    "name": "Channel Name",
    "subscribers": 1000000
  },
  "views": 123456789,
  "likes": 1234567,
  "upload_date": "2025-01-01",
  "duration": 600,
  "qualities": ["4K", "1080p", "720p", "480p", "360p"]
}
```

---

### Search Videos
```
GET /api/v1/search?q=python+tutorial&limit=20&offset=0

Response: 200 OK
{
  "results": [
    {
      "video_id": "xyz123",
      "title": "Python Tutorial",
      "thumbnail": "https://...",
      "views": 500000,
      "upload_date": "2025-01-01"
    }
  ],
  "total": 15000,
  "next_page": "cursor_abc"
}
```

---

## Step 4: Database Design

### Relational Database (PostgreSQL) - Metadata

**Videos Table:**
```sql
CREATE TABLE videos (
    video_id VARCHAR(20) PRIMARY KEY,
    user_id BIGINT NOT NULL,
    title VARCHAR(200) NOT NULL,
    description TEXT,
    upload_date TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    duration INT, -- seconds
    status VARCHAR(20), -- processing, ready, failed
    visibility VARCHAR(20), -- public, private, unlisted
    
    INDEX idx_user_id (user_id),
    INDEX idx_upload_date (upload_date),
    INDEX idx_status (status),
    FOREIGN KEY (user_id) REFERENCES users(user_id)
);
```

**Video Stats Table (separate for high writes):**
```sql
CREATE TABLE video_stats (
    video_id VARCHAR(20) PRIMARY KEY,
    views BIGINT DEFAULT 0,
    likes BIGINT DEFAULT 0,
    dislikes BIGINT DEFAULT 0,
    comments_count BIGINT DEFAULT 0,
    
    FOREIGN KEY (video_id) REFERENCES videos(video_id)
);
```

**Comments Table:**
```sql
CREATE TABLE comments (
    comment_id BIGINT PRIMARY KEY AUTO_INCREMENT,
    video_id VARCHAR(20) NOT NULL,
    user_id BIGINT NOT NULL,
    content TEXT NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    likes BIGINT DEFAULT 0,
    parent_comment_id BIGINT, -- for replies
    
    INDEX idx_video_id (video_id),
    INDEX idx_user_id (user_id)
);
```

---

### NoSQL Database - Video Files Metadata

**Object Storage Metadata (Cassandra/DynamoDB):**
```
{
  "video_id": "dQw4w9WgXcQ",
  "qualities": {
    "4K": {
      "url": "https://cdn.youtube.com/dQw4w9WgXcQ_4k.mp4",
      "size": 5242880000,
      "bitrate": 20000000
    },
    "1080p": {
      "url": "https://cdn.youtube.com/dQw4w9WgXcQ_1080p.mp4",
      "size": 2097152000,
      "bitrate": 8000000
    },
    ...
  },
  "thumbnail": "https://cdn.youtube.com/thumbnails/dQw4w9WgXcQ.jpg"
}
```

---

## Step 5: High-Level Design

```
┌──────────┐
│  Client  │
└────┬─────┘
     │
     ▼
┌─────────────┐
│     CDN     │ ← Video Streaming (Read Path)
└─────────────┘
     │
     ▼
┌─────────────────┐
│ Load Balancer   │
└────┬────────────┘
     │
     ▼
┌─────────────────────────────────┐
│     API Servers                 │
└─────┬──────────────┬────────────┘
      │              │
      ▼              ▼
┌───────────┐  ┌────────────────┐
│ Metadata  │  │ Object Storage │
│ Database  │  │  (S3/GCS)      │
└───────────┘  └────────────────┘
      │              │
      ▼              ▼
┌───────────────────────────────┐
│  Video Processing Pipeline    │
│  (Transcoding, Thumbnails)    │
└───────────────────────────────┘
```

---

## Step 6: Detailed Design

### 6.1 Video Upload Flow

```
1. User uploads video via web/app
   ↓
2. API server generates video_id
   ↓
3. Get presigned upload URL from object storage
   - Allows direct upload to S3 (bypass API server)
   ↓
4. Client uploads directly to S3/GCS
   - Faster, doesn't overload API servers
   - Shows progress bar
   ↓
5. S3 triggers event on upload complete
   ↓
6. Message queue receives event
   ↓
7. Video processing pipeline starts
   - Transcode to multiple qualities
   - Generate thumbnails
   - Extract metadata (duration, resolution)
   ↓
8. Store processed videos in object storage
   ↓
9. Update video status in database: "ready"
   ↓
10. Video is now available for streaming
```

**Presigned URL Pattern:**
```cpp
#include <string>
#include <aws/s3/S3Client.h>
#include <aws/s3/model/PutObjectRequest.h>
#include <chrono>

// API Server
std::string generate_upload_url(const std::string& video_id, const std::string& user_id) {
    Aws::S3::S3Client s3_client;
    
    // Generate presigned S3 URL (valid for 1 hour)
    Aws::S3::Model::PutObjectRequest request;
    request.SetBucket("youtube-uploads");
    request.SetKey("raw/" + video_id + ".mp4");
    
    // Generate presigned URL with 3600 seconds (1 hour) expiration
    auto presigned_url = s3_client.GeneratePresignedUrl(
        request,
        Aws::Http::HttpMethod::HTTP_PUT,
        3600  // ExpiresIn: 3600 seconds
    );
    
    return presigned_url;
}

// Client uploads directly to S3 using this URL
```

**Benefits:**
- Reduces load on API servers
- Faster uploads (direct to storage)
- Can resume interrupted uploads

---

### 6.2 Video Processing Pipeline

**Step 1: Transcoding (Most Important)**

```
┌──────────────┐
│  Raw Video   │
│  (4K, 60fps) │
└──────┬───────┘
       │
       ▼
┌────────────────────┐
│ Transcoding Worker │
│    (FFmpeg)        │
└─────────┬──────────┘
          │
    ┌─────┴──────────────────────┐
    │                            │
    ▼                            ▼
┌─────────┐               ┌─────────┐
│ 4K/2160p│               │ 1080p   │
│ 20 Mbps │               │ 8 Mbps  │
└─────────┘               └─────────┘
    │                            │
    ▼                            ▼
┌─────────┐               ┌─────────┐
│  720p   │               │  480p   │
│ 5 Mbps  │               │ 2.5 Mbps│
└─────────┘               └─────────┘
    │                            │
    ▼                            ▼
┌─────────┐
│  360p   │
│ 1 Mbps  │
└─────────┘
```

**Parallel Processing:**
- Multiple workers transcode different qualities simultaneously
- Use GPU-accelerated encoding (NVIDIA NVENC)
- Each quality is independent job in queue

**FFmpeg Command Example:**
```bash
ffmpeg -i input.mp4 \
  -vf scale=1920:1080 \
  -c:v libx264 \
  -b:v 8M \
  -c:a aac \
  -b:a 192k \
  output_1080p.mp4
```

---

**Step 2: Thumbnail Generation**

```cpp
#include <string>
#include <vector>
#include <cstdlib>

void generate_thumbnails(const std::string& video_path) {
    // Generate thumbnails at 10%, 50%, 90% of video
    std::vector<std::pair<int, std::string>> positions = {
        {10, "thumb1.jpg"},
        {50, "thumb2.jpg"},
        {90, "thumb3.jpg"}
    };
    
    for (const auto& [frame, output] : positions) {
        std::string cmd = "ffmpeg -i " + video_path + 
                         " -vf \"select='eq(n," + std::to_string(frame) + ")'\" " +
                         "-vframes 1 " + output;
        std::system(cmd.c_str());
    }
}
```

---

**Step 3: Adaptive Bitrate Streaming (HLS/DASH)**

Convert videos to HLS format for adaptive streaming:

```bash
# Generate HLS playlist
ffmpeg -i input.mp4 \
  -c:v libx264 \
  -c:a aac \
  -hls_time 10 \
  -hls_playlist_type vod \
  -hls_segment_filename "segment_%03d.ts" \
  playlist.m3u8
```

**HLS Structure:**
```
video_id/
  ├── playlist_master.m3u8    (master playlist)
  ├── 720p/
  │   ├── playlist.m3u8
  │   ├── segment_000.ts
  │   ├── segment_001.ts
  │   └── ...
  └── 480p/
      ├── playlist.m3u8
      ├── segment_000.ts
      └── ...
```

**Master Playlist (playlist_master.m3u8):**
```
#EXTM3U
#EXT-X-STREAM-INF:BANDWIDTH=5000000,RESOLUTION=1280x720
720p/playlist.m3u8
#EXT-X-STREAM-INF:BANDWIDTH=2500000,RESOLUTION=854x480
480p/playlist.m3u8
```

**Benefits:**
- Player automatically switches quality based on bandwidth
- Smooth playback, no buffering

---

### 6.3 Video Streaming Flow

```
1. User clicks video
   ↓
2. Player requests video metadata
   GET /api/v1/videos/{video_id}
   ↓
3. Server returns available qualities + CDN URLs
   ↓
4. Player requests HLS master playlist
   GET https://cdn.youtube.com/video_id/playlist_master.m3u8
   ↓
5. Player selects quality based on bandwidth
   ↓
6. Player downloads video segments sequentially
   GET segment_000.ts, segment_001.ts, ...
   ↓
7. CDN serves segments (cached at edge locations)
   ↓
8. Player buffers ahead, plays smoothly
   ↓
9. If bandwidth changes, switch to different quality
```

**Adaptive Streaming Logic:**
```javascript
// Simplified player logic
function selectQuality(availableBandwidth) {
  if (availableBandwidth > 8000000) return '1080p';
  if (availableBandwidth > 5000000) return '720p';
  if (availableBandwidth > 2500000) return '480p';
  return '360p';
}

// Continuously monitor and adjust
setInterval(() => {
  const bandwidth = measureBandwidth();
  const quality = selectQuality(bandwidth);
  player.switchQuality(quality);
}, 5000);
```

---

### 6.4 CDN Strategy

**Why CDN is Critical:**
- 70% of internet traffic is video
- Users worldwide need fast access
- Can't serve from single datacenter

**CDN Architecture:**

```
                    ┌──────────────┐
                    │ Origin Server│
                    │ (Object Store)│
                    └───────┬──────┘
                            │
            ┌───────────────┼───────────────┐
            │               │               │
            ▼               ▼               ▼
    ┌──────────────┐ ┌──────────────┐ ┌──────────────┐
    │   CDN Edge   │ │   CDN Edge   │ │   CDN Edge   │
    │  (US-East)   │ │  (Europe)    │ │  (Asia)      │
    └──────────────┘ └──────────────┘ └──────────────┘
           ↑                ↑                ↑
           │                │                │
    ┌──────────┐     ┌──────────┐    ┌──────────┐
    │User (US) │     │User (EU) │    │User(Asia)│
    └──────────┘     └──────────┘    └──────────┘
```

**CDN Flow:**
1. User requests video segment
2. Request goes to nearest CDN edge
3. If cached: return immediately (cache hit)
4. If not cached: CDN fetches from origin, caches, returns to user
5. Next user in same region: cache hit (fast)

**Caching Strategy:**
- Popular videos: Cache at all edges
- Unpopular videos: Cache on-demand (lazy loading)
- Cache TTL: 24 hours to 7 days
- Invalidate cache when video updated/deleted

---

### 6.5 Recommendation System

**Basic Algorithm (Collaborative Filtering):**

```
1. Track user watch history
   - User A watched videos: [1, 2, 3, 5]
   - User B watched videos: [1, 2, 4, 6]
   
2. Find similar users
   - User A and B both watched [1, 2]
   - They might like each other's videos
   
3. Recommend videos
   - Recommend video 4, 6 to User A
   - Recommend video 3, 5 to User B
```

**Architecture:**

```
┌─────────────────┐
│  User Activity  │ ──→ ┌─────────────────┐
│  (views, likes) │     │ Message Queue   │
└─────────────────┘     └────────┬────────┘
                                 │
                                 ▼
                        ┌─────────────────┐
                        │ ML Pipeline     │
                        │ (Spark/Hadoop)  │
                        └────────┬────────┘
                                 │
                                 ▼
                        ┌─────────────────┐
                        │ Model Training  │
                        │ (TensorFlow)    │
                        └────────┬────────┘
                                 │
                                 ▼
                        ┌─────────────────┐
                        │Recommendation DB│
                        │  (Redis/Cassandra)│
                        └─────────────────┘
```

**Real-time Recommendations:**
```cpp
#include <string>
#include <vector>
#include <optional>
#include <sw/redis++/redis.h>

using namespace sw::redis;

std::vector<Video> get_recommendations(int user_id) {
    auto redis = Redis("tcp://127.0.0.1:6379");
    
    // Get from pre-computed recommendations
    auto recommendations = redis.get("recommendations:" + std::to_string(user_id));
    
    if (!recommendations) {
        // Fallback: trending videos
        return get_trending_videos();
    }
    
    // Parse and return recommendations
    return parse_video_list(*recommendations);
}
```

**Factors Considered:**
- User watch history
- Like/dislike patterns
- Search history
- Video categories
- Trending videos
- Subscriber uploads

---

### 6.6 View Count System

**Challenge:** Billions of views/day, can't update DB for each view

**Solution: Batch Updates**

```
┌─────────┐
│  User   │
│ watches │
│  video  │
└────┬────┘
     │
     ▼
┌────────────┐
│ Redis      │  (Increment counter)
│ views:123  │  INCR views:video_123
└────┬───────┘
     │
     │ (Every 5 minutes)
     ▼
┌────────────┐
│ Aggregator │
│  Worker    │
└────┬───────┘
     │
     ▼
┌────────────┐
│ Database   │ (Batch update)
│ UPDATE     │ UPDATE video_stats 
│ views      │ SET views = views + 1000
└────────────┘ WHERE video_id = 123
```

**Benefits:**
- Reduces DB writes by 1000x
- Fast increments in Redis
- Eventually consistent (okay for view counts)

---

## Step 7: Scaling Strategies

### 7.1 Storage Scaling

**Challenge:** 500 PB/year storage

**Solutions:**

1. **Object Storage (S3, GCS)**
   - Automatically scales
   - Pay per GB
   - Durable (99.999999999% durability)

2. **Tiered Storage**
   - Hot tier (SSD): Recent/popular videos
   - Warm tier (HDD): Older videos
   - Cold tier (Glacier): Archive

3. **Delete Low-View Videos**
   - Videos with < 100 views after 1 year
   - Send notification before deletion
   - Saves significant storage

---

### 7.2 Database Scaling

**Sharding Strategy:**

```
Shard by video_id hash:
- Shard 1: video_ids starting with 0-3
- Shard 2: video_ids starting with 4-7
- Shard 3: video_ids starting with 8-b
- Shard 4: video_ids starting with c-f
```

**Separate Databases:**
- Video metadata: PostgreSQL (sharded)
- Comments: Cassandra (high write volume)
- Analytics: ClickHouse (time-series data)
- Cache: Redis (distributed)

---

### 7.3 Transcoding Scaling

**Distributed Transcoding:**

```
┌──────────────────┐
│ Message Queue    │
│  (Kafka/SQS)     │
└────┬─────────────┘
     │
     ├──→ Worker 1 (GPU server)
     ├──→ Worker 2 (GPU server)
     ├──→ Worker 3 (GPU server)
     └──→ Worker N (GPU server)
```

**Auto-scaling:**
- Scale workers based on queue depth
- More uploads = more workers
- Less uploads = fewer workers
- Use spot instances for cost savings

**Priority Queue:**
```
High priority: Popular channels, verified accounts
Low priority: New channels, low subscribers
```

---

## Step 8: Additional Features

### 8.1 Live Streaming

**Differences from VOD (Video on Demand):**
- Real-time encoding (< 3 seconds latency)
- No transcoding delays
- Uses RTMP/WebRTC protocols

**Architecture:**
```
Streamer → RTMP Server → Transcoder → CDN → Viewers
```

---

### 8.2 Copyright Detection

**Content ID System:**
```
1. Upload video
   ↓
2. Generate audio/video fingerprint
   ↓
3. Compare with copyright database
   ↓
4. If match found:
   - Block video
   - OR Monetize (share revenue)
   - OR Track only
```

---

### 8.3 Monetization

**Ad Insertion:**
```
Video segments:
[intro.ts] → [ad1.ts] → [content.ts] → [ad2.ts] → [outro.ts]

Dynamically insert ads based on:
- User demographics
- Video content
- Ad bidding system
```

---

## Complete Architecture Diagram

```
┌─────────────────────────────────────────────────────────┐
│                         CLIENT                          │
└────────┬────────────────────────────────────────┬───────┘
         │                                        │
         │ (Upload)                               │ (Stream)
         ▼                                        ▼
┌─────────────────┐                      ┌─────────────────┐
│  Upload API     │                      │      CDN        │
└────────┬────────┘                      │  (CloudFront/   │
         │                               │   Akamai)       │
         ▼                               └────────┬────────┘
┌─────────────────┐                              │
│ Object Storage  │ ←────────────────────────────┘
│  (S3/GCS)       │
└────────┬────────┘
         │
         ▼
┌─────────────────────────────────────────┐
│       Message Queue (Kafka)             │
└────────┬────────────────────────────────┘
         │
         ▼
┌────────────────────────────────────────────────┐
│         Transcoding Workers (GPU)              │
│  ┌──────────┐ ┌──────────┐ ┌──────────┐      │
│  │ Worker 1 │ │ Worker 2 │ │ Worker N │      │
│  └──────────┘ └──────────┘ └──────────┘      │
└────────┬───────────────────────────────────────┘
         │
         ▼
┌─────────────────────────────────────────┐
│      Object Storage (Processed)         │
└─────────────────────────────────────────┘

┌──────────────────────────────────────────┐
│           Metadata Layer                 │
│  ┌──────────────┐  ┌──────────────┐     │
│  │ PostgreSQL   │  │   Redis      │     │
│  │ (Sharded)    │  │  (Cache)     │     │
│  └──────────────┘  └──────────────┘     │
└──────────────────────────────────────────┘

┌──────────────────────────────────────────┐
│      Analytics & Recommendations         │
│  ┌──────────────┐  ┌──────────────┐     │
│  │  ClickHouse  │  │    Spark     │     │
│  │ (Analytics)  │  │ (ML Pipeline)│     │
│  └──────────────┘  └──────────────┘     │
└──────────────────────────────────────────┘
```

---

## Key Takeaways

✅ **Use presigned URLs** for direct uploads (bypass API servers)
✅ **CDN is mandatory** for video delivery at scale
✅ **Adaptive bitrate streaming** (HLS/DASH) for smooth playback
✅ **Parallel transcoding** with GPU workers
✅ **Batch updates** for view counts (reduce DB writes)
✅ **Separate databases** for different workloads
✅ **Tiered storage** to save costs

---

## Interview Tips

1. **Emphasize CDN early** - Critical for video delivery
2. **Discuss transcoding** - Shows understanding of video processing
3. **Mention costs** - Storage is expensive at this scale
4. **HLS/DASH** - Demonstrates knowledge of streaming protocols
5. **Read-heavy system** - Influences all design decisions

---

## Practice Questions

1. How would you handle 4K video uploads (large file sizes)?
2. How to ensure video processing doesn't fail?
3. How to detect and remove copyrighted content?
4. How to implement video recommendations?
5. How to reduce CDN costs?

---

**Next:** Chapter 16 - Design Uber (Real-time Location Service)
