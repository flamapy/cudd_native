import itertools
import sys
import threading

import pytest

from flamapy_cudd import CONSTRAINT_SORTS, Logic2BDDError, compile_bdd

from dddmp_eval import parse


def _check(variables, expressions, predicate, **options):
    """The compiled BDD must agree with `predicate` on every assignment."""
    bdd = parse(compile_bdd(variables, expressions, **options))
    assert sorted(bdd.ordered) == sorted(variables)
    expected = 0
    for values in itertools.product([False, True], repeat=len(variables)):
        assignment = dict(zip(variables, values))
        assert bdd.evaluate(assignment) == predicate(assignment), assignment
        expected += predicate(assignment)
    assert bdd.count() == expected
    return bdd


def test_operators():
    _check(["a", "b", "c"],
           ["(a -> (b or c))", "((not b) <-> c)", "(if a then b else c)"],
           lambda v: ((not v["a"]) or v["b"] or v["c"]) and ((not v["b"]) == v["c"])
           and (v["b"] if v["a"] else v["c"]))


def test_xor_is_exactly_one_and_mux_at_most_one():
    _check(["a", "b", "c"], ["xor(a, b, c)"], lambda v: sum(v.values()) == 1)
    _check(["a", "b", "c"], ["mux(a, b, c)"], lambda v: sum(v.values()) <= 1)


@pytest.mark.parametrize("simplify", [True, False])
@pytest.mark.parametrize("operator, allowed", [("xor", {1}), ("mux", {0, 1})])
def test_groups_with_fixed_members(operator, allowed, simplify):
    """Including the contradictions: they crashed (0.1.1), and a xor with no member was true."""
    variables = ["a", "b", "c", "d"]
    for size in (2, 3, 4):
        group = variables[:size]
        for fixed in itertools.product([None, False, True], repeat=size):
            literals = {name: value for name, value in zip(group, fixed) if value is not None}
            _check(variables,
                   [f"{operator}({', '.join(group)})",
                    *(name if value else f"(not {name})" for name, value in literals.items())],
                   lambda v: sum(v[name] for name in group) in allowed
                   and all(v[name] == value for name, value in literals.items()),
                   simplify=simplify)


def test_feature_model_group():
    variables = ["root", "a", "b", "c", "d"]
    expressions = ["root", "(a -> root)", "(b -> root)", "(c -> root)", "mux(a, b, c)",
                   "(d -> a)"]
    _check(variables, expressions,
           lambda v: v["root"] and sum([v["a"], v["b"], v["c"]]) <= 1
           and (not v["d"] or v["a"]))


def test_unused_variables_are_kept():
    bdd = _check(["x", "unused", "y"], ["(x or y)"], lambda v: v["x"] or v["y"])
    assert "unused" in bdd.ordered


def test_constant_results():
    assert parse(compile_bdd(["a", "b"], [])).count() == 4
    # Contradictions found while simplifying, while building, and with no simplification.
    for expressions, simplify in [(["a", "(not a)"], True), (["xor(a, b)", "(a and b)"], True),
                                  (["a", "b", "(not (a and b))"], True),
                                  (["a", "(not a)"], False)]:
        bdd = parse(compile_bdd(["a", "b"], expressions, simplify=simplify))
        assert bdd.count() == 0
        assert sorted(bdd.ordered) == ["a", "b"]


@pytest.mark.parametrize("sort", CONSTRAINT_SORTS)
@pytest.mark.parametrize("reorder", [True, False])
def test_options_do_not_change_the_function(sort, reorder):
    variables = [f"v{i}" for i in range(8)]
    expressions = ["(v0 -> v1)", "((v2 and v3) -> v7)", "xor(v4, v5, v6)", "(v1 or v6)",
                   "(v7 <-> (not v0))"]

    def predicate(v):
        return ((not v["v0"]) or v["v1"]) and ((not (v["v2"] and v["v3"])) or v["v7"]) \
            and sum([v["v4"], v["v5"], v["v6"]]) == 1 and (v["v1"] or v["v6"]) \
            and (v["v7"] == (not v["v0"]))

    _check(variables, expressions, predicate, constraint_sort=sort, reorder=reorder)
    _check(variables, expressions, predicate, constraint_sort=sort, reorder=reorder,
           simplify=False, static_components=False, dynamic_components=False)


def test_repeated_calls_do_not_share_state():
    first = compile_bdd(["a", "b", "c"], ["(a -> b)", "c"])
    other = compile_bdd(["p", "q"], ["(p or q)", "(not p)"])
    assert compile_bdd(["a", "b", "c"], ["(a -> b)", "c"]) == first
    assert parse(other).count() == 1


def test_syntax_error_raises_and_process_survives():
    with pytest.raises(Logic2BDDError) as error:
        compile_bdd(["a", "b"], ["(a -> )"])
    assert isinstance(error.value, ValueError)
    assert parse(compile_bdd(["a"], ["a"])).count() == 1


def test_undeclared_variable_raises():
    with pytest.raises(Logic2BDDError):
        compile_bdd(["a"], ["(a or b)"])


def test_invalid_arguments():
    with pytest.raises(ValueError):
        compile_bdd(["a", "a"], ["a"])
    with pytest.raises(ValueError):
        compile_bdd(["a"], ["a\nb"])
    with pytest.raises(ValueError):
        compile_bdd(["a"], ["a"], constraint_sort="unknown")


@pytest.mark.skipif(sys.platform == "emscripten", reason="no threads in Pyodide")
def test_threads():
    variables = [f"v{i}" for i in range(12)]
    expressions = [f"(v{i} -> v{i + 1})" for i in range(11)]
    expected = compile_bdd(variables, expressions)
    results = []

    def work():
        results.append(compile_bdd(variables, expressions))

    threads = [threading.Thread(target=work) for _ in range(4)]
    for thread in threads:
        thread.start()
    for thread in threads:
        thread.join()
    assert results == [expected] * 4
