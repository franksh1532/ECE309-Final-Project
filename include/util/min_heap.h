// =========================================================================
// File: min_heap.h
// Path: include/util/min_heap.h
//
// Description:
// Manual binary min heap and bounded top-k selection
// Heap is stored in a vector with the smallest element at index 0
//
// =========================================================================

// --------- 7.3 Restrictions ---------
//
// NOT ALLOWED:
// priority_queue, make_heap/push_heap/pop_heap/sort_heap, 
// sort, stable_sort, partial_sort, nth_element, set/multiset, 
// map/multimap
//
// ALLOWED:
// std::vector, std::swap, std::reverse, std::pair
//
// ------------------------------------

#pragma once
#include <algorithm>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

template <typename T, typename Less = std::less<T>>
class MinHeap{
    public:
        explicit MinHeap(Less less = Less()) : less_(std::move(less)) {}

        // add the new value at the end then restore heap order
        void push(T value){
            data_.push_back(std::move(value));
            sift_up(data_.size() - 1);
        }

        // return the smallest element without removing it
        const T& top() const{
            if (empty()){
                throw std::out_of_range("MinHeap::top on empty heap");
            }
            return data_[0];
        }

        // remove and return the smallest element
        T pop(){
            if (empty()){
                throw std::out_of_range("MinHeap::pop on empty heap");
            }

            T result = std::move(data_[0]);  // save root before replacing it

            // a single element has no other node to move into the root
            if (data_.size() == 1){
                data_.pop_back();
                return result;
            }

            data_[0] = std::move(data_.back());  // move the last node to the root
            data_.pop_back();
            sift_down(0);                        // restore heap order from the root

            return result;
        }

        std::size_t size() const noexcept { return data_.size(); }
        bool        empty() const noexcept { return data_.empty(); }
        void        clear() noexcept { data_.clear(); }

    private:
        // move a node upward while it is smaller than its parent
        void sift_up(std::size_t i){
            while (i > 0){  // stop at the root to avoid unsigned underflow
                const std::size_t parent = (i - 1) / 2;

                // use supplied comparator, not built in < operator
                if (!less_(data_[i], data_[parent])){
                    break;
                }

                std::swap(data_[i], data_[parent]);
                i = parent;
            }
        }

        // move a node downward while one of its children is smaller
        void sift_down(std::size_t i){
            const std::size_t n = data_.size();

            while (i < n / 2){  // only nodes in the first half have children
                const std::size_t left = 2 * i + 1;
                const std::size_t right = 2 * i + 2;
                std::size_t smaller = left;

                // compare both children if the right child exists
                if (right < n && less_(data_[right], data_[left])){
                    smaller = right;
                }

                // stop if the parent is already in heap order
                if (!less_(data_[smaller], data_[i])){
                    break;
                }

                std::swap(data_[i], data_[smaller]);
                i = smaller;
            }
        }

        std::vector<T> data_;
        Less           less_;
};

// return the k largest items (by less) largest first
// keep at most k items in the heap instead of sorting the entire input

// O(n log k) time for k >= 2, O(n) for k == 1, O(k) extra space
template <typename T, typename Less = std::less<T>>
std::vector<T> top_k(const std::vector<T>& items, std::size_t k, Less less = Less()){
    // avoid calling top() on an empty heap when k is zero
    if (k == 0 || items.empty()){
        return {};
    }

    MinHeap<T, Less> heap(less);  // use the same comparator as the caller

    for (const T& item : items){

        if (heap.size() < k){
            heap.push(item);  // fill the heap until it holds k items
        }

        else if (less(heap.top(), item)){
            // the new item is better than the smallest retained item
            heap.pop();
            heap.push(item);
        }

    }

    // popping gives smallest to largest; reverse for largest to smallest
    std::vector<T> result;
    result.reserve(heap.size());

    while (!heap.empty()){
        result.push_back(heap.pop());
    }

    std::reverse(result.begin(), result.end());

    return result;
}
