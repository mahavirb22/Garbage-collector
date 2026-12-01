# MiniGC

MiniGC is a small, header-only C++17 mark-and-sweep garbage collector for
learning about reachability and memory management. It manages only objects
allocated through `minigc::gc_new<T>()`; it is not a garbage collector for
arbitrary C++ programs.

## Project layout

```text
include/minigc/minigc.hpp  Public header-only library
examples/demo.cpp          Interactive demonstrations
tests/test_gc.cpp          Automated behavior tests
docs/design.md             Design and complexity notes
CMakeLists.txt             Build and CTest configuration
```

## Build and run

Requires CMake 3.16+ and a C++17 compiler.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/minigc_demo
```

On Windows, run the demo as `.\build\Debug\minigc_demo.exe` with a
multi-configuration generator, or `.\build\minigc_demo.exe` with a
single-configuration generator.

## Basic usage

Managed classes implement `gc_trace()` and trace each `member_ptr` field:

```cpp
#include <minigc/minigc.hpp>

struct Node {
    int value;
    minigc::member_ptr<Node> next;

    explicit Node(int v) : value(v) {}
    void gc_trace() {
        if (next) next.trace();
    }
};

int main() {
    auto root = minigc::gc_new<Node>(42);
    minigc::collect();
}
```

See [docs/design.md](docs/design.md) for the object model, algorithm,
complexities, and limitations.
