# ECE 309: Data Structures and Object-Oriented Programming for Electrical and Computer Engineers · Final Project — Skills, Memory, and Command Policy

**Final project for the course ECE 309: Data Structures and Object-Oriented Programming for Electrical and Computer Engineers at North Carolina State University.**

## Overview

MiniHarness is a C++17 command line application that manages model conversations & tool interactions. The final project builds on Projects 2 and 3 by adding persistent memory, context selection, command policies, and skill management.


### Features

- **Persistent memory:** Store, recall, list, and forget memories across sessions.
- **Context management:** Select messages within a token budget while protecting system, pinned, and recent messages.
- **Command policies:** Evaluate simulated commands using an allowlist, argument pattern checks, confirmation requests, and sliding window rate limiting. Commands are not executed.
- **Skill management:** Search skill descriptions, resolve dependencies in dependency first order, detect cycles and missing requirements, and cache skill contents.



### Data structures and algorithms

| Component | Implementation |
|---|---|
| `MinHeap` and `top_k` | Vector backed binary heap and bounded top-k selection |
| `LruCache` | Hash table and manually linked doubly linked list |
| `MemoryIndex` | Pointer based binary search tree |
| Context selection | Min heap with role and age priorities |
| Command policies | Polymorphism, composite policy chain, and a timestamp queue |
| `DepGraph` | Directed adjacency lists, three-color DFS, and reverse BFS |
| `SkillIndex` | Hash based inverted index and heap based relevance ranking |

## Building and Testing

The project uses CMake and a C++17 compiler. The implementation was tested on Ubuntu/WSL2 with warnings treated as errors and AddressSanitizer and UndefinedBehaviorSanitizer enabled.

```sh
cmake -S . -B build-linux -DMH_WERROR=ON -DMH_SANITIZE=ON
cmake --build build-linux -j
ctest --test-dir build-linux --output-on-failure
```

### Verification

- **47 final project unit tests:** 8 instructor provided examples and 39 additional tests.
- **23 regression tests:** 14 from Project 2 and 9 from Project 3.
- **11 end to end sessions:** scripted application behavior and integration checks.
- **Performance measurements:** top-k versus full sorting, sequential versus shuffled BST height, and indexed versus linear search.

To run the final test suite (ora specific component independently):
```sh
./build-linux/test_final
./build-linux/test_final graph_
```

## Documentation

See the [final design log](docs/design-log-final.md) for implementation rationaleand test screenshots.





