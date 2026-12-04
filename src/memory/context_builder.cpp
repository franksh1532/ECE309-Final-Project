// =========================================================================
// File: context_builder.cpp
// Path: src/memory/context_builder.cpp
//
// Description:
// Select conversation messages that fit within the context token budget
// Use a min heap to drop unprotected messages by role/age
//
// =========================================================================


// --------- 7.3 Restrictions ---------
//
// NOT ALLOWED:
// sort, stable_sort, partial_sort, nth_element, 
// priority_queue, make_heap, set/multiset, map/multimap
//
// ALLOWED:
// your MinHeap, std::vector
//
// ------------------------------------




#include "memory/context_builder.h"
#include "util/min_heap.h"

#include <utility>



ContextPlan select_context(const std::vector<ContextItem>& items, std::size_t budget, std::size_t keep_recent){
    ContextPlan plan;
    const std::size_t n = items.size();

    // calculate the total tokens before removing any messages
    for (const ContextItem& item : items){
        plan.total_tokens += item.tokens;
    }

    // initially mark every message as kept
    std::vector<bool> keep(n, true);

    // only build the heap if the conversation exceeds the budget
    if (plan.total_tokens > budget){
        MinHeap<std::pair<int, std::size_t>> heap;

        // find the start of the protected recent messages
        // check before subtracting to prevent unsigned underflow
        const std::size_t recent_start = (keep_recent >= n) ? 0 : n - keep_recent;

        for (std::size_t i = 0; i < n; ++i){
            // system, pinned and recent messages must never be removed
            if (items[i].role == Role::System || items[i].pinned || i >= recent_start){
                continue;
            }

            // pairs compare rank 1st then index (oldest first)
            heap.push({drop_rank(items[i].role), i});
        }

        // remove the lowest prio message until the token budget fits
        // stop if only protected messages remain (even if still over budget)
        while (plan.total_tokens > budget && !heap.empty()){
            const std::size_t i = heap.pop().second;
            keep[i] = false;
            plan.total_tokens -= items[i].tokens;
        }
    }

    // collect remaining indices in their original chronological order
    for (std::size_t i = 0; i < n; ++i){
        if (keep[i]){
            plan.keep.push_back(i);
        }
    }

    // protected messages may exceed the budget on their own
    plan.over_budget = (plan.total_tokens > budget);
    return plan;
}
