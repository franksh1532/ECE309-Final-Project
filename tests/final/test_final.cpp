// =========================================================================
// ECE 309 - Final Project
// Hailey Franks
// Fall 2026
//
// File: test_final.cpp
// Path: tests/final/test_final.cpp
//
// Description: ECE 309 Final Project unit tests (section 8)
// Contains 47 total tests: 8 instructor examples and 39 additional tests
// Tests are grouped by component; original TEST(...) names are preserved
//
// --------------------------------------------------------------------------
//
// Run all:       ./build-linux/test_final
// Run one area:  ./build-linux/test_final heap_
// Run one test:  ./build-linux/test_final =heap_pops_in_order
// List tests:    ./build-linux/test_final --list
// Benchmarks:    tests 8 (heap), 22 (BST), 47 (index)
//
// (Timing is reported for the design log, not used as a pass threshold)
// =========================================================================




// --------- 7.3 Restrictions ---------
// STL use follows the per file restrictions defined in Section 7.3
//
// Section 8 explicitly requires comparing our top_k implementation
// against a full std::sort for correctness & performance
//
// Section 8 also requires comparing BST heights (using sequential
// and shuffled insertion orders), std::shuffle generates the
// randomized insertion order
//
// These standard library functions are used for testing purposes and
// are not substitutes for the required data structure implementations
// ------------------------------------




// #########################################################################
//                   TABLE OF CONTENTS - grouped by component
// #########################################################################
//
// Retained example tests have [PROVIDED] next to them
//
// 1) MinHeap and top-k (8 tests)
//    01. Heap ordering and duplicates - heap_pops_in_order [PROVIDED]
//    02. Empty heap exceptions - heap_empty_exceptions
//    03. Single element, clear and reuse - heap_single_clear_reuse
//    04. Top-k boundary values - heap_top_k_boundaries
//    05. Reverse heap comparator - heap_reverse_comparator
//    06. Custom record comparator - heap_custom_comparator
//    07. Bounded top-k comparisons - heap_top_k_bounded_comparisons
//    08. Top-k versus full-sort benchmark - heap_top_k_random_timing
//
//  ---
//
// 2) LRU Cache (7 tests)
//    09. LRU eviction after access - lru_evicts_least_recently_used [PROVIDED]
//    10. LRU access order and statistics - lru_get_recency_and_stats
//    11. Update an existing cache entry - lru_update_existing_key
//    12. Zero-capacity cache - lru_zero_capacity
//    13. Single-capacity cache - lru_single_capacity
//    14. Erase from every list position - lru_erase_positions
//    15. Cache clear and reuse - lru_clear_and_reuse
//
//  ---
//
// 3) MemoryIndex (BST) (7 tests)
//    16. BST two-child removal - bst_remove_two_children [PROVIDED]
//    17. BST insertion, lookup and height - bst_insert_find_and_height
//    18. BST leaf and single-child removal - bst_remove_leaf_and_one_child
//    19. BST root and successor child - bst_remove_root_successor_child
//    20. Repeated BST root removal - bst_remove_roots_until_empty
//    21. BST clear and reuse - bst_clear_and_reuse
//    22. Sequential versus shuffled BST height - bst_sequential_vs_shuffled_height
//
//  ---
//
// 4) Context Selection (5 tests)
//    23. Context budget worked example - ctx_spec_example [PROVIDED]
//    24. Context exact fit and empty input - ctx_fits_and_empty
//    25. Protected messages over budget - ctx_protected_over_budget
//    26. Context role and age priority - ctx_drop_rank_and_age
//    27. Recent-message and zero-budget boundaries - ctx_recent_and_zero_budget
//
//  ---
//
// 5) Command Policies (8 tests)
//    28. Rate-limit window boundary - pol_rate_limit_window_boundary [PROVIDED]
//    29. Policy precedence and short-circuit - pol_chain_first_deny_stops_first_ask_wins [PROVIDED]
//    30. Exact program allowlist - pol_allowlist_exact_match
//    31. Forbidden command substrings - pol_argument_patterns
//    32. Exact confirmation policy - pol_confirm_exact_match
//    33. Rate-limit queue tracking - pol_rate_limit_tracking
//    34. All 27 policy combinations - pol_chain_all_combinations
//    35. Nested policies and rate-limit slots - pol_nested_chain_and_rate_limit
//
//  ---
//
// 6) Dependency Graph (7 tests)
//    36. DFS diamond and active cycle path - graph_order_and_cycle_message [PROVIDED]
//    37. Graph node and edge operations - graph_nodes_and_edges
//    38. Diamond dependency ordering - graph_diamond_and_edge_order
//    39. Exact cycle error messages - graph_exact_cycle_errors
//    40. Missing dependencies and first error - graph_missing_and_first_error
//    41. Reverse BFS distance and cycles - graph_dependents_distance_and_cycles
//    42. Deep dependency chain - graph_chain_and_deep_order
//
//  ---
//
// 7) SkillIndex (5 tests)
//    43. Index ranking and ties - index_ranking_and_ties [PROVIDED]
//    44. Unique postings and normalized words - index_unique_postings_and_words
//    45. Search ranking and query boundaries - index_query_boundaries
//    46. Randomized linear-search agreement - index_random_linear_agreement
//    47. Indexed versus linear search benchmark - index_search_timing
//
// #########################################################################



// -- TEST FRAMEWORK/HELPERS --
#include "../mini_test.h"
#include "../test_helpers.h"

// -- PROJECT HEADERS --
#include "memory/context_builder.h"
#include "memory/memory_index.h"
#include "memory/memory_store.h"
#include "policy/policies.h"
#include "policy/policy_chain.h"
#include "skills/dep_graph.h"
#include "skills/skill_catalog.h"
#include "skills/skill_index.h"
#include "util/lru_cache.h"
#include "util/min_heap.h"

// -- STANDARD LIBRARY HEADERS --
#include <algorithm>    // REQUIRED reference sorting & randomized test inputs
#include <chrono>       // performance timing & duration calculations
#include <cstdio>       // printing performance measurements
#include <cstdint>      // fixed width int types for memory IDs
#include <functional>   // custom heap and top_k comparators
#include <random>       // reproducible randomized test data
#include <stdexcept>    // exception type verification
#include <memory>       // smart pointers/policy ownership
#include <string>       // keys/messages/documents/queries
#include <utility>      // ownership transfers using std::move
#include <vector>       // test inputs & expected result sequences






// ------------------------------------







// =========================================================================
// SECTION 1: MINHEAP AND TOP-K - TESTS 01-08 (8 tests)
// 1 instructor-provided example, 7 additional tests
// =========================================================================

// -------------------------------------------------------------------------
// TEST 01: Heap ordering and duplicates
// Source: instructor provided example
// Description: Push unsorted integers and verify minimum first pops, including repeated values
// Purpose: Catch violations of the min heap ordering invariant OR accidental loss of duplicate entries
// -------------------------------------------------------------------------
TEST(heap_pops_in_order){
    MinHeap<int> h;
    // insert out of order, including the duplicate 1
    for (int x : {5, 1, 4, 1, 3}) h.push(x);
    // the duplicate must occupy its own heap entry
    CHECK_EQ(h.size(), std::size_t{5});
    CHECK_EQ(h.top(), 1);
    // removing every root should produce ascending order
    std::vector<int> got;
    while (!h.empty()) got.push_back(h.pop());
    CHECK_EQ(got, (std::vector<int>{1, 1, 3, 4, 5}));
}

// -------------------------------------------------------------------------
// TEST 02: Empty heap exceptions
// Description: Verify top() & pop() throw std::out_of_range on an empty heap
// Purpose: Ensure invalid root access fails explicitly rather than reading from an empty vector
// -------------------------------------------------------------------------
TEST(heap_empty_exceptions){
    MinHeap<int> h;

    // no push has occurred; this exercises the initial empty state
    CHECK(h.empty());

    // both operations require a root; empty access must throw
    CHECK_THROWS(h.top(), std::out_of_range);
    CHECK_THROWS(h.pop(), std::out_of_range);
}

// -------------------------------------------------------------------------
// TEST 03: Single element, clear and reuse
// Description: Check single element removal, empty state after clear & subsequent insertion
// Purpose: Catch stale heap state when the final item is removed or the container is cleared & reused
// -------------------------------------------------------------------------
TEST(heap_single_clear_reuse){
    MinHeap<int> h;

    h.push(42);

    CHECK_EQ(h.pop(), 42);
    CHECK(h.empty());

    h.push(9);
    h.push(-3);

    // clear must remove every element, not just the root
    h.clear();

    CHECK_EQ(h.size(), std::size_t{0});

    // reuse the same object to detect stale state left behind by clear()
    h.push(7);
    h.push(2);

    CHECK_EQ(h.pop(), 2);
    CHECK_EQ(h.pop(), 7);

    CHECK(h.empty());
}

// -------------------------------------------------------------------------
// TEST 04: Top-k boundary values
// Description: Exercise empty input, k = 0, k = 1, normal k, k = n and k > n
// Purpose: Ensure selection never returns more than the available items and handles zero length results safely
// -------------------------------------------------------------------------
TEST(heap_top_k_boundaries){

    const std::vector<int> items{5, 1, 9, 3, 7, 9};

    // zero length or empty selection produces no results
    CHECK(top_k(items, 0).empty());
    CHECK(top_k(std::vector<int>{}, 3).empty());

    // compare complete ranked vectors, retaining duplicate values
    CHECK_EQ(top_k(items, 1), (std::vector<int>{9}));
    CHECK_EQ(top_k(items, 3), (std::vector<int>{9, 9, 7}));
    // k equal to or greater than n must return the entire ranked input
    CHECK_EQ(top_k(items, items.size()), (std::vector<int>{9, 9, 7, 5, 3, 1}));
    CHECK_EQ(top_k(items, 20), (std::vector<int>{9, 9, 7, 5, 3, 1}));
}

// -------------------------------------------------------------------------
// TEST 05: Reverse heap comparator
// Description: Use std::greater to reverse heap order & top-k ranking
// Purpose: Show that the comparator defines the heap and ranking order, rather than assuming numeric ascending order
// -------------------------------------------------------------------------
TEST(heap_reverse_comparator){
    MinHeap<int, std::greater<int>> h;

    for (int x : {3, 8, -1, 8, 2}){
        h.push(x);
    }

    // with greater<int>, the heap root is the largest numeric value
    std::vector<int> got;

    while (!h.empty()){
        got.push_back(h.pop());
    }

    CHECK_EQ(got, (std::vector<int>{8, 8, 3, 2, -1}));
    // reversing the comparator also reverses which values count as the best k
    CHECK_EQ(top_k(std::vector<int>{3, 8, -1, 2}, 2, std::greater<int>{}), (std::vector<int>{-1, 2}));
}

// -------------------------------------------------------------------------
// TEST 06: Custom record comparator
// Description: Rank records with no operator<; verify the comparator and tie rule are honored
// Purpose: Demonstrate that generic heap operations honor a supplied comparator and do not require a record operator<
// -------------------------------------------------------------------------
TEST(heap_custom_comparator){
    struct Scored{
        int score;
        int id;
    };

    const bool newer_first = true;

    auto less = [newer_first](const Scored& a, const Scored& b){

        if (a.score != b.score){
            return a.score < b.score;
        }

        // when scores tie larger id ranks higher
        return newer_first ? a.id < b.id : a.id > b.id;
    };

    const std::vector<Scored> items{{3, 1}, {1, 2}, {3, 4}, {2, 3}};
    MinHeap<Scored, decltype(less)> h(less);

    for (const auto& item : items){
        h.push(item);
    }

    // id 2 has the lowest score; after its removal, id 3 becomes the root
    CHECK_EQ(h.top().id, 2);
    CHECK_EQ(h.pop().id, 2);
    CHECK_EQ(h.top().id, 3);

    // equal scores favor the larger ID under this custom comparator
    const auto best = top_k(items, 2, less);

    REQUIRE(best.size() == 2);

    CHECK_EQ(best[0].id, 4);
    CHECK_EQ(best[1].id, 1);
}

// -------------------------------------------------------------------------
// TEST 07: Bounded top-k comparisons
// Description: Count comparisons for a fixed small-k workload to detect full sort behavior
// Purpose: Detect excessive ordering work on a fixed small-k workload without relying on machine dependent timing
// -------------------------------------------------------------------------
TEST(heap_top_k_bounded_comparisons){
    constexpr std::size_t n = 100000;

    std::mt19937 rng(310);
    std::uniform_int_distribution<int> dist(-1000000, 1000000);
    std::vector<int> items;

    items.reserve(n);

    for (std::size_t i = 0; i < n; ++i){
        items.push_back(dist(rng));
    }

    // count ordering comparisons only; machine speed is not a pass criterion
    std::size_t comparisons = 0;

    auto less = [&comparisons](int a, int b){
        ++comparisons;
        return a < b;
    };

    const auto best = top_k(items, 10, less);

    // the reference sort does not use the instrumented comparator
    std::sort(items.begin(), items.end(), std::greater<int>{});
    items.resize(10);

    CHECK_EQ(best, items);
    CHECK(comparisons < 3 * n);  // generous bound for this fixed small-k workload
}

// -------------------------------------------------------------------------
// TEST 08: Top-k versus full sort benchmark
// Description: Compare results & print both timings for 100,000 random integers, k = 10
// Purpose: Provide reproducible correctness & performance evidence for bounded selection versus sorting the entire input
// -------------------------------------------------------------------------
TEST(heap_top_k_random_timing){
    constexpr std::size_t n = 100000;
    constexpr std::size_t k = 10;

    std::mt19937 rng(309);  // fixed seed makes the input reproducible
    std::uniform_int_distribution<int> dist(-1000000, 1000000);
    std::vector<int> items;

    items.reserve(n);
    for (std::size_t i = 0; i < n; ++i){
        items.push_back(dist(rng));
    }

    // copy the same input before timing the full sort
    std::vector<int> sorted = items;

    // measure the two algorithms independently using identical input
    using Clock = std::chrono::steady_clock;

    const auto heap_start = Clock::now();
    const auto best = top_k(items, k);
    const auto heap_end = Clock::now();

    const auto sort_start = Clock::now();

    std::sort(sorted.begin(), sorted.end(), std::greater<int>{});

    const auto sort_end = Clock::now();

    sorted.resize(k);  // keep only the first k items of the sorted result

    const double heap_ms = std::chrono::duration<double, std::milli>(heap_end - heap_start).count();
    const double sort_ms = std::chrono::duration<double, std::milli>(sort_end - sort_start).count();

    std::printf("    [measurement] n=%zu, k=%zu: top_k = %.3f ms; full sort = %.3f ms\n", n, k, heap_ms, sort_ms);
    // compare against the sorted prefix so the benchmark also checks correctness
    CHECK_EQ(best, sorted);
}

// =========================================================================
// SECTION 2: LRU CACHE - TESTS 09-15 (7 tests)
// 1 instructor-provided example, 6 additional tests
// =========================================================================

// -------------------------------------------------------------------------
// TEST 09: LRU eviction after access
// Source: instructor provided example
// Description: Refresh a cached key then verify the least recently used entry is evicted
// Purpose: Verify that eviction depends on access recency, not insertion order alone
// -------------------------------------------------------------------------
TEST(lru_evicts_least_recently_used){
    LruCache<std::string, int> c(2);
    // fill the 2 entry cache before refreshing a
    c.put("a", 1);
    c.put("b", 2);
    REQUIRE(c.get("a") != nullptr);   // "a" is now the most recent
    c.put("c", 3);                    // full: "b" must go
    // verify both membership and the final recency order
    CHECK(c.contains("a"));
    CHECK(!c.contains("b"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"c", "a"}));
    // exactly 1 insertion required an eviction
    CHECK_EQ(c.stats().evictions, std::size_t{1});
}

// -------------------------------------------------------------------------
// TEST 10: LRU access order and statistics
// Description: Verify get refreshes recency, contains does not, and hit/miss counts are correct
// Purpose: Distinguish recency changing lookups from membership checks & verify accurate cache accounting
// -------------------------------------------------------------------------
TEST(lru_get_recency_and_stats){
    LruCache<std::string, int> c(3);

    c.put("a", 1);
    c.put("b", 2);
    c.put("c", 3);

    // a middle node becomes the head when accessed
    const int* value = c.get("b");
    REQUIRE(value != nullptr);
    CHECK_EQ(*value, 2);
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"b", "c", "a"}));

    // checking for a key does not make it more recent
    CHECK(c.contains("a"));
    CHECK(!c.contains("missing"));

    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"b", "c", "a"}));
    // contains() is not a get(), so only the earlier access counts as a hit
    CHECK_EQ(c.stats().hits, std::size_t{1});
    CHECK_EQ(c.stats().misses, std::size_t{0});

    // a missing key must not be inserted into the map
    CHECK(c.get("missing") == nullptr);
    CHECK_EQ(c.size(), std::size_t{3});
    CHECK_EQ(c.stats().misses, std::size_t{1});

    c.put("d", 4);  // "a" is still the least recently used
    CHECK(!c.contains("a"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"d", "b", "c"}));
    CHECK_EQ(c.stats().evictions, std::size_t{1});
}

// -------------------------------------------------------------------------
// TEST 11: Update an existing cache entry
// Description: Replace a value without eviction, update recency, then check the next victim
// Purpose: Catch implementations that evict or duplicate an existing key when updating a full cache
// -------------------------------------------------------------------------
TEST(lru_update_existing_key){
    LruCache<int, std::string> c(2);

    c.put(1, "old");
    c.put(2, "second");
    c.put(1, "new");  // cache is full, but this key already exists

    // updating a full cache must neither increase size nor count as an eviction
    CHECK_EQ(c.size(), std::size_t{2});
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{1, 2}));
    CHECK_EQ(c.stats().evictions, std::size_t{0});
    CHECK_EQ(c.stats().hits, std::size_t{0});
    CHECK_EQ(c.stats().misses, std::size_t{0});

    // verify the cached value was replaced, not merely moved to the front
    const std::string* value = c.get(1);
    REQUIRE(value != nullptr);
    CHECK_EQ(*value, std::string("new"));

    c.put(3, "third");  // key 2, not the updated key 1, is evicted
    CHECK(!c.contains(2));

    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{3, 1}));
    CHECK_EQ(c.stats().evictions, std::size_t{1});
}

// -------------------------------------------------------------------------
// TEST 12: Zero capacity cache
// Description: Verify no entry can be stored or evicted & all gets are misses
// Purpose: Ensure a zero capacity cache performs no list insertion or eviction & still records misses
// -------------------------------------------------------------------------
TEST(lru_zero_capacity){
    LruCache<int, int> c(0);

    c.put(1, 10);
    c.put(2, 20);

    // zero capacity must remain empty after attempted insertions
    CHECK_EQ(c.capacity(), std::size_t{0});
    CHECK_EQ(c.size(), std::size_t{0});
    CHECK(c.keys_mru_to_lru().empty());

    // attempted puts must leave neither a map entry nor a removable list node
    CHECK(!c.contains(1));
    CHECK(!c.erase(2));

    CHECK(c.get(1) == nullptr);
    CHECK(c.get(2) == nullptr);

    CHECK_EQ(c.stats().hits, std::size_t{0});
    CHECK_EQ(c.stats().misses, std::size_t{2});
    CHECK_EQ(c.stats().evictions, std::size_t{0});

    c.clear();  // clearing an empty cache must also be safe

    CHECK_EQ(c.stats().misses, std::size_t{2});
}

// -------------------------------------------------------------------------
// TEST 13: Single capacity cache
// Description: Exercise update/eviction/removal & reuse when head & tail are the same node
// Purpose: Exercise the special case where the same node is both the head & tail of the recency list
// -------------------------------------------------------------------------
TEST(lru_single_capacity){
    LruCache<int, int> c(1);

    c.put(1, 10);
    c.put(1, 11);  // update, not eviction
    const int* updated = c.get(1);
    REQUIRE(updated != nullptr);
    CHECK_EQ(*updated, 11);
    CHECK_EQ(c.stats().evictions, std::size_t{0});

    // changing the key at capacity one exercises both list endpoints
    c.put(2, 20);  // evict the only existing node
    CHECK(!c.contains(1));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{2}));
    CHECK_EQ(c.stats().evictions, std::size_t{1});

    // remove the sole entry and verify the empty list transition
    REQUIRE(c.erase(2));
    CHECK_EQ(c.size(), std::size_t{0});
    CHECK(c.keys_mru_to_lru().empty());

    c.put(3, 30);  // head and tail must both be valid after reuse

    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{3}));
    const int* value = c.get(3);

    REQUIRE(value != nullptr);
    CHECK_EQ(*value, 30);
    CHECK_EQ(c.stats().evictions, std::size_t{1});
}

// -------------------------------------------------------------------------
// TEST 14: Erase from every list position
// Description: Remove head, middle, tail & last node, check recency order & size
// Purpose: Catch broken neighbor links or stale hash map entries when unlinking nodes from different positions
// -------------------------------------------------------------------------
TEST(lru_erase_positions){
    LruCache<int, int> c(5);

    for (int key = 1; key <= 5; ++key){
        c.put(key, key * 10);
    }

    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{5, 4, 3, 2, 1}));

    // each removal must preserve the links between surviving nodes
    REQUIRE(c.erase(5));  // head
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{4, 3, 2, 1}));
    REQUIRE(c.erase(3));  // middle
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{4, 2, 1}));
    REQUIRE(c.erase(1));  // tail
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{4, 2}));

    // removed keys must also disappear from the lookup table
    CHECK(!c.erase(3));  // already removed
    CHECK(!c.contains(5));
    CHECK(!c.contains(3));
    CHECK(!c.contains(1));
    CHECK_EQ(c.size(), std::size_t{2});

    REQUIRE(c.erase(4));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{2}));
    REQUIRE(c.erase(2));  // last node
    CHECK(c.keys_mru_to_lru().empty());
    CHECK_EQ(c.size(), std::size_t{0});
    CHECK_EQ(c.stats().evictions, std::size_t{0});
}

// -------------------------------------------------------------------------
// TEST 15: Cache clear and reuse
// Description: Free entries without resetting statistics or capacity, verify reuse
// Purpose: Ensure clearing releases cached entries without resetting capacity or cumulative statistics
// -------------------------------------------------------------------------
TEST(lru_clear_and_reuse){
    LruCache<std::string, int> c(2);

    c.put("a", 1);
    c.put("b", 2);
    REQUIRE(c.get("a") != nullptr);  // 1 hit
    CHECK(c.get("missing") == nullptr);  // 1 miss
    c.put("c", 3);  // 1 eviction

    // clear frees nodes but preserves accumulated statistics
    c.clear();
    c.clear();  // clearing twice must not double free any nodes

    CHECK_EQ(c.size(), std::size_t{0});
    CHECK_EQ(c.capacity(), std::size_t{2});
    CHECK(c.keys_mru_to_lru().empty());
    CHECK(!c.contains("a"));
    CHECK(!c.contains("c"));
    CHECK_EQ(c.stats().hits, std::size_t{1});
    CHECK_EQ(c.stats().misses, std::size_t{1});
    CHECK_EQ(c.stats().evictions, std::size_t{1});

    c.put("x", 10);
    c.put("y", 20);
    c.put("z", 30);  // verify eviction still works after clear

    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"z", "y"}));
    // the new eviction adds to the previous total rather than starting from 0
    CHECK_EQ(c.stats().evictions, std::size_t{2});
    CHECK_EQ(c.stats().hits, std::size_t{1});
    CHECK_EQ(c.stats().misses, std::size_t{1});
}

// =========================================================================
// SECTION 3: MEMORYINDEX (BST) - TESTS 16-22 (7 tests)
// 1 instructor provided example, 6 additional tests
// =========================================================================

// -------------------------------------------------------------------------
// TEST 16: BST two child removal
// Source: instructor provided example
// Description: Remove a two child node, verify sorted traversal/records & count
// Purpose: Catch incorrect successor replacement, lost records, or a stale node count after deletion
// -------------------------------------------------------------------------
TEST(bst_remove_two_children){
    MemoryIndex t;
    // 70 has both a left child (60) and a right child (80)
    for (std::uint64_t id : {50, 30, 70, 60, 80}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    // removing 70 must preserve all surviving IDs in sorted order & retain the contents of the successor record (80)
    REQUIRE(t.remove(70));
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{30, 50, 60, 80}));
    CHECK(t.find(70) == nullptr);
    REQUIRE(t.find(80) != nullptr);
    CHECK_EQ(t.find(80)->text, std::string("m80"));
    // replacing a record with its successor must reduce the count only once
    CHECK_EQ(t.size(), std::size_t{4});
}

// -------------------------------------------------------------------------
// TEST 17: BST insertion, lookup and height
// Description: Check duplicate rejection, missing IDs, in-order traversal & a known height
// Purpose: Verify the BST ordering invariant & show that duplicate insertion can't overwrite an existing record
// -------------------------------------------------------------------------
TEST(bst_insert_find_and_height){
    MemoryIndex t;
    // known tree: 40 -> (20, 60), 20 -> (10, 30), 60 -> (null, 70),
    // and 30 -> (25, null); the longest path has 4 nodes
    for (std::uint64_t id : {40, 20, 60, 10, 30, 70, 25}){
        REQUIRE(t.insert({id, "m" + std::to_string(id)}));
    }
    CHECK_EQ(t.size(), std::size_t{7});
    CHECK_EQ(t.height(), std::size_t{4});  // longest path is 40, 20, 30, 25

    CHECK(!t.insert({30, "replacement"}));  // duplicates must not modify records
    CHECK_EQ(t.size(), std::size_t{7});
    REQUIRE(t.find(30) != nullptr);
    CHECK_EQ(t.find(30)->text, std::string("m30"));
    // an unsuccessful lookup or removal must not change the tree
    CHECK(t.find(99) == nullptr);
    CHECK(!t.remove(99));
    CHECK_EQ(t.size(), std::size_t{7});

    // in-order traversal must return IDs in strictly ascending order
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r){ ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{10, 20, 25, 30, 40, 60, 70}));
}

// -------------------------------------------------------------------------
// TEST 18: BST leaf and single child removal
// Description: Remove a leaf & nodes with only a left or right child, check remaining records
// Purpose: Catch lost subtrees or incorrect parent links in the leaf & one child removal cases
// -------------------------------------------------------------------------
TEST(bst_remove_leaf_and_one_child){
    MemoryIndex t;
    for (std::uint64_t id : {50, 30, 20, 70, 80, 90}){
        REQUIRE(t.insert({id, std::to_string(id)}));
    }

    REQUIRE(t.remove(90));  // leaf
    CHECK(t.find(90) == nullptr);
    CHECK_EQ(t.size(), std::size_t{5});

    REQUIRE(t.remove(30));  // only a left child (20)
    CHECK(t.find(30) == nullptr);
    REQUIRE(t.find(20) != nullptr);
    CHECK_EQ(t.size(), std::size_t{4});

    REQUIRE(t.remove(70));  // only a right child (80)
    CHECK(t.find(70) == nullptr);
    REQUIRE(t.find(80) != nullptr);
    CHECK_EQ(t.size(), std::size_t{3});
    // only the root and its two surviving children should remain
    CHECK_EQ(t.height(), std::size_t{2});

    // verify the surviving children are still reachable in the correct order
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r){ ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{20, 50, 80}));
}

// -------------------------------------------------------------------------
// TEST 19: BST root and successor child
// Description: Remove a two child root without losing the successor's right subtree
// Purpose: Catch loss of the successor’s right child when a two child root is replaced
// -------------------------------------------------------------------------
TEST(bst_remove_root_successor_child){
    MemoryIndex t;
    for (std::uint64_t id : {50, 30, 80, 60, 90, 65}){
        REQUIRE(t.insert({id, "m" + std::to_string(id)}));
    }

    REQUIRE(t.remove(50));  // successor = 60, with right child 65
    CHECK(t.find(50) == nullptr);
    CHECK_EQ(t.size(), std::size_t{5});
    REQUIRE(t.find(60) != nullptr);
    CHECK_EQ(t.find(60)->text, std::string("m60"));
    // the successor’s former child must still be reachable with its own record
    REQUIRE(t.find(65) != nullptr);
    CHECK_EQ(t.find(65)->text, std::string("m65"));

    // successor 60 replaces the root record, child 65 remains in the tree
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r){ ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{30, 60, 65, 80, 90}));

    // also test a successor that is the immediate right child of the root
    MemoryIndex direct;
    for (std::uint64_t id : {10, 5, 20, 25}){
        REQUIRE(direct.insert({id, std::to_string(id)}));
    }
    REQUIRE(direct.remove(10));
    CHECK_EQ(direct.size(), std::size_t{3});
    ids.clear();
    direct.for_each_in_order([&](const MemoryRecord& r){ ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{5, 20, 25}));
}

// -------------------------------------------------------------------------
// TEST 20: Repeated BST root removal
// Description: Remove successive roots, including left only root, verify size & height
// Purpose: Verify that root replacement works through every size down to an empty tree
// -------------------------------------------------------------------------
TEST(bst_remove_roots_until_empty){
    MemoryIndex t;
    for (std::uint64_t id = 1; id <= 8; ++id){
        REQUIRE(t.insert({id, std::to_string(id)}));
    }

    // ascending insertion creates a right only chain
    for (std::uint64_t id = 1; id <= 8; ++id){
        REQUIRE(t.remove(id));
        CHECK(t.find(id) == nullptr);
        CHECK_EQ(t.size(), static_cast<std::size_t>(8 - id));
        CHECK_EQ(t.height(), static_cast<std::size_t>(8 - id));
    }
    // an additional removal from the empty tree must fail without changing size
    CHECK(!t.remove(8));
    CHECK_EQ(t.size(), std::size_t{0});

    // root with only a left child
    REQUIRE(t.insert({2, "two"}));
    REQUIRE(t.insert({1, "one"}));
    REQUIRE(t.remove(2));
    REQUIRE(t.find(1) != nullptr);
    CHECK_EQ(t.size(), std::size_t{1});
}

// -------------------------------------------------------------------------
// TEST 21: BST clear and reuse
// Description: Check empty tree behavior, repeated clear, traversal & reinsertion
// Purpose: Ensure an emptied tree is safe to traverse, destroy, populate again
// -------------------------------------------------------------------------
TEST(bst_clear_and_reuse){
    MemoryIndex t;
    CHECK_EQ(t.size(), std::size_t{0});
    CHECK_EQ(t.height(), std::size_t{0});
    CHECK(t.find(1) == nullptr);
    CHECK(!t.remove(1));

    // traversing an empty tree must never invoke the callback
    std::size_t visits = 0;
    t.for_each_in_order([&](const MemoryRecord&){ ++visits; });
    CHECK_EQ(visits, std::size_t{0});

    for (std::uint64_t id : {3, 1, 4, 2}){
        REQUIRE(t.insert({id, std::to_string(id)}));
    }
    t.clear();
    t.clear();  // should not double free any nodes
    CHECK_EQ(t.size(), std::size_t{0});
    CHECK_EQ(t.height(), std::size_t{0});
    CHECK(t.find(3) == nullptr);
    t.for_each_in_order([&](const MemoryRecord&){ ++visits; });
    CHECK_EQ(visits, std::size_t{0});

    // reinsertion into a cleared tree must establish a new root
    REQUIRE(t.insert({9, "new"}));
    REQUIRE(t.find(9) != nullptr);
    CHECK_EQ(t.find(9)->text, std::string("new"));
    CHECK_EQ(t.size(), std::size_t{1});
    CHECK_EQ(t.height(), std::size_t{1});
}

// -------------------------------------------------------------------------
// TEST 22: Sequential versus shuffled BST height
// Description: Measure heights after inserting the same 1,000 IDs in 2 orders
// Purpose: Measure how insertion order affects the height & potential lookup cost of an unbalanced BST
// -------------------------------------------------------------------------
TEST(bst_sequential_vs_shuffled_height){
    constexpr std::size_t n = 1000;
    MemoryIndex sequential;
    MemoryIndex shuffled;
    std::vector<std::uint64_t> ids;
    ids.reserve(n);

    for (std::uint64_t id = 1; id <= n; ++id){
        ids.push_back(id);
        REQUIRE(sequential.insert({id, std::to_string(id)}));
    }

    std::mt19937 rng(309);  // fixed seed for reproducible insertion order

    // the key set stays fixed, only insertion order changes between the two trees
    std::shuffle(ids.begin(), ids.end(), rng);
    for (std::uint64_t id : ids){
        REQUIRE(shuffled.insert({id, std::to_string(id)}));
    }

    // measure height in nodes, not edges
    // both trees contain the same IDs
    const std::size_t sequential_height = sequential.height();
    const std::size_t shuffled_height = shuffled.height();
    std::printf("    [measurement] n=%zu: sequential BST height = %zu; shuffled BST height = %zu\n",
                n, sequential_height, shuffled_height);

    CHECK_EQ(sequential.size(), n);
    CHECK_EQ(shuffled.size(), n);
    CHECK_EQ(sequential_height, n);  // an unbalanced tree degenerates into a chain
    CHECK(shuffled_height > 0);
    CHECK(shuffled_height < sequential_height);
}

// =========================================================================
// SECTION 4: CONTEXT SELECTION - TESTS 23-27 (5 tests)
// 1 instructor-provided example, 4 additional tests.
// =========================================================================

// -------------------------------------------------------------------------
// TEST 23: Context budget worked example
// Source: instructor provided example
// Description: Reproduce specification section 4.4: remove tools first, then the oldest assistant
// Purpose: Check that context selection follows the specification’s worked example & preserves chronological order
// -------------------------------------------------------------------------
TEST(ctx_spec_example){
    std::vector<ContextItem> items{
        {Role::System, 10, false},     // 0  protected
        {Role::User, 10, false},       // 1
        {Role::Assistant, 10, false},  // 2  dropped 3rd (oldest assistant)
        {Role::Tool, 10, false},       // 3  dropped 1st
        {Role::Assistant, 10, false},  // 4
        {Role::Tool, 10, false},       // 5  dropped 2nd
        {Role::User, 10, false},       // 6  recent: protected
        {Role::Assistant, 10, false}}; // 7  recent: protected
    // 80 tokens total; retain the last two messages and drop 30 tokens
    ContextPlan p = select_context(items, 50, 2);
    // retained indices must refer to the original conversation, in order
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 4, 6, 7}));
    CHECK_EQ(p.total_tokens, std::size_t{50});
    CHECK(!p.over_budget);
}

// -------------------------------------------------------------------------
// TEST 24: Context exact fit and empty input
// Description: Keep all messages when the budget fits, check an empty conversation
// Purpose: Ensure the context builder never discards messages unnecessarily when the available budget already fits
// -------------------------------------------------------------------------
TEST(ctx_fits_and_empty){
    const std::vector<ContextItem> items{
        {Role::User, 5, false},
        {Role::Tool, 2, false},
        {Role::Assistant, 3, false}
    };

    // both an exact fit and a larger budget should keep every index
    for (std::size_t budget : {10u, 20u}){
        ContextPlan p = select_context(items, budget, 0);
        CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 2}));
        CHECK_EQ(p.total_tokens, std::size_t{10});
        CHECK(!p.over_budget);
    }

    // a recent count larger than an empty conversation must be harmless
    ContextPlan empty = select_context({}, 0, 10);
    CHECK(empty.keep.empty());
    CHECK_EQ(empty.total_tokens, std::size_t{0});
    CHECK(!empty.over_budget);
}

// -------------------------------------------------------------------------
// TEST 25: Protected messages over budget
// Description: Retain system, pinned & recent messages even when they exceed the budget
// Purpose: Verify that protected content takes precedence over satisfying token budget
// -------------------------------------------------------------------------
TEST(ctx_protected_over_budget){
    const std::vector<ContextItem> items{
        {Role::System, 5, false},    // 0: system (protected)
        {Role::Tool, 7, true},       // 1: pinned (protected)
        {Role::User, 9, false},      // 2: removable
        {Role::Assistant, 4, false}, // 3: removable
        {Role::Tool, 3, false}       // 4: recent (protected)
    };

    // the protected entries total 15 tokens, regardless of the budget
    ContextPlan p = select_context(items, 15, 1);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 4}));
    CHECK_EQ(p.total_tokens, std::size_t{15});
    CHECK(!p.over_budget);  // protected messages fit exactly

    // lower the budget by one token
    // the same protected set must remain
    p = select_context(items, 14, 1);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 4}));
    CHECK_EQ(p.total_tokens, std::size_t{15});
    CHECK(p.over_budget);   // protected messages cannot be removed
}

// -------------------------------------------------------------------------
// TEST 26: Context role and age priority
// Description: Remove by role then by oldest index, stopping when the budget is satisfied
// Purpose: Distinguish role based priority & chronological tie breaking from token size based removal
// -------------------------------------------------------------------------
TEST(ctx_drop_rank_and_age){
    const std::vector<ContextItem> items{
        {Role::User, 4, false},      // 0: dropped last
        {Role::Assistant, 6, false}, // 1: dropped third
        {Role::Tool, 2, false},      // 2: dropped first
        {Role::Assistant, 3, false}, // 3: dropped fourth
        {Role::Tool, 5, false}       // 4: dropped second
    };

    // the oldest tool is removed even though another tool has more tokens
    ContextPlan p = select_context(items, 18, 0);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 3, 4}));
    CHECK_EQ(p.total_tokens, std::size_t{18});
    CHECK(!p.over_budget);

    // removing both tools leaves 13 tokens
    // the oldest assistant must also go
    p = select_context(items, 12, 0);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 3}));
    CHECK_EQ(p.total_tokens, std::size_t{7});
    CHECK(!p.over_budget);  // both tools & oldest assistant removed

    p = select_context(items, 4, 0);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0}));
    CHECK_EQ(p.total_tokens, std::size_t{4});
    CHECK(!p.over_budget);  // user message survives both assistants
}

// -------------------------------------------------------------------------
// TEST 27: Recent message and zero budget boundaries
// Description: Check keep_recent >= size, zero budget and zero token messages
// Purpose: Catch unsigned index underflow & incorrect handling of zero token or fully protected conversations
// -------------------------------------------------------------------------
TEST(ctx_recent_and_zero_budget){
    const std::vector<ContextItem> items{
        {Role::Tool, 0, false},
        {Role::Assistant, 2, false},
        {Role::User, 3, false}
    };

    // protect all messages without unsigned underflow when recent exceeds size
    for (std::size_t recent : {3u, 10u}){
        ContextPlan p = select_context(items, 0, recent);
        CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 2}));
        CHECK_EQ(p.total_tokens, std::size_t{5});
        CHECK(p.over_budget);  // every message is protected
    }

    // with protection disabled, all 3 entries can be removed to meet 0 budget
    ContextPlan p = select_context(items, 0, 0);
    CHECK(p.keep.empty());
    CHECK_EQ(p.total_tokens, std::size_t{0});
    CHECK(!p.over_budget);

    // zero token messages are retained if the budget already fits
    p = select_context({{Role::Tool, 0, false}}, 0, 0);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0}));
    CHECK_EQ(p.total_tokens, std::size_t{0});
    CHECK(!p.over_budget);
}

// =========================================================================
// SECTION 5: COMMAND POLICIES - TESTS 28-35 (8 tests)
// 2 instructor-provided examples, 6 additional tests
// =========================================================================

// -------------------------------------------------------------------------
// TEST 28: Rate-limit window boundary
// Source: instructor provided example
// Description: Verify an allowed timestamp expires exactly at the sliding window boundary
// Purpose: Catch an off by one error at the exact expiration boundary of the sliding time window
// -------------------------------------------------------------------------
TEST(pol_rate_limit_window_boundary){
    // control time directly instead of waiting for real seconds
    ManualClock clock(100);
    RateLimitPolicy p(2, 10.0, clock);   // at most 2 per 10 s
    CommandRequest req;
    req.program = "ls";
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 100
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 101
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Deny);    // t = 102: 2 in the window
    // move to the exact boundary, not 1 second beyond it
    clock.advance(8);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 110: 100 has left (110 - 100 = 10)
    CHECK(p.tracked() <= 2u);
}

// -------------------------------------------------------------------------
// TEST 29: Policy precedence and short circuit
// Source: instructor provided example
// Description: Return the first Ask unless a Deny appears, skip policies after the first Deny
// Purpose: Verify that a more restrictive decision overrides Ask & prevents later policy side effects
// -------------------------------------------------------------------------
TEST(pol_chain_first_deny_stops_first_ask_wins){
    // 2 Ask decisions: the first must be returned unchanged
    auto ask1 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask1");
    auto ask2 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask2");
    PolicyChain chain;
    REQUIRE(chain.add(std::make_unique<FixedPolicy>(Decision::Kind::Allow, "ok")));
    REQUIRE(chain.add(std::move(ask1)));
    REQUIRE(chain.add(std::move(ask2)));
    CommandRequest req;
    req.program = "git";
    Decision d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Ask);
    // equal prio decisions preserve the first policy identity
    CHECK_EQ(d.policy, std::string("ask1"));

    // append a Deny and a trailing policy to check short circuit behavior
    auto deny = std::make_unique<FixedPolicy>(Decision::Kind::Deny, "no");
    auto after = std::make_unique<FixedPolicy>(Decision::Kind::Allow, "after");
    FixedPolicy* after_ptr = after.get();   // still valid: the chain owns it now

    REQUIRE(chain.add(std::move(deny)));
    REQUIRE(chain.add(std::move(after)));
    d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Deny);
    CHECK_EQ(d.policy, std::string("no"));
    CHECK_EQ(after_ptr->calls, 0);     // never evaluated: the chain stopped at the Deny
}

// -------------------------------------------------------------------------
// TEST 30: Exact program allowlist
// Description: Accept only exact program names, reject aliases, case changes & an empty list
// Purpose: Prevent permissive matching by substring, case folding, argument content, or path alias
// -------------------------------------------------------------------------
TEST(pol_allowlist_exact_match){
    using Kind = Decision::Kind;
    AllowlistPolicy p({"ls", "git", "ls"});
    Decision d = p.evaluate({"ls", {"-l"}, ""});

    CHECK(d.kind == Kind::Allow);
    CHECK_EQ(d.policy, std::string("allowlist"));
    CHECK(!d.reason.empty());

    // an allowed word appearing in arguments must not permit a different program
    for (const std::string& program : std::vector<std::string>{"LS", "ls-extra", "/bin/ls", ""}){
        d = p.evaluate({program, {"ls"}, ""});

        CHECK(d.kind == Kind::Deny);
        CHECK_EQ(d.policy, std::string("allowlist"));
        CHECK(!d.reason.empty());
    }

    // an empty allowlist must fail closed, even for a normally allowed program
    AllowlistPolicy empty(std::vector<std::string>{});
    CHECK(empty.evaluate({"ls", {}, ""}).kind == Kind::Deny);
}

// -------------------------------------------------------------------------
// TEST 31: Forbidden command substrings
// Description: Match patterns across the entire command line & ignore empty patterns
// Purpose: Verify that forbidden patterns apply to the joined command line and that empty patterns do not block everything
// -------------------------------------------------------------------------
TEST(pol_argument_patterns){
    using Kind = Decision::Kind;
    ArgumentPatternPolicy p({"", ";", "blocked phrase", "prefix"});

    // exercise a pattern inside an argument, across words and inside a program name
    for (const CommandRequest& req : std::vector<CommandRequest>{{"echo", {"one;two"}, ""}, {"blocked", {"phrase"}, ""}, {"prefix-tool", {}, ""}}){
        Decision d = p.evaluate(req);

        CHECK(d.kind == Kind::Deny);
        CHECK_EQ(d.policy, std::string("patterns"));
        CHECK(!d.reason.empty());
    }
    Decision d = p.evaluate({"echo", {"hello"}, ""});

    CHECK(d.kind == Kind::Allow);
    CHECK_EQ(d.policy, std::string("patterns"));
    CHECK(!d.reason.empty());

    // an empty string would match every command if it were not ignored
    ArgumentPatternPolicy empty({""});

    CHECK(empty.evaluate({"echo", {}, ""}).kind == Kind::Allow);
}

// -------------------------------------------------------------------------
// TEST 32: Exact confirmation policy
// Description: Ask for listed programs, allow others regardless of arguments
// Purpose: Ensure confirmation is based on exact program identity rather than matching argument text
// -------------------------------------------------------------------------
TEST(pol_confirm_exact_match){
    using Kind = Decision::Kind;
    ConfirmPolicy p({"git", "make"});
    Decision d = p.evaluate({"git", {"status"}, ""});

    CHECK(d.kind == Kind::Ask);
    CHECK_EQ(d.policy, std::string("confirm"));
    CHECK(!d.reason.empty());
    CHECK(p.evaluate({"make", {}, ""}).kind == Kind::Ask);

    // an argument named git does not turn echo into a confirmation request
    d = p.evaluate({"echo", {"git"}, ""});

    CHECK(d.kind == Kind::Allow);
    CHECK_EQ(d.policy, std::string("confirm"));
    CHECK(!d.reason.empty());
    // case sensitive matching treats Git and git as different program names
    CHECK(p.evaluate({"Git", {}, ""}).kind == Kind::Allow);

    ConfirmPolicy empty(std::vector<std::string>{});
    CHECK(empty.evaluate({"git", {}, ""}).kind == Kind::Allow);
}

// -------------------------------------------------------------------------
// TEST 33: Rate limit queue tracking
// Description: Verify expiry, denied requests, zero capacity and bounded timestamp storage
// Purpose: Catch unbounded timestamp storage & verify that denied requests do not consume additional slots
// -------------------------------------------------------------------------
TEST(pol_rate_limit_tracking){
    using Kind = Decision::Kind;
    ManualClock clock(100);
    RateLimitPolicy p(1, 10.0, clock);
    const CommandRequest req{"ls", {}, ""};
    Decision d = p.evaluate(req);

    CHECK(d.kind == Kind::Allow);
    CHECK_EQ(d.policy, std::string("ratelimit"));
    CHECK(!d.reason.empty());

    clock.advance(9);

    // repeated denials cannot grow the queue
    for (int i = 0; i < 100; ++i){
        d = p.evaluate(req);
        CHECK(d.kind == Kind::Deny);
        CHECK_EQ(d.policy, std::string("ratelimit"));
        CHECK(!d.reason.empty());
        CHECK_EQ(p.tracked(), std::size_t{1});
    }

    // the original timestamp expires exactly at t = 110
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Kind::Allow);

    // repeated expiration and acceptance must keep storage bounded over time
    for (int i = 0; i < 1000; ++i){
        clock.advance(10);
        CHECK(p.evaluate(req).kind == Kind::Allow);
        CHECK_EQ(p.tracked(), std::size_t{1});
    }

    RateLimitPolicy zero(0, 10.0, clock);

    CHECK(zero.evaluate(req).kind == Kind::Deny);
    CHECK_EQ(zero.tracked(), std::size_t{0});
}

// -------------------------------------------------------------------------
// TEST 34: All 27 policy combinations
// Description: Check empty/null handling, precedence, unchanged decisions & call counts
// Purpose: Exhaustively check decision precedence and short circuiting for every three policy combination
// -------------------------------------------------------------------------
TEST(pol_chain_all_combinations){
    using Kind = Decision::Kind;
    const CommandRequest req{"git", {"status"}, ""};
    PolicyChain empty;

    CHECK(!empty.add(nullptr));
    CHECK_EQ(empty.size(), std::size_t{0});

    Decision d = empty.evaluate(req);

    CHECK(d.kind == Kind::Deny);
    CHECK_EQ(d.policy, std::string("chain"));
    CHECK(!d.reason.empty());

    // enumerate every combination independently (3 * 3 * 3)
    const std::vector<Kind> kinds{Kind::Allow, Kind::Ask, Kind::Deny};
    for (Kind a : kinds){
        for (Kind b : kinds){
            for (Kind c : kinds){
                PolicyChain chain;
                const std::vector<Kind> choices{a, b, c};
                std::vector<FixedPolicy*> children;

                // -1 means no policy of that decision kind has been encountered
                int first_deny = -1;
                int first_ask = -1;

                for (int i = 0; i < 3; ++i){
                    const Kind kind = choices[i];

                    auto child = std::make_unique<FixedPolicy>(kind, "child" + std::to_string(i));
                    children.push_back(child.get());  // chain owns the child after add()
                    REQUIRE(chain.add(std::move(child)));

                    if (kind == Kind::Deny && first_deny == -1) first_deny = i;
                    if (kind == Kind::Ask && first_ask == -1) first_ask = i;
                }

                CHECK_EQ(chain.size(), std::size_t{3});
                d = chain.evaluate(req);

                // independently determine which leaf decision should win
                const int winner = (first_deny != -1) ? first_deny : first_ask;

                if (winner == -1){
                    CHECK(d.kind == Kind::Allow);
                    CHECK_EQ(d.policy, std::string("chain"));
                    CHECK(!d.reason.empty());
                }

                else {
                    CHECK(d.kind == choices[winner]);
                    CHECK_EQ(d.policy, "child" + std::to_string(winner));
                    CHECK_EQ(d.reason, std::string("fixed ") + to_string(choices[winner]));
                }

                // verify policies after the first Deny were never evaluated
                for (int i = 0; i < 3; ++i){
                    CHECK_EQ(children[i]->calls, (first_deny != -1 && i > first_deny) ? 0 : 1);
                }
            }
        }
    }
}

// -------------------------------------------------------------------------
// TEST 35: Nested policies and rate limit slots
// Description: Preserve nested leaf decisions, earlier Deny skips rate limiting, Ask uses a slot
// Purpose: Verify that composition preserves the deciding leaf & that evaluation order affects stateful policies correctly
// -------------------------------------------------------------------------
TEST(pol_nested_chain_and_rate_limit){
    using Kind = Decision::Kind;
    ManualClock clock;
    PolicyChain outer;

    auto nested = std::make_unique<PolicyChain>();

    REQUIRE(nested->add(std::make_unique<AllowlistPolicy>(std::vector<std::string>{"git", "ls"})));
    REQUIRE(nested->add(std::make_unique<ConfirmPolicy>(std::vector<std::string>{"git"})));
    REQUIRE(outer.add(std::move(nested)));

    auto limiter = std::make_unique<RateLimitPolicy>(1, 10.0, clock);
    RateLimitPolicy* rate = limiter.get();
    REQUIRE(outer.add(std::move(limiter)));

    // a nested Deny must preserve its leaf name and bypass the limiter
    Decision d = outer.evaluate({"other", {}, ""});
    CHECK(d.kind == Kind::Deny);
    CHECK_EQ(d.policy, std::string("allowlist"));
    CHECK_EQ(rate->tracked(), std::size_t{0});

    // Ask survives the chain but the rate limiter still records the request
    const CommandRequest git{"git", {"status"}, ""};
    ConfirmPolicy confirm({"git"});
    const Decision expected = confirm.evaluate(git);
    d = outer.evaluate(git);
    CHECK(d.kind == Kind::Ask);
    CHECK_EQ(d.policy, expected.policy);
    CHECK_EQ(d.reason, expected.reason);
    CHECK_EQ(rate->tracked(), std::size_t{1});

    // the earlier Ask consumed the sole available rate-limit slot
    d = outer.evaluate({"ls", {}, ""});
    CHECK(d.kind == Kind::Deny);
    CHECK_EQ(d.policy, std::string("ratelimit"));
    clock.advance(10);
    CHECK(outer.evaluate({"ls", {}, ""}).kind == Kind::Allow);
}

// =========================================================================
// SECTION 6: DEPENDENCY GRAPH - TESTS 36-42 (7 tests)
// 1 instructor provided example, 6 additional tests
// =========================================================================

// -------------------------------------------------------------------------
// TEST 36: DFS diamond and active cycle path
// Source: instructor provided example
// Description: Load shared dependencies once, exclude completed nodes from the cycle error
// Purpose: Distinguish a shared, completed dependency from a genuine back edge on the active DFS path
// -------------------------------------------------------------------------
TEST(graph_order_and_cycle_message){
    DepGraph g;
    for (const char* n : {"a", "b", "c", "d"}) g.add_node(n);
    g.add_edge("a", "b");   // a requires b
    g.add_edge("a", "c");
    g.add_edge("b", "d");
    g.add_edge("c", "d");   // diamond: d is reached twice, but it is not a cycle
    // shared requirement d should be appended only once
    std::vector<std::string> order;
    std::string error;
    REQUIRE(g.order_from("a", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"d", "b", "c", "a"}));

    // reuse the same graph to distinguish an actual cycle from the diamond
    g.add_edge("c", "a");   // now a -> c -> a is a cycle
    CHECK(!g.order_from("a", &order, &error));
    CHECK_EQ(error, std::string("cycle: a -> c -> a"));
}

// -------------------------------------------------------------------------
// TEST 37: Graph node and edge operations
// Description: Check duplicates, unknown sources, missing targets & insertion order
// Purpose: Ensure graph insertion maintains consistent forward and reverse edges even for undeclared requirements
// -------------------------------------------------------------------------
TEST(graph_nodes_and_edges){
    // the graph may reference an undeclared target, but not an undeclared source
    DepGraph g;
    CHECK_EQ(g.node_count(), std::size_t{0});
    CHECK(!g.has_node("a"));
    CHECK(g.requirements("unknown").empty());
    CHECK(!g.add_edge("unknown", "a"));
    REQUIRE(g.add_node("a"));
    REQUIRE(g.add_node("b"));
    CHECK(!g.add_node("a"));
    REQUIRE(g.add_edge("a", "missing"));
    REQUIRE(g.add_edge("a", "b"));
    CHECK(!g.add_edge("a", "b"));
    // registering an edge must not silently create its missing target node
    CHECK(!g.has_node("missing"));
    CHECK_EQ(g.node_count(), std::size_t{2});
    CHECK_EQ(g.requirements("a"), (std::vector<std::string>{"missing", "b"}));
    CHECK_EQ(g.dependents("b"), (std::vector<std::string>{"a"}));
    REQUIRE(g.add_node("missing"));  // resolve a formerly missing requirement
    CHECK(g.requirements("missing").empty());
    CHECK_EQ(g.dependents("missing"), (std::vector<std::string>{"a"}));
}

// -------------------------------------------------------------------------
// TEST 38: Diamond dependency ordering
// Description: Preserve edge order and emit shared requirements only once
// Purpose: Separate DFS insertion order requirements from reverse BFS alphabetical tie breaking
// -------------------------------------------------------------------------
TEST(graph_diamond_and_edge_order){
    DepGraph g;

    for (const char* name : {"root", "z", "a", "shared", "isolated"}){
        REQUIRE(g.add_node(name));
    }

    REQUIRE(g.add_edge("root", "z"));  // z must be visited before a
    REQUIRE(g.add_edge("root", "a"));
    REQUIRE(g.add_edge("z", "shared"));
    REQUIRE(g.add_edge("a", "shared"));

    // DFS respects inserted edge order
    // reverse BFS sorts same distance names
    std::vector<std::string> order;
    std::string error;

    REQUIRE(g.order_from("root", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"shared", "z", "a", "root"}));
    // a and z are equally distant
    // alphabetical order takes precedence here
    CHECK_EQ(g.dependents("shared"), (std::vector<std::string>{"a", "z", "root"}));
    CHECK(g.dependents("isolated").empty());
}

// -------------------------------------------------------------------------
// TEST 39: Exact cycle error messages
// Description: Verify self loops, three node cycles & cycles below the starting node
// Purpose: Verify that cycle diagnostics identify only the active cycle, including self loops
// -------------------------------------------------------------------------
TEST(graph_exact_cycle_errors){
    DepGraph g;

    for (const char* name : {"root", "a", "b", "c", "self"}){
        REQUIRE(g.add_node(name));
    }

    REQUIRE(g.add_edge("self", "self"));
    REQUIRE(g.add_edge("root", "a"));
    REQUIRE(g.add_edge("a", "b"));
    REQUIRE(g.add_edge("b", "c"));
    REQUIRE(g.add_edge("c", "a"));

    std::vector<std::string> order;
    std::string error;

    // the reported path contains the cycle itself not an unrelated root
    CHECK(!g.order_from("self", &order, &error));
    CHECK_EQ(error, std::string("cycle: self -> self"));
    CHECK(!g.order_from("root", &order, &error));
    CHECK_EQ(error, std::string("cycle: a -> b -> c -> a"));
    // changing the starting node changes the first repeated node in the cycle path
    CHECK(!g.order_from("b", &order, &error));
    CHECK_EQ(error, std::string("cycle: b -> c -> a -> b"));
}

// -------------------------------------------------------------------------
// TEST 40: Missing dependencies and first error
// Description: Distinguish unknown roots from missing requirements & report the first DFS error
// Purpose: Check deterministic error precedence and confirm that fixing 1 missing requirement exposes the next error
// -------------------------------------------------------------------------
TEST(graph_missing_and_first_error){
    DepGraph g;

    for (const char* name : {"root", "a", "b"}){
        REQUIRE(g.add_node(name));
    }

    REQUIRE(g.add_edge("root", "a"));
    REQUIRE(g.add_edge("root", "b"));
    REQUIRE(g.add_edge("a", "gone"));
    REQUIRE(g.add_edge("b", "root"));

    std::vector<std::string> order;
    std::string error;

    // check root validation before traversal and missing edge validation during DFS
    CHECK(!g.order_from("unknown", &order, &error));
    CHECK_EQ(error, std::string("unknown: unknown"));
    // a was inserted before b, so its missing requirement must be reported first
    CHECK(!g.order_from("root", &order, &error));
    CHECK_EQ(error, std::string("missing: gone (required by a)"));
    REQUIRE(g.add_node("gone"));  // fix first problem, next DFS error is the cycle
    CHECK(!g.order_from("root", &order, &error));
    CHECK_EQ(error, std::string("cycle: root -> b -> root"));
}

// -------------------------------------------------------------------------
// TEST 41: Reverse BFS distance and cycles
// Description: Verify nearest first ordering, alphabetical ties, missing nodes & cycle safety
// Purpose: Catch duplicate visits & incorrect distance ordering when reverse edges contain shared paths or cycles
// -------------------------------------------------------------------------
TEST(graph_dependents_distance_and_cycles){
    DepGraph g;

    for (const char* name : {"z", "m", "a", "b", "leaf", "isolated"}){
        REQUIRE(g.add_node(name));
    }

    REQUIRE(g.add_edge("z", "missing"));
    REQUIRE(g.add_edge("m", "missing"));
    REQUIRE(g.add_edge("a", "z"));
    REQUIRE(g.add_edge("b", "m"));
    REQUIRE(g.add_edge("a", "m"));  // 2 paths to a; it appears once
    REQUIRE(g.add_edge("leaf", "a"));
    REQUIRE(g.add_edge("z", "a"));  // cycle between a and z
    // distance takes priority over alphabetical order; duplicate paths appear once
    CHECK_EQ(g.dependents("missing"), (std::vector<std::string>{"m", "z", "a", "b", "leaf"}));
    // the start node must not reappear in its own dependent list through a cycle
    CHECK_EQ(g.dependents("a"), (std::vector<std::string>{"leaf", "z"}));
    CHECK_EQ(g.dependents("z"), (std::vector<std::string>{"a", "leaf"}));
    CHECK(g.dependents("isolated").empty());
    CHECK(g.dependents("unknown").empty());
}

// -------------------------------------------------------------------------
// TEST 42: Deep dependency chain
// Description: Verify exact order of a 5,000 node chain & independent repeated traversals
// Purpose: Stress dependency traversal depth & verify that one call does not contaminate the next
// -------------------------------------------------------------------------
TEST(graph_chain_and_deep_order){
    DepGraph g;
    const int n = 5000;
    // construct 0 -> 1 -> ... -> 4999, with each node requiring its successor
    for (int i = 0; i < n; ++i){
        REQUIRE(g.add_node(std::to_string(i)));
        if (i > 0){
            REQUIRE(g.add_edge(std::to_string(i - 1), std::to_string(i)));
        }
    }

    // start with existing output to verify that a successful traversal replaces it
    std::vector<std::string> order{"old output"};
    std::string error = "unchanged";
    REQUIRE(g.order_from("0", &order, &error));
    REQUIRE(order.size() == static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i){
        CHECK_EQ(order[i], std::to_string(n - 1 - i));
    }
    CHECK_EQ(error, std::string("unchanged"));
    // a fresh traversal from the last node has no further requirements
    REQUIRE(g.order_from("4999", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"4999"}));
}

// =========================================================================
// SECTION 7: SKILLINDEX - TESTS 43-47 (5 tests)
// 1 instructor-provided example, 4 additional tests
// =========================================================================

// -------------------------------------------------------------------------
// TEST 43: Index ranking and ties
// Source: instructor provided example
// Description: Rank distinct matching words & break equal scores by smaller document ID
// Purpose: Verify the relevance rule, deterministic tie breaking & correspondence between postings & search results
// -------------------------------------------------------------------------
TEST(index_ranking_and_ties){
    SkillIndex ix;
    ix.add(0, "format numbers");
    ix.add(1, "csv report with table and numbers");
    ix.add(2, "table format");
    ix.add(3, "unrelated");
    // document 1 scores three; documents 0 and 2 tie at one
    CHECK_EQ(ix.search("csv table numbers", 10), (std::vector<std::size_t>{1, 0, 2}));

    // document 2 matches both words, so it wins when only one result is requested
    CHECK_EQ(ix.search("format table", 1), (std::vector<std::size_t>{2}));

    // check the actual posting list, not only search results
    REQUIRE(ix.postings("numbers") != nullptr);
    CHECK_EQ(*ix.postings("numbers"), (std::vector<std::size_t>{0, 1}));
}

// -------------------------------------------------------------------------
// TEST 44: Unique postings and normalized words
// Description: Check one posting per document, punctuation, case, missing words & nonconsecutive IDs
// Purpose: Ensure token normalization & repeated words don't inflate the vocabulary or posting lists
// -------------------------------------------------------------------------
TEST(index_unique_postings_and_words){
    SkillIndex ix;

    CHECK_EQ(ix.word_count(), std::size_t{0});
    ix.add(2, "CSV csv, TABLE-42 table");
    ix.add(9, "csv! report 42");
    ix.add(14, "---");  // no words to index

    // repeated/case varied words & punctuation must not inflate postings
    // the distinct normalized tokens are csv, table, 42, and report
    CHECK_EQ(ix.word_count(), std::size_t{4});
    REQUIRE(ix.postings("csv") != nullptr);
    CHECK_EQ(*ix.postings("csv"), (std::vector<std::size_t>{2, 9}));
    REQUIRE(ix.postings("table") != nullptr);
    CHECK_EQ(*ix.postings("table"), (std::vector<std::size_t>{2}));
    REQUIRE(ix.postings("42") != nullptr);
    CHECK_EQ(*ix.postings("42"), (std::vector<std::size_t>{2, 9}));
    CHECK(ix.postings("missing") == nullptr);
    CHECK(ix.postings("CSV") == nullptr);  // postings() expects lowercase
}

// -------------------------------------------------------------------------
// TEST 45: Search ranking and query boundaries
// Description: Check empty/unmatched queries, repeated words, ties & result limits
// Purpose: Verify that distinct word scoring & result limits remain correct at query boundaries
// -------------------------------------------------------------------------
TEST(index_query_boundaries){
    SkillIndex ix;

    CHECK(ix.search("csv", 5).empty());  // empty index
    ix.add(3, "csv CSV csv table");
    ix.add(8, "table report");
    ix.add(11, "csv report");
    ix.add(20, "report");

    // no query tokens, no matches or k = 0 must produce no results
    CHECK(ix.search("", 4).empty());
    CHECK(ix.search("!!!", 4).empty());
    CHECK(ix.search("missing", 4).empty());
    CHECK(ix.search("csv", 0).empty());

    // repeated words must not increase the score of any document
    CHECK_EQ(ix.search("CSV csv csv REPORT report", 10), (std::vector<std::size_t>{11, 3, 8, 20}));

    // document 8 matches both tokens
    //  among single matches, id 3 is smallest
    CHECK_EQ(ix.search("TABLE report", 2), (std::vector<std::size_t>{8, 3}));
    CHECK_EQ(ix.search("csv table report", 1), (std::vector<std::size_t>{3}));
}

// -------------------------------------------------------------------------
// TEST 46: Randomized linear search agreement
// Description: Compare indexed search with the provided linear baseline across 3,000 documents
// Purpose: Use example’s linear implementation as an independent reference across varied randomized queries
// -------------------------------------------------------------------------
TEST(index_random_linear_agreement){
    std::mt19937 rng(309);
    std::uniform_int_distribution<int> word(0, 99);
    SkillIndex ix;
    std::vector<std::string> docs;

    // use the same seeded corpus for both index construction and the linear reference
    for (std::size_t id = 0; id < 3000; ++id){
        std::string doc;

        for (int j = 0; j < 8; ++j){
            doc += " word" + std::to_string(word(rng));
        }

        docs.push_back(doc);
        ix.add(id, doc);
    }

    // vary the query and result limit while using the same reference documents
    for (int i = 0; i < 40; ++i){
        std::string query = "word" + std::to_string(word(rng)) + " word" + std::to_string(word(rng)) + " absent";
        const std::size_t k = static_cast<std::size_t>(i % 13);
        CHECK_EQ(ix.search(query, k), linear_search(docs, query, k));
    }
}

// -------------------------------------------------------------------------
// TEST 47: Indexed versus linear search benchmark
// Description: Print average query times for 100, 1,000 and 5,000 documents, verify equal results
// Purpose: Measure query scalability at all required corpus sizes while checking equal results against the linear baseline
// -------------------------------------------------------------------------
TEST(index_search_timing){
    using Clock = std::chrono::steady_clock;

    const std::size_t k = 5;
    const int repeats = 10;

    const std::vector<std::string> queries{"topic3 group7", "topic11 group13", "topic23 group19", "topic37 group29", "topic59 group31", "notindexed"};

    for (std::size_t n : {100u, 1000u, 5000u}){
        SkillIndex ix;
        std::vector<std::string> docs;

        // generate and index documents BEFORE timing either search
        for (std::size_t id = 0; id < n; ++id){
            std::string doc = "skill instructions example topic" + std::to_string(id % 61) + " group" + std::to_string(id % 37);
            docs.push_back(doc);
            ix.add(id, doc);
        }

        // save results so correctness checks do not affect timed intervals
        std::vector<std::vector<std::size_t>> indexed, scanned;
        const std::size_t count = queries.size() * repeats;
        indexed.reserve(count);
        scanned.reserve(count);

        auto start = Clock::now();
        for (int r = 0; r < repeats; ++r){

            for (const auto& query : queries){
                indexed.push_back(ix.search(query, k));
            }

        }

        // use a separate timing boundary before starting the linear search workload
        auto middle = Clock::now();

        for (int r = 0; r < repeats; ++r){

            for (const auto& query : queries){
                scanned.push_back(linear_search(docs, query, k));
            }

        }

        auto end = Clock::now();

        // validate identical rankings only after both timed runs have finished
        REQUIRE(indexed.size() == scanned.size());

        for (std::size_t i = 0; i < indexed.size(); ++i){
            CHECK_EQ(indexed[i], scanned[i]);
        }

        // average milliseconds per query (no timing-based pass/fail threshold)
        const double index_ms = std::chrono::duration<double, std::milli>(middle - start).count() / count;
        const double linear_ms = std::chrono::duration<double, std::milli>(end - middle).count() / count;
        std::printf("    [measurement] documents=%zu, queries=%zu, k=%zu: index = %.6f ms/query; linear = %.6f ms/query\n", n, count, k, index_ms, linear_ms);
    }
}

int main(int argc, char** argv) { return mt::run_all(argc, argv); }
