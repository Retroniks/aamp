#!/bin/sh
# Package and install the extension
# Usage: install.sh [code command]
set -eu

if [ "$#" -gt 1 ]; then
	printf 'Usage: %s [code command]\n' "$0" >&2
	exit 1
fi

code_cmd=${1:-code}
if [ "$#" -eq 0 ] && ! command -v code >/dev/null 2>&1; then
	code_cmd=code-oss
fi
if ! command -v "$code_cmd" >/dev/null 2>&1; then
	printf 'Editor command "%s" not found. Pass the editor command as an argument.\n' "$code_cmd" >&2
	exit 1
fi
if ! command -v npx >/dev/null 2>&1; then
	printf 'npx not found. Install Node.js and npm before running this script.\n' >&2
	exit 1
fi

temp_root=$(CDPATH= cd -- "${TMPDIR:-/tmp}" && pwd -P)
temp_dir=$(mktemp -d "$temp_root/vscode-property-file.XXXXXXXX")
vsix="$temp_dir/vscode-property-file.vsix"
trap 'rm -f -- "$vsix"; rmdir -- "$temp_dir"' EXIT
trap 'exit 1' HUP INT TERM

(
	CDPATH= cd -- "$(dirname -- "$0")"
	TMPDIR="$temp_root" npx --yes @vscode/vsce package --allow-missing-repository --skip-license --out "$vsix"
)
"$code_cmd" --install-extension "$vsix" --force

printf '\nDone. Reload VS Code with Developer: Reload Window.\n'
