// =========================================================================
// File: policy_chain.cpp
// Path: src/policy/policy_chain.cpp
//
// Description:
// Combine policies using the composite pattern, evaluate in insertion order
// & return the most restrictive decision
// =========================================================================



// --------- 7.3 Restrictions ---------
//
// NOT ALLOWED:
// (No restrictions)
//
// ALLOWED:
// any STL
//
// ------------------------------------




#include "policy/policy_chain.h"

#include <utility>




bool PolicyChain::add(std::unique_ptr<Policy> child){
    // reject null children before modifying the vector
    if (!child){
        return false;
    }

    // transfer ownership of the policy to the chain
    children_.push_back(std::move(child));

    return true;
}



std::size_t PolicyChain::size() const noexcept { return children_.size(); }



Decision PolicyChain::evaluate(const CommandRequest& req){
    // an empty chain should deny by default
    if (children_.empty()){
        return Decision::deny("no policies configured", name());
    }


    Decision result = Decision::allow("all policies allowed the command", name());


    // use a reference because unique_ptr cannot be copied
    for (const auto& child : children_){
        Decision d = child->evaluate(req);

        // deny overrides everything.. do not evaluate any later policies
        if (d.kind == Decision::Kind::Deny){
            return d;
        }

        // remember only the first Ask
        // continue in case later policy denies
        if (d.kind == Decision::Kind::Ask && result.kind == Decision::Kind::Allow){
            result = std::move(d);
        }
    }

    // return the first Ask unchanged, or chain's Allow if all allowed
    return result;
}
