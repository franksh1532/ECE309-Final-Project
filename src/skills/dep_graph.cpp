// =========================================================================
// File: dep_graph.cpp
// Path: src/skills/dep_graph.cpp
//
// Description:
// Directed graph for skill dependencies
// DFS determines dependency load order
// BFS over reversed edges finds skills that depend on a given skill
// =========================================================================



// --------- 7.3 Restrictions ---------
//
// NOT ALLOWED:
// graph libraries
//
// ALLOWED:
// any STL container (unordered_map, vector, queue, ...) 
// and std::sort for BFS ties
//
// ------------------------------------




#include "skills/dep_graph.h"

// added includes
#include <algorithm>        // added
#include <unordered_set>    // added
#include <queue>            // added
#include <utility>          // added



bool DepGraph::add_node(const std::string& name){
    // create an empty requirements list if the node doesn't already exist
    return requires_.try_emplace(name).second;
}



bool DepGraph::add_edge(const std::string& from, const std::string& to){
    auto it = requires_.find(from);
    if (it == requires_.end()){
        return false;  // source must exist.. target is allowed to be missing
    }

    auto& edges = it->second;
    if (std::find(edges.begin(), edges.end(), to) != edges.end()){
        return false;  // don't add duplicate edges
    }

    edges.push_back(to);                // forward edge: from requires to
    required_by_[to].push_back(from);   // reverse edge: to is required by from
    return true;
}




bool DepGraph::has_node(const std::string& name) const{
    return requires_.find(name) != requires_.end();
}



std::size_t DepGraph::node_count() const noexcept{
    return requires_.size();
}



const std::vector<std::string>& DepGraph::requirements(const std::string& name) const{
    const auto it = requires_.find(name);

    if (it != requires_.end()){
        return it->second;  // return the requirements in insertion order
    }

    static const std::vector<std::string> none;  // outlives the call
    return none;
}



bool DepGraph::order_from(const std::string& root, std::vector<std::string>* out, std::string* error) const{

    if (!has_node(root)){
        *error = "unknown: " + root;
        return false;
    }

    // start fresh for every traversal
    // absent color entries are white
    std::unordered_map<std::string, Color> color;
    std::vector<std::string> path;
    out->clear();

    return dfs(root, color, path, out, error);
}



bool DepGraph::dfs(const std::string& node, std::unordered_map<std::string, Color>& color, std::vector<std::string>& path, std::vector<std::string>* out, std::string* error) const{
    color[node] = Color::Gray;  // node is active on the current DFS path
    path.push_back(node);

    // follow requirements in their original insertion order
    for (const std::string& next : requirements(node)){

        if (!has_node(next)){
            *error = "missing: " + next + " (required by " + node + ")";
            return false;
        }


        const auto it = color.find(next);
        const Color state = (it == color.end()) ? Color::White : it->second;


        if (state == Color::Gray){
            // cycle: include only the active path from the repeated node
            *error = "cycle: ";
            auto start = std::find(path.begin(), path.end(), next);

            for (; start != path.end(); ++start){
                *error += *start + " -> ";
            }
            *error += next;
            return false;
        }

        else if (state == Color::White){
            // visit an unvisited requirement, propagating the first error
            if (!dfs(next, color, path, out, error)){
                return false;
            }
        }
        // a black node is already finished; don't visit it a 2nd time
    }

    color[node] = Color::Black;
    path.pop_back();       // remove finished nodes from the active path
    out->push_back(node);  // post-order: dependencies are appended first
    return true;
}




std::vector<std::string> DepGraph::dependents(const std::string& name) const{
    std::vector<std::string> result;
    std::unordered_set<std::string> seen;
    std::queue<std::pair<std::string, std::size_t>> pending;
    std::vector<std::pair<std::size_t, std::string>> found;

    // the starting skill may be missing.. exclude it even if a cycle exists
    seen.insert(name);
    pending.push({name, 0});

    while (!pending.empty()){
        const auto current = pending.front();
        pending.pop();

        const auto it = required_by_.find(current.first);
        if (it == required_by_.end()){
            continue;  // NO skills depend directly on this node
        }

        for (const std::string& next : it->second){
            if (seen.insert(next).second){
                // 1st discovery by BFS gives the shortest distance
                const std::size_t distance = current.second + 1;
                pending.push({next, distance});
                found.push_back({distance, next});
            }
        }
    }

    // pair comparison sorts by distance 1st then alphabetically by name
    std::sort(found.begin(), found.end());
    result.reserve(found.size());
    for (const auto& item : found){
        result.push_back(item.second);
    }

    return result;
}
