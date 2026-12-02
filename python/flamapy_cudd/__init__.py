"""Logic2BDD on CUDD: build BDDs from propositional constraints, natively.

Logic2BDD (David Fernández-Amorós, UNED) builds the BDD of a set of constraints clause by
clause with CUDD, grouping related variables, scheduling the constraints and reordering the
variables dynamically. The result is returned in DDDMP text format, which flamapy's BDD plugin
(flamapy-bdd) loads with any dd engine.

Expression syntax, one constraint per expression:

* variables are plain names; `not`, `and`, `or`, `->` (implies), `<->` (iff);
* `xor(a, b, ...)` exactly one, `mux(a, b, ...)` at most one (plain variables only);
* `if c then a else b`; parentheses.

`<->` binds tighter than `and`/`or` and operators must be separated by spaces, so write every
binary operation in parentheses: `(a -> (b or c))`. Words like `and`, `or`, `not`, `xor`,
`mux`, `if`, `then`, `else` cannot be variable names.
"""
from typing import Iterable, Sequence

from flamapy_cudd._core import Logic2BDDError
from flamapy_cudd._core import compile as _compile

__all__ = ["CONSTRAINT_SORTS", "Logic2BDDError", "compile_bdd"]
__version__ = "0.1.1"

CONSTRAINT_SORTS = ("none", "minspan", "minimax", "remember", "smartspan")


def compile_bdd(variables: Sequence[str],
                expressions: Iterable[str],
                *,
                constraint_sort: str = "none",
                reorder: bool = True,
                simplify: bool = True,
                static_components: bool = True,
                dynamic_components: bool = True,
                inflation: float = 10.0,
                min_nodes: int = 0,
                cache_multiplier: float = 1.0,
                max_memory: int = 0,
                verbose: bool = False) -> str:
    """Build the BDD of the conjunction of `expressions` and return it in DDDMP text format.

    Args:
        variables: every variable, in the initial order (the first one on top). Variables
            that no expression mentions are kept as free variables.
        expressions: the constraints, in Logic2BDD syntax (see the module docstring).
        constraint_sort: how constraints are scheduled, one of CONSTRAINT_SORTS.
        reorder: reorder the variables dynamically while building.
        simplify: simplify the constraints before building.
        static_components: group the variables of related constraints before building.
        dynamic_components: reorder each group of related variables separately.
        inflation: growth of the BDD (in %) that triggers a reordering.
        min_nodes: no reordering until the BDD has this many nodes.
        cache_multiplier: multiplier of CUDD's default cache size.
        max_memory: memory limit for CUDD in bytes (0: CUDD's default).
        verbose: print Logic2BDD's progress messages.

    Raises:
        Logic2BDDError (a ValueError): invalid expressions or options; the message includes
            Logic2BDD's explanation.
        MemoryError: CUDD ran out of memory.
    """
    if constraint_sort not in CONSTRAINT_SORTS:
        raise ValueError(f"Unknown constraint_sort {constraint_sort!r}. "
                         f"Use one of {CONSTRAINT_SORTS}.")
    variables = list(variables)
    if len(set(variables)) != len(variables):
        raise ValueError("Variable names must be unique.")
    lines = []
    for expression in expressions:
        text = expression.strip()
        if not text or "\n" in text or "\r" in text:
            raise ValueError(f"Invalid expression {expression!r}: expressions must be "
                             "non-empty and fit in one line.")
        lines.append(text)
    text = "".join(f"{line}\n" for line in lines)
    return _compile(variables, text, constraint_sort=constraint_sort, reorder=reorder,
                    simplify=simplify, static_components=static_components,
                    dynamic_components=dynamic_components, inflation=inflation,
                    min_nodes=min_nodes, cache_multiplier=cache_multiplier,
                    max_memory=float(max_memory), verbose=verbose)
