#include <minigc/minigc.hpp>
#include <cstdlib>
#include <iostream>

struct Node {
    int val;
    minigc::member_ptr<Node> next;
    Node(int v) : val(v) {}
    void gc_trace() { if (next) next.trace(); }
    ~Node() { std::cout << "  destroying node " << val << "\n"; }
};

struct DeepNode {
    int val;
    minigc::member_ptr<DeepNode> next;
    explicit DeepNode(int v) : val(v) {}
    void gc_trace() { if (next) next.trace(); }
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

void demo_deep_graph() {
    std::cout << "--- deep graph test ---\n";
    constexpr int node_count = 50000;
    auto root = minigc::gc_new<DeepNode>(0);
    auto current = root;
    for (int i = 1; i < node_count; ++i) {
        auto next = minigc::gc_new<DeepNode>(i);
        current->next = next;
        current = next;
    }

    current = nullptr;
    minigc::collect();
    auto* node = root.operator->();
    for (int i = 1; i < node_count && node->next; ++i)
        node = node->next.operator->();
    if (node->val != node_count - 1 ||
        minigc::live_count() < static_cast<std::size_t>(node_count)) {
        std::cerr << "deep graph was not retained\n";
        std::exit(1);
    }
    std::cout << "retained " << minigc::live_count()
              << " nodes; last value=" << node->val << "\n\n";
}

int main() {
    demo_cycle();
    demo_reachable();
    demo_deep_graph();
}
