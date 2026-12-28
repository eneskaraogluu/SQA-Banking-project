"""Inventory executable C statements and measure whole decision outcomes."""

import bisect
import collections
import csv
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory


def location(loc):
    return loc.get("expansionLoc", loc)


def begin(node):
    return location(node["range"]["begin"])["offset"]


def end(node):
    loc = location(node["range"]["end"])
    return loc["offset"] + loc["tokLen"]


def children(node):
    return [child for child in node.get("inner", []) if child.get("kind")]


def descendants(node):
    yield node
    for child in children(node):
        yield from descendants(child)


def statements(node):
    kind = node["kind"]
    inner = children(node)
    if kind == "CompoundStmt":
        for child in inner:
            yield from statements(child)
        return
    if kind in {"CaseStmt", "DefaultStmt", "LabelStmt"}:
        yield from statements(inner[-1])
        return
    if kind == "NullStmt" or (kind == "DeclStmt" and not any("init" in c for c in inner)):
        return
    yield node
    if kind == "IfStmt":
        for child in inner[1:]:
            yield from statements(child)
    elif kind in {"WhileStmt", "ForStmt", "SwitchStmt"}:
        yield from statements(inner[-1])


def ast(root, path):
    command = ["clang", "-std=c17", "-D_POSIX_C_SOURCE=200809L", "-Iinclude",
               "-Xclang", "-ast-dump=json", "-fsyntax-only", str(path)]
    return json.loads(subprocess.check_output(command, cwd=root))


def functions(tree):
    for node in children(tree):
        if node["kind"] != "FunctionDecl" or "includedFrom" in node.get("loc", {}):
            continue
        body = next((n for n in children(node) if n["kind"] == "CompoundStmt"), None)
        if body:
            yield node, body


TOKEN = re.compile(rb'''"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|/\*.*?\*/|//[^\n]*|[();:]''', re.S)


def control_span(source, node):
    matches = TOKEN.finditer(source, begin(node))
    head = next(matches)
    assert head[0] == b"("
    left, depth, separators = head.end(), 1, []
    for token in matches:
        value = token[0]
        if value == b"(":
            depth += 1
        elif value == b")":
            depth -= 1
            if depth == 0:
                if node["kind"] == "ForStmt":
                    assert len(separators) == 2
                    return separators[0].end(), separators[1].start()
                return left, token.start()
        elif value == b";" and depth == 1:
            separators.append(token)
    raise ValueError("Unbalanced control expression")


def conditions(source, body):
    for node in descendants(body):
        kind = node["kind"]
        if kind in {"IfStmt", "WhileStmt", "ForStmt"}:
            left, right = control_span(source, node)
            if source[left:right].strip():
                yield left, right, kind
        elif kind == "ConditionalOperator":
            cond = children(node)[0]
            yield begin(cond), end(cond), kind
        elif kind in {"CaseStmt", "DefaultStmt"}:
            left = begin(node)
            yield left, source.index(b":", left), kind


PROBE = br"""
#include <errno.h>

static int sqa_decision_probe(unsigned site, int value) {
  static bool seen[512][3];
  if (!seen[site][value]) {
    int saved_errno = errno;
    FILE *log = fopen(getenv("SQA_DECISIONS_FILE"), "a");
    if (!log)
      abort();
    if (fprintf(log, "%u %d\n", site, value) < 0 || fclose(log))
      abort();
    seen[site][value] = true;
    errno = saved_errno;
  }
  return value;
}

"""


def csv_write(path, headers, rows):
    with path.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.writer(stream)
        writer.writerow(headers)
        writer.writerows(rows)


def run(root, out):
    profile = json.loads((out / "profile.json").read_text())
    mapped = {Path(item["filename"]).name: item["segments"]
              for data in profile["data"] for item in data["files"]}
    rows, sites, edits = [], [], {}
    for path in sorted((root / "src").glob("*.c")):
        source = path.read_bytes()
        lines = [0] + [m.end() for m in re.finditer(b"\n", source)]
        segments = mapped[path.name]
        positions = [(seg[0], seg[1]) for seg in segments]
        edits[path.name] = []
        fns = list(functions(ast(root, path)))
        edits[path.name].append((begin(fns[0][0]), 1, 0, PROBE))
        for fn, body in fns:
            for node in statements(body):
                offset = begin(node)
                line = bisect.bisect_right(lines, offset)
                column = offset - lines[line - 1] + 1
                ix = bisect.bisect_right(positions, (line, column)) - 1
                segment = segments[ix] if ix >= 0 else None
                hits = segment[2] if segment and segment[3] and not segment[5] else None
                rows.append([path.name, fn["name"], line, column, node["kind"],
                             hits if hits is not None else "unmapped",
                             source.splitlines()[line-1].strip().decode()])
            for left, right, kind in conditions(source, body):
                line = bisect.bisect_right(lines, left)
                sites.append((path.name, fn["name"], line, kind,
                              " ".join(source[left:right].decode().split())))
                number = len(sites) - 1
                if kind in {"CaseStmt", "DefaultStmt"}:
                    edits[path.name].append((right + 1, 1, 0,
                                             f" sqa_decision_probe({number}, 2);".encode()))
                else:
                    span = right - left
                    edits[path.name].append((left, 2, -span,
                                             b"sqa_decision_probe(%d, !!(" % number))
                    edits[path.name].append((right, 0, span, b"))"))
    assert len(sites) < 512
    assert len(rows) and len(sites)
    csv_write(out / "statements.csv", ["Module", "Function", "Line", "Column",
                                     "AST kind", "Mapped count", "Source line"], rows)
    with TemporaryDirectory() as scratch:
        work = Path(scratch)
        for d in ("src", "include", "scripts", "tests"):
            shutil.copytree(root / d, work / d)
        shutil.copy2(root / "Makefile", work)
        trace = work / "trace.txt"
        for name, changes in edits.items():
            path = work / "src" / name
            source = path.read_bytes()
            for offset, _, _, replacement in sorted(changes, reverse=True):
                source = source[:offset] + replacement + source[offset:]
            path.write_bytes(source)
        env = {**os.environ, "SQA_DECISIONS_FILE": str(trace)}
        with (out / "decision-suite.log").open("w", encoding="utf-8") as log:
            subprocess.run(["make", "test"], stdout=log, stderr=subprocess.STDOUT,
                           cwd=work, env=env, timeout=120, check=True)
        hits = collections.Counter(tuple(map(int, line.split()))
                                   for line in trace.read_text().splitlines())
    decision_rows = []
    for i, site in enumerate(sites):
        expected = (2,) if site[3] in {"CaseStmt", "DefaultStmt"} else (1, 0)
        for outcome in expected:
            decision_rows.append([*site, {0: "false", 1: "true", 2: "case"}[outcome],
                                  hits[i, outcome]])
    csv_write(out / "decisions.csv", ["Module", "Function", "Line", "AST kind",
                                    "Decision", "Outcome", "Processes observed"],
              decision_rows)
    summary = {
        "statement_sites": len(rows),
        "statement_hits": sum(isinstance(r[5], int) and r[5] > 0 for r in rows),
        "statement_unmapped": sum(r[5] == "unmapped" for r in rows),
        "decision_sites": len(sites),
        "decision_outcomes": len(decision_rows),
        "decision_outcomes_hit": sum(r[-1] > 0 for r in decision_rows),
    }
    rendered = json.dumps(summary, indent=2) + "\n"
    (out / "source-summary.json").write_text(rendered)
    print(rendered, end="")


if __name__ == "__main__":
    run(Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve())
