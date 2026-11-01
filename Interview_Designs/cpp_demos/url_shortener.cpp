#include "demo_test.hpp"
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>

// In-memory demo mapping short codes to destinations; this instance is not distributed.
// Creator/visitor identity is intentionally omitted because accounts are out of scope.
class UrlShortener {
public:
    // Accepts HTTP(S) prefixes and returns a code; validation here is intentionally basic.
    std::optional<std::string> shorten(const std::string& destination) {
        if (destination.rfind("https://", 0) != 0 && destination.rfind("http://", 0) != 0) {
            return std::nullopt;
        }
        const std::string code = encode(nextId_++);
        destinations_[code] = destination;
        return code;
    }

    // Resolves a code without mutating state; unknown codes return nullopt.
    std::optional<std::string> resolve(const std::string& code) const {
        const auto found = destinations_.find(code);
        if (found == destinations_.end()) {
            return std::nullopt;
        }
        return found->second;
    }

private:
    // Encodes a unique local counter in Base62; sequential IDs are not unguessable.
    static std::string encode(std::uint64_t value) {
        constexpr char alphabet[] = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
        std::string code;
        do {
            code.push_back(alphabet[value % 62]);
            value /= 62;
        } while (value != 0);
        return code;
    }

    std::uint64_t nextId_ = 1;
    std::unordered_map<std::string, std::string> destinations_;
};

int main() {
    UrlShortener service;
    const auto code = service.shorten("https://example.com/article");
    CHECK(code);
    CHECK(service.resolve(*code) == "https://example.com/article");
    CHECK(!service.shorten("not-a-url"));
    CHECK(!service.resolve("missing"));
}