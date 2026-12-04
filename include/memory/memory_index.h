// =========================================================================
// File: memory_index.h
// Path: include/memory/memory_index.h
//
// Description: Binary search tree of memory records keyed by id
//
// =========================================================================




// --------- 7.3 Restrictions ---------
//
// NOT ALLOWED:
// map, set, unordered_map, unordered_set (and multi- versions, or their headers);
// a sorted std::vector of records
//
// ALLOWED:
// std::function, std::vector for a traversal stack
//
// ------------------------------------






// MemoryStore uses this unbalanced, pointer based BST for remember, forget, and ordered listing (specification 4.3.)
// The public API is fixed 
// Helpers operate on individual subtrees

#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

struct MemoryRecord {
    std::uint64_t id = 0;     // unique key; shown to the model as "m<id>"
    std::string   text;
};


class MemoryIndex {
    public:
        MemoryIndex() = default;
        ~MemoryIndex();                       // frees every node

        MemoryIndex(const MemoryIndex&) = delete;
        MemoryIndex& operator=(const MemoryIndex&) = delete;

        // adds `rec`
        // returns false (and changes nothing) if a record with the same id is already stored
        bool insert(MemoryRecord rec);

        // the record with this id, or nullptr 
        // the pointer is valid until the next insert/remove/clear
        const MemoryRecord* find(std::uint64_t id) const;

        // removes the record with this id
        // returns false if there is none
        // handles all three cases: leaf, one child, two children
        bool remove(std::uint64_t id);

        std::size_t size() const noexcept;

        // number of nodes on the longest root to leaf path
        // 0 for an empty tree, 1 for a single node
        std::size_t height() const;

        // calls fn on every record in ascending id order
        void for_each_in_order(const std::function<void(const MemoryRecord&)>& fn) const;

        // removes every record
        void clear();

    private:
        // each node stores a memory record and pointers to its two children
        struct Node {
            MemoryRecord rec;
            Node* left = nullptr;
            Node* right = nullptr;
        };

        Node* root_ = nullptr;
        std::size_t count_ = 0;

        // recursive helpers operate on a subtree, NOT entire tree
        static void destroy(Node* node);
        static std::size_t height_of(const Node* node);
        static void in_order(const Node* node, const std::function<void(const MemoryRecord&)>& fn);
};
