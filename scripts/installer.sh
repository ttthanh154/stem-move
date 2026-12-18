#!/usr/bin/env bash
# Build from Linux with NSIS 3 and the completed Windows build.
set -euo pipefail
cd "$(dirname "$0")/.."
export LC_ALL=C
shopt -s nullglob nocaseglob
mkdir -p release
libs=(build/windows/*.dll)
for file in build/windows/{Xe-dua-Thong-thai.exe,SDL3.dll,onnxruntime.dll} scripts/move.ico HUONG-DAN.txt; do
    [[ -s "$file" ]] || { echo "Missing $file" >&2; exit 1; }
done

# Keep the install and uninstall lists in sync. Never remove user exports
# or the separate directory containing the saved questions and preferences.
check_path() {
    [[ $1 =~ ^[a-zA-Z0-9./_+@-]+$ ]] || { echo "Unexpected package path: $1" >&2; exit 1; }
}
{
    echo '!macro InstallLibraries'
    for file in "${libs[@]}"; do
        check_path "$file"
        printf '  File "%s"\n' "$file"
    done
    echo '!macroend'
    echo '!macro RemovePayload'
    for file in "${libs[@]}"; do
        printf '  Delete "$INSTDIR\\%s"\n' "${file##*/}"
    done
    while IFS= read -r path; do
        check_path "$path"
        printf '  Delete "$INSTDIR\\%s"\n' "${path//\//\\}"
    done < <(find assets -type f | sort)
    while IFS= read -r path; do
        check_path "$path"
        printf '  RMDir "$INSTDIR\\%s"\n' "${path//\//\\}"
    done < <(find assets -type d | sort -r)
    echo '!macroend'
    cat scripts/installer.nsi
} | LC_ALL=C.UTF-8 makensis -INPUTCHARSET UTF8 -V3 -
