#!/usr/bin/env python3
"""Compare two Graphify code graphs without relying on path-derived node ids."""

from __future__ import annotations

import argparse
import collections
import hashlib
import json
from pathlib import Path
from typing import Any


def load_graph(path: Path) -> dict[str, Any]:
    with path.open("r", encoding="utf-8") as handle:
        return json.load(handle)


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for block in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def write_text_lf(path: Path, text: str) -> None:
    with path.open("w", encoding="utf-8", newline="\n") as handle:
        handle.write(text)


def normalized_label(node: dict[str, Any]) -> str:
    label = str(node.get("norm_label") or node.get("label") or "")
    if label.endswith("()"):
        label = label[:-2]
    label = label.lstrip(".")
    for prefix in ("pharaoh_", "restore_"):
        if label.startswith(prefix):
            label = label[len(prefix) :]
            break
    return label


def callable_index(
    graph: dict[str, Any], source_prefix: str
) -> tuple[dict[str, list[dict[str, Any]]], dict[str, str]]:
    by_label: dict[str, list[dict[str, Any]]] = collections.defaultdict(list)
    id_to_label: dict[str, str] = {}
    for node in graph.get("nodes", []):
        source = str(node.get("source_file") or "")
        if not source.startswith(source_prefix):
            continue
        if not node.get("_callable") or node.get("_callable_class"):
            continue
        label = normalized_label(node)
        if not label:
            continue
        by_label[label].append(node)
        id_to_label[str(node["id"])] = label
    return dict(by_label), id_to_label


def call_edges(
    graph: dict[str, Any], id_to_label: dict[str, str]
) -> set[tuple[str, str]]:
    result: set[tuple[str, str]] = set()
    for edge in graph.get("links", graph.get("edges", [])):
        if edge.get("relation") not in {"calls", "indirect_call"}:
            continue
        source = id_to_label.get(str(edge.get("source")))
        target = id_to_label.get(str(edge.get("target")))
        if source and target:
            result.add((source, target))
    return result


def file_counts(
    labels: set[str], index: dict[str, list[dict[str, Any]]]
) -> list[dict[str, Any]]:
    counts: collections.Counter[str] = collections.Counter()
    examples: dict[str, list[str]] = collections.defaultdict(list)
    for label in sorted(labels):
        for node in index[label]:
            source = str(node.get("source_file") or "<unknown>")
            counts[source] += 1
            if len(examples[source]) < 12:
                examples[source].append(label)
    return [
        {"source_file": source, "callables": count, "examples": examples[source]}
        for source, count in counts.most_common()
    ]


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("upstream_graph", type=Path)
    parser.add_argument("clean_graph", type=Path)
    parser.add_argument("--upstream-prefix", default="src/game/")
    parser.add_argument("--clean-prefix", default="game/")
    parser.add_argument("--upstream-commit", required=True)
    parser.add_argument("--clean-commit", required=True)
    parser.add_argument("--json", dest="json_path", type=Path, required=True)
    parser.add_argument("--markdown", dest="markdown_path", type=Path, required=True)
    args = parser.parse_args()

    upstream = load_graph(args.upstream_graph)
    clean = load_graph(args.clean_graph)
    upstream_index, upstream_ids = callable_index(upstream, args.upstream_prefix)
    clean_index, clean_ids = callable_index(clean, args.clean_prefix)

    upstream_labels = set(upstream_index)
    clean_labels = set(clean_index)
    shared = upstream_labels & clean_labels
    only_upstream = upstream_labels - clean_labels
    only_clean = clean_labels - upstream_labels
    upstream_calls = call_edges(upstream, upstream_ids)
    clean_calls = call_edges(clean, clean_ids)
    comparable_upstream_calls = {
        edge for edge in upstream_calls if edge[0] in shared and edge[1] in shared
    }
    comparable_clean_calls = {
        edge for edge in clean_calls if edge[0] in shared and edge[1] in shared
    }

    result = {
        "schema": 1,
        "warning": (
            "Name normalization is a navigation aid, not equivalence proof. "
            "Renamed, split, inlined, callback and indirect functions require native evidence."
        ),
        "inputs": {
            "upstream": {
                "commit": args.upstream_commit,
                "graph_sha256": sha256(args.upstream_graph),
                "nodes": len(upstream.get("nodes", [])),
                "edges": len(upstream.get("links", upstream.get("edges", []))),
                "source_prefix": args.upstream_prefix,
            },
            "clean": {
                "commit": args.clean_commit,
                "graph_sha256": sha256(args.clean_graph),
                "nodes": len(clean.get("nodes", [])),
                "edges": len(clean.get("links", clean.get("edges", []))),
                "source_prefix": args.clean_prefix,
            },
        },
        "callables": {
            "upstream_labels": len(upstream_labels),
            "clean_labels": len(clean_labels),
            "shared_normalized_labels": len(shared),
            "only_upstream_labels": len(only_upstream),
            "only_clean_labels": len(only_clean),
            "only_upstream_by_file": file_counts(only_upstream, upstream_index),
        },
        "calls_between_shared_labels": {
            "upstream": len(comparable_upstream_calls),
            "clean": len(comparable_clean_calls),
            "shared": len(comparable_upstream_calls & comparable_clean_calls),
            "only_upstream": sorted(comparable_upstream_calls - comparable_clean_calls),
            "only_clean": sorted(comparable_clean_calls - comparable_upstream_calls),
        },
    }
    args.json_path.parent.mkdir(parents=True, exist_ok=True)
    write_text_lf(args.json_path, json.dumps(result, indent=2) + "\n")

    top_files = result["callables"]["only_upstream_by_file"][:25]
    lines = [
        "# Tutankhamun / clean Graphify comparison",
        "",
        f"- Upstream commit: `{args.upstream_commit}`",
        f"- Clean commit: `{args.clean_commit}` (dirty worktree graph)",
        f"- Upstream focused graph: {result['inputs']['upstream']['nodes']} nodes, "
        f"{result['inputs']['upstream']['edges']} edges",
        f"- Clean focused graph: {result['inputs']['clean']['nodes']} nodes, "
        f"{result['inputs']['clean']['edges']} edges",
        f"- Normalized callable labels: {len(upstream_labels)} upstream, "
        f"{len(clean_labels)} clean, {len(shared)} shared",
        "",
        "The low name overlap is expected: clean deliberately renames native owners, "
        "splits large routines and contains generated/native-address units. Treat the "
        "lists below as discovery leads, not missing-function proof.",
        "",
        "## Largest upstream-only name groups",
        "",
        "| Callables | Upstream file | Examples |",
        "|---:|---|---|",
    ]
    for entry in top_files:
        examples = ", ".join(f"`{name}`" for name in entry["examples"][:5])
        lines.append(
            f"| {entry['callables']} | `{entry['source_file']}` | {examples} |"
        )
    lines.extend(
        [
            "",
            "## Shared-name call edges",
            "",
            f"- Upstream comparable edges: {len(comparable_upstream_calls)}",
            f"- Clean comparable edges: {len(comparable_clean_calls)}",
            f"- Exact shared edges: {len(comparable_upstream_calls & comparable_clean_calls)}",
            "",
            "Complete machine-readable candidates and graph hashes are in the paired JSON file.",
        ]
    )
    write_text_lf(args.markdown_path, "\n".join(lines) + "\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
