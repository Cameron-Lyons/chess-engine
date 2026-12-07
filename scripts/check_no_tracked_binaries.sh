#!/usr/bin/env bash
# Fail if git tracks ELF or Mach-O binaries.
# Prebuilt engine/test binaries belong in bazel-bin/, not the repo.
# See README "Notes": use Bazel outputs rather than prebuilt binaries.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

if ! command -v git >/dev/null 2>&1; then
    echo "missing required command: git" >&2
    exit 1
fi

if ! command -v file >/dev/null 2>&1; then
    echo "missing required command: file" >&2
    exit 1
fi

offenders=()
while IFS= read -r -d '' path; do
    [[ -z "$path" || ! -e "$path" ]] && continue
    desc="$(file -b "$path" 2>/dev/null || true)"
    if [[ "$desc" == ELF*executable* ||
        "$desc" == ELF*'shared object'* ||
        "$desc" == 'Mach-O '* ]]; then
        offenders+=("$path ($desc)")
    fi
done < <(git ls-files -z)

if [[ "${#offenders[@]}" -eq 0 ]]; then
    echo "No tracked ELF/Mach-O binaries."
    exit 0
fi

echo "Tracked prebuilt binaries detected (${#offenders[@]}):" >&2
for offender in "${offenders[@]}"; do
    echo "  - $offender" >&2
done
cat >&2 <<'EOF'

Fix: remove them from git (git rm --cached <path>), keep using Bazel outputs
(bazel run //:engine_uci, ./bazel-bin/...), and rely on .gitignore entries for
/bin/ and ad-hoc root test_* / debug_* binaries.
EOF
exit 1
