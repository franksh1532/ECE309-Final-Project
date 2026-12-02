// src/tools/tool_registry.cpp — YOU IMPLEMENT (spec §4.3).
//
// A hand-written hash table. No std::unordered_map / std::map / std::set.


#include "tools/tool_registry.h"

#include <cstdint>
#include <string>
#include <utility>



// creates initial bucket array
ToolRegistry::ToolRegistry() : buckets_(kInitialBucketCount){}



// destructor
ToolRegistry::~ToolRegistry() = default;




std::size_t ToolRegistry::hash(std::string_view key) noexcept
{
    // 64-bit FNV-1a: every character affects the result and order matters
    std::uint64_t h = 14695981039346656037ULL;

    for (unsigned char c : key){
        h ^= c;
        h *= 1099511628211ULL;
    }

    return static_cast<std::size_t>(h);
}




bool ToolRegistry::add(std::unique_ptr<Tool> tool)
{
    if (tool == nullptr){
        return false;
    }

    const std::string name = tool->name();

    // keep the original tool if this name is already registered
    if (find(name) != nullptr){
        return false;
    }

    // resize before inserting if the next tool would pass the threshold
    const double next_load =
        static_cast<double>(size_ + 1) /
        static_cast<double>(buckets_.size());

    if (next_load > kMaxLoadFactor){
        rehash(buckets_.size() * 2);
    }

    const std::size_t index = hash(name) % buckets_.size();

    // moving the unique_ptr does not move the Tool object itself
    buckets_[index].push_back(std::move(tool));
    ++size_;

    return true;
}




Tool* ToolRegistry::find(std::string_view name) const
{
    if (buckets_.empty()){
        return nullptr;
    }

    const std::size_t index = hash(name) % buckets_.size();

    for (const auto& tool : buckets_[index]){
        if (tool->name() == std::string(name)){
            return tool.get();
        }
    }

    return nullptr;
}




std::size_t ToolRegistry::size() const noexcept
{
    return size_;
}




void ToolRegistry::for_each(const std::function<void(const Tool&)>& fn) const
{
    for (const auto& bucket : buckets_){
        for (const auto& tool : bucket){
            fn(*tool);
        }
    }
}




std::size_t ToolRegistry::bucket_count() const noexcept
{
    return buckets_.size();
}




double ToolRegistry::load_factor() const noexcept
{
    if (buckets_.empty()){
        return 0.0;
    }

    return static_cast<double>(size_) / static_cast<double>(buckets_.size());
}




std::size_t ToolRegistry::max_probe_length() const
{
    std::size_t longest = 0;

    for (const auto& bucket : buckets_){
        if (bucket.size() > longest){
            longest = bucket.size();
        }
    }

    return longest;
}




// rehashes the bucket array with a new size
void ToolRegistry::rehash(std::size_t new_bucket_count)
{
    std::vector<Bucket> new_buckets(new_bucket_count);

    for (auto& bucket : buckets_){
        for (auto& tool : bucket){
            const std::string name = tool->name();
            const std::size_t index = hash(name) % new_bucket_count;

            // only the unique_ptr moves, so the Tool stays at the same address
            new_buckets[index].push_back(std::move(tool));
        }
    }

    buckets_ = std::move(new_buckets);
}
