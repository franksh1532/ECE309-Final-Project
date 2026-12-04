// =========================================================================
// File: lru_cache.h
// Path: include/util/lru_cache.h
//
// Description:
//   Manual implementation of an LRU (Least Recently Used) cache with fixed
//   capacity 
//   Provides O(1) expected time complexity for get() and put()
//   ops using a combo of a hash map + doubly linked list
//
// =========================================================================


// --------- 7.3 Restrictions ---------
//
// NOT ALLOWED:
// std::list, std::deque, std::forward_list (even just including their headers); 
// a std::vector you shift around to keep recency order
//
// ALLOWED:
// std::unordered_map
//
// ------------------------------------



// head_ is the MOST recently used node
// tail_ is the LEAST recently used
// the hash map & list refer to the same allocated nodes (specification 4.2)



#pragma once
#include <cstddef>
#include <functional>
#include <unordered_map>
#include <utility>
#include <vector>

template <typename Key, typename Value, typename Hash = std::hash<Key>>
class LruCache{
    public:
        struct Stats {
            std::size_t hits = 0;        // get() found the key
            std::size_t misses = 0;      // get() did not find the key
            std::size_t evictions = 0;   // put() removed the LRU entry to make room
        };

        // a cache holding at most `capacity` entries 
        // capacity 0 is legal: such a cache never stores anything (every get() is a miss)
        explicit LruCache(std::size_t capacity) : capacity_(capacity) {}

        // frees every node
        ~LruCache() { clear(); }

        // copying a cache of raw pointer nodes is not needed.. forbid it
        LruCache(const LruCache&) = delete;
        LruCache& operator=(const LruCache&) = delete;



        // HIT: marks the entry most recently used, counts a hit, returns a
        //      pointer to its value (valid until the next put/erase/clear)
        // MISS: counts a miss & returns nullptr
        const Value* get(const Key& key){
            auto it = map_.find(key);  // look up the key without inserting anything

            if (it == map_.end()){
                ++stats_.misses;
                return nullptr;
            }

            // a successful get counts as a use = move the node to the head
            Node* node = it->second;
            move_to_front(node);
            ++stats_.hits;

            return &node->value;
        }

        // KEY PRESENT: replaces its value & marks it most recently used (no eviction no hit/miss counted)
        // KEY ABSENT: if cache is full, evicts the least recently used entry (counting one eviction)
        //              then inserts the new entry as most recently used (with capacity 0 does nothing)
        void put(const Key& key, Value value){
            // a cache with 0 capacity never stores anything
            if (capacity_ == 0){
                return;
            }

            auto it = map_.find(key);

            // update an existing entry without allocating or evicting a node
            if (it != map_.end()){
                Node* node = it->second;
                node->value = std::move(value);
                move_to_front(node);
                return;
            }

            // create new node and add its pointer to map
            // insert BEFORE eviction so a failed allocation does not lose an entry
            Node* node = new Node{key, std::move(value), nullptr, nullptr};

            try{
                map_.emplace(node->key, node);
            }

            catch (...){
                delete node;  // free the new node if inserting into the map fails
                throw;
            }

            // if the cache was full, remove the least recently used node
            if (map_.size() > capacity_){
                Node* victim = tail_;

                map_.erase(victim->key);  // erase the key BEFORE deleting its node

                unlink(victim);
                delete victim;
                ++stats_.evictions;
            }

            push_front(node);  // the newly inserted entry is now the most recent
        }

        // true if the key is cached 
        // does NOT change recency or stats
        bool contains(const Key& key) const{
            // only check the map, don't change the list/statistics
            return map_.find(key) != map_.end();
        }

        // removes the key if present (not an eviction) 
        // returns whether it was
        bool erase(const Key& key){
            auto it = map_.find(key);

            if (it == map_.end()){
                return false;
            }

            // remove the node from BOTH structures before freeing its memory
            Node* node = it->second;

            map_.erase(it);

            unlink(node);
            delete node;

            return true;  // manual removal is NOT an eviction
        }

        // removes every entry; stats kept
        void clear(){
            map_.clear();  // the map only stores pointers.. not the nodes themselves

            Node* node = head_;

            while (node != nullptr){
                Node* next = node->next;  // save the next pointer BEFORE deleting
                delete node;
                node = next;
            }

            head_ = nullptr;
            tail_ = nullptr;
            // leave stats_/capacity_ unchanged
        }

        std::size_t size() const noexcept { return map_.size(); }
        std::size_t capacity() const noexcept { return capacity_; }
        Stats       stats() const noexcept { return stats_; }

        // keys from most -> least recently used by walking the list from head_
        // used by the tests to check recency order
        std::vector<Key> keys_mru_to_lru() const {
            std::vector<Key> out;
            for (Node* n = head_; n != nullptr; n = n->next) out.push_back(n->key);
            return out;
        }

    private:
        struct Node {
            Key   key;
            Value value;
            Node* prev;
            Node* next;
        };

        // detach a node from the list without deleting it
        void unlink(Node* node){
            if (node->prev != nullptr){
                node->prev->next = node->next;  // previous node skips this node
            }
            else{
                head_ = node->next;  // node was the head
            }

            if (node->next != nullptr){
                node->next->prev = node->prev;  // next node skips this node
            }
            else{
                tail_ = node->prev;  // node was the tail
            }

            // clear the links now that the node is detached
            node->prev = nullptr;
            node->next = nullptr;
        }

        // insert a detached node at the head (most recently used)
        void push_front(Node* node){
            node->prev = nullptr;
            node->next = head_;  // the old head follows the new head

            if (head_ != nullptr){
                head_->prev = node;
            }
            else{
                tail_ = node;  // empty list: the new node is also the tail
            }

            head_ = node;
        }

        // refresh recency without allocating a new node or changing the map
        void move_to_front(Node* node){
            if (node != head_){
                unlink(node);
                push_front(node);
            }
        }

        std::unordered_map<Key, Node*, Hash> map_;
        Node*       head_ = nullptr;
        Node*       tail_ = nullptr;
        std::size_t capacity_;
        Stats       stats_;
};
