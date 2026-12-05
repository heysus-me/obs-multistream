#!/usr/bin/env bash
# Build a versioned Debian package without leaking the caller's private umask.
set -euo pipefail
umask 022
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
version=${1:?Usage: package-deb.sh DEBIAN_VERSION [BUILD_DIR]}
build=${2:-"$root/build"}
dpkg --validate-version "$version"
arch=$(dpkg --print-architecture)
name="obs-multistream-${version}-${arch}"
mkdir -p "$root/release"
(
  cd "$build"
  cpack -G DEB -D "CPACK_DEBIAN_PACKAGE_VERSION=$version" -D "CPACK_PACKAGE_FILE_NAME=$name"
)
pkg="$root/release/$name.deb"
test -f "$pkg"
stage=$(mktemp -d)
trap 'rm -rf -- "$stage"' EXIT
dpkg-deb -R "$pkg" "$stage"
# Explicit directory modes, including archive root, prevent unreadable
# installed resource trees. Preserve executable bits on non-data files.
find "$stage" -type d -exec chmod 0755 {} +
find "$stage/usr/share/obs/obs-plugins/obs-multi-rtmp" -type f -exec chmod 0644 {} +
# Preserve the explicit OBS dependency for split-libobs distributions, but
# remove exact repeated dependency clauses from CPack/shlibdeps output.
python3 - "$stage/DEBIAN/control" <<'PY'
import pathlib, re, sys
p = pathlib.Path(sys.argv[1])
s = p.read_text()
def dedup(m):
    parts = [part.strip() for part in m.group(1).replace("\n", " ").split(",")]
    return "Depends: " + ", ".join(dict.fromkeys(parts))
s = re.sub(r"^Depends:[ \t]*(.*(?:\n[ \t]+[^\n]*)*)", dedup, s, flags=re.M)
p.write_text(s)
PY
chmod 0644 "$stage/DEBIAN/control"
dpkg-deb --root-owner-group --build "$stage" "$pkg.new"
# Validate metadata and archive permissions before replacing the artifact.
test "$(dpkg-deb -f "$pkg.new" Version)" = "$version"
test "$(dpkg-deb -f "$pkg.new" Package)" = obs-multi-rtmp
dpkg-deb -c "$pkg.new" | awk '
  $6 ~ /\/usr\/share\/obs\/obs-plugins\/obs-multi-rtmp(\/|$)/ {
    if ($1 ~ /^d/ && $1 != "drwxr-xr-x") bad=1
    if ($1 ~ /^-/ && $1 != "-rw-r--r--") bad=1
    if ($6 ~ /\/locale\/en-US.ini$/ && $1 == "-rw-r--r--") found=1
  }
  END { exit (bad || !found) }
'
mv -- "$pkg.new" "$pkg"
dpkg-deb -f "$pkg" Package Version Architecture Depends
printf 'Package: %s\n' "$pkg"
