//
//  dddmpText.hpp
//  Logic2BDD
//
//  A writer of single-root BDDs in DDDMP text format (version 2.0, variables by name),
//  written from CUDD's public API so that the library does not need the dddmp package.
//  The output can be read by CUDD's dddmp loader and by flamapy-bdd.
//

#ifndef dddmpText_hpp
#define dddmpText_hpp

#include <string>
#include <vector>

#include "cudd.h"

// `names[i]` is the name of the variable with CUDD index i. Every variable of the manager is
// listed in the header (`.orderedvarnames`), in level order, whether it is used or not.
std::string writeDddmpText(DdManager* dd, DdNode* root, const std::vector<std::string>& names,
                           const std::string& ddName);

#endif /* dddmpText_hpp */
