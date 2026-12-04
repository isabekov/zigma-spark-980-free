# zigma-spark-980 — Issue 04

[All robot variants](README.md) · Documentation snapshot: 2026-11-29 · Firmware identity: `issue04-russian-original`

## 1. Summary and compatibility

Linux 4.14.14 **#23**, **overlay** flash layout, **russian** native protocol family. Modern saved-map reader; navigation pose block is shifted by +12 bytes relative to the original Zigma build. Do not reuse its pose offset.

**State key:** implemented = supported by the current software; verified = observed on this variant; pending = not yet established; not implemented = no supporting functionality. Firmware recognition does not guarantee that every operation completes successfully.

| Capability | Implementation status | Validation / limitation |
| --- | --- | --- |
| SSH / Tools / Full | Catalogued | Exact base and complete required component checks must pass. |
| Basic clean / pause / dock / fan | Implemented | Dispatch enabled; physical completion is not implied by queue success. |
| Status / battery / settings | Implemented | Exact app cache; cache read time is not measurement time. |
| Area / cleaning time | Implemented | See the statistics fields and units for this firmware; cache availability does not establish measurement freshness. |
| Active map | Implemented | Unavailable if the native cache is absent; no saved-map substitution. |
| Saved-map preview | Implemented | Modern saved-map reader; navigation pose block is shifted by +12 bytes relative to the original Zigma build. Do not reuse its pose offset. |
| Map restore | Implemented for reviewed formats | Requires native import contract; see the map format and native import requirements. |
| Native individual map deletion | Implemented adapter | Protected-library deletion is a different operation. |
| No-go polygons | Implemented | Readback does not prove persistence or physical avoidance. |
| Separate no-vacuum / no-mop | Implemented | Classified polygon record. |
| Virtual-wall editing | Pending / see native adapter | Do not infer wall writing from polygon support. |
| Live LiDAR | Implemented profile | Exact navigation hash required; zero/unavailable data is not a live scan. |
| Active pose / heading | Implemented cache reader | Cached coordinates do not establish fresh physical localization. |
| Go-to / rectangle cleaning | Implemented dispatch | Frame, units and actual completion require independent evidence. |
| Measured arrival confirmation | Pending | Fresh sensor time required; cached match is not arrival. |
| Manual drive / held directions | Not enabled for this target | No independently enabled manual-drive target established for this case; the current manual adapter is restricted to Caccamora. Basic clean/pause/dock are separate. |
| Absolute heading command | Not implemented | No verified public adapter. |
| Cold boot / original hardware | See section 9 | See the outstanding limitations for this variant. |

## 2. Identity and provenance

| Property | Value |
| --- | --- |
| Case | zigma-spark-980/issue-04 |
| Installer base | ciccia-original-kernel23 |
| Component/native pair | issue04-russian-original |
| Kernel | Linux 4.14.14 #23 |
| App SHA-256 | `8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c` |
| Navigation SHA-256 | `1b2751efd2a4d5afc208fce099401d90c581f0cec41cfe440e9a39d519ece664` |
| Wi-Fi executables | /root/bin |
| Wi-Fi library search | /root/lib:/lib:/usr/lib |
| Hardware identity | Model/case name identifies provenance; a shared executable is not proof of identical MCU, LiDAR or calibration. |

The received backup identifies the original firmware sample. It may already contain SSH bootstrap changes. Hashes identify exact bytes; private firmware images and device configuration are not distributed here.

| Firmware sample | Whole-image SHA-256 |
| --- | --- |
| Received original | `6d73351c2386620001473364f114c25bc3ae43b2e067024b5a4b053bad401a62` |

## 3. Flash layout and partition hashes

All offsets are from byte zero of the NOR image, with exclusive end addresses. Hashes below cover the **entire partition including padding**, not just the embedded filesystem or kernel.

| MTD | Region | Start | Size (hex / bytes) | End exclusive |
| --- | --- | --- | --- | --- |
| 0 | uboot | 0x0 | 0x50000 / 327680 | 0x50000 |
| 1 | dtb | 0x50000 | 0x10000 / 65536 | 0x60000 |
| 2 | kernel | 0x60000 | 0x300000 / 3145728 | 0x360000 |
| 3 | rootfs | 0x360000 | 0x800000 / 8388608 | 0xb60000 |
| 4 | data | 0xb60000 | 0x4a0000 / 4849664 | 0x1000000 |
| 5 | firmware | 0x1000000 | 0x1000000 / 16777216 | 0x2000000 |

The data JFFS2 supplies the overlay upper over SquashFS. The separate firmware JFFS2 is mounted at `/root/firmware/arobot`; active `/root` paths may be symlinks/bind mounts into it.

### Original partition inventory

| Region | Start | Size | SHA-256 |
| --- | --- | --- | --- |
| uboot | 0x0 | 0x50000 | `168160f18ce0437a18769a1e73a8b1b6b3845aee3dd1a050a4fc0d9aa54d0489` |
| dtb | 0x50000 | 0x10000 | `0ed7dd1f94706b4202101727c57a4f5a9c966559078c89f7f37ced7115ad3b3b` |
| kernel | 0x60000 | 0x300000 | `0e912343ba5e0ce27e302c3b98b0755540be6c503838d6bf8cca0633d2300d3c` |
| rootfs | 0x360000 | 0x800000 | `84f570dfc1bcdf115e7e009025861a5c2b0a72be6d6315b28a1828e50fcc065f` |
| data | 0xb60000 | 0x4a0000 | `da1362d9bf64474033e2941e7d65bd292d249518e857936bf53dee6cf3034311` |
| firmware | 0x1000000 | 0x1000000 | `8e789e1b7f91c32e34fa5e6d22c4609e8b0dee559b3a4851d58a60eed51f2314` |

## 4. Executables and component hashes

These are the installer’s reviewed expected hashes, with component overrides applied. They are acceptance inputs, not a new measurement of a running robot. Numeric calibration templates and explicit alternatives retain their own scope.

| Runtime path | Expected SHA-256 |
| --- | --- |
| /bin/busybox | `101dbf222f6ba88368242e9ce8f83ea90aa3b114772ac3ab70bb0a71c73cbccf` |
| /dev/mtd1 | `0ed7dd1f94706b4202101727c57a4f5a9c966559078c89f7f37ced7115ad3b3b` |
| /dev/mtd2 | `0e912343ba5e0ce27e302c3b98b0755540be6c503838d6bf8cca0633d2300d3c` |
| /dev/mtd3 | `84f570dfc1bcdf115e7e009025861a5c2b0a72be6d6315b28a1828e50fcc065f` |
| /etc/init.d/S70user | `dcfe47f7fda31f66bcef490719aff2eb9ac635bfd8a954162367e03acedad2d4` |
| /etc/inittab | `1fa0bd9865c42c44fa045f63abe7b91fe975180c94964ca32f02cb9f0e4a22b4` |
| /root/app_server/daemon | `a0a587b633a184010c904a5e58de21039b893bafd06af40a7c9000548b5aeebc` |
| /root/app_server/wifi_app_server_grit | `8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c` |
| /root/bin/hold380 | `8a5a2538c5b21b6916867b2ea4173d45b2a1d9fafbcc16e1f66eb37f7f536e58` |
| /root/bin/wpa_supplicant | `45b23ee81401f80def60690441d2afb0c18e8d2c27240452b938e1c1ee45f22c` |
| /root/etc/init.d/S35prepare | `45978edb827d6d9a6599e0a7623e2a436af5b1a8e88d80de269ce2c1770331d5` |
| /root/etc/init.d/S50app | `07c8aa36ce74e8f8571eeac5c7002d3161f197ccc0b91ceafd79a079bc24699a` |
| /root/etc/init.d/S51hoslam | `7805c5c4b9915d580aca1f192bb9eb6ac22cf547d71cf8d3444f255158791987` |
| /root/etc/init.d/S60wifi | `caec448ba14a2849218f900e6dbca87000e7a6ce79e2b3253ee251c9644a450f` |
| /root/etc/init.d/S70yg | `4763d5eb69652f338f6abf29e92da90753893819b339ea3bf48414a864ea800d` |
| /root/etc/init.d/S99daemon | `09569de87689f48f4d4ea62d2055588d4b1f8bb783acd375bd1801694885f612` |
| /root/firmware/arobot/modules/8723ds.ko | `7458199f2da7f87a6c2d06f60e4b2f8a7396883f7cf4b035c792c4a585c3dcc9` |
| /root/hoslam/demo_rplidar | `1b2751efd2a4d5afc208fce099401d90c581f0cec41cfe440e9a39d519ece664` |
| /root/lib/libnl.so.1 | `9ab8d584e5f3205f24dcaaed049a562183801741f22206650df5d43f3611cb53` |
| /root/yg/ygclient | `2bc882825a5d8d56286f5f792add41a842593d292ee059317ff2d3fbc8c95d2e` |
| /usr/sbin/dropbear | `4384269322e256de64f34cbff3d3a9f08735f86e5a4a27daff3997ad3dcbff06` |

Normalized navigation calibration template SHA-256: `fd7bca141bf8b63cb7d1a03f12ac905b9e1cf8876316130b6c8be819d638016b`. Only the reviewed numeric fields may differ.

### Archived filesystem binary/library inventory

Paths retain the archive namespace (for example `/upper`); these are regular-file hashes from the firmware inventory, distinct from installer expectations. Symlink contents, private settings, maps and credentials are excluded. SquashFS files not present in this writable-tree inventory are not implied to be absent.

| Archived path | Bytes | SHA-256 |
| --- | --- | --- |
| /upper/root/bin/rtk_hciattach | 43800 | `d0ce86f479780f0acc634789c0473e35bbe07ea532259d853142b7c1f6ff492b` |

Normalized calibration template: `fd7bca141bf8b63cb7d1a03f12ac905b9e1cf8876316130b6c8be819d638016b`. This is a separate acceptance rule, not permission to substitute an arbitrary script.

## 5. Process memory and address contracts

The host ABI is ARM32 little-endian. Hex offsets below are byte offsets. Integers are unsigned 32-bit unless marked otherwise; floats are IEEE-754 binary32. A process virtual address is not a NOR offset, a physical RAM address or an ELF file offset. SysV `long mtype` is outside the payload passed to `msgsnd`. Match `/proc/<pid>/exe` SHA-256 and process identity before using any address. Repeated snapshots and bounds checks are required; never call a native getter merely to inspect a cache.

| App object | Virtual address / size |
| --- | --- |
| Status cache | 0x49c44 / 100 bytes |
| Initialization | 0x4ab5c |
| Volume byte | 0x49d92 |
| Classified zone pointer | 0x4ab88 |

| Navigation object | Address / offset |
| --- | --- |
| Singleton pointer slot | 0x4687a4 |
| Expected singleton base | 0x47e440 |
| Expected vtable | 0x45f544 |
| Pose block offset | 0x112c |

Russian navigation pose offset is `+0x112c`, not `+0x1120`. Constructor `0x74498`, getter `0x5f1d0` and writer `0x7d354` establish the shift. Original-hardware RAM validation remains separate.

Sources: [app profiles](../src/robot/src/zigma_app_profile.h), [navigation profiles](../src/robot/src/zigma_navigation_profile.h), [split configurations](../src/robot/src/zigma_robojet_zones.h). Addresses describe these hashes only; RAM, code entry addresses and structure offsets must remain labelled separately.

### Pose structure and raster conversion

At singleton + pose_offset, read 40 bytes: validity bytes +0/+1 must both be 1; float X/Y/heading at +28/+32/+36. At singleton +`0xe44`, read 28 bytes: float origin +8/+12, u32 dimensions +16/+20, float resolution +24. Compare both snapshots, singleton and vtable. Grid conversion is `x=origin_x+pose_x/resolution`, `y=origin_y-pose_y/resolution`; heading is `atan2(-sin(theta),cos(theta))`. This is a cached pose with no measurement timestamp.

The scan starts at singleton base +4 and contains 360 float32 ranges (1440 bytes). The reader compares two copies, retries up to three times, requires finite values in [0,100], and revalidates the singleton/vtable. Demand-driven samples are spaced by 2000 ms; no scan request is sent to the controller. For validity and sampling behavior, see the exact-hash [LiDAR reader](../src/robot/src/zigma_laser_observer.h); scan snapshots do not prove continuous fresh sensor input.

## 6. Communications and command formats

The host ABI is ARM32 little-endian. Hex offsets below are byte offsets. Integers are unsigned 32-bit unless marked otherwise; floats are IEEE-754 binary32. A process virtual address is not a NOR offset, a physical RAM address or an ELF file offset. SysV `long mtype` is outside the payload passed to `msgsnd`.

The current CLI looks up, rather than creates, navigation queue `ftok("/", 14)`. Basic controls use mtype 1 and **4096 zero-padded payload bytes**: payload +0 is little-endian length 6; +4 is `AA 03 group opcode value checksum`; checksum is `(group + opcode + value) & 255`. The app JSON route uses `ftok("/", 1)`, a command-specific mtype (1 for control, 4 for settings, 9 for supported map management), a NUL-terminated JSON string in a 4096-byte zero-padded payload. Queue numbers are runtime values; project 14 is not a hard-coded queue ID. A successful send establishes dispatch only.

| Operation | Wire contract | Completion / caveat |
| --- | --- | --- |
| Clean / resume | group `02`, opcode `22`, value `02` (`AA 03 02 22 02 26`) | CLI sends fan first, start once, waits 500 ms, then repeats fan. |
| Pause | `AA 03 02 26 00 28` | Confirm state separately; early pause can precede a pending start. |
| Dock | `AA 03 02 22 03 27` | Charging/arrival requires subsequent evidence. |
| Fan Quiet / Normal / Strong | group `02`, opcode `24`, value `02` / `00` / `01`; checksum `28` / `26` / `27` | CLI levels 1/2/3 differ from native values. `setfan` does not send clean. |
| Water Low / Default / High | group `02`, opcode `25`, value `02` / `00` / `01`; checksum `29` / `27` / `28` | Captured live with the app server's `WaterLevel` (MCU 4.05.56). CLI levels 1/2/3 (`setwater`, `mop`) use the same mapping as the fan. With the tank the MCU applies them; value `03` (Max) is refused. With the dustbin they change nothing. Each one makes the MCU re-detect the accessory. `mop` sends water, start once, then water again after 500 ms. |
| Accessory | app-server status cache (100 bytes): word 1 fan, word 2 water | Fan `11` = water tank, water `11` = dustbin. The observer reports `accessory` and `water {raw, level, name}`. |
| Go to | app JSON `{"ProtocolVersion":"1.0","FanStatus":"0","goto_point":[x,y],"cmd_origin":"app"}` | Coordinate conversion is variant-specific; cached pose cannot establish measured arrival. |
| Volume | app mtype4 JSON `{"ProtocolVersion":"1.0","Volume":n,"cmd_origin":"app"}`, integer 0–100 | Current CLI checks subsequent volume readback. |
| Configuration readback | navigation mtype 16; zeroed 4096-byte payload; native reply mtype 17 | Reads native configuration into the app cache; do not consume the firmware's queue. |
| Zone replacement | Variant-specific contract below | Dispatch, cache readback, persistence and physical exclusion are separate results. |
| Saved-map import / delete / reset | Variant-specific contracts and historical evidence below | A preview decoder does not establish a writer. |
| Absolute heading | No verified public adapter (`setheadingblock` exits without dispatch) | Not implemented. |
| Wake | Experimental timed clean/pause, documented in [wake research](../src/robot/WAKE.md) | No independent universally verified wake opcode. May initiate cleaning. |
| Manual directions | [Manual control contract](../src/robot/MANUAL_CONTROL.md) and [implementation](../src/robot/src/zigma_manual.h) | Timing, state and deadman behavior are part of the contract. |
| Reboot | Local `/root/bin/hold380 && reboot` | Linux shell operation, not an ordinary navigation JSON request. |

These are implementation contracts, not a claim that every firmware or MCU completes every command. The SPI/RPC layer below navigation is distinct from SysV IPC. Where a variant-specific MCU opcode, response or frame has not been decoded, it remains **unknown**; do not substitute another binary's addresses. See [control semantics](../docs/FIRMWARE-CONTROLS.md), [CLI](../src/robot/src/zigmactl.c), [navigation JSON](../src/robot/src/zigma_navigation.h) and [zone encoders](../src/robot/src/zigma_zones.c).

### Other decoded app messages and passive map channel

The reviewed original app interface also uses these JSON fields, always with `ProtocolVersion:"1.0"` and `cmd_origin:"app"`. A native parser in one family does not establish support in another; map import/deletion overrides below take precedence.

| Message | mtype | JSON fields / encoding |
| --- | --- | --- |
| Rectangle cleaning | 1 | `WorkStatus:"PlanningRect"`, `planning_rect_x`, `planning_rect_y`; coordinate arrays after this variant's raster-to-control transform |
| Continue cleaning setting | 1 | `ContinueCleaning`; use the reviewed settings adapter for value validation |
| Voice volume | 4 | `Volume`: integer 0–100 |
| Obstacle crossing | 4 | `over_ridge`; use the reviewed settings adapter |
| Clear current map | 1 | `WorkStatus:"ClearMap"`; exact native clear contract still required |
| Individual map deletion | navigation 27 | **Not** the app JSON route: this app server (`8084000b…`) logs the `DelHismapIds` count and IDs with `%s` and crashes before dispatch, then wipes `/tmp/app_server.log` on restart. Zigma Free sends navigation queue `ftok("/",14)` type 27 with `u32 length, u32 id` directly, as for Puron. Navigation (`1b2751ef…`) reads the ID at payload+4; ID 0 means delete-all and is never sent. See [Issue04 deletion](../src/robot/src/zigma_map_delete_issue04.h). |
| Map loading (original JSON family only) | 9 | `HisMapId`, `HisFilePath`; archive/import requirements remain variant-specific |

The original passive map channel is System V shared memory `ftok("/",3)`, 204800 bytes, attached read-only and compared across snapshots. The local IPC implementation is [zigma_local_ipc.c](../src/robot/src/zigma_local_ipc.c). Issue15/X-Style use the dedicated native-cache readers described here; stale generic shared memory is not a substitute. Local queue IDs and shared-memory IDs are allocated at runtime.

### Variant-specific geometry messages

Classified polygons as in the reviewed app profile. Configuration readback dispatcher `0x76faa` → handler `0x77e20` → type17 sender `0x77e60` belongs to Russian navigation only.

## 7. Maps, coordinates and persistence

Modern saved-map reader; navigation pose block is shifted by +12 bytes relative to the original Zigma build. Do not reuse its pose offset.

Saved files have `relo` magic, version at +4 and total size at +8; the ordinary modern parser checks the native ID at +20 against `MAP_<id>`. Legacy slots need separate identity handling. Filenames, logical references, active-map frame identifiers and spatial alignment are different concepts.

| Encoding | Header and blocks | Integrity / support |
| --- | --- | --- |
| relo v0 / v1 | 24 / 156-byte header; three little-endian length-prefixed blocks: zones, 16-byte metadata, Grid2D protobuf | Checksum at header−4: sum bytes up to file-size−4, excluding checksum field. Preview decoding; relo1 import additionally requires the exact Issue15 restore profile. |
| relo v2 | 156-byte header; four length-prefixed blocks: zones, 16-byte metadata, Grid2D, relocation | Additive uint32 byte sum over whole file excluding +152..155. |
| relo v4 | 156-byte header; six length-prefixed blocks: zones, metadata, GRID, three opaque relocation blocks | Same checksum exclusion +152..155. Preview only; relocation payloads are not an implemented restore contract. |
| relo v6 / v7 | Embedded GRID v2 | Supported GRID decoder; exact native import still depends on executable profile. |
| GRID v2 | 120-byte header; version +4, size +8, f64 resolution +16, f64 maxima X/Y +24/+32, u32 width/height +40/+44, cells +76, compressed size +80, auxiliary size +84 | LZ4 cell payload starts +120; decoded occupancy is two bytes/cell. Dimensions ≤2048 each and ≤1,000,000 cells. |
| Vendor Grid2D protobuf | Limits field1: resolution f64 field1, maxima message field2, dimensions message field3; cells field2; empty occupancy marker field4 | Cells contain N uint16 costs (≤32767) then N uint8 auxiliary values. Exactly 2N values, not upstream Cartographer's single matrix. TSDF field5 is rejected. |
| Split zone block | 12-byte header; wall count +4 and polygon count +8 | Exact size `12 + 16*walls + 32*polygons`; 2 or 4 float coordinate pairs per record, no class. |

The parser bounds every block and validates repeated file reads. Runtime revision is an FNV-derived change identifier, not a SHA-256 evidence hash. Native grids, display cells and navigation/control coordinates must not be interchanged. Full decoder: [map reader](../src/robot/src/zigma_maps.c), [relo formats](../src/robot/src/zigma_map_v2.h), [native import](../src/robot/src/zigma_map_native.h).
## 8. Boot, hardware and timezone

Wi-Fi executables: `/root/bin`; library path: `/root/lib:/lib:/usr/lib`. Startup scripts, driver and calibration hashes are in section 4. Use the driver, LiDAR model and calibration belonging to this firmware and device.

Timezone audit must inspect `/etc/profile`, login/startup scripts, `TZ`, `/etc/localtime` and `/root/etc/localtime`, then separately compare UTC, SSH, selected web zone, cron, native processes and log timestamps after an authorized boot. An offline Asia/Shanghai file does not prove the effective process zone. Do not offset UTC to compensate. RoboJet mismatch was recorded; Ciccio/Caccamora checks were consistent. For this exact image, unrecorded runtime checks remain pending.

## 9. Known limitations

Features marked pending in the compatibility table have not been confirmed for this exact device and firmware. Map placement, command completion and persistence after reboot must not be inferred from successful dispatch or a readable cache. Missing addresses and command contracts remain unknown.

## 10. Technical references

- [Firmware catalogue](../installer/computer/known-firmware.json): exact firmware recognition rules.
- [App memory profiles](../src/robot/src/zigma_app_profile.h) and [navigation memory profiles](../src/robot/src/zigma_navigation_profile.h).
- [Map formats](../src/robot/src/zigma_map_v2.h), [map reader](../src/robot/src/zigma_maps.c) and [zone protocol](../src/robot/src/zigma_zones.c).

## 11. Additional protocol details

The known address, communication and map contracts are listed in sections 5–7. No additional variant-specific contract is established here.
