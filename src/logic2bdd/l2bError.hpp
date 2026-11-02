//
//  l2bError.hpp
//  Logic2BDD
//
//  Errors are reported with exceptions instead of exit(), so that Logic2BDD can run inside
//  another process (e.g. as a Python extension). The message printed just before the error
//  (to std::cout or std::cerr) explains it; the library API attaches that output to the
//  exception it reports.
//

#ifndef l2bError_hpp
#define l2bError_hpp

#include <stdexcept>
#include <string>

class L2BError : public std::runtime_error {
public:
    explicit L2BError(const std::string& what) : std::runtime_error(what) {}
};

// The constraints are contradictory (found while simplifying them): the BDD is false.
class L2BUnsatisfiable : public L2BError {
public:
    explicit L2BUnsatisfiable(const std::string& what) : L2BError(what) {}
};

[[noreturn]] inline void l2bFail(const char* file, int line) {
    std::string name(file);
    std::string::size_type slash = name.find_last_of("/\\");
    if (slash != std::string::npos)
        name = name.substr(slash + 1);
    throw L2BError("Logic2BDD error (" + name + ":" + std::to_string(line) + ")");
}

#define L2B_FAIL() l2bFail(__FILE__, __LINE__)

#endif /* l2bError_hpp */
