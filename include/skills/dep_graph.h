// =========================================================================
// File: dep_graph.h
// Path: include/skills/dep_graph.h
//
// Description:
// Defines a directed dependency graph using forward & reverse adjacency lists
// Supports 3 color DFS for dependency ordering/cycle detection/missing requirements 
// as well as reverse BFS for identifying dependent skills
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




#pragma once
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>




class DepGraph {
public:
    // adds a node 
    // returns false if it already exists
    bool add_node(const std::string& name);

    // adds the edge from -> to ("from requires to"). 
    // returns false (and adds nothing) if `from` is not a node, or the same edge already exists
    // `to` does NOT need to be a node: a requirement on a skill that does not exist is allowed here and reported later by order_from()
    bool add_edge(const std::string& from, const std::string& to);

    bool        has_node(const std::string& name) const;
    std::size_t node_count() const noexcept;

    // the direct requirements of `name`, in the order the edges were added
    // empty for an unknown name
    const std::vector<std::string>& requirements(const std::string& name) const;

    // DEPTH-FIRST SEARCH. The load order for `root`: root and everything it
    // needs, directly or indirectly, each exactly once, every skill AFTER all
    // of its requirements (so root is last). Visit requirements in the order
    // the edges were added; the output is the DFS post-order.
    //
    // On success: returns true, *out = the order, *error untouched.
    // On failure: returns false, *error = exactly one of
    //   "unknown: <root>"                  root is not a node
    //   "missing: <x> (required by <y>)"   the DFS reached an edge y -> x
    //                                      and x is not a node
    //   "cycle: <a> -> <b> -> ... -> <a>"  the DFS reached an edge to a node
    //                                      that is still on the current DFS
    //                                      path; list that path from that
    //                                      node, then the node again
    // reporting the FIRST problem the DFS meets. *out is unspecified.
    // Example: a requires b, b requires c, c requires a; order_from("a")
    // fails with "cycle: a -> b -> c -> a".
    bool order_from(const std::string& root, std::vector<std::string>* out, std::string* error) const;

    // BREADTH-FIRST SEARCH over the edges REVERSED. Every skill that
    // requires `name` directly or indirectly ("what breaks if I delete
    // name?"), nearest first: sorted by BFS distance, and alphabetically
    // within the same distance. Does not include `name` itself. Works even
    // if `name` is not a node (a missing requirement) or the graph has
    // cycles. Empty if nothing depends on it.
    std::vector<std::string> dependents(const std::string& name) const;

// -------------

private:
    // forward and reverse adjacency lists (edge order is preserved)
    std::unordered_map<std::string, std::vector<std::string>> requires_;
    std::unordered_map<std::string, std::vector<std::string>> required_by_;

    // white = not visited
    // gray = on current DFS path
    // black = finished
    enum class Color { White, Gray, Black };

    bool dfs(const std::string& node, std::unordered_map<std::string, Color>& color, std::vector<std::string>& path, std::vector<std::string>* out, std::string* error) const;
};
