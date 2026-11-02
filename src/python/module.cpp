// Python bindings of the Logic2BDD library (flamapy_cudd._core).
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "api.hpp"
#include "l2bError.hpp"

namespace py = pybind11;

PYBIND11_MODULE(_core, m) {
    m.doc() = "Logic2BDD on CUDD (D. Fernández-Amorós, UNED): BDDs from propositional "
              "constraints, returned in DDDMP text format.";

    py::register_exception<L2BError>(m, "Logic2BDDError", PyExc_ValueError);

    m.def(
        "compile",
        [](const std::vector<std::string>& variables, const std::string& expressions,
           const std::string& constraint_sort, bool reorder, bool simplify,
           bool static_components, bool dynamic_components, double inflation, int min_nodes,
           double cache_multiplier, double max_memory, bool verbose) {
            logic2bdd::Options options;
            options.constraintSort    = constraint_sort;
            options.reorder           = reorder;
            options.simplify          = simplify;
            options.staticComponents  = static_components;
            options.dynamicComponents = dynamic_components;
            options.inflation         = inflation;
            options.minNodes          = min_nodes;
            options.cacheMultiplier   = cache_multiplier;
            options.maxMemory         = max_memory;
            options.verbose           = verbose;
            py::gil_scoped_release release;
            return logic2bdd::compile(variables, expressions, options);
        },
        py::arg("variables"), py::arg("expressions"), py::kw_only(),
        py::arg("constraint_sort") = "none", py::arg("reorder") = true,
        py::arg("simplify") = true, py::arg("static_components") = true,
        py::arg("dynamic_components") = true, py::arg("inflation") = 10.0,
        py::arg("min_nodes") = 0, py::arg("cache_multiplier") = 1.0,
        py::arg("max_memory") = 0.0, py::arg("verbose") = false,
        "Build the BDD of the expressions (one per line) and return it in DDDMP format.");
}
