#!/bin/bash
# tools/ci/ios-shots.sh Origin.app OUT: the simulator app on an iPhone and an iPad (the newest of each the Mac has), a
# screenshot of each screen in OUT with the app's log. SB_IOS_DEMO opens a screen at the start (platform/ios).
set -euo pipefail
APP="$1"; OUT="$2"; mkdir -p "$OUT"
ID=io.github.betterstremio.origin
pick() {
  xcrun simctl list devices available -j | python3 -c '
import json, sys, re
d = json.load(sys.stdin)["devices"]
runtimes = sorted((r for r in d if "SimRuntime.iOS" in r), key=lambda r: [int(n) for n in re.findall(r"\d+", r)], reverse=True)
for prefix in sys.argv[1:]:
    for r in runtimes:
        for x in d[r]:
            if x["name"].startswith(prefix):
                print(x["udid"]); sys.exit()
sys.exit("no simulator")' "$@"
}
shoot() { # udid kind name demo seconds
  local play=""
  [ "$4" = player ] && play="$PWD/docs/brag.mp4" # (the simulator reads the Mac's files)
  SIMCTL_CHILD_SB_SKIP_LOGIN=1 SIMCTL_CHILD_SB_IOS_DEMO="$4" SIMCTL_CHILD_SB_PLAY="$play" \
    xcrun simctl launch --terminate-running-process --stderr="$OUT/$2-$3.log" "$1" $ID >/dev/null
  sleep "$5"
  xcrun simctl io "$1" screenshot "$OUT/$2-$3.png" >/dev/null 2>&1
  sips -Z 1400 "$OUT/$2-$3.png" >/dev/null
}
for kind in iPhone iPad; do
  if [ $kind = iPhone ]; then udid="$(pick 'iPhone 17' 'iPhone 16' iPhone)"; else udid="$(pick 'iPad Pro 11' 'iPad Air' iPad)"; fi
  xcrun simctl boot "$udid"
  xcrun simctl bootstatus "$udid" -b >/dev/null
  xcrun simctl ui "$udid" appearance dark
  xcrun simctl status_bar "$udid" override --time 9:41 --batteryState charged --batteryLevel 100 || true
  xcrun simctl install "$udid" "$APP"
  shoot "$udid" $kind first "" 60 # (the first launch: the simulator's network wakes up)
  shoot "$udid" $kind settings settings 20
  shoot "$udid" $kind settings-page settings-page 20
  shoot "$udid" $kind search search 25
  shoot "$udid" $kind title title 30
  shoot "$udid" $kind menu menu 30
  shoot "$udid" $kind player player 30
  shoot "$udid" $kind home "" 30
  rm -f "$OUT/$kind-first.png" "$OUT/$kind-first.log"
  xcrun simctl shutdown "$udid"
done
ls -l "$OUT"
