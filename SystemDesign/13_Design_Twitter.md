# Chapter 13: Design Twitter

## Problem Statement

Design a social media platform like Twitter where users can:
- Post tweets (280 characters)
- Follow other users
- View timeline (feed of tweets from followed users)
- Like and retweet
- Search tweets

**Scale:**
- 500 million users
- 100 million daily active users (DAU)
- 200 million tweets/day
- Average user follows 200 people
- 5000 tweets viewed per user per day

---

## Step 1: Requirements Clarification

### Functional Requirements

✅ **Core features:**
- Post tweet (text, images, videos)
- Follow/unfollow users
- View timeline (home feed)
- View user profile
- Like, retweet, reply
- Search tweets
- Trending topics

✅ **Out of scope** (for this design):
- Direct messages
- Notifications (push)
- Analytics
- Ads

---

### Non-Functional Requirements

✅ **Availability** - System should be highly available (eventual consistency okay)
✅ **Latency** - Timeline loads in < 500ms
✅ **Scalability** - Handle 500M users, millions of tweets/day
✅ **Consistency** - Eventual consistency acceptable (seeing tweet 1-2 seconds late is okay)

---

## Step 2: Capacity Estimation

### Storage

**Tweets:**
```
Daily tweets: 200M
Text: 280 chars × 2 bytes = 560 bytes
Metadata: 200 bytes (user_id, timestamp, etc.)
Total per tweet: ~1 KB

Daily storage: 200M × 1 KB = 200 GB/day
Annual storage: 200 GB × 365 = 73 TB/year
5 years: 365 TB
```

**Media (images/videos):**
```
20% of tweets have media
Average size: 500 KB per media

Daily media: 200M × 0.2 × 500 KB = 20 TB/day
Annual: 7.3 PB/year
```

**Total storage (5 years): ~40 PB**

---

### Traffic

**Read/Write Ratio:**
```
Reads (view timeline): Very heavy
Writes (post tweet): Light
Ratio: 100:1 (read-heavy system)
```

**Requests per second:**
```
Daily active users: 100M
Views per user: 5000 tweets/day
Total daily reads: 500 billion

QPS (queries per second):
500B / 86400 seconds = ~6M QPS (peak could be 3x = 18M QPS)

Writes: 200M tweets/day = 2,300 tweets/second (peak 7K/sec)
```

---

### Bandwidth

**Incoming (writes):**
```
200M tweets/day × 1 KB = 200 GB/day
+ Media: 20 TB/day
Total: ~20 TB/day = 2.5 GB/second
```

**Outgoing (reads):**
```
500B reads × 1 KB = 500 TB/day
+ Media: Way more
~6 GB/second (excluding media CDN)
```

---

## Step 3: System Interface (API Design)

### Post Tweet
```
POST /api/v1/tweets
{
  "text": "Hello World!",
  "media_urls": ["https://..."],
  "reply_to": null
}

Response: 201 Created
{
  "tweet_id": "12345",
  "user_id": "67890",
  "text": "Hello World!",
  "created_at": "2025-01-01T10:00:00Z"
}
```

---

### Get Timeline (Home Feed)
```
GET /api/v1/timeline?cursor=abc123&limit=20

Response: 200 OK
{
  "tweets": [
    {
      "tweet_id": "12345",
      "user": {"id": "1", "name": "Alice", "avatar": "..."},
      "text": "Hello!",
      "created_at": "2025-01-01T10:00:00Z",
      "likes": 42,
      "retweets": 10
    },
    ...
  ],
  "next_cursor": "xyz789"
}
```

---

### Follow User
```
POST /api/v1/users/{user_id}/follow

Response: 200 OK
{"status": "following"}
```

---

### Search Tweets
```
GET /api/v1/search?q=system+design&limit=20

Response: 200 OK
{
  "tweets": [...],
  "total": 1234
}
```

---

## Step 4: High-Level Design

```
┌─────────────┐
│   Clients   │
│ (Web/Mobile)│
└──────┬──────┘
       │
┌──────▼───────┐
│ Load Balancer│
└──────┬───────┘
       │
┌──────▼──────────────────────────────┐
│          API Gateway                │
│  (Authentication, Rate Limiting)    │
└──────┬──────────────────────────────┘
       │
   ┌───┴────┬─────────┬──────────┬───────────┐
   │        │         │          │           │
┌──▼───┐ ┌─▼────┐ ┌──▼─────┐ ┌──▼──────┐ ┌──▼──────┐
│Tweet │ │User  │ │Timeline│ │ Search  │ │ Media   │
│Service│ │Service│ │Service│ │ Service │ │ Service │
└──┬───┘ └─┬────┘ └──┬─────┘ └───┬─────┘ └───┬─────┘
   │       │         │           │            │
┌──▼───┐ ┌─▼────┐ ┌──▼─────┐ ┌───▼──────┐ ┌──▼──────┐
│Tweet │ │User  │ │Redis   │ │Elastic-  │ │   S3    │
│  DB  │ │  DB  │ │ Cache  │ │ search   │ │ (CDN)   │
└──────┘ └──────┘ └────────┘ └──────────┘ └─────────┘
       │
   ┌───▼────────┐
   │ Message    │
   │ Queue      │
   └────────────┘
```

---

## Step 5: Detailed Component Design

### 1. Tweet Service

**Responsibilities:**
- Create tweet
- Get tweet by ID
- Delete tweet
- Update tweet stats (likes, retweets)

**Database Schema (PostgreSQL/MySQL):**
```sql
CREATE TABLE tweets (
    tweet_id BIGINT PRIMARY KEY,
    user_id BIGINT NOT NULL,
    text VARCHAR(280) NOT NULL,
    media_urls TEXT[],
    reply_to BIGINT,
    created_at TIMESTAMP NOT NULL,
    likes_count INT DEFAULT 0,
    retweets_count INT DEFAULT 0,
    INDEX idx_user_created (user_id, created_at DESC)
);

CREATE TABLE tweet_likes (
    tweet_id BIGINT,
    user_id BIGINT,
    created_at TIMESTAMP,
    PRIMARY KEY (tweet_id, user_id)
);

CREATE TABLE retweets (
    tweet_id BIGINT,
    user_id BIGINT,
    created_at TIMESTAMP,
    PRIMARY KEY (tweet_id, user_id)
);
```

**API Implementation:**
```python
class TweetService:
    def create_tweet(self, user_id, text, media_urls=None):
        # Generate unique ID
        tweet_id = generate_snowflake_id()
        
        # Store in database
        tweet = {
            'tweet_id': tweet_id,
            'user_id': user_id,
            'text': text,
            'media_urls': media_urls,
            'created_at': datetime.now()
        }
        db.tweets.insert(tweet)
        
        # Publish event for timeline fanout
        message_queue.publish('tweet.created', {
            'tweet_id': tweet_id,
            'user_id': user_id,
            'timestamp': tweet['created_at']
        })
        
        return tweet
    
    def get_tweet(self, tweet_id):
        # Check cache first
        cached = redis.get(f"tweet:{tweet_id}")
        if cached:
            return cached
        
        # Query database
        tweet = db.tweets.find_one({'tweet_id': tweet_id})
        
        # Cache for 1 hour
        redis.setex(f"tweet:{tweet_id}", 3600, tweet)
        
        return tweet
```

---

### 2. User Service

**Responsibilities:**
- User registration/authentication
- User profile
- Follow/unfollow
- Get followers/following

**Database Schema:**
```sql
CREATE TABLE users (
    user_id BIGINT PRIMARY KEY,
    username VARCHAR(50) UNIQUE NOT NULL,
    email VARCHAR(100) UNIQUE NOT NULL,
    password_hash VARCHAR(255) NOT NULL,
    name VARCHAR(100),
    bio TEXT,
    avatar_url VARCHAR(255),
    followers_count INT DEFAULT 0,
    following_count INT DEFAULT 0,
    created_at TIMESTAMP NOT NULL
);

CREATE TABLE follows (
    follower_id BIGINT,
    following_id BIGINT,
    created_at TIMESTAMP,
    PRIMARY KEY (follower_id, following_id),
    INDEX idx_follower (follower_id),
    INDEX idx_following (following_id)
);
```

**Graph Database Alternative (Neo4j):**
```cypher
// Create user
CREATE (u:User {user_id: 123, username: 'alice'})

// Follow relationship
MATCH (a:User {user_id: 123}), (b:User {user_id: 456})
CREATE (a)-[:FOLLOWS]->(b)

// Get followers
MATCH (follower:User)-[:FOLLOWS]->(user:User {user_id: 123})
RETURN follower

// Get following
MATCH (user:User {user_id: 123})-[:FOLLOWS]->(following:User)
RETURN following

// Recommend users (friends of friends)
MATCH (me:User {user_id: 123})-[:FOLLOWS]->()-[:FOLLOWS]->(suggested:User)
WHERE NOT (me)-[:FOLLOWS]->(suggested) AND me <> suggested
RETURN suggested, COUNT(*) AS mutual_friends
ORDER BY mutual_friends DESC
```

---

### 3. Timeline Service (Most Complex!)

**Challenge:** Generate personalized feed efficiently for millions of users

#### Approach 1: Pull Model (Fan-out on Read)

**How it works:**
```
User requests timeline
→ Get list of followed users (200 users)
→ Fetch latest tweets from each user
→ Merge and sort by timestamp
→ Return top 20
```

**Pros:**
- ✅ Simple
- ✅ No storage overhead
- ✅ Always fresh

**Cons:**
- ❌ Slow (query 200 users every time)
- ❌ High database load
- ❌ Not scalable

**Implementation:**
```python
def get_timeline_pull(user_id, limit=20):
    # Get followed users
    following = db.follows.find({'follower_id': user_id})
    following_ids = [f['following_id'] for f in following]
    
    # Get tweets from all followed users (expensive!)
    tweets = db.tweets.find({
        'user_id': {'$in': following_ids}
    }).sort('created_at', -1).limit(limit)
    
    return list(tweets)
```

---

#### Approach 2: Push Model (Fan-out on Write) - USED BY TWITTER

**How it works:**
```
User posts tweet
→ For each follower:
   → Add tweet to follower's pre-computed timeline
→ When follower requests timeline:
   → Just read pre-computed list (fast!)
```

**Pros:**
- ✅ Very fast reads
- ✅ Timeline pre-computed
- ✅ Scalable reads

**Cons:**
- ❌ Slow writes (if user has 1M followers)
- ❌ Storage overhead (duplicate tweet references)
- ❌ Celebrity problem (Katy Perry: 100M followers!)

**Implementation:**
```python
# When tweet is posted
@message_queue.subscribe('tweet.created')
def fanout_tweet(event):
    tweet_id = event['tweet_id']
    user_id = event['user_id']
    
    # Get all followers
    followers = db.follows.find({'following_id': user_id})
    
    # Add tweet to each follower's timeline
    for follower in followers:
        redis.lpush(f"timeline:{follower['follower_id']}", tweet_id)
        redis.ltrim(f"timeline:{follower['follower_id']}", 0, 999)  # Keep last 1000

# When user requests timeline
def get_timeline_push(user_id, limit=20):
    # Get tweet IDs from pre-computed list
    tweet_ids = redis.lrange(f"timeline:{user_id}", 0, limit - 1)
    
    # Fetch full tweet objects (batch query)
    tweets = db.tweets.find({'tweet_id': {'$in': tweet_ids}})
    
    # Sort by original order
    tweets_dict = {t['tweet_id']: t for t in tweets}
    sorted_tweets = [tweets_dict[tid] for tid in tweet_ids if tid in tweets_dict]
    
    return sorted_tweets
```

---

#### Approach 3: Hybrid Model (Best for Production)

**Strategy:**
```
Regular users: Push model (pre-compute timelines)
Celebrities (>1M followers): Pull model (compute on demand)

Why?
- Celebrity posts to 100M followers = 100M writes (too expensive!)
- But only ~1000 celebrities
- So fetch celebrity tweets on demand (merge with pre-computed feed)
```

**Implementation:**
```python
CELEBRITY_THRESHOLD = 1_000_000

def get_timeline_hybrid(user_id, limit=20):
    # Get pre-computed timeline (non-celebrity tweets)
    regular_tweets = redis.lrange(f"timeline:{user_id}", 0, limit * 2)
    
    # Get followed celebrities
    following = db.follows.find({'follower_id': user_id})
    celebrity_ids = [
        f['following_id'] for f in following
        if get_follower_count(f['following_id']) > CELEBRITY_THRESHOLD
    ]
    
    if celebrity_ids:
        # Fetch celebrity tweets on demand
        celebrity_tweets = db.tweets.find({
            'user_id': {'$in': celebrity_ids},
            'created_at': {'$gte': datetime.now() - timedelta(days=7)}
        }).sort('created_at', -1).limit(50)
    else:
        celebrity_tweets = []
    
    # Merge and sort
    all_tweet_ids = regular_tweets + [t['tweet_id'] for t in celebrity_tweets]
    tweets = db.tweets.find({'tweet_id': {'$in': all_tweet_ids}})
    sorted_tweets = sorted(tweets, key=lambda t: t['created_at'], reverse=True)
    
    return sorted_tweets[:limit]
```

---

### 4. Search Service (Elasticsearch)

**Index tweets for full-text search**

**Elasticsearch mapping:**
```json
{
  "mappings": {
    "properties": {
      "tweet_id": {"type": "keyword"},
      "user_id": {"type": "keyword"},
      "username": {"type": "keyword"},
      "text": {"type": "text", "analyzer": "standard"},
      "hashtags": {"type": "keyword"},
      "mentions": {"type": "keyword"},
      "created_at": {"type": "date"},
      "likes_count": {"type": "integer"},
      "retweets_count": {"type": "integer"}
    }
  }
}
```

**Indexing pipeline:**
```python
@message_queue.subscribe('tweet.created')
def index_tweet(event):
    tweet = get_tweet(event['tweet_id'])
    
    # Extract hashtags and mentions
    hashtags = extract_hashtags(tweet['text'])
    mentions = extract_mentions(tweet['text'])
    
    # Index in Elasticsearch
    es.index(index='tweets', body={
        'tweet_id': tweet['tweet_id'],
        'user_id': tweet['user_id'],
        'username': get_username(tweet['user_id']),
        'text': tweet['text'],
        'hashtags': hashtags,
        'mentions': mentions,
        'created_at': tweet['created_at'],
        'likes_count': tweet['likes_count'],
        'retweets_count': tweet['retweets_count']
    })

# Search
def search_tweets(query, limit=20):
    result = es.search(index='tweets', body={
        'query': {
            'multi_match': {
                'query': query,
                'fields': ['text', 'hashtags', 'username']
            }
        },
        'sort': [{'created_at': 'desc'}],
        'size': limit
    })
    
    return [hit['_source'] for hit in result['hits']['hits']]
```

---

### 5. Media Service

**Handle image/video uploads**

```python
def upload_media(file):
    # Generate unique filename
    filename = f"{generate_uuid()}.{get_extension(file)}"
    
    # Upload to S3
    s3.upload_file(
        file,
        bucket='twitter-media',
        key=f"tweets/{filename}",
        ExtraArgs={'ContentType': file.content_type}
    )
    
    # Return CDN URL
    cdn_url = f"https://cdn.twitter.com/tweets/{filename}"
    
    # Create thumbnail (async)
    message_queue.publish('media.process', {
        'filename': filename,
        'operations': ['thumbnail', 'compress']
    })
    
    return cdn_url

# Background worker
@message_queue.subscribe('media.process')
def process_media(event):
    filename = event['filename']
    
    # Download from S3
    file = s3.download(filename)
    
    # Create thumbnail
    thumbnail = create_thumbnail(file, size=(200, 200))
    s3.upload(thumbnail, f"tweets/thumbnails/{filename}")
    
    # Compress
    compressed = compress_image(file, quality=85)
    s3.upload(compressed, f"tweets/{filename}")
```

---

## Step 6: Database Sharding

**Strategy: Shard by user_id**

```
Why user_id?
- Most queries filter by user_id
- Users follow users (related data on same shard)
- Even distribution

Shard = hash(user_id) % num_shards

Shard 1: Users 0-99M
Shard 2: Users 100M-199M
Shard 3: Users 200M-299M
...
```

**Tweets table sharding:**
```python
def get_shard_for_user(user_id):
    return user_id % NUM_SHARDS

def insert_tweet(tweet):
    shard = get_shard_for_user(tweet['user_id'])
    databases[shard].tweets.insert(tweet)

def get_user_tweets(user_id):
    shard = get_shard_for_user(user_id)
    return databases[shard].tweets.find({'user_id': user_id})
```

---

## Step 7: Caching Strategy

### 1. User Data (Redis)
```python
# Cache user profile (1 hour TTL)
redis.setex(f"user:{user_id}", 3600, user_data)

# Cache followers list (5 minutes)
redis.setex(f"followers:{user_id}", 300, follower_ids)
```

### 2. Tweet Data (Redis)
```python
# Cache individual tweets (1 hour)
redis.setex(f"tweet:{tweet_id}", 3600, tweet_data)

# Cache user's latest tweets (5 minutes)
redis.setex(f"user_tweets:{user_id}", 300, tweet_ids)
```

### 3. Timeline (Redis List)
```python
# Pre-computed timeline (stored indefinitely, updated on new tweet)
redis.lpush(f"timeline:{user_id}", tweet_id)
redis.ltrim(f"timeline:{user_id}", 0, 999)  # Keep last 1000
```

### 4. CDN for Media
```
Static assets: images, videos, avatars
Edge locations worldwide
Cache-Control: max-age=31536000 (1 year)
```

---

## Step 8: Additional Features

### Trending Topics

**Implementation:**
```python
# Real-time counting (Redis)
@message_queue.subscribe('tweet.created')
def update_trends(event):
    tweet = get_tweet(event['tweet_id'])
    hashtags = extract_hashtags(tweet['text'])
    
    for hashtag in hashtags:
        # Increment count (sliding window)
        redis.zincrby('trends:hourly', 1, hashtag)
    
# Get top trends
def get_trending_topics(limit=10):
    return redis.zrevrange('trends:hourly', 0, limit - 1, withscores=True)

# Reset hourly
@scheduler.every(1.hour)
def reset_trends():
    redis.delete('trends:hourly')
```

---

### Rate Limiting

```python
from flask_limiter import Limiter

limiter = Limiter(app, key_func=lambda: request.headers.get('X-User-ID'))

@app.route('/api/v1/tweets', methods=['POST'])
@limiter.limit("50 per hour")  # Max 50 tweets per hour
def create_tweet():
    ...
```

---

### Analytics (Optional)

```python
@message_queue.subscribe('tweet.created')
def track_analytics(event):
    # Send to analytics pipeline (Kafka)
    kafka.produce('analytics', {
        'event': 'tweet_created',
        'user_id': event['user_id'],
        'tweet_id': event['tweet_id'],
        'timestamp': event['timestamp']
    })

# Aggregation in data warehouse (Spark/Flink)
```

---

## Step 9: Scalability & Performance

### Load Balancing
```
Round-robin for stateless API servers
Consistent hashing for cache servers
Geographic routing (nearest data center)
```

### Auto-Scaling
```
Scale API servers based on CPU (>70% → add servers)
Scale databases based on connections
Scale cache based on memory usage
```

### Database Optimization
```
Indexes on frequently queried columns
Read replicas for timeline queries
Write to master, read from replicas
Connection pooling
```

---

## Final Architecture Diagram

```
          ┌─────────────┐
          │     CDN     │ (Images, videos)
          └─────────────┘
                │
┌───────────────▼───────────────┐
│      Load Balancer            │
└───────────────┬───────────────┘
                │
┌───────────────▼───────────────┐
│        API Gateway            │
│  (Auth, Rate Limit, Routing)  │
└───────┬───────────────────────┘
        │
    ┌───┴──────┬──────────┬──────────┐
    │          │          │          │
┌───▼────┐ ┌──▼─────┐ ┌──▼─────┐ ┌──▼──────┐
│ Tweet  │ │  User  │ │Timeline│ │ Search  │
│Service │ │ Service│ │Service │ │ Service │
│        │ │        │ │        │ │         │
│[Cache] │ │[Cache] │ │[Cache] │ │  (ES)   │
└───┬────┘ └───┬────┘ └───┬────┘ └─────────┘
    │          │          │
┌───▼──────────▼──────────▼────┐
│      Message Queue            │
│        (Kafka/RabbitMQ)       │
└───────────────┬───────────────┘
                │
    ┌───────────┼───────────┐
    │           │           │
┌───▼────┐  ┌──▼─────┐  ┌──▼──────┐
│ Tweet  │  │  User  │  │Timeline │
│   DB   │  │   DB   │  │Worker   │
│(Sharded)│  │(Sharded)│  │ Pool   │
└────────┘  └────────┘  └─────────┘
```

---

## Key Takeaways

✅ **Use hybrid timeline approach** - Push for regular users, pull for celebrities
✅ **Shard by user_id** - Co-locate related data
✅ **Cache aggressively** - Timelines, tweets, user data
✅ **Async processing** - Fanout via message queues
✅ **Elasticsearch for search** - Full-text tweet search
✅ **CDN for media** - Images and videos
✅ **Read-heavy optimization** - More reads than writes (100:1)
✅ **Eventual consistency** - Acceptable for social media

## Next Steps

Continue to **14_Design_URL_Shortener.md** for another design!
