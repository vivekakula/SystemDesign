#include "demo_test.hpp"
#include <map>
#include <string>
#include <utility>
#include <vector>

// Guest and HotelManager are actors; reservations retain the guest ID for ownership checks.
struct Guest { std::string id; };
struct HotelManager { std::string id; };

struct Reservation {
    std::string guestId;
    int checkIn;
    int checkOut;
};

// In-memory room-night inventory; concurrent production booking needs a database transaction/lock.
class HotelInventory {
public:
    // Seeds one day's capacity; duplicate setup is rejected to avoid accidental inventory resets.
    bool setAvailability(const HotelManager& manager, int day, int rooms) {
        if (manager.id.empty() || day < 0 || rooms < 0) {
            return false;
        }
        return available_.emplace(day, rooms).second;
    }

    // Checks every night before decrementing any, so an unavailable date cannot partially book a stay.
    bool book(const Guest& guest, const std::string& bookingId, int checkIn, int checkOut) {
        if (guest.id.empty() || bookingId.empty() || checkIn < 0 || checkOut <= checkIn ||
            bookings_.count(bookingId) != 0) {
            return false;
        }
        for (int day = checkIn; day < checkOut; ++day) {
            const auto inventory = available_.find(day);
            if (inventory == available_.end() || inventory->second <= 0) {
                return false;
            }
        }
        for (int day = checkIn; day < checkOut; ++day) {
            --available_[day];
        }
        bookings_[bookingId] = {guest.id, checkIn, checkOut};
        return true;
    }

    // Restores the nights for one known booking and rejects repeated cancellation.
    bool cancel(const Guest& guest, const std::string& bookingId) {
        const auto found = bookings_.find(bookingId);
        if (guest.id.empty() || found == bookings_.end() || found->second.guestId != guest.id) {
            return false;
        }
        for (int day = found->second.checkIn; day < found->second.checkOut; ++day) {
            ++available_[day];
        }
        bookings_.erase(found);
        return true;
    }

private:
    std::map<int, int> available_;
    std::map<std::string, std::pair<int, int>> bookings_;
};

int main() {
    const Guest guest{"guest-1"};
    const Guest otherGuest{"guest-2"};
    const HotelManager manager{"manager-1"};
    HotelInventory inventory;
    CHECK(!inventory.setAvailability(manager, 9, -1));
    CHECK(inventory.setAvailability(manager, 10, 1));
    CHECK(!inventory.setAvailability(manager, 10, 5));
    CHECK(inventory.setAvailability(manager, 11, 1));
    CHECK(!inventory.book(guest, "missing-day", 10, 13));
    CHECK(inventory.book(guest, "b1", 10, 12));
    CHECK(!inventory.book(otherGuest, "b2", 11, 12));
    CHECK(!inventory.book(guest, "b1", 10, 11));
    CHECK(!inventory.cancel(otherGuest, "b1"));
    CHECK(inventory.cancel(guest, "b1"));
    CHECK(!inventory.cancel(guest, "b1"));
    CHECK(inventory.book(otherGuest, "b2", 10, 12));
}