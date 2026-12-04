// =========================================================================
// File: policies.cpp
// Path: src/policy/policies.cpp
//
// Description:
// Evaluate command requests using the four concrete policy classes
// Commands are simulated by the provided harness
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




#include "policy/policies.h"

#include <utility>





// allowlist: allow only an exact match with a listed program
AllowlistPolicy::AllowlistPolicy(const std::vector<std::string>& programs) : programs_(programs.begin(), programs.end()) {}

Decision AllowlistPolicy::evaluate(const CommandRequest& req){
    // look up the program name, not the full command line
    if (programs_.find(req.program) != programs_.end()){
        return Decision::allow("program is on the allowlist", name());
    }

    return Decision::deny("'" + req.program + "' is not on the allowlist", name());
}

// patterns: check the entire command line for forbidden substrings
ArgumentPatternPolicy::ArgumentPatternPolicy(std::vector<std::string> patterns) : patterns_(std::move(patterns)) {}

Decision ArgumentPatternPolicy::evaluate(const CommandRequest& req){
    const std::string line = req.command_line();

    for (const std::string& pattern : patterns_){
        // ignore empty patterns; find returns npos if no match exists
        if (!pattern.empty() && line.find(pattern) != std::string::npos){
            return Decision::deny("command contains forbidden pattern \"" + pattern + "\"", name());
        }
    }

    return Decision::allow("no forbidden patterns found", name());
}

// confirm: listed programs require user confirmation
ConfirmPolicy::ConfirmPolicy(const std::vector<std::string>& programs) : programs_(programs.begin(), programs.end()) {}

Decision ConfirmPolicy::evaluate(const CommandRequest& req){
    if (programs_.find(req.program) != programs_.end()){
        return Decision::ask("confirmation required for '" + req.program + "'", name());
    }

    return Decision::allow("confirmation not required", name());
}

// rate limit: keep only the timestamps of requests allowed in the current window
RateLimitPolicy::RateLimitPolicy(std::size_t max_commands, double window_seconds, const Clock& clock) : max_(max_commands), window_(window_seconds), clock_(clock) {}

Decision RateLimitPolicy::evaluate(const CommandRequest& req){
    (void)req;  // rate limiting depends on time, not the command contents
    const double now = clock_.now_seconds();

    // oldest timestamps are at the front of the queue
    // a request exactly window_ seconds old no longer counts
    while (!times_.empty() && now - times_.front() >= window_){
        times_.pop();
    }

    // deny if the window is full (including max_ == 0)
    // denied requests are never added to the queue
    if (times_.size() >= max_){
        return Decision::deny("rate limit: " + std::to_string(max_) + " commands per " + std::to_string(window_) + " s", name());
    }

    // record every request this policy allows, even if a later policy denies it
    times_.push(now);

    return Decision::allow("within rate limit", name());
}

std::size_t RateLimitPolicy::tracked() const noexcept { return times_.size(); }
