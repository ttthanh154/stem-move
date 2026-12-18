#!/usr/bin/env bash
# Run after building Windows x64 and portable Linux x64.
set -euo pipefail
cd "$(dirname "$0")/.."
export LC_ALL=C
shopt -s nullglob nocaseglob
win=Giai-do-Tri-luc-Windows-x64
linux=Giai-do-Tri-luc-Linux-x64
source_zip=Giai-do-Tri-luc-Source.zip
packages=("$win.zip" "$linux.tar.gz" "$source_zip")
src=(src assets vendor scripts docs tests .gitignore HUONG-DAN.txt README.md Makefile)
dlls=(build/windows/*.dll)
libs=(build/portable/*.so build/portable/*.so.*)
onnx=(build/portable/libonnxruntime.so*)
for file in build/windows/{Giai-do-Tri-luc.exe,SDL3.dll,onnxruntime.dll} \
            build/portable/{Giai-do-Tri-luc,libSDL3.so.0} "${onnx[0]:-build/portable/libonnxruntime.so*}"; do
    [[ -s "$file" ]] || { echo "Missing $file" >&2; exit 1; }
done
for path in "${src[@]}"; do
    [[ -e "$path" ]] || { echo "Missing $path" >&2; exit 1; }
done
mkdir -p release
stage=$(mktemp -d "${TMPDIR:-/tmp}/stem-move-pack.XXXXXXXX")
trap 'rm -rf -- "$stage"' EXIT
for name in "$win" "$linux"; do
    mkdir "$stage/$name"
    cp -R assets HUONG-DAN.txt "$stage/$name/"
done
cp -L build/windows/Giai-do-Tri-luc.exe "${dlls[@]}" "$stage/$win/"
# Resolve build-time symlinks so a portable archive never points back to
# a developer's build tree. Preserve links between duplicate library names.
cp -L --preserve=links build/portable/Giai-do-Tri-luc "${libs[@]}" "$stage/$linux/"
chmod -R u+rwX,go+rX "$stage/$win" "$stage/$linux"
chmod 755 "$stage/$linux/Giai-do-Tri-luc"
(
    cd "$stage"
    zip -q -r "$win.zip" "$win"
    tar -czf "$linux.tar.gz" "$linux"
)
zip -q -r "$stage/$source_zip" "${src[@]}"
if [[ ${1:-} == --installer ]]; then
    bash scripts/installer.sh
    packages+=(setup.exe)
fi
mv "$stage/$win.zip" "$stage/$linux.tar.gz" "$stage/$source_zip" release/
(cd release && sha256sum "${packages[@]}" > SHA256SUMS.txt && sha256sum -c SHA256SUMS.txt)
