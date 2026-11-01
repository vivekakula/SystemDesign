#include "demo_test.hpp"
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// Sequence numbers represent ordering within this one in-memory conversation.
struct Message {
    std::string id;
    std::string sender;
    std::string text;
    std::size_t sequence;
};

// User is the sending actor; message history stores its stable ID.
struct User {
    std::string id;
};

// Stores ordered messages and treats an identical message ID/payload retry as idempotent.
class Conversation {
public:
    // Returns false for invalid input or reuse of an ID with a different payload.
    bool send(const std::string& id, const User& sender, const std::string& text) {
        if (id.empty() || sender.id.empty() || text.empty()) {
            return false;
        }
        const auto previous = messagesById_.find(id);
        if (previous != messagesById_.end()) {
            return previous->second.sender == sender.id && previous->second.text == text;
        }
        Message message{id, sender.id, text, messages_.size() + 1};
        messages_.push_back(message);
        messagesById_.emplace(id, std::move(message));
        return true;
    }

    // Exposes read-only history so callers cannot bypass sequence assignment.
    const std::vector<Message>& messages() const {
        return messages_;
    }

private:
    std::unordered_map<std::string, Message> messagesById_;
    std::vector<Message> messages_;
};

int main() {
    const User alice{"alice"};
    const User bob{"bob"};
    Conversation chat;
    CHECK(chat.send("m1", alice, "hello"));
    CHECK(chat.send("m1", alice, "hello"));
    CHECK(!chat.send("m1", alice, "different payload"));
    CHECK(!chat.send("", alice, "invalid"));
    CHECK(chat.send("m2", bob, "hi"));
    CHECK(chat.messages().size() == 2);
    CHECK(chat.messages()[1].sequence == 2);
}