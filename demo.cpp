#include "minigc.hpp"
#include <iostream>

struct Node {
    int val;
    minigc::member_ptr<Node> next;
    Node(int v) : val(v) {}
    void gc_trace() { if (next) next.trace(); }
    ~Node() { std::cout << "  destroying node " << val << "\n"; }
};

void demo_cycle() {
    std::cout << "--- cycle test (shared_ptr would leak this) ---\n";
    {
        auto a = minigc::gc_new<Node>(1);
        auto b = minigc::gc_new<Node>(2);
        a->next = b;
        b->next = a;
    }
    std::cout << "live before collect: " << minigc::live_count() << "\n";
    minigc::collect();
    std::cout << "live after collect: " << minigc::live_count() << "\n\n";
}

void demo_reachable() {
    std::cout << "--- transitive reachability test ---\n";
    auto keep = minigc::gc_new<Node>(100);
    {
        auto temp = minigc::gc_new<Node>(200);
        keep->next = temp;
    }
    minigc::collect();
    std::cout << "survived: keep->val=" << keep->val
              << " keep->next->val=" << keep->next->val << "\n";
}

int main() {
    demo_cycle();
    demo_reachable();
}
