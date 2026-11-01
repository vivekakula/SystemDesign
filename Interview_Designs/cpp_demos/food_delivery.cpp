#include "demo_test.hpp"
#include <string>

// Order lifecycle states accepted by the transition function below.
enum class OrderStatus { Placed, Accepted, Preparing, PickedUp, Delivered, Cancelled };

// These roles interact with an order but have separate identities and responsibilities.
struct Customer { std::string id; };
struct Restaurant { std::string id; };
struct Courier { std::string id; };

struct Order {
    std::string id;
    std::string customerId;
    std::string restaurantId;
    OrderStatus status = OrderStatus::Placed;
    std::string courierId;

    Order(std::string orderId, const Customer& customer, const Restaurant& restaurant)
        : id(std::move(orderId)), customerId(customer.id), restaurantId(restaurant.id) {}
};

// State-machine transition: rejects illegal jumps such as Placed directly to Delivered.
bool transition(Order& order, OrderStatus next) {
    const bool valid =
        (order.status == OrderStatus::Placed && (next == OrderStatus::Accepted || next == OrderStatus::Cancelled)) ||
        (order.status == OrderStatus::Accepted && (next == OrderStatus::Preparing || next == OrderStatus::Cancelled)) ||
        (order.status == OrderStatus::Preparing && next == OrderStatus::PickedUp) ||
        (order.status == OrderStatus::PickedUp && next == OrderStatus::Delivered);
    if (!valid) {
        return false;
    }
    order.status = next;
    return true;
}

int main() {
    const Customer customer{"customer-1"};
    const Restaurant restaurant{"restaurant-1"};
    const Courier courier{"courier-4"};
    Order order{"order-1", customer, restaurant};
    CHECK(transition(order, OrderStatus::Accepted));
    CHECK(transition(order, OrderStatus::Preparing));
    order.courierId = courier.id;
    CHECK(transition(order, OrderStatus::PickedUp));
    CHECK(transition(order, OrderStatus::Delivered));
    CHECK(!transition(order, OrderStatus::Cancelled));
}