#include <minigc/minigc.hpp>

#include <iostream>

struct Message {
    int number;
    minigc::member_ptr<Message> next;

    explicit Message(int value) : number(value) {}

    void gc_trace() {
        if (next) next.trace();
    }
};

int main() {
    {
        auto first = minigc::gc_new<Message>(1);
        auto second = minigc::gc_new<Message>(2);
        first->next = second;

        second = nullptr;
        minigc::collect();

        std::cout << "First message: " << first->number << '\n'
                  << "Linked message: " << first->next->number << '\n'
                  << "Managed objects: " << minigc::live_count() << '\n';
    }

    minigc::collect();
    std::cout << "Objects after root leaves scope: "
              << minigc::live_count() << '\n';
}
