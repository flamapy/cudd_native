# flamapy-cudd

Native BDD construction for [flamapy](https://flamapy.org): **Logic2BDD** by David
Fernández-Amorós (UNED) on his modified version of [CUDD](https://github.com/ivmai/cudd) 3.0,
packaged as a Python extension.

Logic2BDD builds the BDD of a set of propositional constraints clause by clause. It groups
related variables, schedules the constraints and reorders variables dynamically with
range-restricted sifting. It handles feature models that the pure-Python BDD engines cannot.
The BDD comes back in DDDMP text format, which `flamapy-bdd` loads with any `dd` engine.

```python
from flamapy_cudd import compile_bdd

dddmp = compile_bdd(["root", "a", "b"], ["root", "(a -> root)", "(b -> root)", "mux(a, b)"])
```

With `flamapy-bdd`, install the extra (`pip install flamapy-bdd[fast]`). `FmToBDD` then uses
this package automatically.

## Layout

- `vendor/cudd`: CUDD 3.0.0. The first commit has the upstream sources unchanged; the next
  ones apply David Fernández-Amorós's changes.
- `src/logic2bdd`: Logic2BDD, the library API (`api.hpp`) and the generated parser
  (`generated/`; regenerate it with Bison ≥ 3 and flex when the grammar changes).
- `src/python`, `python/flamapy_cudd`: the Python extension.

## Building

```bash
pip install .                         # the Python extension (scikit-build-core + CMake)
cmake -S . -B build && cmake --build build   # the logic2bdd command-line tool
```

Wheels for Linux, macOS, Windows and Pyodide are built with cibuildwheel.

## License

See `LICENSE`. Logic2BDD is © David Fernández-Amorós; CUDD is BSD-3-Clause (University of
Colorado).
