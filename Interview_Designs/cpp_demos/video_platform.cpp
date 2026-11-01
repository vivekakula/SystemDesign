#include "demo_test.hpp"
#include <string>
#include <unordered_map>
#include <utility>

// Explicit lifecycle states prevent playback before processing succeeds.
enum class VideoState { Uploaded, Processing, Ready, Rejected };

// Creator is the actor that owns uploaded videos.
struct Creator {
    std::string id;
};

// Viewer is the actor requesting playback; this demo treats ready videos as public.
struct Viewer {
    std::string id;
};

struct Video {
    std::string id;
    std::string ownerId;
    VideoState state = VideoState::Uploaded;
};

// Demonstrates upload-to-publication state changes; media bytes live outside this model.
class VideoService {
public:
    // Registers a unique video ID in its initial Uploaded state.
    bool upload(const Creator& creator, std::string videoId) {
        if (creator.id.empty() || videoId.empty() || videos_.count(videoId) != 0) {
            return false;
        }
        videos_.emplace(videoId, Video{std::move(videoId), creator.id});
        return true;
    }

    // Starts processing only once and only from Uploaded.
    bool startProcessing(const std::string& id) {
        auto found = videos_.find(id);
        if (found == videos_.end() || found->second.state != VideoState::Uploaded) {
            return false;
        }
        found->second.state = VideoState::Processing;
        return true;
    }

    // Completes processing as Ready or Rejected; invalid state transitions fail.
    bool finishProcessing(const std::string& id, bool valid) {
        auto found = videos_.find(id);
        if (found == videos_.end() || found->second.state != VideoState::Processing) {
            return false;
        }
        found->second.state = valid ? VideoState::Ready : VideoState::Rejected;
        return true;
    }

    // A video is playable only after successful processing.
    bool canPlay(const Viewer& viewer, const std::string& id) const {
        if (viewer.id.empty()) {
            return false;
        }
        const auto found = videos_.find(id);
        return found != videos_.end() && found->second.state == VideoState::Ready;
    }

private:
    std::unordered_map<std::string, Video> videos_;
};

int main() {
    const Creator creator{"creator1"};
    const Viewer viewer{"viewer1"};
    VideoService service;
    CHECK(!service.upload(creator, ""));
    CHECK(service.upload(creator, "v1"));
    CHECK(!service.upload(Creator{"creator2"}, "v1"));
    CHECK(!service.canPlay(viewer, "v1"));
    CHECK(!service.finishProcessing("v1", true));
    CHECK(service.startProcessing("v1"));
    CHECK(service.finishProcessing("v1", true));
    CHECK(service.canPlay(viewer, "v1"));
}