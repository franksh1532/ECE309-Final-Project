// src/tools/workspace.cpp — YOU IMPLEMENT (spec §4.4).
//
// Workspace::resolve: a purely lexical check, steps 1–6 of the spec.
// Do not touch the filesystem here (no exists(), canonical(), ...).
// The constructor, root() and check_symlinks() are provided in
// workspace_provided.cpp.

#include "tools/workspace.h"

#include <string>

namespace fs = std::filesystem;


bool Workspace::resolve(std::string_view user_path, fs::path* out, std::string* reason) const
{
    // reject an empty path
    if (user_path.empty()){
        *reason = "empty path";
        return false;
    }


    // reject embedded null characters
    if (user_path.find('\0') != std::string_view::npos){
        *reason = "path contains null character";
        return false;
    }


    fs::path p{std::string(user_path)};


    // paths must be relative to the workspace
    if (p.is_absolute() || p.has_root_path()){
        *reason = "absolute paths are not allowed";
        return false;
    }


    // remove ".", duplicate separators, and collapsible ".." components
    fs::path normalized = p.lexically_normal();


    // a leading ".." means the normalized path escapes the workspace
    if (normalized.begin() != normalized.end() && *normalized.begin() == fs::path("..")){
        *reason = "path escapes the workspace";
        return false;
    }


    // "." refers to the workspace root itself
    if (normalized == fs::path(".")){
        *out = root();
    }
    else{
        *out = root() / normalized;
    }


    reason->clear();
    
    return true;
}