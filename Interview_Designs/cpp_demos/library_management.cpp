#include "demo_test.hpp"
#include <string>
#include <unordered_map>

// Active loan record ties one physical copy to one member.
struct Loan {
    std::string memberId;
    std::string copyId;
};

// Member borrows copies; Librarian manages which physical copies exist.
struct Member { std::string id; };
struct Librarian { std::string id; };

// Small in-memory circulation model; a database constraint is needed for multi-process safety.
class Library {
public:
    // Registers a unique physical copy as available.
    bool addCopy(const Librarian& librarian, const std::string& copyId) {
        return !librarian.id.empty() && !copyId.empty() && available_.emplace(copyId, true).second;
    }

    // Claims an available copy for a member; duplicate checkout is rejected.
    bool checkout(const Member& member, const std::string& copyId) {
        auto copy = available_.find(copyId);
        if (member.id.empty() || copy == available_.end() || !copy->second || loans_.count(copyId) != 0) {
            return false;
        }
        copy->second = false;
        loans_[copyId] = {member.id, copyId};
        return true;
    }

    // Only the borrowing member can return the active loan.
    bool returnCopy(const Member& member, const std::string& copyId) {
        const auto loan = loans_.find(copyId);
        if (member.id.empty() || loan == loans_.end() || loan->second.memberId != member.id) {
            return false;
        }
        loans_.erase(loan);
        available_[copyId] = true;
        return true;
    }

private:
    std::unordered_map<std::string, bool> available_;
    std::unordered_map<std::string, Loan> loans_;
};

int main() {
    const Member memberA{"member-a"};
    const Member memberB{"member-b"};
    const Librarian librarian{"librarian-1"};
    Library library;
    CHECK(library.addCopy(librarian, "copy-1"));
    CHECK(!library.addCopy(librarian, "copy-1"));
    CHECK(library.checkout(memberA, "copy-1"));
    CHECK(!library.addCopy(librarian, "copy-1"));
    CHECK(!library.checkout(memberB, "copy-1"));
    CHECK(!library.returnCopy(memberB, "copy-1"));
    CHECK(library.returnCopy(memberA, "copy-1"));
    CHECK(library.checkout(memberB, "copy-1"));
}