//
//  api.cpp
//  Logic2BDD as a library (see api.hpp).
//

#include "api.hpp"

#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <sstream>

#include "Transform.hpp"
#include "VariableTable.hpp"
#include "dddmpText.hpp"
#include "l2bError.hpp"
#include "synExp.hpp"

// Global state of simplify.cpp.
extern std::map<std::string, std::set<int>> reverseIndex;
extern int numChanges;

namespace logic2bdd {

namespace {

std::mutex buildMutex;

// Sends a stream to another buffer while alive.
class Redirect {
public:
    Redirect(std::ostream& stream, std::streambuf* target)
        : stream_(stream), saved_(stream.rdbuf(target)) {}
    ~Redirect() { stream_.rdbuf(saved_); }
private:
    std::ostream&   stream_;
    std::streambuf* saved_;
};

// The last non-empty lines of the captured output, which explain an error.
std::string lastLines(const std::string& text, size_t count) {
    std::vector<std::string> lines;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line))
        if (line.find_first_not_of(" \t\r") != std::string::npos)
            lines.push_back(line);
    std::string result;
    size_t first = lines.size() > count ? lines.size() - count : 0;
    for (size_t i = first; i < lines.size(); i++)
        result += (i > first ? "\n" : "") + lines[i];
    return result;
}

// The constant false function over `variables`, in DDDMP format.
std::string falseBDD(const std::vector<std::string>& variables) {
    DdManager* dd = Cudd_Init(0, 0, CUDD_UNIQUE_SLOTS, CUDD_CACHE_SLOTS, 64UL << 20);
    if (dd == nullptr)
        throw std::bad_alloc();
    for (size_t i = 0; i < variables.size(); i++)
        Cudd_bddNewVar(dd);
    std::string result;
    try {
        result = writeDddmpText(dd, Cudd_ReadLogicZero(dd), variables, "logic2bdd");
    }
    catch (...) {
        Cudd_Quit(dd);
        throw;
    }
    Cudd_Quit(dd);
    return result;
}

void resetGlobalState() {
    VariableTable::reset();
    synExp::resetCounters();
    reverseIndex.clear();
    numChanges = 0;
}

}  // namespace

std::string compile(const std::vector<std::string>& variables,
                    const std::string&              expressions,
                    const Options&                  options) {
    std::lock_guard<std::mutex> lock(buildMutex);
    std::ostringstream captured;
    std::streambuf* target = options.verbose ? nullptr : captured.rdbuf();
    std::unique_ptr<Redirect> out, err;
    if (target != nullptr) {
        out.reset(new Redirect(std::cout, target));
        err.reset(new Redirect(std::cerr, target));
    }
    resetGlobalState();
    try {
        Transform transform;
        transform.writeFiles         = false;
        transform.verbose            = options.verbose;
        transform.raw                = true;
        transform.simplify           = options.simplify;
        transform.static_components  = options.staticComponents;
        transform.dynamic_components = options.dynamicComponents;
        transform.reorder            = options.reorder;
        transform.constReorder       = options.constraintSort;
        transform.inflation          = options.inflation;
        transform.minNodes           = options.minNodes;
        transform.cacheMultiplier    = options.cacheMultiplier;
        transform.maxMemory          = options.maxMemory;
        if (options.reorder)  // The default methods of the command-line tool
            transform.reorderMethod = {"CUDD_REORDER_SIFT", "CUDD_REORDER_WINDOW4_CONV",
                                       "CUDD_REORDER_SYMM_SIFT"};
        transform.setVariables(variables);
        transform.readExpString(expressions);
        transform.treatVarsAndConstraints();
        std::string result = transform.buildBDDToString();
        resetGlobalState();
        return result;
    }
    catch (const L2BUnsatisfiable&) {
        // Simplification proved the constraints contradictory.
        resetGlobalState();
        return falseBDD(variables);
    }
    catch (const std::bad_alloc&) {
        resetGlobalState();
        throw;
    }
    catch (const std::exception& e) {
        resetGlobalState();
        std::string context = options.verbose ? "" : lastLines(captured.str(), 5);
        std::string message = e.what();
        if (!context.empty())
            message += "\n" + context;
        throw L2BError(message);
    }
}

}  // namespace logic2bdd
