// =========================================================================
// File: memory_index.cpp
// Path: src/memory/memory_index.cpp
//
// Description:
// Manual binary search tree for memory records ordered by numeric id
// Implements insertion/search/removal/traversal/height/cleanup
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






#include "memory/memory_index.h"

#include <algorithm>
#include <utility>





MemoryIndex::~MemoryIndex(){
    clear();  // free all allocated nodes when the tree is destroyed
}

bool MemoryIndex::insert(MemoryRecord rec){
    // link points to the pointer that leads to the current node
    // (root_ or the left/right pointer of a parent node)
    Node** link = &root_;

    while (*link != nullptr){
        Node* node = *link;

        if (rec.id < node->rec.id){
            link = &node->left;  // smaller ids go left
        }
        else if (rec.id > node->rec.id){
            link = &node->right;  // larger ids go right
        }
        else{
            return false;  // duplicate id: do not replace the existing record
        }
    }

    // link now points to an empty child pointer (or an empty root_)
    *link = new Node{std::move(rec), nullptr, nullptr};
    ++count_;
    return true;
}

const MemoryRecord* MemoryIndex::find(std::uint64_t id) const{
    const Node* node = root_;

    while (node != nullptr){
        if (id < node->rec.id){
            node = node->left;
        }

        else if (id > node->rec.id){
            node = node->right;
        }

        else{
            return &node->rec;  // found the record, no tree changes needed
        }
    }

    return nullptr;  // reached an empty child without finding the id
}

bool MemoryIndex::remove(std::uint64_t id){
    // track the actual pointer that leads to the node being removed
    // this allows changing a parent's child pointer OR root_ directly
    Node** link = &root_;

    while (*link != nullptr && (*link)->rec.id != id){
        Node* node = *link;
        if (id < node->rec.id){
            link = &node->left;
        }
        else{
            link = &node->right;
        }
    }

    if (*link == nullptr){
        return false;  // id does not exist = leave the tree and count unchanged
    }

    Node* node = *link;

    // CASE 1: leaf node (no children)
    if (node->left == nullptr && node->right == nullptr){
        *link = nullptr;
        delete node;
    }

    // CASE 2: 1 child, replace the node with its only child
    else if (node->left == nullptr || node->right == nullptr){
        *link = (node->left != nullptr) ? node->left : node->right;
        delete node;
    }
    // CASE 3: 2 children, use the IN-ORDER successor
    else{
        // the successor is the smallest id in the RIGHT subtree
        Node** successor_link = &node->right;
        while ((*successor_link)->left != nullptr){
            successor_link = &(*successor_link)->left;
        }

        Node* successor = *successor_link;
        node->rec = std::move(successor->rec);  // replace the record not the node

        // the successor has no left child, but may have a right child
        // reconnect that child before deleting old successor node
        *successor_link = successor->right;
        delete successor;
    }

    --count_;  // exactly 1 node was removed in every successful case
    return true;
}

std::size_t MemoryIndex::size() const noexcept{
    return count_;
}

std::size_t MemoryIndex::height() const{
    return height_of(root_);
}

void MemoryIndex::for_each_in_order(const std::function<void(const MemoryRecord&)>& fn) const{
    in_order(root_, fn);
}

void MemoryIndex::clear(){
    destroy(root_);  // delete all nodes, including the root
    root_ = nullptr;
    count_ = 0;
}






// =========================================================================
//  PRIVATE HELPER FUNCTIONS
// =========================================================================

// post-order traversal: delete both children before deleting their parent
void MemoryIndex::destroy(Node* node){
    if (node == nullptr){
        return;
    }

    destroy(node->left);
    destroy(node->right);
    delete node;
}

// height counts nodes, not edges (empty = 0, leaf = 1)
std::size_t MemoryIndex::height_of(const Node* node){
    if (node == nullptr){
        return 0;
    }

    // take the longer of the 2 subtree heights then count this node
    return 1 + std::max(height_of(node->left), height_of(node->right));
}

// in-order traversal: visit smaller ids -> then current id -> then larger ids
void MemoryIndex::in_order(const Node* node, const std::function<void(const MemoryRecord&)>& fn){
    if (node == nullptr){
        return;
    }

    in_order(node->left, fn);
    fn(node->rec);
    in_order(node->right, fn);
}
