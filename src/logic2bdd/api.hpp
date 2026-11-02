//
//  api.hpp
//  Logic2BDD as a library: build a BDD from variables and expressions given in memory and
//  get it back in DDDMP text format, without files and without terminating the process on
//  errors.
//

#ifndef logic2bdd_api_hpp
#define logic2bdd_api_hpp

#include <string>
#include <vector>

namespace logic2bdd {

struct Options {
    // How the constraints are scheduled: "none" (as given), "minspan", "minimax",
    // "remember" or "smartspan".
    std::string constraintSort    = "none";
    // Dynamic variable reordering while building (sifting, window and symmetric sifting).
    bool        reorder           = true;
    // Simplify the constraints before building (propagate variables fixed to a value).
    bool        simplify          = true;
    // Group the variables of connected constraints before building / while reordering.
    bool        staticComponents  = true;
    bool        dynamicComponents = true;
    // Percentage of growth of the BDD that triggers a reordering.
    double      inflation         = 10;
    // No reordering until the BDD has this many nodes.
    int         minNodes          = 0;
    // Multiplier of CUDD's default cache size.
    double      cacheMultiplier   = 1;
    // Memory limit for CUDD in bytes; 0 lets CUDD choose.
    double      maxMemory         = 0;
    // Print Logic2BDD's progress messages to stdout/stderr.
    bool        verbose           = false;
};

// Builds the BDD of the conjunction of `expressions` (one per line, Logic2BDD syntax) over
// `variables` (initial order: as given) and returns it in DDDMP text format. Every variable
// is kept in the BDD, used or not. Throws L2BError (a std::runtime_error) on invalid input,
// with Logic2BDD's last messages in the description. Calls are serialized: it can be called
// from several threads, but builds run one at a time.
std::string compile(const std::vector<std::string>& variables,
                    const std::string&              expressions,
                    const Options&                  options = Options());

}  // namespace logic2bdd

#endif /* logic2bdd_api_hpp */
