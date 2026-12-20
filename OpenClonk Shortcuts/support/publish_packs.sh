#!/usr/bin/env bash
# Called over SSH, once to stage a delta and again after public verification.
set -euo pipefail
umask 022
export LC_ALL=C
site=$1/openclonk
previous=$2
archive=$3
checksum=$4
old_build=$5
new_build=$6
activate=${7:-}
for hash in "$previous" "$checksum" "$old_build" "$new_build"; do
    [[ $hash =~ ^[a-f0-9]{64}$ ]]
done
cd "$site"
exec 9<.
flock -x 9
[[ ! -L $site && ! -L releases && ! -L index.html ]]
grep -Fq "data-openclonk-release=\"$previous\"" index.html || {
    echo "Live release changed. Run the shortcut again." >&2
    exit 1
}
prior=releases/$previous
[[ -d $prior && ! -L $prior ]]
tmp=$(mktemp -d releases/.packs.XXXXXXXX)
trap 'rm -rf -- "$tmp"' EXIT

# Match deploy_tonky.package_release's sorted, content-addressed file index.
release_hash() {
    (cd "$1" && find . -type f -printf '%P\0' | sort -z | xargs -0 sha256sum) |
        sha256sum | cut -d' ' -f1
}

if [[ -n $activate ]]; then
    [[ $activate =~ ^[a-f0-9]{64}$ && ! -L releases/$activate ]]
    [[ $(release_hash "releases/$activate") == "$activate" ]]
    sed "s/$previous/$activate/g" index.html > "$tmp/index.html"
    grep -Fq "releases/$activate/" "$tmp/index.html"
    mv -Tf "$tmp/index.html" index.html
    exit 0
fi

[[ $(release_hash "$prior") == "$previous" ]] || {
    echo "Existing release failed checksum verification." >&2
    exit 1
}
cp -- "$archive" "$tmp/delta.tar"
printf '%s  %s\n' "$checksum" "$tmp/delta.tar" | sha256sum --status -c -
next=$tmp/release
mkdir "$next"
tar -xf "$tmp/delta.tar" -C "$next" --no-same-owner --no-same-permissions
# Hard-link unchanged files only after extraction. Never write to a shared inode.
for file in "$prior"/*; do
    case ${file##*/} in assets|asset-manifest.json) continue ;; esac
    cp -al -- "$file" "$next/"
done
for pack in "$prior/assets/$old_build"/*; do
    target="$next/assets/$new_build/${pack##*/}"
    if [[ ! -e $target ]]; then ln -- "$pack" "$target"; fi
done
id=$(release_hash "$next")
dest=releases/$id
[[ ! -L $dest ]]
if [[ -e $dest ]]; then
    [[ $(release_hash "$dest") == "$id" ]]
else
    mv -T "$next" "$dest"
fi
echo "$id"
