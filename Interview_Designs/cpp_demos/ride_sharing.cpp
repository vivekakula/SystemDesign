#include "demo_test.hpp"
#include <cmath>
#include <limits>
#include <optional>
#include <unordered_map>
#include <unordered_set>

// Planar coordinates keep the matching example small; production uses geo indexes and road distance.
struct Point {
    double x;
    double y;
};

struct Driver {
    int id;
    Point location;
    bool available = true;
};

// Rider is the requesting actor; one rider may create many ride requests over time.
struct Rider {
    int id;
};

struct Ride {
    int id;
    int riderId;
    int driverId;
    Point pickup;
    Point dropoff;
};

// In-memory ride lifecycle with nearest-available-driver matching.
class RideService {
public:
    // Adds one valid driver without replacing an existing driver's state.
    bool addDriver(Driver driver) {
        return driver.id > 0 && valid(driver.location) && drivers_.emplace(driver.id, driver).second;
    }

    // Claims the nearest available driver and rejects duplicate ride IDs or invalid coordinates.
    std::optional<Ride> requestRide(const Rider& rider, int rideId, Point pickup, Point dropoff) {
        if (rider.id <= 0 || rideId <= 0 || !valid(pickup) || !valid(dropoff) ||
            rideIds_.count(rideId) != 0) {
            return std::nullopt;
        }
        auto best = drivers_.end();
        double bestDistance = std::numeric_limits<double>::infinity();
        for (auto current = drivers_.begin(); current != drivers_.end(); ++current) {
            if (!current->second.available) {
                continue;
            }
            const double dx = current->second.location.x - pickup.x;
            const double dy = current->second.location.y - pickup.y;
            const double distance = dx * dx + dy * dy;
            if (distance < bestDistance ||
                (distance == bestDistance && best != drivers_.end() && current->first < best->first)) {
                bestDistance = distance;
                best = current;
            }
        }
        if (best == drivers_.end()) {
            return std::nullopt;
        }
        best->second.available = false;
        rideIds_.insert(rideId);
        const Ride ride{rideId, rider.id, best->first, pickup, dropoff};
        rides_.emplace(rideId, ride);
        return ride;
    }

    // Completes an active ride, moves the driver to the dropoff, and makes the driver available.
    bool completeRide(int rideId) {
        const auto ride = rides_.find(rideId);
        if (ride == rides_.end()) {
            return false;
        }
        auto& driver = drivers_.at(ride->second.driverId);
        driver.location = ride->second.dropoff;
        driver.available = true;
        rides_.erase(ride);
        return true;
    }

private:
    // Rejects NaN and infinity before they can corrupt distance comparisons.
    static bool valid(Point point) {
        return std::isfinite(point.x) && std::isfinite(point.y);
    }

    std::unordered_map<int, Driver> drivers_;
    std::unordered_map<int, Ride> rides_;
    std::unordered_set<int> rideIds_;
};

int main() {
    const Rider rider{101};
    RideService service;
    CHECK(service.addDriver({1, {0.0, 0.0}}));
    CHECK(service.addDriver({2, {10.0, 10.0}}));
    CHECK(!service.addDriver({1, {1.0, 1.0}}));
    const auto ride = service.requestRide(rider, 50, {1.0, 1.0}, {5.0, 5.0});
    CHECK(ride && ride->driverId == 1);
    CHECK(!service.requestRide(rider, 50, {1.0, 1.0}, {3.0, 3.0}));
    CHECK(!service.requestRide(rider, 51, {std::numeric_limits<double>::quiet_NaN(), 1.0}, {3.0, 3.0}));
    const auto nextRide = service.requestRide(rider, 51, {1.0, 1.0}, {2.0, 2.0});
    CHECK(nextRide && nextRide->driverId == 2);
    CHECK(service.completeRide(50));
    CHECK(!service.requestRide(rider, 50, {5.0, 5.0}, {6.0, 6.0}));
    const auto thirdRide = service.requestRide(rider, 52, {5.0, 5.0}, {6.0, 6.0});
    CHECK(thirdRide && thirdRide->driverId == 1);
}