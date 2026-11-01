#include "demo_test.hpp"
#include <cstdint>
#include <string>
#include <unordered_map>

// Revision makes progress updates from multiple devices comparable.
struct Progress {
    std::string titleId;
    int positionSeconds;
    std::uint64_t revision = 0;
};

// Subscriber is the account actor; Profile represents one viewing identity under that account.
struct Subscriber {
    std::string id;
};

struct Profile {
    std::string id;
    std::string subscriberId;
};

// Keeps the newest accepted playback position per profile and title.
class WatchProgressService {
public:
    // Ignores invalid or stale revisions so delayed device updates cannot rewind progress.
    bool save(const Subscriber& subscriber, const Profile& profile, const std::string& titleId,
              int positionSeconds, std::uint64_t revision) {
        if (subscriber.id.empty() || profile.id.empty() || profile.subscriberId != subscriber.id ||
            titleId.empty() || positionSeconds < 0 || revision == 0) {
            return false;
        }
        auto& current = progress_[profile.id][titleId];
        if (revision <= current.revision) {
            return false;
        }
        current = {titleId, positionSeconds, revision};
        return true;
    }

    // Returns zero when the profile has not started the title.
    int resumeAt(const Subscriber& subscriber, const Profile& profile, const std::string& titleId) const {
        if (subscriber.id.empty() || profile.subscriberId != subscriber.id) {
            return 0;
        }
        const auto profileProgress = progress_.find(profile.id);
        if (profileProgress == progress_.end()) {
            return 0;
        }
        const auto title = profileProgress->second.find(titleId);
        return title == profileProgress->second.end() ? 0 : title->second.positionSeconds;
    }

private:
    std::unordered_map<std::string, std::unordered_map<std::string, Progress>> progress_;
};

int main() {
    const Subscriber subscriber{"sub-1"};
    const Profile profile{"profile-1", subscriber.id};
    const Profile otherSubscriberProfile{"profile-2", "sub-2"};
    WatchProgressService service;
    CHECK(service.save(subscriber, profile, "movie-7", 120, 2));
    CHECK(!service.save(subscriber, profile, "movie-7", 90, 1));
    CHECK(!service.save(subscriber, profile, "movie-7", -1, 3));
    CHECK(!service.save(subscriber, otherSubscriberProfile, "movie-7", 200, 3));
    CHECK(service.resumeAt(subscriber, profile, "movie-7") == 120);
    CHECK(service.resumeAt(subscriber, otherSubscriberProfile, "movie-7") == 0);
}