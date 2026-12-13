#!/bin/sh
# Builds the NextBSD (Gershwin) package of Olaireky's GNUstep window:
# olaireky-VERSION-gershwin.pkg (a name apart from the Mac's Olaireky-VERSION.pkg,
# which GitHub's releases take for the same).
#
#   sh gnustep/package-nextbsd.sh [output directory]   (on NextBSD, from the repository)
#
# NextBSD's pkg installs a package file that is not NextBSD's own only under
# /usr/local and /var: Olaireky.app is in /usr/local/share/olaireky, and the
# package's script links it into /Local/Applications. It reads the record of
# WhiteGate Lite (the whitegate package).
set -e
cd "$(dirname "$0")"
OUT=${1:-$(pwd)/..}
VERSION=$(sed -n 's/^VERSION = //p' GNUmakefile)
SHARE=/usr/local/share/olaireky
WORK=$(mktemp -d /tmp/olaireky-pkg.XXXXXX)
STAGE=$WORK/stage
trap 'rm -rf "$WORK"' EXIT

. /System/Library/Makefiles/GNUstep.sh
gmake clean >/dev/null && gmake
install -d $STAGE$SHARE
cp -R Olaireky.app $STAGE$SHARE/

(cd $STAGE/usr/local && find . -type f -o -type l | sed 's|^\./||' | sort) > $WORK/plist
cat > $WORK/+MANIFEST <<EOF
name: olaireky
version: "$VERSION"
origin: local/olaireky
comment: "Olaireky: how much each program sends and receives, from WhiteGate's record"
desc: <<EOD
Olaireky for NextBSD (Gershwin): how much each program and each place sent
and received, by the hour, day and month, from the record WhiteGate Lite
keeps. The window is Olaireky in /Local/Applications.
EOD
maintainer: "wainohito@users.noreply.github.com"
www: "https://github.com/wainohito/olaireky"
prefix: /usr/local
abi: "$(pkg config abi)"
licenselogic: "single"
licenses: [ "MIT" ]
deps: {
  glib: { origin: "$(pkg query %o glib)", version: "$(pkg query %v glib)" },
}
EOF
cat >> $WORK/+MANIFEST <<'EOF'
scripts: {
  post-install: <<EOD
mkdir -p /Local/Applications
# One built and installed by hand before: the package takes its place.
rm -rf /Local/Applications/Olaireky.app
ln -s /usr/local/share/olaireky/Olaireky.app /Local/Applications/Olaireky.app
EOD
  pre-deinstall: <<EOD
[ -L /Local/Applications/Olaireky.app ] && rm -f /Local/Applications/Olaireky.app || true
EOD
}
messages: [
  { message: <<EOD
Olaireky is in /Local/Applications. It shows what WhiteGate Lite records:
install the whitegate package too.
Olaireky は /Local/Applications にあります。WhiteGate Lite の記録を表示する
ので、whitegate のパッケージも入れてください。
EOD
  , type: install }
]
EOF

mkdir -p "$OUT"
# The GNUstep libraries are the system's (/System/Library/Libraries), not a
# package's: pkg is not to look for them.
pkg -o SHLIB_REQUIRE_IGNORE_GLOB='libgnustep-*,libobjc.so*,libBlocksRuntime.so*' \
  create -M $WORK/+MANIFEST -r $STAGE -p $WORK/plist -o "$OUT"
mv "$OUT/olaireky-$VERSION.pkg" "$OUT/olaireky-$VERSION-gershwin.pkg"
echo "$OUT/olaireky-$VERSION-gershwin.pkg"
