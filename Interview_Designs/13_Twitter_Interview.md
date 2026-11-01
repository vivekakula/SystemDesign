# Twitter-Style Social Feed: Interview Sheet

Detailed reference: [13_Design_Twitter.md](../13_Design_Twitter.md)
Runnable C++17 demo: [twitter.cpp](cpp_demos/twitter.cpp)

## 1. Problem

Design a social platform where users publish short posts and view a home feed from accounts they follow.

## 2. Requirements

Core: publish, follow/unfollow, profile, timeline, like/reply, search. Prioritize fast feed reads and high availability; a short delay before a new post appears is acceptable. Exclude direct messages and ads.

## 3. Actors

User, feed reader, content moderator, and internal services that publish or index posts.

## 4. Use Cases

Publish a post; follow an account; request a paginated feed; like or reply; search public posts; remove violating content.

## 5. Entities

User, Post, Follow, TimelineEntry, Like, and MediaAsset.

## 6. Relationships

A user authors many posts and follows many users. A timeline entry references a post and recipient. Likes and replies link users to posts. Media is stored separately from post text.

## 7. UML

```mermaid
classDiagram
    User "1" --> "0..*" Post : authors
    User "1" --> "0..*" Follow : follows
    Post "1" --> "0..*" TimelineEntry : appears in
    User "1" --> "0..*" TimelineEntry : receives
    Post "1" --> "0..*" Like
```

## 8. Responsibilities

Post service validates and stores posts; follow service owns the graph; feed service builds pages; media service stores blobs; moderation service applies policy. C++ model sketch:

```cpp
#include <cstdint>
#include <string>
#include <vector>

struct Post {
    std::uint64_t id;
    std::uint64_t authorId;
    std::string text;
};

class FeedService {
public:
    std::vector<Post> getHomeFeed(std::uint64_t userId, std::uint64_t cursor);
};
```

## 9. Patterns

Use fan-out-on-write for ordinary accounts and fan-out-on-read for very high-follower accounts. An outbox/event pattern can reliably publish post-created events after database commits.

## 10. Services

API gateway, post, user/follow, feed, search, media, and moderation services. Keep media bytes in object storage and serve them through a CDN.

## 11. Database

Store posts by author and time; store follow edges for both follower and followee lookups; keep feed entries in a low-latency store. Use search indexes for search, not as the source of truth.

## 12. Concurrency

Generate unique post IDs. Make feed fan-out idempotent so retries do not duplicate entries. Use cursor pagination to avoid unstable offset pages. Reconcile follow/unfollow events with feed generation.

## 13. Scalability

The reference assumes about 200 million posts per day and a strongly read-heavy workload. Partition by user/post key, cache recent feeds, batch fan-out, and isolate viral-account traffic. Measure feed latency and fan-out backlog.

## 14. Extensions

Add recommendations, ranking, trends, ads, or direct messages only after their requirements and data-isolation needs are clear.