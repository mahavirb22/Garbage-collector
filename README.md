# MiniGC

MiniGC is a small, header-only C++17 mark-and-sweep garbage collector for
learning about reachability and memory management. It manages only objects
allocated through `minigc::gc_new<T>()`; it is not a garbage collector for
arbitrary C++ programs.

## Project layout

```text
include/minigc/minigc.hpp  Public header-only library
examples/demo.cpp          Interactive demonstrations
examples/managed_graph.cpp Program-integration example
examples/simple_program.cpp Beginner-friendly usage example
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

## Using MiniGC in a program

MiniGC is not a drop-in collector for arbitrary C++ code. It manages only
objects created with `gc_new`. To manage a type, represent GC-owned references
with `member_ptr` and implement `gc_trace()` to visit those references. Keep
objects that should stay alive in `gc_ptr` roots. Ordinary stack variables,
raw pointers, `new`, and standard smart pointers are not tracked by MiniGC.

The [managed graph example](examples/managed_graph.cpp) models an application
that depends on a database and logger. The child handles leave scope, but both
objects stay alive while reachable from the application root. Once that root
leaves scope, the next collection reclaims the whole graph.

For a smaller example, [simple_program.cpp](examples/simple_program.cpp) creates
two linked messages, collects while the first is still a root, then collects
again after that root leaves scope.

To compile and run that example directly on Windows with MinGW:

```powershell
g++ -std=c++17 -Iinclude examples\simple_program.cpp -o simple_program.exe
.\simple_program.exe
```

See [docs/design.md](docs/design.md) for the object model, algorithm,
complexities, and limitations.
