"""Smoke test without pytest, for targets where pytest is awkward to install (Pyodide).

Builds the BDD of a small feature model and checks it against brute force.
Run it as a script: `python tests/smoke.py`.
"""
import itertools

from flamapy_cudd import compile_bdd

from dddmp_eval import parse

VARIABLES = ["root", "a", "b", "c", "d"]
EXPRESSIONS = ["root", "(a -> root)", "(b -> root)", "(c -> root)", "(d -> root)",
               "(root -> a)", "xor(b, c)", "(d -> b)"]


def expected(v: dict) -> bool:
    return (v["root"] and v["a"] and v["b"] != v["c"] and (not v["d"] or v["b"]))


def main() -> None:
    bdd = parse(compile_bdd(VARIABLES, EXPRESSIONS))
    for bits in itertools.product([False, True], repeat=len(VARIABLES)):
        assignment = dict(zip(VARIABLES, bits))
        assert bdd.evaluate(assignment) == expected(assignment), assignment
    assert bdd.count() == 3, bdd.count()
    print("flamapy_cudd smoke test passed")


if __name__ == "__main__":
    main()
