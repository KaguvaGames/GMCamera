#!/bin/bash
# Laptop (Git Bash): runs extgen on the Mac mini with this repo's spec.gmidl and brings the generated files back.
#     bash tools/mac/extgen.sh
# Only the generated files come back; then tools/sync_yy.py puts back what extgen doesn't know (HTML5 file, options...).
set -eu
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
R='Github/GMCamera'; X='source/GMCamera_gml/extensions/GMCamera'
cd "$ROOT"
tar czf - $X/GMCamera.yy $X/GMCamera.ext $X/source/spec.gmidl $X/source/config.json source/GMCamera_gml/scripts/GMCamera_API \
    source/GMCamera_gml/scripts/ExtensionCore_api | ssh -o BatchMode=yes macmini "mkdir -p ~/$R && cd ~/$R && tar xzf - 2>/dev/null; cd $X/source && ~/tools/extgen/extgen -c config.json" | tail -30
ssh -o BatchMode=yes macmini "cd ~/$R && tar czf - docs/extgen_docs.js $X/GMCamera.yy $X/injections $X/AndroidSource/Java/code_gen \$(cd ~/$R && ls $X/AndroidSource/Java/*.java) $X/source/code_gen \
    $X/source/CMakeLists.txt $X/source/CMakePresets.json $X/source/cmake $X/source/extgen.schema.json $X/source/.gitignore $X/source/.clang-format $X/source/templates \
    \$(ls -d $X/source/src 2>/dev/null) source/GMCamera_gml/scripts/GMCamera_API source/GMCamera_gml/scripts/ExtensionCore_api" > "$ROOT/_extgen.tgz"
mkdir -p "$ROOT/_extgen"; tar xzf "$ROOT/_extgen.tgz" -C "$ROOT/_extgen"
# hand-written files extgen only scaffolds once: never overwrite ours
for f in $(cd "$ROOT/_extgen" && find $X/source/src $X/AndroidSource/Java -maxdepth 3 -type f -not -path '*/code_gen/*' 2>/dev/null); do
    [ -f "$ROOT/$f" ] && rm "$ROOT/_extgen/$f"
done
cp -r "$ROOT/_extgen/." "$ROOT/"; rm -rf "$ROOT/_extgen" "$ROOT/_extgen.tgz"
[ -f "$ROOT/tools/sync_yy.py" ] && python "$ROOT/tools/sync_yy.py"
echo "extgen done"
