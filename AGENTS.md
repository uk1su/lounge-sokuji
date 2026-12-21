# Working on Lounge Sokuji / QuickScore

This is a C++17 / Qt6 OBS plugin (`mk8dx-quickscore`, v1.0.x). Start with `README.md` and `docs/HANDOFF.md` (note: some sections in `docs/HANDOFF.md` are historical; keep current v1.0.x dock behavior in mind).

## Architecture & Invariants

- **Active recognition**: `src/ui/main-dock.cpp` -> `src/core/jev-api-reader.cpp` -> TypeSafe Jev 1.14 HTTP API. Legacy LocalReader and Python workers are not the active API path. Do not accidentally restore the GPU startup dependency.
- **Outputs & Discord**: Preserve the existing score line, UTF-8 `score.txt` without a trailing newline, and Discord auto-post behavior (v1.0.9+ keeps auto-post enabled and hides the checkbox from the dock UI).
- **Result detection**: Independent of name recognition. Preserve stable frames, the initial non-result guard, one automatic request per result cycle, and cancellation of late replies.
- **Team completion (single-deficit deduction)**: Single-deficit completion (消去法) IS enabled when missing rows belong to a single deficit team; still never guess or fill across multiple deficit teams. Keep confidence / probability / margin checks. Team sizes and the 82-point total validate a result.
- **Team identity**: A team's first grapheme identifies it; the user's team is the first configured tag, never a hardcoded `ITF`. Preserve NFKC / case / kana identity rules and distinguish voiced kana.
- **Dock review UI & template learning**: v1.0.0+ simplified the dock UI (`MainDock::review()` skips the manual confirmation UI). Never auto-train the CPU template bank from unverified API answers alone.
- **Course recognition**: Total race count is fixed at 12R. `CourseRecognizer::resolveCourseInput()` (`src/core/course-aliases.hpp`) normalizes player aliases to official course names.

## Cross-Agent & Security Rules

- **No unapproved git writes**: Never run `git commit` or `git push` without explicit human approval. Keep edits minimal and do not revert unrelated uncommitted changes.
- **Secrets**: API keys and PATs stay outside Git (`cmake/local-secrets.cmake` is gitignored). Use Windows Credential Manager or process-scoped environment variables. Never print secrets, put them in remote URLs, or commit screenshots, session history, settings, or raw capture reports.
- **Platform boundary (Linux VM vs Windows/macOS)**: Building `mk8dx-quickscore` and running CTest (`tests/`) require Windows (MSVC / Qt6 / obs-deps / C++/WinRT) or macOS (Apple Vision). Do not attempt to compile Windows WinRT/libobs targets on a Linux VM; restrict Linux VM work here to platform-agnostic logic/docs inspection.
- **Testing & OBS DLL deployment**: Mock HTTP tests (`tests/mock-http.hpp`) do not prove live recognition accuracy; real Jev API calls cost money—never run unbounded retry loops. Before replacing an installed OBS DLL, verify OBS is stopped, back up, install, compare SHA-256 hashes, then verify the restart log separately from libobs tests.
- **Docs**: Keep `README.md`, `CHANGELOG.md`, and handoff status accurate when changing the implementation.
