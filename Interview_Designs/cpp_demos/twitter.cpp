#include <algorithm>
#include "demo_test.hpp"
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

// Feed item ordered by its monotonically increasing demo ID.
struct Post {
    int id;
    int authorId;
    std::string text;
};

// User is the social-platform actor; feed and follow relationships use its stable ID.
struct User {
    int id;
};

// In-memory feed model; a production service would partition posts and build feeds asynchronously.
class FeedService {
public:
    // Adds a follow edge; self-follows and duplicate edges are rejected.
    bool follow(const User& user, const User& author) {
        if (user.id <= 0 || author.id <= 0 || user.id == author.id) {
            return false;
        }
        return following_[user.id].insert(author.id).second;
    }

    // Removes an existing follow edge and reports whether anything changed.
    bool unfollow(const User& user, const User& author) {
        const auto found = following_.find(user.id);
        return found != following_.end() && found->second.erase(author.id) != 0;
    }

    // Stores a validated post and returns its ID, or nullopt when input is invalid.
    std::optional<int> publish(const User& author, std::string text) {
        if (author.id <= 0 || text.empty() || text.size() > 280) {
            return std::nullopt;
        }
        const int id = nextId_++;
        posts_.push_back({id, author.id, std::move(text)});
        return id;
    }

    // Builds a newest-first page; beforeId is an exclusive cursor, not an offset.
    std::vector<Post> timeline(const User& user, int beforeId, std::size_t limit) const {
        std::vector<Post> result;
        if (user.id <= 0 || beforeId <= 0 || limit == 0) {
            return result;
        }
        const auto follows = following_.find(user.id);
        for (const auto& post : posts_) {
            const bool followsAuthor = follows != following_.end() &&
                                       follows->second.count(post.authorId) != 0;
            if (post.id < beforeId && (post.authorId == user.id || followsAuthor)) {
                result.push_back(post);
            }
        }
        std::sort(result.begin(), result.end(), [](const Post& left, const Post& right) {
            return left.id > right.id;
        });
        if (result.size() > limit) {
            result.resize(limit);
        }
        return result;
    }

private:
    int nextId_ = 1;
    std::vector<Post> posts_;
    std::unordered_map<int, std::unordered_set<int>> following_;
};

int main() {
    const User alice{1};
    const User bob{2};
    const User charlie{3};
    FeedService feed;
    CHECK(feed.follow(alice, bob));
    CHECK(!feed.follow(alice, alice));
    feed.publish(bob, "hello");
    feed.publish(charlie, "not in this feed");
    feed.publish(alice, "my post");
    CHECK(!feed.publish(alice, std::string(281, 'x')));

    const auto timeline = feed.timeline(alice, 100, 1);
    CHECK(timeline.size() == 1);
    CHECK(timeline.front().text == "my post");
    CHECK(feed.timeline(alice, 100, 0).empty());
}