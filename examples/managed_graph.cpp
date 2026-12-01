#include <minigc/minigc.hpp>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

struct Task {
    std::string name;
    std::vector<minigc::member_ptr<Task>> dependencies;

    explicit Task(std::string task_name) : name(std::move(task_name)) {}

    void gc_trace() {
        for (const auto& dependency : dependencies)
            if (dependency) dependency.trace();
    }

    ~Task() { std::cout << "reclaiming " << name << '\n'; }
};

int main() {
    {
        auto application = minigc::gc_new<Task>("application");
        {
            auto database = minigc::gc_new<Task>("database");
            auto logger = minigc::gc_new<Task>("logger");
            application->dependencies.emplace_back(database);
            application->dependencies.emplace_back(logger);
        }

        minigc::collect();
        std::cout << "tasks retained through application root: "
                  << minigc::live_count() << '\n';
    }

    minigc::collect();
    std::cout << "tasks remaining after root is released: "
              << minigc::live_count() << '\n';
}
