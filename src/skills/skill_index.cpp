// =========================================================================
// File: skill_index.cpp
// Path: src/skills/skill_index.cpp
//
// Description:
// Implements an inverted index that maps distinct words to lists of
// document IDs 
// Ranks by the number of DISTINCT matching query words using top_k 
// preferring smaller document IDs when scores are tied
//
// =========================================================================




// --------- 7.3 Restrictions ---------
//
// NOT ALLOWED:
// sort, stable_sort, partial_sort, nth_element,
// priority_queue, make_heap
//
// ALLOWED:
// std::unordered_map, std::vector, your top_k
//
// ------------------------------------




#include "skills/skill_index.h"
#include "util/min_heap.h"
#include "util/text.h"

#include <utility>



void SkillIndex::add(std::size_t doc_id, std::string_view text){
    // index each distinct word only ONCE for this document
    for (const std::string& word : unique_tokens(text)){
        postings_[word].push_back(doc_id);
    }
}




const std::vector<std::size_t>* SkillIndex::postings(std::string_view word) const{
    // convert to string to look up a key in the C++17 unordered_map
    auto it = postings_.find(std::string(word));

    if (it == postings_.end()){
        return nullptr;  // word isn't indexed
    }

    return &it->second;  // address of existing posting list
}




std::size_t SkillIndex::word_count() const noexcept{
    return postings_.size();  // one map entry per distinct word
}




std::vector<std::size_t> SkillIndex::search(std::string_view query, std::size_t k) const{

    if (k == 0){
        return {};
    }

    // score only documents that contain at least 1 query word
    std::unordered_map<std::size_t, std::size_t> scores;

    for (const std::string& word : unique_tokens(query)){
        const auto* ids = postings(word);

        if (ids == nullptr){
            continue;  // no documents contain this word
        }

        for (std::size_t id : *ids){
            ++scores[id];  // 1 point for each DISTINCT matching word
        }
    }

    // store each match as (score, document id) for top_k
    using Hit = std::pair<std::size_t, std::size_t>;
    std::vector<Hit> hits;
    hits.reserve(scores.size());

    for (const auto& entry : scores){
        hits.push_back({entry.second, entry.first});
    }

    // comparator returns true if a is worse than b
    // lower score is worse.. if tied then the larger document id is worse
    auto worse = [](const Hit& a, const Hit& b){

        if (a.first != b.first){
            return a.first < b.first;
        }

        return a.second > b.second;
    };

    // heap keeps at most k matches, with the worst retained match at its root
    const auto best = top_k(hits, k, worse);

    // return only the document ids, already ranked best -> worst
    std::vector<std::size_t> result;
    result.reserve(best.size());

    for (const Hit& hit : best){
        result.push_back(hit.second);
    }

    return result;
}
