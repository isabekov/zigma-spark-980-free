# Multi-area cleaning (up to 10 rectangles per session)

Status: **implemented and deployed; field validation incomplete.** The factory
firmware accepts and parses several rectangles in one command (confirmed in the
app server log on the robot). The first live run stopped with a `Malfunction`
about 30 seconds after leaving the dock; the cause has not been determined yet.
See [Field test](#field-test-2026-11-29).

Checked on a Spark 980 with factory firmware 4.5.56, profile
`spark980-fw4556-overlay20`, app server profile `zigma-issue04`
(`wifi_app_server_grit` SHA-256 `8084000b…516c`).

## Summary

| Layer | Before | Now |
|---|---|---|
| Web UI (`src/web/app.js`) | one selection, "Clean this area" | queue of up to 10 rectangles, numbered on the map, "+ Add another area", "Clean N areas" |
| Agent API (`POST /api/commands`, `area_clean`) | `{"rect":{…}}` | `{"rects":[{…},…]}` (1–10); `{"rect":{…}}` still accepted |
| Agent capability | `area_clean: true` | plus `area_clean_max`: 10 on `zigma-issue04` (and demo), 1 on all other app-server builds |
| Native helper `zigma-area-arm` | `X_MIN Y_MIN X_MAX Y_MAX` | 1–10 groups of `X_MIN Y_MIN X_MAX Y_MAX`; more than one only on the verified app-server hash |
| Factory protocol | `planning_rect_x/y` with 4 entries | the same fields with 4·N entries — no new native message |

Versions: `free-zigma-agent-arm` V1.56 → **V1.57**, `zigma-area-arm` V1.2 → **V1.3**.

## Findings: how the factory firmware handles areas

The original phone app could select several areas. The vendor cloud is gone, but
the local message format it used is still parsed by the factory app server.

### Where the parser is

`wifi_app_server_grit` is a stripped, dynamically linked ARM (Thumb-2) binary,
but it still exports many function names (`wifi_app_msg_send_zone_clean`,
`send_msg_to_hoslam_app`, a statically linked cJSON, …). The steps were:

1. Copy the binary from the running robot (it is identical to the one in the
   NOR backup, `nor-backup.bin`, which is the alternative source):

   ```sh
   ssh -i zigma_key root@ROBOT 'cat /root/app_server/wifi_app_server_grit' > wifi_app_server_grit
   sha256sum wifi_app_server_grit   # 8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c
   ```

2. Find the string `planning_rect_x` (file offset `0x1cd01`, address `0x2cd01`)
   and the literal-pool words that point to it (`0x216f8`, `0x21d90`, `0x2309c`,
   `0x239b4`).

3. Disassemble with the project toolchain
   (`src/robot/build/toolchain/…/bin/arm-linux-objdump -d`) and read the code
   that loads those pool words.

### What the parser does (address `0x21a88`, inside the command dispatcher)

```
x = cJSON_GetObjectItem(msg, "planning_rect_x")      // must be an array
y = cJSON_GetObjectItem(msg, "planning_rect_y")      // must be an array
if size(x) != size(y): ignore
if size(x) == 0: free stored zones, log "clear zone clean"
n = size(x) / 4                                       // number of rectangles
log "zone clean: %d", n
store = malloc(n*32 + 4)                              // 4 corners × (x,y) floats per rectangle
msg_out = { len = n*16 + 8, count = n, … }            // 1024-byte buffer → n ≤ 63
for i in 0..n-1:
    corners 4i..4i+3 → store (all four corners)
    msg_out[i] = { x[4i], -y[4i], x[4i+2], -y[4i+2] } // corner 0 and the opposite corner 2, Y negated
send_msg_to_hoslam_app(type 4, msg_out)               // to demo_rplidar
wifi_app_msg_send_zone_clean()                        // report back
```

So `planning_rect_x` / `planning_rect_y` are **lists of rectangles, four corners
each**, not a single polygon. The single-rectangle message Zigma Free already
sent is just the case N = 1. The navigation binary (`demo_rplidar`) contains
`get_next_rect`, `next_rect:%f,%f,%f,%f` and `relocation goto clean rects
failed`, which is consistent with it iterating over a rectangle list.

Native message for two rectangles:

```json
{"ProtocolVersion":"1.0","WorkStatus":"PlanningRect",
 "planning_rect_x":[-10,-10,30,30, 50,50,70,70],
 "planning_rect_y":[-20,40,40,-20, 60,80,80,60],
 "cmd_origin":"app"}
```

Corner order per rectangle is (min,min), (min,max), (max,max), (max,min). This
is the order Zigma already used; the parser only reads corners 0 and 2 for
navigation.

### Other app-server builds

Only the `zigma-issue04` build (`8084000b…`) was disassembled. For the
`zigma` (`4cf07099…`), `puron` (`784fbcda…`) and `robojet-issue08`
(`8e323cfe…`) builds the agent advertises `area_clean_max: 1`, and
`zigma-area-arm` refuses more than one rectangle unless the receiving process
hash is in `multi_area_verified()`. To enable another build, repeat the
procedure above on its binary, confirm the same `size/4` loop, then add its hash
to `multi_area_verified()` in `src/robot/src/zigma_area.c` and its profile name
to `area_clean_max()` in `src/robot/src/zigma_agent.c`.

## What changed in the code

- `src/robot/src/zigma_area.c`: accepts 4·N integers (N = 1..10), validates each
  rectangle (min < max, |v| ≤ 20000), builds the 4·N corner arrays, and gates
  N > 1 by app-server hash. The output for N = 1 is byte-identical to V1.2.
- `src/robot/src/zigma_agent.c`: `area_rects()` reads `rects` or the legacy
  `rect`; `issue_area()` validates every rectangle against the current map
  (same map id, size and origin; whole cells; inside the map) and rejects the
  whole request if any one is invalid ("Area 3 is not a valid rectangle…").
  It runs the helper once with all coordinates. `area_clean_max()` publishes
  the limit in `capabilities`.
- `src/web/app.js`, `index.html`, `style.css`: the area tool keeps
  `app.areaQueue`. Draw a rectangle → **+ Add another area** → draw the next. Queued
  areas are drawn solid and numbered, and listed as removable chips under the map.
  **Clean N areas** sends all of them (plus the one being edited). The queue is cleared
  when the tool changes, the map changes, or a map reset is pending. The UI sends
  both `rect` and `rects` for a single area, so it still works with an older agent.
  `activeArea` now stores `rects`; old `sessionStorage` entries with `rect` are
  converted.
- Tests: `installer/tests/test_area_multi.js`, `src/robot/tests/test_area.sh`
  (`make test-area`), `src/robot/tests/test_web_area.c` (`make test-web-area`).

## Field test (2026-11-29)

Two 6×6-cell rectangles in the open room next to the dock (grid (122,56) and
(132,64), map 15) were sent through `POST /api/commands`:

```
WorkStatus: PlanningRect
reset zone clean, do not send zone clean cmd
zone clean: 2
zone clean[0]: [(2.00, 27.00), (8.00, 21.00)]
zone clean[1]: [(12.00, 19.00), (18.00, 13.00)]
(AM380) new_state:13
```

The app server accepted both rectangles and the robot left the dock. About
30 seconds later the status changed to `Malfunction` (AM380 `new_state:1`); the
Home and Power buttons blinked red and the robot was power-cycled. The vendor
error code was not captured: `/tmp/app_server.log` and the agent's event list
live in RAM and were lost on reboot.

Open questions to settle before calling the feature working:

1. Does a **single** area of the same size and place give the same error? If so,
   the cause is area cleaning in general (or the location), not multi-area.
2. Were the rectangles too small? Their real size depends on the map
   resolution, which is not yet confirmed. A 6-cell side may be smaller than the
   robot.
3. What `errno` did the AM380 report? To find out, copy the log to the PC during
   the next test:

   ```sh
   ssh -i zigma_key root@ROBOT 'tail -F /tmp/app_server.log' > app_server-$(date +%H%M%S).log &
   ```

## Deploying a new web UI or firmware parts over SSH

This applies to a robot that already runs Zigma Free. All Zigma files live on
the robot's writable overlay. The factory programs (`wifi_app_server_grit`,
`demo_rplidar`) are never changed.

### 1. What is where on the robot

| Component | Path on robot | Built from |
|---|---|---|
| Web UI | `/root/zigma-free/src/{app.js,index.html,style.css,nor.js,favicon.svg}` | `src/web/` |
| Web server / API / scheduler | `/root/zigma-free/free-zigma-agent-arm` | `src/robot/src/zigma_agent.c` |
| Area / zones / maps / options helpers | `/root/zigma-free/zigma-{area,zones,maps,options}-arm` | `src/robot/src/zigma_*.c` |
| Observer, core, network daemons | `/root/zigma-free/zigma-{observe,core,network}-arm` | `src/robot/src/` |
| Basic control CLI | `/root/bin/zigmactl` | `src/robot/src/zigmactl.c` |
| Installed inventory (versions, hashes) | `/root/zigma-free/release.json` | written by the installer / upgrade |
| Service control | `/root/zigma-free/zigma-free-service {status,repair-web,repair-observer,…}` | `installer/robot/src/` |

The agent is started by `zigma-free-service` with `--web-dir /root/zigma-free/src`
and `--area-bin /root/zigma-free/zigma-area-arm`. Helpers are separate
processes, started once per command, so replacing a helper needs no restart.

Find out what the robot runs before deploying:

```sh
K=~/Zigma/<install-folder>/zigma_key
ssh -i $K root@ROBOT 'cat /root/zigma-free/installer-version.txt;
  for b in /root/zigma-free/*-arm /root/bin/zigmactl; do $b --version; done;
  cd /root/zigma-free/src && sha256sum *'
```

Compare the web file hashes with `git show <commit>:src/web/app.js | sha256sum`
to find the commit the robot was installed from. Deploy every component that
changed between that commit and yours (`git diff --stat <commit> HEAD -- src
installer/robot`). Otherwise you can end up with, for example, a new agent
calling an old `zigmactl`. In this deployment the robot ran `v1.1-rc22`
(commit `9298a7d`), so `zigmactl` V1.23 → V1.35 went with the agent.

### 2. Build

```sh
cd src/robot
make                          # first run downloads the ARM musl toolchain (tools/install-arm-toolchain.sh)
make test-area test-web-area  # plus the other test-* targets; node installer/tests/*.js for the UI
```

Binaries go to `src/robot/build/musl/`. They are static ARMv5 builds and run
on the robot's V3s as they are. If you change `versions.json`,
`zigma_versions_generated.h` is regenerated and every binary is rebuilt.

### 3. Recommended path: the project's upgrade tool

`installer/computer/upgrade-from-linux.sh` (`upgrade.py`) packages a full
release. It copies the current files to the PC, stages the new ones, swaps them
in a detached transaction (`upgrade-transaction.sh`), restarts the affected
daemons, checks health and the inventory through `/api/about`, and rolls back
automatically on failure. It needs Python with `paramiko`. Use it for anything
you are going to keep.

### 4. Manual hot-swap (what was done here)

Run these from the PC while the robot is idle (docked, no error). Use a small
wrapper so the key path works in any shell:

```sh
cat > rs <<'EOF'
#!/bin/sh
exec ssh -o BatchMode=yes -i "$HOME/Zigma/<install-folder>/zigma_key" root@ROBOT "$@"
EOF
chmod +x rs
```

**a. Back up the files you will replace, to the PC**

```sh
B=~/Zigma/<install-folder>/backup-$(date +%Y%m%d-%H%M%S); mkdir -p $B/src
for f in free-zigma-agent-arm zigma-area-arm release.json; do ./rs "cat /root/zigma-free/$f" > $B/$f; done
./rs 'cat /root/bin/zigmactl' > $B/zigmactl
for f in app.js index.html style.css nor.js favicon.svg; do ./rs "cat /root/zigma-free/src/$f" > $B/src/$f; done
(cd $B && sha256sum -b * src/* > SHA256SUMS)   # compare with: ./rs 'sha256sum …'
```

Keep backups on the PC. The rootfs overlay has only about 4 MB free.

**b. Update `release.json`.** The About page compares the installed files with
this inventory. For each replaced binary, set `version` (from
`src/robot/versions.json`), `sha256` and `compiled_at`. Web files are not
listed in it.

**c. Stage in RAM and verify**

```sh
./rs 'rm -rf /tmp/zigma-deploy && mkdir -m 700 /tmp/zigma-deploy'
for f in free-zigma-agent-arm zigma-area-arm zigmactl app.js index.html style.css release.json SHA256SUMS; do
  ./rs "cat > /tmp/zigma-deploy/$f" < $f
done
./rs 'cd /tmp/zigma-deploy && sha256sum -c SHA256SUMS && chmod 700 *-arm zigmactl &&
      ./free-zigma-agent-arm --version && ./zigma-area-arm --dry-run 0 0 10 10 20 20 30 30'
```

`--dry-run` prints the native JSON without touching any queue, so it is safe on
a live robot.

**d. Swap atomically and restart only the web agent**

```sh
./rs 'set -e; st=/tmp/zigma-deploy; base=/root/zigma-free
put() { cp "$st/$1" "$2.new"; chmod "$3" "$2.new"; sync; mv -f "$2.new" "$2"; }
put zigma-area-arm       $base/zigma-area-arm       700
put zigmactl             /root/bin/zigmactl         700
put free-zigma-agent-arm $base/free-zigma-agent-arm 700
for f in app.js index.html style.css; do put $f $base/src/$f 600; done
put release.json         $base/release.json         600
sync
$base/zigma-free-service repair-web
$base/zigma-free-service status && echo service-ok
$base/free-zigma-agent-arm --version; /root/bin/zigmactl check-control'
```

- Copying to `name.new` and then using `mv` replaces the file in one rename. A process
  still running the old binary keeps its inode. A crash halfway through leaves either the old
  file or the new one, never a partly written binary.
- `repair-web` stops the registered agent (TERM, then KILL after 8 s) and starts
  it again with the normal arguments. Use `repair-observer` after replacing
  `zigma-observe-arm`. `zigma-core-arm` and `zigma-network-arm` are supervised by
  `zigma-mode`, so the upgrade tool restarts them with their recorded identity.
  Prefer the upgrade tool for those two.
- **UI only:** if only `app.js`/`index.html`/`style.css` changed, step **d**
  with the three web files is enough. The agent reads them from disk, so
  `repair-web` is not even needed; reload the browser (Ctrl+Shift+R).
- **Helper only** (`zigma-area-arm`, `zigma-zones-arm`, …): replace the file; it
  is used from the next command onwards.

**e. Verify through the API**

```sh
T=$(./rs 'cat /root/zigma-free/data/access.token')   # do not print or share it
curl -s -H "Authorization: Bearer $T" http://ROBOT:8765/api/status | python3 -m json.tool | grep -A8 capabilities
```

Expect `"area_clean_max": 10` on a `zigma-issue04` robot.

**f. Roll back**

Put the backed-up files back with the same `put` sequence (from `$B`) and run
`repair-web`. The backup for this deployment is in
`~/Zigma/ZigmaSpark980-20261128-120519/backup-pre-multiarea-*/`.

### 5. Things to keep in mind

- Do not deploy while the robot is cleaning. `repair-web` interrupts any
  web request or schedule that is running.
- The helpers check the SHA-256 of the process reading the factory queue. A
  helper built for a different firmware profile refuses to send rather than
  sending a wrong message.
- `/tmp` (logs, observation, agent events) is RAM and is lost on reboot. Copy
  logs to the PC during any field test whose result you want to keep.
- After a factory reflash or a reinstall from an older bundle, files copied by
  hand are overwritten. Commit the source changes and package a release to make
  them permanent.
