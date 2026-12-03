// =========================================================================
// File: test_final.cpp
// Path: tests/final/test_final.cpp
//
// Description: 
// Final test suite for ECE 309 project, containing the required test cases
// for the project.
//
// =========================================================================






// ==============================================================================================
// ==============================================================================================
//                       --- TESTS: Table of Contents/Summary ---
//
// TODO: write better summaries (I wanna make this a TOC of sorts)
// TODO: write "titles" or identifying names for the examples, then follow with their description
//
//
//  --- Memory ---
// 1. items come back smallest first, duplicates included
// 2. the least recently USED entry is evicted, and get() counts as a use
// 3. removing a node with two children keeps the tree sorted,
//    keeps every other record, and lowers size() by exactly one
// 4. context selection: remove tools first, then the oldest assistant reply
//
//  --- Policy ---
// 5. the sliding window; A request exactly `window` seconds
//    after an allowed one no longer counts it
// 6. first Deny wins and later policies are not asked; with no
//    Deny, the FIRST Ask is returned unchanged
//
//  --- Skills ---
// 7. post-order load order, and a cycle message that lists
//    only the nodes still on the DFS path (b is already finished)
// 8. rank by number of distinct query words; ties go to the
//    smaller doc id
//
//
//
//
//  --- Heap and top-k ---
//  9. top()/pop() both reject empty heap
// 10. single node, clear, and reuse
// 11. top-k with zero, one, normal, and oversized k values
// 12. reverse comparator (largest at root)
// 13. custom comparator for records without operator
// 14. compare top_k against full sort and print required timing measurements
// 15. count comparator calls rather than relying on machine dependent speed
//
//  --- LRU cache ---
// 16. get refreshes recency, contains does not, and stats are accurate
// 17. update a cached value without eviction or a size change
// 18. zero capacity, misses, and no evictions
// 19. single-node capacity, eviction, erase and reuse
// 20. erase head, middle, tail, and last node
// 21. clear, preserve stats, and reuse
//
//  --- MemoryIndex (BST) ---
// 22. insert, find, duplicate rejection, in-order traversal and height
// 23. remove a leaf and nodes with one left or right child
// 24. remove a two-child root without losing the successor's right child
// 25. remove successive roots until empty, including a left-only root
// 26. empty tree behavior, clear twice, and reuse
// 27. measure heights for 1,000 sequential and shuffled ids
//
//  --- Context selection ---
// 28. keep all messages if the budget fits; empty conversation
// 29. system, pinned and recent protection; protected items over budget
// 30. role priority, oldest first and stopping at the budget
// 31. keep_recent boundary cases and zero token budget
//
//  --- Command policies ---
// 32. allowlist exact matching and empty list
// 33. forbidden substrings and empty patterns
// 34. confirmation decisions and exact matching
// 35. rate limit queue tracking, expiry, zero capacity and bounded memory
// 36. empty chain, all 27 combinations, unchanged decisions and short circuit
// 37. nested chains, Ask consuming rate slots and earlier Deny skipping them
//
//  --- Dependency graph ---
// 38. node and edge insertion, duplicates, missing targets and edge order
// 39. chain order, repeated traversals and a 5,000-node chain
// 40. diamond dependencies, edge order and shared requirements
// 41. exact self-loop and three-node cycle messages
// 42. unknown roots, missing requirements and first DFS error
// 43. reverse BFS distance order, ties, cycles and missing nodes
//
//  --- Skill index ---
// 44. unique postings, token normalization and missing words
// 45. query boundaries, repeated words, ranking and ties
// 46. randomized agreement with the provided linear search
// 47. indexed vs. linear query timings at 100, 1000 and 5000 documents
// ==============================================================================================
// ==============================================================================================



#include "../mini_test.h"
#include "../test_helpers.h"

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

// additional includes added here
#include <algorithm>    // added
#include <chrono>       // added
#include <cstdio>       // added
#include <cstdint>
#include <functional>   // added
#include <random>       // added
#include <stdexcept>    // added
#include <memory>
#include <string>
#include <utility>
#include <vector> 











// ##############
// TODO: delete this course provided commented section before submission
// TODO: write proper comment headers/descriptions for some example test cases
// TODO: improve spacing of the example test cases for readability



// tests/final/test_final.cpp — YOUR TEST SUITE (spec §8).
//
// You need at least 20 tests. The 8 examples below are given and count:
//   Memory  (4): heap, lru, bst, ctx
//   Policy  (2): pol x2
//   Skills  (2): graph, index
// Write at least 12 more of your own, covering the list in spec §8.
// Name tests <area>_<what> with the areas heap, lru, bst, ctx, pol, graph,
// index, so the summary groups them.
//
//   ./build/test_final              run everything
//   ./build/test_final lru_         only tests whose names start with lru_
//   ./build/test_final =lru_evicts_least_recently_used    one test, exactly
//   ./build/test_final --list       list test names
//
// If a sanitizer error (ASan/UBSan) aborts the run, the tests after it do
// not run: rerun the failing test alone with =its_name and read the FIRST
// stack frame that is in your own file.
//
// CHECK_EQ(a, b) prints both values when it fails (vectors too), so prefer
// it over CHECK(a == b).
//
// Helpers you can use (tests/test_helpers.h): TempDir, write_text,
// write_skill, FixedPolicy, ScriptedConfirmer, LinesInput, StringOutput,
// parse_ok, args1. ManualClock is in policy/policy.h.


  

// =========================================================================
// Memory — 4 examples
// =========================================================================

// Example 1 (heap): items come back smallest first, duplicates included.
TEST(heap_pops_in_order) {
    MinHeap<int> h;
    for (int x : {5, 1, 4, 1, 3}) h.push(x);
    CHECK_EQ(h.size(), std::size_t{5});
    CHECK_EQ(h.top(), 1);
    std::vector<int> got;
    while (!h.empty()) got.push_back(h.pop());
    CHECK_EQ(got, (std::vector<int>{1, 1, 3, 4, 5}));
}

// Example 2 (lru): the least recently USED entry is evicted, and get()
// counts as a use.
TEST(lru_evicts_least_recently_used) {
    LruCache<std::string, int> c(2);
    c.put("a", 1);
    c.put("b", 2);
    REQUIRE(c.get("a") != nullptr);   // "a" is now the most recent
    c.put("c", 3);                    // full: "b" must go
    CHECK(c.contains("a"));
    CHECK(!c.contains("b"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"c", "a"}));
    CHECK_EQ(c.stats().evictions, std::size_t{1});
}

// Example 3 (bst): removing a node with two children keeps the tree sorted,
// keeps every other record, and lowers size() by exactly one.
TEST(bst_remove_two_children) {
    MemoryIndex t;
    for (std::uint64_t id : {50, 30, 70, 60, 80}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    REQUIRE(t.remove(70));
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{30, 50, 60, 80}));
    CHECK(t.find(70) == nullptr);
    REQUIRE(t.find(80) != nullptr);
    CHECK_EQ(t.find(80)->text, std::string("m80"));
    CHECK_EQ(t.size(), std::size_t{4});
}

// Example 4 (ctx): the worked example in spec §4.4.
TEST(ctx_spec_example) {
    std::vector<ContextItem> items{
        {Role::System, 10, false},     // 0  protected
        {Role::User, 10, false},       // 1
        {Role::Assistant, 10, false},  // 2  dropped 3rd (oldest assistant)
        {Role::Tool, 10, false},       // 3  dropped 1st
        {Role::Assistant, 10, false},  // 4
        {Role::Tool, 10, false},       // 5  dropped 2nd
        {Role::User, 10, false},       // 6  recent: protected
        {Role::Assistant, 10, false}}; // 7  recent: protected
    ContextPlan p = select_context(items, 50, 2);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 4, 6, 7}));
    CHECK_EQ(p.total_tokens, std::size_t{50});
    CHECK(!p.over_budget);
}

// =========================================================================
// Policy — 2 examples
// =========================================================================

// Example 5 (pol): the sliding window. A request exactly `window` seconds
// after an allowed one no longer counts it.
TEST(pol_rate_limit_window_boundary) {
    ManualClock clock(100);
    RateLimitPolicy p(2, 10.0, clock);   // at most 2 per 10 s
    CommandRequest req;
    req.program = "ls";
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 100
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 101
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Deny);    // t = 102: two in the window
    clock.advance(8);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 110: 100 has left (110 - 100 = 10)
    CHECK(p.tracked() <= 2u);
}

// Example 6 (pol): first Deny wins and later policies are not asked; with no
// Deny, the FIRST Ask is returned unchanged.
TEST(pol_chain_first_deny_stops_first_ask_wins) {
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
    CHECK_EQ(d.policy, std::string("ask1"));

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

// =========================================================================
// Skills — 2 examples
// =========================================================================

// Example 7 (graph): post-order load order, and a cycle message that lists
// only the nodes still on the DFS path (b is already finished).
TEST(graph_order_and_cycle_message) {
    DepGraph g;
    for (const char* n : {"a", "b", "c", "d"}) g.add_node(n);
    g.add_edge("a", "b");   // a requires b
    g.add_edge("a", "c");
    g.add_edge("b", "d");
    g.add_edge("c", "d");   // diamond: d is reached twice, but it is not a cycle
    std::vector<std::string> order;
    std::string error;
    REQUIRE(g.order_from("a", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"d", "b", "c", "a"}));

    g.add_edge("c", "a");   // now a -> c -> a is a cycle
    CHECK(!g.order_from("a", &order, &error));
    CHECK_EQ(error, std::string("cycle: a -> c -> a"));
}

// Example 8 (index): rank by number of distinct query words; ties go to the
// smaller doc id.
TEST(index_ranking_and_ties) {
    SkillIndex ix;
    ix.add(0, "format numbers");
    ix.add(1, "csv report with table and numbers");
    ix.add(2, "table format");
    ix.add(3, "unrelated");
    CHECK_EQ(ix.search("csv table numbers", 10), (std::vector<std::size_t>{1, 0, 2}));
    CHECK_EQ(ix.search("format table", 1), (std::vector<std::size_t>{2}));
    REQUIRE(ix.postings("numbers") != nullptr);
    CHECK_EQ(*ix.postings("numbers"), (std::vector<std::size_t>{0, 1}));
}












// -----------------------------










// =========================================================================
//
//                    --- HEAP AND TOP-K: 7 ADDITIONAL TESTS --- 
//
// =========================================================================



// ==========================================================
//  TEST 9
//  - top() and pop() must both REJECT an empty heap
// ==========================================================
TEST(heap_empty_exceptions){
    MinHeap<int> h;

    CHECK(h.empty());

    CHECK_THROWS(h.top(), std::out_of_range);
    CHECK_THROWS(h.pop(), std::out_of_range);
}



// ==========================================================
//  TEST 10
//  - test a single node, clearing the heap, and using it
//    again
// ==========================================================
TEST(heap_single_clear_reuse){
    MinHeap<int> h;

    h.push(42);

    CHECK_EQ(h.pop(), 42);
    CHECK(h.empty());

    h.push(9);
    h.push(-3);

    h.clear();

    CHECK_EQ(h.size(), std::size_t{0});

    h.push(7);
    h.push(2);

    CHECK_EQ(h.pop(), 2);
    CHECK_EQ(h.pop(), 7);

    CHECK(h.empty());
}





// ==========================================================
//  TEST 11
//  - check top-k with zero, one, normal, and oversized k values
// ==========================================================
TEST(heap_top_k_boundaries){

    const std::vector<int> items{5, 1, 9, 3, 7, 9};

    CHECK(top_k(items, 0).empty());
    CHECK(top_k(std::vector<int>{}, 3).empty());

    CHECK_EQ(top_k(items, 1), (std::vector<int>{9}));
    CHECK_EQ(top_k(items, 3), (std::vector<int>{9, 9, 7}));
    CHECK_EQ(top_k(items, items.size()), (std::vector<int>{9, 9, 7, 5, 3, 1}));
    CHECK_EQ(top_k(items, 20), (std::vector<int>{9, 9, 7, 5, 3, 1}));
}


// ==========================================================
//  TEST 12
//  - std::greater reverses the ordering so that the largest number is now 
//    at the root
// ==========================================================
TEST(heap_reverse_comparator){
    MinHeap<int, std::greater<int>> h;

    for (int x : {3, 8, -1, 8, 2}){
        h.push(x);
    }

    std::vector<int> got;

    while (!h.empty()){
        got.push_back(h.pop());
    }

    CHECK_EQ(got, (std::vector<int>{8, 8, 3, 2, -1}));
    CHECK_EQ(top_k(std::vector<int>{3, 8, -1, 2}, 2, std::greater<int>{}), (std::vector<int>{-1, 2}));
}



// ==========================================================
//  TEST 13
//  - custom records have no operator<
//  - the supplied lambda defines the order
// ==========================================================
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

    CHECK_EQ(h.top().id, 2);
    CHECK_EQ(h.pop().id, 2);
    CHECK_EQ(h.top().id, 3);

    const auto best = top_k(items, 2, less);

    REQUIRE(best.size() == 2);

    CHECK_EQ(best[0].id, 4);
    CHECK_EQ(best[1].id, 1);
}


// ==========================================================
//  TEST 14
//  - compare top_k against a full sort using the same random 
//    input
//  - design log requires these measurements: 100,000 numbers, 
//    k = 10 (spec 8)
// ==========================================================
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
    CHECK_EQ(best, sorted);
}

// ==========================================================
//  TEST 15
//  - count comparator calls rather than relying on 
//    machine dependent speed
// ==========================================================
TEST(heap_top_k_bounded_comparisons){
    constexpr std::size_t n = 100000;
    
    std::mt19937 rng(310);
    std::uniform_int_distribution<int> dist(-1000000, 1000000);
    std::vector<int> items;
    
    items.reserve(n);

    for (std::size_t i = 0; i < n; ++i){
        items.push_back(dist(rng));
    }

    std::size_t comparisons = 0;

    auto less = [&comparisons](int a, int b){
        ++comparisons;
        return a < b;
    };

    const auto best = top_k(items, 10, less);

    std::sort(items.begin(), items.end(), std::greater<int>{});
    items.resize(10);

    CHECK_EQ(best, items);
    CHECK(comparisons < 3 * n);  // generous bound for this fixed small-k workload
}



// =========================================================================
//
//                    --- LRU CACHE: 6 ADDITIONAL TESTS ---
//
// =========================================================================



// ==========================================================
//  TEST 16
//  - get refreshes the recency order and counts hits/misses
//  - contains does not affect recency or statistics
// ==========================================================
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



// ==========================================================
//  TEST 17
//  - update an existing key without eviction or size changes
//  - updating a value also moves its node to the head
// ==========================================================
TEST(lru_update_existing_key){
    LruCache<int, std::string> c(2);

    c.put(1, "old");
    c.put(2, "second");
    c.put(1, "new");  // cache is full, but this key already exists

    CHECK_EQ(c.size(), std::size_t{2});
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{1, 2}));
    CHECK_EQ(c.stats().evictions, std::size_t{0});
    CHECK_EQ(c.stats().hits, std::size_t{0});
    CHECK_EQ(c.stats().misses, std::size_t{0});


    const std::string* value = c.get(1);
    REQUIRE(value != nullptr);
    CHECK_EQ(*value, std::string("new"));

    c.put(3, "third");  // key 2, not the updated key 1, is evicted
    CHECK(!c.contains(2));

    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{3, 1}));
    CHECK_EQ(c.stats().evictions, std::size_t{1});
}



// ==========================================================
//  TEST 18
//  - capacity zero must never store or evict anything
//  - all get calls count as misses
// ==========================================================
TEST(lru_zero_capacity){
    LruCache<int, int> c(0);

    c.put(1, 10);
    c.put(2, 20);

    CHECK_EQ(c.capacity(), std::size_t{0});
    CHECK_EQ(c.size(), std::size_t{0});
    CHECK(c.keys_mru_to_lru().empty());
    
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



// ==========================================================
//  TEST 19
//  - capacity one means the same node is both head and tail
//  - replace, erase, and reuse the single-node cache
// ==========================================================
TEST(lru_single_capacity){
    LruCache<int, int> c(1);

    c.put(1, 10);
    c.put(1, 11);  // update, not eviction
    const int* updated = c.get(1);
    REQUIRE(updated != nullptr);
    CHECK_EQ(*updated, 11);
    CHECK_EQ(c.stats().evictions, std::size_t{0});

    c.put(2, 20);  // evict the only existing node
    CHECK(!c.contains(1));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{2}));
    CHECK_EQ(c.stats().evictions, std::size_t{1});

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



// ==========================================================
//  TEST 20
//  - erase the head, a middle node, the tail, and the last node
//  - check the list order after each removal
// ==========================================================
TEST(lru_erase_positions){
    LruCache<int, int> c(5);

    for (int key = 1; key <= 5; ++key){
        c.put(key, key * 10);
    }

    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{5, 4, 3, 2, 1}));

    REQUIRE(c.erase(5));  // head
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{4, 3, 2, 1}));
    REQUIRE(c.erase(3));  // middle
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{4, 2, 1}));
    REQUIRE(c.erase(1));  // tail
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<int>{4, 2}));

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



// ==========================================================
//  TEST 21
//  - clear frees every node but keeps the accumulated stats
//  - repeated clear and subsequent reuse must both be safe
// ==========================================================
TEST(lru_clear_and_reuse){
    LruCache<std::string, int> c(2);

    c.put("a", 1);
    c.put("b", 2);
    REQUIRE(c.get("a") != nullptr);  // one hit
    CHECK(c.get("missing") == nullptr);  // one miss
    c.put("c", 3);  // one eviction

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
    CHECK_EQ(c.stats().evictions, std::size_t{2});
    CHECK_EQ(c.stats().hits, std::size_t{1});
    CHECK_EQ(c.stats().misses, std::size_t{1});
}



// =========================================================================
//
//                  --- MEMORY INDEX (BST): 6 ADDITIONAL TESTS ---
//
// =========================================================================


// ==========================================================
//  TEST 22
//  - insert into a known tree shape, reject a duplicate id
//  - verify search, sorted traversal, count and height
// ==========================================================
TEST(bst_insert_find_and_height){
    MemoryIndex t;
    // known tree: 40 -> (20, 60), 20 -> (10, 30), 60 -> (null, 70),
    // and 30 -> (25, null); the longest path has four nodes
    for (std::uint64_t id : {40, 20, 60, 10, 30, 70, 25}){
        REQUIRE(t.insert({id, "m" + std::to_string(id)}));
    }
    CHECK_EQ(t.size(), std::size_t{7});
    CHECK_EQ(t.height(), std::size_t{4});  // longest path is 40, 20, 30, 25

    CHECK(!t.insert({30, "replacement"}));  // duplicates must not modify records
    CHECK_EQ(t.size(), std::size_t{7});
    REQUIRE(t.find(30) != nullptr);
    CHECK_EQ(t.find(30)->text, std::string("m30"));
    CHECK(t.find(99) == nullptr);
    CHECK(!t.remove(99));
    CHECK_EQ(t.size(), std::size_t{7});

    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r){ ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{10, 20, 25, 30, 40, 60, 70}));
}


// ==========================================================
//  TEST 23
//  - remove a leaf and nodes with only one child
//  - test both a left-only child and a right-only child
// ==========================================================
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
    CHECK_EQ(t.height(), std::size_t{2});

    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r){ ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{20, 50, 80}));
}


// ==========================================================
//  TEST 24
//  - remove a root with two children
//  - successor has a right child that must not be lost
// ==========================================================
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
    REQUIRE(t.find(65) != nullptr);
    CHECK_EQ(t.find(65)->text, std::string("m65"));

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


// ==========================================================
//  TEST 25
//  - repeatedly remove the root of a one-sided tree
//  - verify root updates, count and the final empty tree
// ==========================================================
TEST(bst_remove_roots_until_empty){
    MemoryIndex t;
    for (std::uint64_t id = 1; id <= 8; ++id){
        REQUIRE(t.insert({id, std::to_string(id)}));
    }

    // ascending insertion creates a right-only chain
    for (std::uint64_t id = 1; id <= 8; ++id){
        REQUIRE(t.remove(id));
        CHECK(t.find(id) == nullptr);
        CHECK_EQ(t.size(), static_cast<std::size_t>(8 - id));
        CHECK_EQ(t.height(), static_cast<std::size_t>(8 - id));
    }
    CHECK(!t.remove(8));
    CHECK_EQ(t.size(), std::size_t{0});

    // root with only a left child
    REQUIRE(t.insert({2, "two"}));
    REQUIRE(t.insert({1, "one"}));
    REQUIRE(t.remove(2));
    REQUIRE(t.find(1) != nullptr);
    CHECK_EQ(t.size(), std::size_t{1});
}


// ==========================================================
//  TEST 26
//  - empty tree behavior, clear twice, then reuse the tree
// ==========================================================
TEST(bst_clear_and_reuse){
    MemoryIndex t;
    CHECK_EQ(t.size(), std::size_t{0});
    CHECK_EQ(t.height(), std::size_t{0});
    CHECK(t.find(1) == nullptr);
    CHECK(!t.remove(1));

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

    REQUIRE(t.insert({9, "new"}));
    REQUIRE(t.find(9) != nullptr);
    CHECK_EQ(t.find(9)->text, std::string("new"));
    CHECK_EQ(t.size(), std::size_t{1});
    CHECK_EQ(t.height(), std::size_t{1});
}


// ==========================================================
//  TEST 27
//  - compare heights of 1,000 sequential and shuffled ids
//  - print both heights for the design log (spec section 8)
// ==========================================================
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
    std::shuffle(ids.begin(), ids.end(), rng);
    for (std::uint64_t id : ids){
        REQUIRE(shuffled.insert({id, std::to_string(id)}));
    }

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
//
//              --- CONTEXT SELECTION: 4 ADDITIONAL TESTS ---
//
// =========================================================================


// ==========================================================
//  TEST 28
//  - keep all messages when they fit (including an exact fit)
//  - check an empty conversation and a zero token budget
// ==========================================================
TEST(ctx_fits_and_empty){
    const std::vector<ContextItem> items{
        {Role::User, 5, false},
        {Role::Tool, 2, false},
        {Role::Assistant, 3, false}
    };

    for (std::size_t budget : {10u, 20u}){
        ContextPlan p = select_context(items, budget, 0);
        CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 2}));
        CHECK_EQ(p.total_tokens, std::size_t{10});
        CHECK(!p.over_budget);
    }

    ContextPlan empty = select_context({}, 0, 10);
    CHECK(empty.keep.empty());
    CHECK_EQ(empty.total_tokens, std::size_t{0});
    CHECK(!empty.over_budget);
}


// ==========================================================
//  TEST 29
//  - protect system messages, pinned items, and recent items
//  - keep protected messages even if they exceed the budget
// ==========================================================
TEST(ctx_protected_over_budget){
    const std::vector<ContextItem> items{
        {Role::System, 5, false},    // 0: system (protected)
        {Role::Tool, 7, true},       // 1: pinned (protected)
        {Role::User, 9, false},      // 2: removable
        {Role::Assistant, 4, false}, // 3: removable
        {Role::Tool, 3, false}       // 4: recent (protected)
    };

    ContextPlan p = select_context(items, 15, 1);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 4}));
    CHECK_EQ(p.total_tokens, std::size_t{15});
    CHECK(!p.over_budget);  // protected messages fit exactly

    p = select_context(items, 14, 1);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 4}));
    CHECK_EQ(p.total_tokens, std::size_t{15});
    CHECK(p.over_budget);   // protected messages cannot be removed
}


// ==========================================================
//  TEST 30
//  - drop by role first, then oldest index within that role
//  - stop immediately when the budget is reached or undershot
// ==========================================================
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

    p = select_context(items, 12, 0);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 3}));
    CHECK_EQ(p.total_tokens, std::size_t{7});
    CHECK(!p.over_budget);  // both tools and oldest assistant removed

    p = select_context(items, 4, 0);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0}));
    CHECK_EQ(p.total_tokens, std::size_t{4});
    CHECK(!p.over_budget);  // user message survives both assistants
}


// ==========================================================
//  TEST 31
//  - keep_recent equal to or larger than the conversation size
//  - zero budget and no protected messages (including zero-token items)
// ==========================================================
TEST(ctx_recent_and_zero_budget){
    const std::vector<ContextItem> items{
        {Role::Tool, 0, false},
        {Role::Assistant, 2, false},
        {Role::User, 3, false}
    };

    for (std::size_t recent : {3u, 10u}){
        ContextPlan p = select_context(items, 0, recent);
        CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 2}));
        CHECK_EQ(p.total_tokens, std::size_t{5});
        CHECK(p.over_budget);  // every message is protected
    }

    ContextPlan p = select_context(items, 0, 0);
    CHECK(p.keep.empty());
    CHECK_EQ(p.total_tokens, std::size_t{0});
    CHECK(!p.over_budget);

    // zero-token messages are retained if the budget already fits
    p = select_context({{Role::Tool, 0, false}}, 0, 0);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0}));
    CHECK_EQ(p.total_tokens, std::size_t{0});
    CHECK(!p.over_budget);
}





// =========================================================================
//
//              --- COMMAND POLICIES: 6 ADDITIONAL TESTS ---
//
// =========================================================================


// ==========================================================
//  TEST 32
//  - allowlist uses exact program names (not prefixes or arguments)
//  - empty allowlist denies everything
// ==========================================================
TEST(pol_allowlist_exact_match){
    using Kind = Decision::Kind;
    AllowlistPolicy p({"ls", "git", "ls"});
    Decision d = p.evaluate({"ls", {"-l"}, ""});

    CHECK(d.kind == Kind::Allow);
    CHECK_EQ(d.policy, std::string("allowlist"));
    CHECK(!d.reason.empty());

    for (const std::string& program : std::vector<std::string>{"LS", "ls-extra", "/bin/ls", ""}){
        d = p.evaluate({program, {"ls"}, ""});

        CHECK(d.kind == Kind::Deny);
        CHECK_EQ(d.policy, std::string("allowlist"));
        CHECK(!d.reason.empty());
    }

    AllowlistPolicy empty(std::vector<std::string>{});
    CHECK(empty.evaluate({"ls", {}, ""}).kind == Kind::Deny);
}


// ==========================================================
//  TEST 33
//  - patterns match substrings anywhere in the complete command line
//  - ignore empty patterns, and allow commands with no matching pattern
// ==========================================================
TEST(pol_argument_patterns){
    using Kind = Decision::Kind;
    ArgumentPatternPolicy p({"", ";", "blocked phrase", "prefix"});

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

    ArgumentPatternPolicy empty({""});

    CHECK(empty.evaluate({"echo", {}, ""}).kind == Kind::Allow);
}


// ==========================================================
//  TEST 34
//  - listed programs ask for confirmation, all others allow
//  - matching is exact and ignores arguments
// ==========================================================
TEST(pol_confirm_exact_match){
    using Kind = Decision::Kind;
    ConfirmPolicy p({"git", "make"});
    Decision d = p.evaluate({"git", {"status"}, ""});

    CHECK(d.kind == Kind::Ask);
    CHECK_EQ(d.policy, std::string("confirm"));
    CHECK(!d.reason.empty());
    CHECK(p.evaluate({"make", {}, ""}).kind == Kind::Ask);

    d = p.evaluate({"echo", {"git"}, ""});

    CHECK(d.kind == Kind::Allow);
    CHECK_EQ(d.policy, std::string("confirm"));
    CHECK(!d.reason.empty());
    CHECK(p.evaluate({"Git", {}, ""}).kind == Kind::Allow);

    ConfirmPolicy empty(std::vector<std::string>{});
    CHECK(empty.evaluate({"git", {}, ""}).kind == Kind::Allow);
}


// ==========================================================
//  TEST 35
//  - denied requests never occupy a rate limit slot
//  - expire old timestamps at the exact window boundary
//  - zero capacity and bounded queue size across repeated requests
// ==========================================================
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

    for (int i = 0; i < 100; ++i){
        d = p.evaluate(req);
        CHECK(d.kind == Kind::Deny);
        CHECK_EQ(d.policy, std::string("ratelimit"));
        CHECK(!d.reason.empty());
        CHECK_EQ(p.tracked(), std::size_t{1});
    }

    clock.advance(1);
    CHECK(p.evaluate(req).kind == Kind::Allow);

    for (int i = 0; i < 1000; ++i){
        clock.advance(10);
        CHECK(p.evaluate(req).kind == Kind::Allow);
        CHECK_EQ(p.tracked(), std::size_t{1});
    }

    RateLimitPolicy zero(0, 10.0, clock);

    CHECK(zero.evaluate(req).kind == Kind::Deny);
    CHECK_EQ(zero.tracked(), std::size_t{0});
}


// ==========================================================
//  TEST 36
//  - empty chain denies; null children are rejected
//  - all 27 combinations of three decisions: first Deny or first Ask wins
//  - preserve leaf decision fields and verify short-circuit call counts
// ==========================================================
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

    const std::vector<Kind> kinds{Kind::Allow, Kind::Ask, Kind::Deny};
    for (Kind a : kinds){
        for (Kind b : kinds){
            for (Kind c : kinds){
                PolicyChain chain;
                const std::vector<Kind> choices{a, b, c};
                std::vector<FixedPolicy*> children;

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

                for (int i = 0; i < 3; ++i){
                    CHECK_EQ(children[i]->calls, (first_deny != -1 && i > first_deny) ? 0 : 1);
                }
            }
        }
    }
}


// ==========================================================
//  TEST 37
//  - nested chains preserve the leaf decision and reason
//  - earlier Deny skips rate limiting; Ask still consumes a rate slot
// ==========================================================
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

    Decision d = outer.evaluate({"other", {}, ""});
    CHECK(d.kind == Kind::Deny);
    CHECK_EQ(d.policy, std::string("allowlist"));
    CHECK_EQ(rate->tracked(), std::size_t{0});

    const CommandRequest git{"git", {"status"}, ""};
    ConfirmPolicy confirm({"git"});
    const Decision expected = confirm.evaluate(git);
    d = outer.evaluate(git);
    CHECK(d.kind == Kind::Ask);
    CHECK_EQ(d.policy, expected.policy);
    CHECK_EQ(d.reason, expected.reason);
    CHECK_EQ(rate->tracked(), std::size_t{1});

    d = outer.evaluate({"ls", {}, ""});
    CHECK(d.kind == Kind::Deny);
    CHECK_EQ(d.policy, std::string("ratelimit"));
    clock.advance(10);
    CHECK(outer.evaluate({"ls", {}, ""}).kind == Kind::Allow);
}


// =========================================================================
//
//                    --- DEPENDENCY GRAPH: 6 ADDITIONAL TESTS ---
//
// =========================================================================


// ==========================================================
//  TEST 38
//  - add nodes and edges; reject duplicates and unknown sources
//  - preserve edge order; allow missing targets
// ==========================================================
TEST(graph_nodes_and_edges){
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
    CHECK(!g.has_node("missing"));
    CHECK_EQ(g.node_count(), std::size_t{2});
    CHECK_EQ(g.requirements("a"), (std::vector<std::string>{"missing", "b"}));
    CHECK_EQ(g.dependents("b"), (std::vector<std::string>{"a"}));
    REQUIRE(g.add_node("missing"));  // resolve a formerly missing requirement
    CHECK(g.requirements("missing").empty());
    CHECK_EQ(g.dependents("missing"), (std::vector<std::string>{"a"}));
}


// ==========================================================
//  TEST 39
//  - DFS chain order, repeated calls, and untouched error on success
//  - check a large 5,000-node chain
// ==========================================================
TEST(graph_chain_and_deep_order){
    DepGraph g;
    const int n = 5000;
    for (int i = 0; i < n; ++i){
        REQUIRE(g.add_node(std::to_string(i)));
        if (i > 0){
            REQUIRE(g.add_edge(std::to_string(i - 1), std::to_string(i)));
        }
    }

    std::vector<std::string> order{"old output"};
    std::string error = "unchanged";
    REQUIRE(g.order_from("0", &order, &error));
    REQUIRE(order.size() == static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i){
        CHECK_EQ(order[i], std::to_string(n - 1 - i));
    }
    CHECK_EQ(error, std::string("unchanged"));
    REQUIRE(g.order_from("4999", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"4999"}));
}


// ==========================================================
//  TEST 40
//  - DFS diamond, insertion order and finished node handling
// ==========================================================
TEST(graph_diamond_and_edge_order){
    DepGraph g;

    for (const char* name : {"root", "z", "a", "shared", "isolated"}){
        REQUIRE(g.add_node(name));
    }

    REQUIRE(g.add_edge("root", "z"));  // z must be visited before a
    REQUIRE(g.add_edge("root", "a"));
    REQUIRE(g.add_edge("z", "shared"));
    REQUIRE(g.add_edge("a", "shared"));

    std::vector<std::string> order;
    std::string error;

    REQUIRE(g.order_from("root", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"shared", "z", "a", "root"}));
    CHECK_EQ(g.dependents("shared"), (std::vector<std::string>{"a", "z", "root"}));
    CHECK(g.dependents("isolated").empty());
}


// ==========================================================
//  TEST 41
//  - self-loop, three-node cycle and cycle below the root
//  - exact cycle error strings
// ==========================================================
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

    CHECK(!g.order_from("self", &order, &error));
    CHECK_EQ(error, std::string("cycle: self -> self"));
    CHECK(!g.order_from("root", &order, &error));
    CHECK_EQ(error, std::string("cycle: a -> b -> c -> a"));
    CHECK(!g.order_from("b", &order, &error));
    CHECK_EQ(error, std::string("cycle: b -> c -> a -> b"));
}


// ==========================================================
//  TEST 42
//  - unknown root, missing target and first DFS error
// ==========================================================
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

    CHECK(!g.order_from("unknown", &order, &error));
    CHECK_EQ(error, std::string("unknown: unknown"));
    CHECK(!g.order_from("root", &order, &error));
    CHECK_EQ(error, std::string("missing: gone (required by a)"));
    REQUIRE(g.add_node("gone"));  // fix first problem; next DFS error is the cycle
    CHECK(!g.order_from("root", &order, &error));
    CHECK_EQ(error, std::string("cycle: root -> b -> root"));
}


// ==========================================================
//  TEST 43
//  - reverse BFS: distance before alphabetical order
//  - missing requirements, cycles, duplicate paths and root exclusion
// ==========================================================
TEST(graph_dependents_distance_and_cycles){
    DepGraph g;

    for (const char* name : {"z", "m", "a", "b", "leaf", "isolated"}){
        REQUIRE(g.add_node(name));
    }

    REQUIRE(g.add_edge("z", "missing"));
    REQUIRE(g.add_edge("m", "missing"));
    REQUIRE(g.add_edge("a", "z"));
    REQUIRE(g.add_edge("b", "m"));
    REQUIRE(g.add_edge("a", "m"));  // two paths to a; it appears once
    REQUIRE(g.add_edge("leaf", "a"));
    REQUIRE(g.add_edge("z", "a"));  // cycle between a and z
    CHECK_EQ(g.dependents("missing"), (std::vector<std::string>{"m", "z", "a", "b", "leaf"}));
    CHECK_EQ(g.dependents("a"), (std::vector<std::string>{"leaf", "z"}));
    CHECK_EQ(g.dependents("z"), (std::vector<std::string>{"a", "leaf"}));
    CHECK(g.dependents("isolated").empty());
    CHECK(g.dependents("unknown").empty());
}

// =========================================================================
//
//                    --- SKILL INDEX: 4 ADDITIONAL TESTS ---
//
// =========================================================================

// ==========================================================
//  TEST 44
//  - one posting per document, lowercase tokens, punctuation
//  - nonconsecutive ids and missing words
// ==========================================================
TEST(index_unique_postings_and_words){
    SkillIndex ix;

    CHECK_EQ(ix.word_count(), std::size_t{0});
    ix.add(2, "CSV csv, TABLE-42 table");
    ix.add(9, "csv! report 42");
    ix.add(14, "---");  // no words to index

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

// ==========================================================
//  TEST 45
//  - ranking, ties, repeated query words and k boundaries
// ==========================================================
TEST(index_query_boundaries){
    SkillIndex ix;

    CHECK(ix.search("csv", 5).empty());  // empty index
    ix.add(3, "csv CSV csv table");
    ix.add(8, "table report");
    ix.add(11, "csv report");
    ix.add(20, "report");

    CHECK(ix.search("", 4).empty());
    CHECK(ix.search("!!!", 4).empty());
    CHECK(ix.search("missing", 4).empty());
    CHECK(ix.search("csv", 0).empty());
    // repeated words must not increase the score of any document
    CHECK_EQ(ix.search("CSV csv csv REPORT report", 10),
             (std::vector<std::size_t>{11, 3, 8, 20}));
    CHECK_EQ(ix.search("TABLE report", 2), (std::vector<std::size_t>{8, 3}));
    CHECK_EQ(ix.search("csv table report", 1), (std::vector<std::size_t>{3}));
}

// ==========================================================
//  TEST 46
//  - compare indexed search against the provided linear search
//  - fixed seed for reproducible randomized documents and queries
// ==========================================================
TEST(index_random_linear_agreement){
    std::mt19937 rng(309);
    std::uniform_int_distribution<int> word(0, 99);
    SkillIndex ix;
    std::vector<std::string> docs;

    for (std::size_t id = 0; id < 3000; ++id){
        std::string doc;

        for (int j = 0; j < 8; ++j){
            doc += " word" + std::to_string(word(rng));
        }

        docs.push_back(doc);
        ix.add(id, doc);
    }

    for (int i = 0; i < 40; ++i){
        std::string query = "word" + std::to_string(word(rng)) + " word" + std::to_string(word(rng)) + " absent";
        const std::size_t k = static_cast<std::size_t>(i % 13);
        CHECK_EQ(ix.search(query, k), linear_search(docs, query, k));
    }
}

// ==========================================================
//  TEST 47
//  - required design log timing table: 100, 1000, 5000 documents
//  - same documents, queries and k for both search implementations
// ==========================================================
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

        auto middle = Clock::now();

        for (int r = 0; r < repeats; ++r){

            for (const auto& query : queries){
                scanned.push_back(linear_search(docs, query, k));
            }

        }

        auto end = Clock::now();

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
