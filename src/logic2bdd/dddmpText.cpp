//
//  dddmpText.cpp
//  Logic2BDD (see dddmpText.hpp)
//
//  DDDMP text layout written here:
//
//      .ver DDDMP-2.0          .mode A          .varinfo 3      .dd <name>
//      .nnodes N  .nvars V  .nsuppvars S
//      .suppvarnames <support variables, by CUDD index>
//      .orderedvarnames <all variables, by level>
//      .ids <CUDD index of each support variable>
//      .permids <level of each support variable>
//      .nroots 1  .rootids <root id, negative if complemented>
//      .nodes
//      <id> <variable name> <level> <then id> <else id, negative if complemented>
//      ...
//      .end
//
//  Node 1 is the constant (written as `1 T 1 0 0`); every node comes after its children.
//  As in CUDD, only else edges and the root can be complemented.
//

#include "dddmpText.hpp"

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <utility>

std::string writeDddmpText(DdManager* dd, DdNode* root, const std::vector<std::string>& names,
                           const std::string& ddName) {
    const int nVars = Cudd_ReadSize(dd);
    if ((int)names.size() < nVars)
        throw std::invalid_argument("writeDddmpText: a name is needed for every variable");

    // Number the nodes children first with an explicit stack (BDDs can be deep).
    std::unordered_map<DdNode*, long> ids;
    std::vector<DdNode*> nodes;  // regular nodes in output order
    std::vector<bool> inSupport(nVars, false);
    std::vector<std::pair<DdNode*, bool>> stack;  // (regular node, children done)
    stack.emplace_back(Cudd_Regular(root), false);
    while (!stack.empty()) {
        DdNode* node = stack.back().first;
        bool childrenDone = stack.back().second;
        stack.pop_back();
        if (ids.count(node))
            continue;
        if (Cudd_IsConstant(node)) {
            ids[node] = 0;  // numbered below
            nodes.push_back(node);
            continue;
        }
        if (childrenDone) {
            ids[node] = 0;
            nodes.push_back(node);
            inSupport[Cudd_NodeReadIndex(node)] = true;
            continue;
        }
        stack.emplace_back(node, true);
        DdNode* elseChild = Cudd_Regular(Cudd_E(node));
        DdNode* thenChild = Cudd_Regular(Cudd_T(node));
        if (!ids.count(elseChild)) stack.emplace_back(elseChild, false);
        if (!ids.count(thenChild)) stack.emplace_back(thenChild, false);
    }
    // The constant node first, then the internal nodes in post-order.
    std::stable_partition(nodes.begin(), nodes.end(),
                          [](DdNode* n) { return Cudd_IsConstant(n) != 0; });
    long next = 1;
    for (DdNode* node : nodes)
        ids[node] = next++;

    auto ref = [&ids](DdNode* edge) -> long {
        long id = ids.at(Cudd_Regular(edge));
        return Cudd_IsComplement(edge) ? -id : id;
    };

    std::vector<int> support;
    for (int index = 0; index < nVars; index++)
        if (inSupport[index])
            support.push_back(index);

    std::ostringstream out;
    out << ".ver DDDMP-2.0\n.mode A\n.varinfo 3\n.dd " << ddName << "\n";
    out << ".nnodes " << nodes.size() << "\n.nvars " << nVars << "\n";
    out << ".nsuppvars " << support.size() << "\n.suppvarnames";
    for (int index : support) out << " " << names[index];
    out << "\n.orderedvarnames";
    for (int level = 0; level < nVars; level++)
        out << " " << names[Cudd_ReadInvPerm(dd, level)];
    out << "\n.ids";
    for (int index : support) out << " " << index;
    out << "\n.permids";
    for (int index : support) out << " " << Cudd_ReadPerm(dd, index);
    out << "\n.nroots 1\n.rootids " << ref(root) << "\n.nodes\n";
    for (DdNode* node : nodes) {
        if (Cudd_IsConstant(node)) {
            out << ids[node] << " T 1 0 0\n";
            continue;
        }
        int index = Cudd_NodeReadIndex(node);
        out << ids[node] << " " << names[index] << " " << Cudd_ReadPerm(dd, index) << " "
            << ref(Cudd_T(node)) << " " << ref(Cudd_E(node)) << "\n";
    }
    out << ".end\n";
    return out.str();
}
