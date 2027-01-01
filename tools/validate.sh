#!/usr/bin/env bash
# Runs Apple's auval, a stereo and multi-output check, and pluginval at strictness 10
# on the installed plugin. They do not depend on each other, so they run together.
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."

PLUGINVAL=build/pluginval.app/Contents/MacOS/pluginval
if [[ ! -x "$PLUGINVAL" ]]; then
  curl -fsSL -o build/pluginval.zip https://github.com/Tracktion/pluginval/releases/download/v1.0.4/pluginval_macOS.zip
  echo "3c4c533bda0c5059eea3ddaea752d757ee2025041f0f47e6bcb0e87f6082b29f  build/pluginval.zip" | shasum -a 256 -c - || exit 1
  unzip -q -o build/pluginval.zip -d build
fi

INSTALLED="$HOME/Library/Audio/Plug-Ins/Components/Perkkari.component"
[[ -d "$INSTALLED" ]] || INSTALLED=/Library/Audio/Plug-Ins/Components/Perkkari.component
echo "Checking $INSTALLED"

auval -v aumu Prkk Perk > build/auval.log 2>&1 &
auval=$!
build/perkkari-au-check > build/au-check.log 2>&1 &
check=$!
"$PLUGINVAL" --strictness-level 10 --timeout-ms 120000 --validate "$INSTALLED" > build/pluginval.log 2>&1 &
pluginval=$!

failed=0
report() {
  local verdict=PASSED
  wait "$2" || { verdict=FAILED; failed=1; }
  echo "======== $1" && cat "$3" && echo "$verdict  $1"
}
report "auval -v aumu Prkk Perk" $auval build/auval.log
report "stereo and multi-output" $check build/au-check.log
report "pluginval, strictness 10" $pluginval build/pluginval.log
exit $failed
