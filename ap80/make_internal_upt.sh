#!/bin/bash
# Builds a Hidizs AP80 Pro Max firmware update in which Sonix REPLACES HiBy OS,
# the way sonix-player's packer does it for the HiBy R1: no boot menu, no SD
# card needed, the player starts straight into Sonix.
#
#   sudo ./ap80/make_internal_upt.sh STOCK.upt VERSION [OUT_DIR]
#
#   STOCK.upt   an AP80 Pro Max firmware file YOU supply: the original one from
#               Hidizs, or the Rockbox-patched one (e.g. the
#               ap80max-v12-sonix-patched.upt of the sonix-ap80 releases)
#   VERSION     numbers only, e.g. 2.0.8.1. Goes into system-info.json as
#               OS_version; Sonix's "Update firmware > Via internet" offers a
#               release whose tag (v2.0.8.2) is higher.
#   OUT_DIR     default ./ap80/out-internal
#
# Needs, next to it, a Sonix built with `make target INTERNAL=1` in
# sonix-player/ (sonix_player and sonix_launch).
#
# Writes:
#   OUT_DIR/ap80max.upt               flash it like any firmware update
#   OUT_DIR/sonix-ap80-extras.zip     icon packs and extra fonts: they do not
#                                     fit in the 45 MiB rootfs, so Sonix
#                                     copies them from <card>/sonix-extras/ to
#                                     its internal storage once (extras.c)
#
# What changes in the firmware, and nothing else:
#   - /usr/bin/hiby_player (the stock player) and bootloader.rb (the Rockbox
#     boot menu, when the file has one) are removed
#   - /usr/bin/sonix_player, sonix_launch and the launcher sonix_player.sh go
#     in; S92_03_start_music_player starts the launcher instead of
#     hiby_player.sh
#   - Sonix's resources go to /usr/resource/sonix; the stock interface's own
#     (fonts, litegui, str, layout, unicode) go
# The kernel, the drivers, the boot logo and how the card is mounted stay as
# they are in STOCK.upt.
#
# Linux:  sudo apt install p7zip-full squashfs-tools genisoimage coreutils python3 curl
#
# Licensed under the GNU GPL v3 or later, like the rest of Sonix Player.
set -euo pipefail
trap 'echo "ERROR at line ${LINENO}: ${BASH_COMMAND}" >&2' ERR

for cmd in 7z unsquashfs mksquashfs genisoimage md5sum split python3; do
    command -v "$cmd" >/dev/null || { echo "Missing tool: $cmd (see the top of this script)" >&2; exit 1; }
done
if [[ $# -lt 2 || $# -gt 3 ]]; then
    sed -n '2,20p' "$0" | sed 's/^# \{0,1\}//' >&2
    exit 1
fi
[ "$(id -u)" = 0 ] || { echo "Run as root (sudo): unsquashfs has to keep device nodes and owners." >&2; exit 1; }

here="$(cd "$(dirname "$0")" && pwd)"
repo="$(cd "$here/.." && pwd)"
upt_in="$(realpath "$1")"
version="$2"
out="$(realpath -m "${3:-$here/out-internal}")"
player="$repo/sonix-player/sonix_player"
launch="$repo/sonix-player/sonix_launch"
base_res="$repo/sonix-packer/assets/R3PII/usr/resource/sonix"
overlay="$here/sdcard/sonix-resource-overlay"
# Who to ask for updates: this fork, unless OTA_REPO says otherwise.
ota_repo="${OTA_REPO:-$(git -C "$repo" remote get-url origin 2>/dev/null | sed -E 's#^.*github\.com[:/]##; s#\.git$##')}"

# The partition the rootfs is written to (/proc/mtd on the player: mtd2
# "rootfs", 0x2d00000) and the kernel's (mtd1, 0x500000).
ROOTFS_MAX=$((0x2d00000))

[[ "$version" =~ ^[0-9]+(\.[0-9]+){1,3}$ ]] || { echo "VERSION must be numbers, e.g. 2.0.8.1" >&2; exit 1; }
[ -f "$player" ] || { echo "Build Sonix first: cd sonix-player && make -j8 target INTERNAL=1" >&2; exit 1; }
[ -f "$launch" ] || { echo "sonix_launch is missing: cd sonix-player && make target INTERNAL=1" >&2; exit 1; }
# The internal build looks for its resources in /usr/resource/sonix; the SD
# build on the card. The wrong one would start with no fonts at all.
grep -aq '/data/mnt/sd_0/sonix/resource' "$player" && {
    echo "sonix_player is the SD-card build. Rebuild with: make clean && make -j8 target INTERNAL=1" >&2; exit 1; }
grep -aq '/usr/data/sonix/extras' "$player" || {
    echo "sonix_player was not built with INTERNAL=1." >&2; exit 1; }

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
mkdir -p "$out"

echo "==> unpacking $(basename "$upt_in")"
7z x -y -o"$work/iso" "$upt_in" >/dev/null
[ -d "$work/iso/ota_v0" ] || { echo "$1 does not look like an AP80 Pro Max update (no ota_v0)" >&2; exit 1; }
cat "$work/iso/ota_v0"/xImage.[0-9]* > "$work/xImage"
cat "$work/iso/ota_v0"/rootfs.squashfs.[0-9]* > "$work/rootfs.squashfs"
unsquashfs -f -d "$work/rootfs" "$work/rootfs.squashfs" >/dev/null
root="$work/rootfs"

# What makes this an AP80 Pro Max image of the kind this was written against.
# Anything else stops here rather than producing something that might not boot.
init="$root/etc/init.d/S92_03_start_music_player"
for f in "$init" "$root/usr/bin/bootmode.sh" "$root/etc/init.d/S11jpeg_display_shell"; do
    [ -f "$f" ] || { echo "Unexpected firmware: ${f#$root} is missing." >&2; exit 1; }
done
grep -q 'ota:kernel2' "$root/usr/bin/bootmode.sh" || {
    echo "Unexpected firmware: bootmode.sh does not arm recovery the known way." >&2; exit 1; }
grep -q '/usr/bin/hiby_player.sh' "$init" || {
    echo "Unexpected firmware: S92_03_start_music_player does not start hiby_player.sh." >&2; exit 1; }

echo "==> replacing the player"
rm -f "$root/usr/bin/hiby_player" "$root/usr/bin/bootloader.rb" "$root/usr/bin/hiby_player.sh"
install -m 0755 "$player" "$root/usr/bin/sonix_player"
install -m 0755 "$launch" "$root/usr/bin/sonix_launch"

# The launcher. What sonix.sh does before it starts Sonix from the card (the
# environment Sonix was developed in on this player), then the R1's way of
# running it: sonix_launch waits for the player and reboots when it exits.
cat > "$root/usr/bin/sonix_player.sh" << 'EOS'
#!/bin/sh
# Starts Sonix Player, installed in place of HiBy OS (ap80/make_internal_upt.sh).

killall    sonix_player >/dev/null 2>&1
killall -9 sonix_player >/dev/null 2>&1

# The folders the card and USB drives are mounted on. HiBy's sys_server mounts
# the card on /data/mnt/sd_0 and creates only the last folder; HiBy's player
# made the rest, and a factory reset (rm -rf /data/*) took them away.
mkdir -p /data/mnt/sd_0 /data/mnt/usb 2>/dev/null

# The way back that does not need Sonix to work: a card carrying ap80max.upt
# (e.g. the stock firmware) and an empty file restore-firmware.txt flashes that
# file through the recovery system, the same way Sonix's own "Update firmware"
# does. The flag is deleted first, so it happens once.
restore_from() {
    [ -f "$1/ap80max.upt" ] && [ -f "$1/restore-firmware.txt" ] || return 1
    rm -f "$1/restore-firmware.txt"
    sync
    /usr/bin/bootmode.sh Recovery
    sync
    reboot
    sleep 30
}

# The user's own streaming keys and their copy of HiBy's player (for its Qobuz
# and Tidal keys), from the root of the card into the player's memory, before
# Sonix starts and reads them (src/system/streaming/streamkeys.h). Sonix checks
# the card itself too, but it mounts the card only after loading the keys.
same_file() {
    [ -f "$2" ] || return 1
    [ $(($(wc -c < "$1"))) -eq $(($(wc -c < "$2"))) ] || return 1
    [ "$(md5sum < "$1")" = "$(md5sum < "$2")" ]
}
import_one() {  # import_one <file on card> <copy> <max bytes>
    [ -f "$1" ] || return 0
    size=$(($(wc -c < "$1")))
    [ "$size" -gt 0 ] && [ "$size" -le "$3" ] || return 0
    same_file "$1" "$2" && return 0
    mkdir -p /usr/data/sonix
    if cp "$1" "$2.tmp" && chmod 600 "$2.tmp" && mv "$2.tmp" "$2"; then
        sync
    else
        rm -f "$2.tmp"
    fi
}
import_from() {
    import_one "$1/streaming-keys.ini" /usr/data/sonix/streaming-keys.ini 16384
    # Only a 32-bit little-endian MIPS executable, as the stock player is.
    p="$1/hiby_player"
    if [ -f "$p" ] && [ "$(head -c 4 "$p" | od -An -c | tr -d ' ')" = "177ELF" ] &&
       [ "$(dd if="$p" bs=1 skip=18 count=2 2>/dev/null | od -An -tx1 | tr -d ' ')" = "0800" ]; then
        import_one "$p" /usr/data/sonix/hiby_player 25165824
    fi
}

n=0
while [ $n -lt 15 ]; do
    for d in /data/mnt/sd_0 /usr/data/mnt/sd_0 /mnt/sd_0; do
        grep -q " $d " /proc/mounts && { restore_from "$d"; import_from "$d"; n=99; break; }
    done
    [ -b /dev/mmcblk0p1 ] || [ -b /dev/mmcblk0 ] || break
    [ $n -lt 99 ] || break
    n=$((n + 1))
    sleep 0.2
done
if [ $n -ne 99 ]; then
    # Nothing has mounted the card (firmware without the Rockbox hotplug
    # rule): look for ourselves, then leave it to Sonix, which mounts it.
    mkdir -p /tmp/sdcheck
    for dev in /dev/mmcblk0p1 /dev/mmcblk0; do
        [ -b "$dev" ] || continue
        if mount -o rw "$dev" /tmp/sdcheck 2>/dev/null; then
            restore_from /tmp/sdcheck
            import_from /tmp/sdcheck
            umount /tmp/sdcheck
            break
        fi
    done
fi

# As sonix.sh does on this player: the stock Bluetooth stack started at boot
# is put down, and Sonix brings up its own.
/usr/bin/bt_suspend >/dev/null 2>&1
killall bluealsa bt-agent bluetoothd >/dev/null 2>&1

ulimit -s 1024
export MALLOC_ARENA_MAX=1
cd /tmp

[ -x /usr/bin/sonix_launch ] && exec /usr/bin/sonix_launch /usr/bin/sonix_player
/usr/bin/sonix_player

sleep 1
reboot
EOS
chmod 0755 "$root/usr/bin/sonix_player.sh"
sed -i 's#/usr/bin/hiby_player\.sh#/usr/bin/sonix_player.sh#g' "$init"

# The factory reset (/usr/bin/recovery_all.sh, run at boot by S39) empties
# /data with rm -rf. /data/mnt holds the mount points of the microSD card and
# USB drives: if anything were mounted there by then, it would be erased. Skip
# it in both of the script's ways of deleting.
rec="$root/usr/bin/recovery_all.sh"
python3 - "$rec" << 'PY'
import sys
p = sys.argv[1]
s = open(p).read()
old1 = "\t\tif [ \"$file\" != 'usrlocal_media.db' ];then\n"
new1 = "\t\tif [ \"$file\" != 'usrlocal_media.db' ] && [ \"$file\" != 'mnt' ];then\n"
old2 = "else\n\trm -rf /data/*\n"
new2 = ("else\n"
        "\t# Sonix: never /data/mnt, where the card and USB drives are mounted\n"
        "\tfor file in `ls /data/`\n"
        "\tdo\n"
        "\t\tif [ \"$file\" != 'mnt' ];then\n"
        "\t\t\trm -rf \"/data/\"$file\n"
        "\t\tfi\n"
        "\tdone\n")
assert s.count(old1) == 1 and s.count(old2) == 1, "recovery_all.sh has changed"
s = s.replace(old1, new1).replace(old2, new2)
open(p, "w").write(s)
PY
grep -q "rm -rf /data/\*" "$rec" && { echo "$rec still empties /data/mnt" >&2; exit 1; }
grep -q 'hiby_player' "$init" && { echo "$init still mentions hiby_player" >&2; exit 1; }
chmod 0755 "$init"

echo "==> resources"
res="$root/usr/resource/sonix"
rm -rf "$res"
mkdir -p "$res"
cp -r "$base_res/." "$res/"
# The AP80 overlay without the extras (icons/, fonts/custom/): those go to the
# extras package below.
( cd "$overlay" && find . -type f ! -path './icons/*' ! -path './fonts/custom/*' -print0 ) |
    ( cd "$overlay" && xargs -0 -I{} cp --parents {} "$res/" )
# Root certificates for HTTPS, read first from here (src/system/net/tls.c).
if [ -n "${CACERT:-}" ] && [ -f "$CACERT" ]; then
    cp "$CACERT" "$res/cacert.pem"
else
    curl -fsSL -o "$res/cacert.pem" https://curl.se/ca/cacert.pem
fi
# A plain keys file must not be in an image anybody can unpack.
rm -f "$res/components/streaming-keys.ini"

# system-info.json: the version and where updates come from.
python3 - "$res/components/system-info.json" "$version" "$ota_repo" << 'PY'
import json, sys, time
path, version, repo = sys.argv[1:4]
info = json.load(open(path))
assert info.get("device-name") == "Hidizs AP80 Pro Max", info.get("device-name")
info["OS_version"] = version
info["build_version"] = "internal-" + time.strftime("%d%m%Y%H%M")
info["ota-repo"] = repo
json.dump(info, open(path, "w"), indent=4)
open(path, "a").write("\n")
PY
cat "$res/components/system-info.json"

# The stock interface's own resources: nothing reads them once the stock player
# is gone. Not usr/resource/bt_name and hostname, which the system still uses.
for d in usr/resource/fonts usr/resource/litegui usr/resource/str usr/resource/layout usr/resource/unicode; do
    rm -rf "${root:?}/$d"
done

chmod -R go+rX "$res"
find "$root" \( -name '.DS_Store' -o -name '._*' \) -type f -delete

echo "==> rootfs"
mkdir -p "$work/out/ota_v0"
mksquashfs "$root" "$work/new.squashfs" -comp lzo -all-root -noappend >/dev/null
size=$(stat -c%s "$work/new.squashfs")
echo "    rootfs.squashfs: $size bytes of $ROOTFS_MAX ($(( (ROOTFS_MAX - size) / 1024 )) KiB to spare)"
[ "$size" -le "$ROOTFS_MAX" ] || {
    echo "rootfs.squashfs is $((size - ROOTFS_MAX)) bytes larger than the rootfs partition." >&2; exit 1; }

echo "==> ap80max.upt"
cd "$work/out/ota_v0"
chunks() {  # chunks <file> <name>: 512 KiB pieces, each named after the md5 of the one before
    local file="$1" name="$2" md5 next part
    split -b 512k "$file" --numeric-suffixes=0 -a 4 "$name."
    md5=($(md5sum "$file"))
    local list="ota_md5_$name.$md5"
    for part in $(ls "$name".[0-9]* | sort); do
        next=($(md5sum "$part"))
        echo "$next" >> "$list"
        mv "$part" "$part.$md5"
        md5=$next
    done
}
chunks "$work/new.squashfs" rootfs.squashfs
chunks "$work/xImage" xImage
rootfs_md5=($(md5sum "$work/new.squashfs"))
ximage_md5=($(md5sum "$work/xImage"))
cat > ota_update.in << EOS
ota_version=0

img_type=kernel
img_name=xImage
img_size=$(stat -c%s "$work/xImage")
img_md5=$ximage_md5

img_type=rootfs
img_name=rootfs.squashfs
img_size=$size
img_md5=$rootfs_md5

EOS
echo > ota_v0.ok
echo "current_version=0" > ../ota_config.in
cd "$here"
rm -f "$out/ap80max.upt"
genisoimage -quiet -f -U -J -joliet-long -r -allow-lowercase -allow-multidot \
    -input-charset utf-8 -o "$out/ap80max.upt" "$work/out/"

echo "==> sonix-ap80-extras.zip"
python3 - "$overlay" "$version" "$out/sonix-ap80-extras.zip" << 'PY'
import os, sys, zipfile
src, version, dst = sys.argv[1:4]
with zipfile.ZipFile(dst, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    z.writestr("sonix-extras/VERSION", version + "\n")
    for top in ("icons", os.path.join("fonts", "custom")):
        for dirpath, dirs, files in os.walk(os.path.join(src, top)):
            dirs.sort()
            for name in sorted(files):
                full = os.path.join(dirpath, name)
                z.write(full, "sonix-extras/" + os.path.relpath(full, src).replace(os.sep, "/"))
PY

# Whoever ran this with sudo gets the results.
if [ -n "${SUDO_UID:-}" ]; then
    chown -R "$SUDO_UID:${SUDO_GID:-$SUDO_UID}" "$out"
fi
echo
echo "Done:"
echo "  $out/ap80max.upt            md5 $(md5sum "$out/ap80max.upt" | cut -d' ' -f1)"
echo "  $out/sonix-ap80-extras.zip"
