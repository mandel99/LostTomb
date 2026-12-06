# Active reconstruction

- The active C reconstruction is this repository root: `game/` (C sources and
  headers), `tools/` (REA/Unicorn tooling), `evidence/` and `function-map.csv`.
  The former generated tree `restore/` was removed; its history stays in Git.
  Preserve the other projects (`PharaohRewrite/`, `restore-v7/`, `analysis/`)
  and do not include them in reconstruction commits.
- Reconstruct behavior from the pinned original executable and REA evidence.
  Compilation and finite tests do not establish complete gameplay equivalence.
- The original and restored host games may be launched for focused diagnostics,
  screenshots and visual comparison. Do not use computer-control automation;
  interact only through normal process launch and diagnostic hooks.
- Keep the original CD-music fallback as commented source. Startup must not
  require a CD or external music from a CD.

# Git checkpoints

- The user requests ongoing GitHub pushes. After each verified reconstruction
  checkpoint, create a focused commit and push the current branch to the
  configured GitHub remote.
- Use the existing `main` branch in `mandel99/LostTomb`. Do not create another
  branch for these checkpoints. Preserve the existing local remote in the
  separate `PharaohRewrite` repository.
- If the destination is not configured, request the repository URL. Do not pick
  a different repository merely because it has a related name.
- Never force-push or rewrite published history without explicit authorization.
- Keep original binaries/assets, raw extraction inputs, build outputs, downloaded
  tools, credentials and unrelated projects out of commits.
- Preserve exact source and evidence bytes, including line endings. The
  verification records bind SHA-256 hashes; retain the `.gitattributes` policy.

# Token-efficient workflow

- Use compact, explicit briefs for new subagents (`fork_turns="none"`), not
  full conversation forks. Avoid overlapping author/reviewer work.
- Translate connected batches of approximately100 functions. During writing,
  use shared strict compilation and only necessary ABI checks; defer detailed
  native replay to the batch milestone. Do not create per-function frameworks.
- Reuse existing correct C and evidence, including inactive source. Read only
  relevant excerpts and keep handoffs, progress reports and tool output short.
- Check `CMakeLists.txt` and symbol ownership before adding a canonical
  wrapper; a missing wrapper does not prove that its symbol is absent.
- A full register result requires its live inputs. If a child writes only AL
  or AX, forward the caller's actual EAX instead of using a zeroed ABI frame.
- Establish the logical result width from native consumers before exposing
  full EAX. Prove any discarded bits and record unresolved indirect coverage;
  unobserved flags or stack garbage should not become invented C API inputs.
- Macro-generated QUERY/METHOD entrypoints may already contain complete C. Read
  their shared algorithm before replacing or renaming a runtime owner.
- Reuse saved REA evidence for an unchanged pinned executable. Keep complete
  records in files; return only the needed excerpt or compact result to context.
- Check the result type before summarizing it: report string/array lengths,
  and bound object-key lists. Never enumerate a decompiled string's keys.
- Generated DAT pointer units and native load/store widths are separate facts.
  Reuse cached REA type observations; qualify unavailable/undefined types,
  signedness and overlay aliases against the native instructions. Do not replace
  every global with a DWORD or assume its pointer unit from one load width.
- Give each function one author. Do not start a second review agent or another
  round of discovery for a completed handoff without a concrete unresolved issue.
- Integrate completed handoffs before commissioning more analysis. Agent briefs
  and final handoffs should contain paths, counts, contracts and blockers; keep
  full evidence in files and do not paste complete manifests into tool output.
- Default to small structured tool summaries (about 1000 output tokens). Read
  function bodies only when needed for an edit or a specific unresolved contract.
- Prefer the root plus one implementation agent for routine batches. Additional
  agents need separate substantial work; idle agents and completed packets do
  not justify rediscovery, duplicate reviews or frequent status polling.
- At the approximately100-entry cohort milestone, perform the joint native/C
  comparison before expanding the cohort. Include compiled-only definitions
  in the verification plan; a successful build is not behavior equivalence.
  Batch build fixes, keep reports brief and do not rebuild or recheck an
  unchanged successful checkpoint.

# Batch workflow

- Work in one agent by default. Use a subagent only for a separate substantial
  task that cannot be handled by the active agent without blocking.
- Start every batch with `tools/migration_workflow.ps1 discover`, then use
  `plan` only for the selected source. Do not dump the binding inventory or the
  complete function map into context.
- Never print a complete large C file. Locate functions with `rg -n`, then read
  only the required body and directly used helpers in bounded excerpts.
- Keep ordinary tool output below roughly 2,500 tokens. Report counts, hashes
  and failures; store full manifests in files rather than displaying them.
- Reuse confirmed C before invoking REA or Ghidra. Reverse engineer only a
  function for which project-wide search found no relevant native C owner.
- Migrate connected groups of 20-30 functions. Compile once after the complete
  group. Do not repeat behavior tests for unchanged, previously confirmed C.
- Run `tools/migration_workflow.ps1 verify` after the build. Do not repeat
  equivalent ad-hoc map, SHA, CMake and source-policy scans.
- Keep progress messages and handoffs compact: changed paths, function count,
  build result, library hash and blockers only.
