# Video Platform: Interview Sheet

Detailed reference: [15_Design_YouTube.md](../15_Design_YouTube.md)
Runnable C++17 demo: [video_platform.cpp](cpp_demos/video_platform.cpp)

## 1. Problem

Design a platform for uploading, processing, discovering, and streaming user videos.

## 2. Requirements

Support uploads, transcoding, playback, search, comments, and subscriptions. Playback should start quickly and adapt to network conditions. Exclude live streaming and editing for the core design.

## 3. Actors

Viewer, creator, content moderator, transcoding worker, and catalog/search services.

## 4. Use Cases

Upload video; check processing status; publish metadata; browse/search; request playback; select quality; comment or subscribe.

## 5. Entities

Video, VideoAsset, Rendition, UploadSession, Channel, Comment, Subscription, and PlaybackEvent.

## 6. Relationships

A channel owns videos. A video has source and transcoded renditions. Upload sessions produce assets; comments and playback events reference a video.

## 7. UML

```mermaid
classDiagram
    Channel "1" --> "0..*" Video : owns
    Video "1" *-- "1..*" Rendition
    UploadSession ..> VideoAsset : produces
    Video "1" --> "0..*" Comment
```

## 8. Responsibilities

Upload service issues upload authorization; processing workers validate and transcode; catalog owns metadata; playback service selects a manifest; CDN delivers video segments. C++ domain sketch:

```cpp
#include <string>
#include <vector>

struct Rendition {
    std::string codec;
    int width;
    int height;
    std::string objectKey;
};

struct Video {
    std::string id;
    std::string ownerId;
    std::vector<Rendition> renditions;
};
```

## 9. Patterns

Use asynchronous jobs for transcoding, a state machine for upload/processing/publication, and adaptive bitrate streaming for variable network conditions.

## 10. Services

Upload API, metadata/catalog, transcoding queue and workers, search, playback/manifest, object storage, CDN, and moderation pipeline.

## 11. Database

Store metadata and processing state in a database; store source videos and renditions in object storage. Keep search indexes and playback analytics as derived data.

## 12. Concurrency

Make upload completion idempotent. Allow workers to retry safely and prevent stale jobs from overwriting newer processing state. Track rendition status independently.

## 13. Scalability

Video bytes dominate storage and bandwidth. Use multipart/resumable uploads, queue-based transcoding, multiple renditions, CDN caching, and lifecycle policies. Autoscale workers from queue age as well as depth.

## 14. Extensions

Add live streaming, recommendations, creator analytics, captions, or DRM with explicit latency, privacy, and licensing requirements.