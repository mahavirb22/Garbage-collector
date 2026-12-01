# MiniGC Design

## Goal and scope

MiniGC is an educational, header-only C++ mark-and-sweep collector. It manages
only objects allocated with `minigc::gc_new<T>()`; it does not inspect or collect
ordinary C++ allocations, stack variables, or raw pointers.

Because standard C++ does not expose precise stack and register references to a
library, callers explicitly identify roots and object references using
`gc_ptr<T>`, `member_ptr<T>`, and `gc_trace()`.

## Object model

- `gc_ptr<T>` is a root handle. Its lifetime registers and unregisters it with
  the collector.
- `member_ptr<T>` represents an edge from one managed object to another. It
  does not itself keep the target alive.
- `Box<T>` stores the managed value and GC metadata in the collector's heap list.
- Each managed type implements `gc_trace()` and traces every `member_ptr`
  field it owns.

## Collection algorithm

The managed heap is a directed graph. Objects are vertices, `member_ptr`
fields are edges, and `gc_ptr` instances form the root set.

1. Clear the reusable mark work stack.
2. Mark and enqueue every non-null root.
3. Iteratively process the work stack, calling each object's `gc_trace()`.
4. Sweep the allocation list, deleting unmarked objects and clearing marks on
   retained objects.

Iterative marking handles deep graphs without recursive C++ call-stack growth.
Tracing from roots, rather than counting incoming references, allows the
collector to reclaim unreachable cycles.

## Complexity

For `N` allocated objects, `V` reachable objects, and `E` references walked:

| Operation | Complexity |
| --- | --- |
| Mark | `O(V + E)` |
| Sweep | `O(N)` |
| Full collection | `O(N + E)` |
| Root removal | `O(1)` |

Automatic collection uses estimated `Box<T>` allocation bytes. Its threshold
is updated after collection to `max(2 * live_bytes, 4096)`, saturating on
integer overflow. An allocation that triggers a collection can still take
`O(N + E)`; this threshold is a heuristic, not a universal amortized
constant-time guarantee.

## Limitations

- Only `gc_new` allocations are managed.
- Every managed type must trace all GC references correctly.
- Raw pointers retained across a collection are not roots and can dangle.
- The collector is single-threaded and stop-the-world.
- It does not account for dynamic memory owned internally by managed objects.

## Demonstrations

`examples/demo.cpp` shows unreachable-cycle collection, transitive reachability,
and a 50,000-node chain. `tests/test_gc.cpp` contains automated checks for these
behaviors.
