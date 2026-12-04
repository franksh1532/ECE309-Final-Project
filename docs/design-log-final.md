# Final Project Design Log

**Author:** Hailey Franks  |  **P2 code used:** My own  |  **P3 code used:** My own

**Tools used:** CMake, GNU C++, Ubuntu/WSL2, AddressSanitizer, UndefinedBehaviorSanitizer, Git, provided test framework

**AI Use:** ChatGPT was used for reviewing the project specification, explaining the example code, helping with Ubuntu commands, and giving code comment suggestions. It also provided grammar/technical terminology suggestions for the comments, README, and design log. It assisted in helping debug my code by pointing to lines where errors were. ChatGPT did not rewrite my code to fix errors.



## 1. LRU cache: why get and put are O(1)

The cache combines a key to node unordered map with a manual doubly linked list. The head is most recently used and the tail is the least recently used. A successful `get` finds the node directly (no traversal required). Accessing the head doesn't require any relinking.

On a `get` hit for middle node "M", with previous node "P" and next "N", `unlink` sets `P->next = N` and `N->prev = P`, then sets both `M->prev` and `M->next` to `nullptr`. `push_front` sets `M->prev = nullptr`, `M->next = head_`, the old head's `prev = M`, and `head_ = M`. Clearing M's links leaves it detached.

When `put` needs to evict an entry it allocates the new node with null links and inserts it into the map before removing the victim. This avoids losing an existing entry if the allocation or map insertion fails. The victim is `tail_`. Its key is erased from the map before its memory is freed. For a list containing multiple nodes, the victim's previous node has its `next` set to `nullptr` and `tail_` becomes that previous node. For a single node list both `head_` and `tail_` become `nullptr`. The victim's two links are cleared and the node is deleted. The new node is then inserted using the same `push_front` operations described above. If the list is empty then `tail_` also becomes the new node.

Only a constant number of links are changed. With expected constant time hash lookups and amortized insertions, `get` and `put` are expected O(1).


## 2. Heap and top_k
top_k maintains a vector backed heap of at most k elements, with the lowest ranked element at the root. Once full, it replaces the root only when a better element arrives. Sift-up and sift-down cost O(log k). Popping and reversing the heap returns the highest ranked elements first. This gives O(N log k) time for k >= 2 and O(k) extra space, compared with O(N log N) for full sorting. For k = 1, time is O(N).

With 100,000 random integers and k = 10, my WSL2 test measured `top_k` at **16.663 ms** versus **138.364 ms** for full sorting. Results matched with a speedup of approximately 8.30 times. A comparison count test checks efficiency independently of timing.


![Top-k and full sort benchmark results](images/heap_benchmark.png)

*Figure 1: Heap benchmark with 100,000 integers and k = 10*


## 3. BST height
MemoryIndex is an unbalanced BST keyed by memory ID. Inserting IDs 1 through 1,000 sequentially produced a height of **1,000**, compared with **25** after shuffling. Each sequential ID is larger than the previous ones which forms a right only chain. Shuffling distributes nodes across subtrees. Search, insertion and removal take O(H), where H is tree height. Therefore, `find` can require O(N) comparisons in the sequential tree. AVL balancing would maintain O(log N) regardless of insertion order.

![Sequential and shuffled BST heights](images/bst_height.png)

*Figure 2: BST height comparison for 1,000 IDs*


## 4. Three colors in DFS
White nodes are unvisited, gray nodes are on the active DFS path, and black nodes are finished. An edge to a gray node indicates a cycle, while an edge to a black node does not. Consider the diamond graph A -> B, A -> C, B -> D, C -> D. DFS finishes D through B first. When C reaches D again, D is already black. A two state DFS that treats every previously visited node as a cycle would incorrectly reject this diamond. Appending nodes after processing their requirements produces dependency first order. The active DFS path identifies the exact cycle when one exists.


## 5. Inverted index vs. linear scan
The inverted index stores posting lists for distinct normalized words. Search scores document in the relevant lists and ranks them with `top_k`. The provided linear baseline retokenizes every document. Both methods used identical generated documents and 60 queries per collection size (with k = 5). Index construction was excluded from timing.

| documents | index (ms/query) | linear (ms/query) |
|---:|---:|---:|
| 100 | 0.051942 | 3.465530 |
| 1,000 | 0.164663 | 38.508099 |
| 5,000 | 0.603613 | 165.892220 |

Indexed search returned identical results and was faster at every tested size. Its relative advantage grew because the queries matched only a subset of documents. Common words can produce longer posting lists, and index construction also costs time and memory.

![Indexed and linear search benchmark results](images/index_benchmark.png)

*Figure 3: Average query times at three document counts*


## 6. Threat model

The default policy chain blocks unlisted programs and known forbidden command line patterns. It also requests confirmation for selected programs and limits the rate of allowed requests. Its ordering prevents earlier Deny decisions from consuming rate-limit slots, but an Ask can consume a slot even if the user declines. It is not a security sandbox: an allowlisted interpreter such as `python3` could perform arbitrary operations if actual execution were enabled, and substring matching cannot detect every harmful action. The project simulates commands rather than executing them.


## 7. What I would design differently

For longterm use, I would implement MemoryIndex as an AVL tree. Sequential memory IDs cause the current BST to degenerate as shown by its measured height of 1,000. Tracking node heights and rotating after insertion and removal would keep height logarithmic. This requires more complex update logic but improves worst case lookup performance. I would compare tree heights and insertion and lookup times, retain applicable correctness tests and add rotation specific tests.


## Appendix: Test Results

![Final unit test summary](images/final_tests.png)

*Figure 4: Final project unit test.*

![End to end session results](images/e2e_tests.png)

*Figure 5: End to end tests*

![CTest summary](images/ctest_tests.png)

*Figure 6: Complete CTest results*


###### I've gotten a grand total of 1 hour of sleep across 3 days from trying to crunch out this project. Why did I do this to myself?
