"""A minimal reader of single-root text DDDMP files, to check compiled BDDs in the tests."""
from dataclasses import dataclass
from typing import Mapping


@dataclass
class DddmpBDD:
    ordered: list[str]                     # all variables, top level first
    nodes: dict[int, tuple[str, int, int]]  # id -> (variable, then id, else id)
    root: int

    def evaluate(self, assignment: Mapping[str, bool]) -> bool:
        edge = self.root
        negated = False
        while True:
            negated ^= edge < 0
            node = self.nodes[abs(edge)]
            if node[0] == "T":
                return not negated
            var, then_id, else_id = node
            edge = then_id if assignment[var] else else_id

    def count(self) -> int:
        """Number of satisfying assignments over all the variables."""
        n_vars = len(self.ordered)
        level = {var: i for i, var in enumerate(self.ordered)}
        memo: dict[int, int] = {}

        def models(node_id: int) -> tuple[int, int]:  # (models below its level, its level)
            node = self.nodes[node_id]
            if node[0] == "T":
                return 1, n_vars
            if node_id not in memo:
                var, then_id, else_id = node
                total = 0
                for child in (then_id, else_id):
                    count, child_level = models(abs(child))
                    count *= 2 ** (child_level - level[var] - 1)
                    if child < 0:
                        count = 2 ** (n_vars - level[var] - 1) - count
                    total += count
                memo[node_id] = total
            return memo[node_id], level[node[0]]

        count, root_level = models(abs(self.root))
        count *= 2 ** root_level
        return 2 ** n_vars - count if self.root < 0 else count


def parse(text: str) -> DddmpBDD:
    header: dict[str, list[str]] = {}
    nodes: dict[int, tuple[str, int, int]] = {}
    lines = iter(text.splitlines())
    for line in lines:
        fields = line.split()
        if fields[0] == ".nodes":
            break
        header[fields[0]] = fields[1:]
    for line in lines:
        fields = line.split()
        if fields[0] == ".end":
            break
        nodes[int(fields[0])] = (fields[1], int(fields[3]), int(fields[4]))
    return DddmpBDD(header[".orderedvarnames"], nodes, int(header[".rootids"][0]))
