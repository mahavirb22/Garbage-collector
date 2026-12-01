#include <minigc/minigc.hpp>

#include <cstddef>
#include <iostream>
#include <stdexcept>

struct TestNode {
    int value;
    minigc::member_ptr<TestNode> next;
    static std::size_t destructions;

    explicit TestNode(int v) : value(v) {}
    void gc_trace() {
        if (next) next.trace();
    }
    ~TestNode() { ++destructions; }
};

std::size_t TestNode::destructions = 0;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void test_unreachable_cycle_is_collected() {
    const std::size_t starting_count = minigc::live_count();
    const std::size_t starting_destructions = TestNode::destructions;
    {
        auto first = minigc::gc_new<TestNode>(1);
        auto second = minigc::gc_new<TestNode>(2);
        first->next = second;
        second->next = first;
    }

    minigc::collect();
    require(minigc::live_count() == starting_count,
            "unreachable cycle remained in the heap");
    require(TestNode::destructions == starting_destructions + 2,
            "cycle objects were not both destroyed");
}

void test_transitively_reachable_object_survives() {
    const std::size_t starting_count = minigc::live_count();
    {
        auto root = minigc::gc_new<TestNode>(10);
        {
            auto child = minigc::gc_new<TestNode>(20);
            root->next = child;
        }

        minigc::collect();
        require(minigc::live_count() == starting_count + 2,
                "reachable child was collected");
        require(root->next->value == 20,
                "reachable child has an unexpected value");
    }

    minigc::collect();
    require(minigc::live_count() == starting_count,
            "objects became unreachable but were not collected");
}

void test_deep_graph_is_traced_iteratively() {
    constexpr int node_count = 50000;
    const std::size_t starting_count = minigc::live_count();
    {
        auto root = minigc::gc_new<TestNode>(0);
        auto current = root;
        for (int i = 1; i < node_count; ++i) {
            auto next = minigc::gc_new<TestNode>(i);
            current->next = next;
            current = next;
        }

        current = nullptr;
        minigc::collect();
        require(minigc::live_count() == starting_count + node_count,
                "deep reachable chain was not retained");

        auto* node = root.operator->();
        for (int i = 1; i < node_count; ++i) {
            require(static_cast<bool>(node->next),
                    "deep chain ended before its final node");
            node = node->next.operator->();
        }
        require(node->value == node_count - 1,
                "deep chain's final node has an unexpected value");
    }

    minigc::collect();
    require(minigc::live_count() == starting_count,
            "deep chain became unreachable but was not collected");
}

int main() {
    try {
        test_unreachable_cycle_is_collected();
        test_transitively_reachable_object_survives();
        test_deep_graph_is_traced_iteratively();
    } catch (const std::exception& error) {
        std::cerr << "Test failure: " << error.what() << '\n';
        return 1;
    }

    std::cout << "All MiniGC tests passed.\n";
}
