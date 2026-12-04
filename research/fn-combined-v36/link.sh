#!/bin/sh
set -eu
lab=$1
source_root=$2
stock_root=$3
[ "$(readlink /proc/self/ns/mnt)" != "$(readlink /proc/1/ns/mnt)" ]
mount -t tmpfs -o size=1m,mode=0755 tmpfs "$lab/mnt"
mkdir "$lab/mnt/date-source" "$lab/mnt/date-stock"
mount --bind "$source_root" "$lab/mnt/date-source"
mount --bind "$stock_root" "$lab/mnt/date-stock"
mount -o remount,bind,ro "$lab/mnt/date-stock"
[ "$source_root" -ef "$lab/mnt/date-source" ]
[ "$stock_root" -ef "$lab/mnt/date-stock" ]
chroot "$lab" /bin/bash -se <<'LINK'
source=/mnt/date-source
stock=/mnt/date-stock
tools=/project/work/armv7-eabihf--glibc--stable-2020.08-1/bin
names=(fnq_component horizontal_belt fnq_mode_manager menu_event stock_widget menu_tap freestanding_memory)
objects=()
for name in "${names[@]}"; do objects+=("$source/out/objects/$name.o"); done
artifact="$source/out/liba7m3_fn_quick404.so"
"$tools/arm-linux-ld.bfd" -m armelf_linux_eabi -shared -z now \
  -z combreloc --hash-style=both --no-as-needed --soname liba7m3_fn_quick404.so \
  -T "$source/relocs-adjacent.ld" --version-script="$source/src/fnq_component.map" \
  "${objects[@]}" "$stock/libObj.so" "$stock/viewUnified2.so" \
  "$stock/viewUnified4.so" "$stock/viewUnified6.so" "$source/out/stock/libgcc_s.so.1" \
  -o "$artifact"
"$tools/arm-linux-readelf" -h -d -l -S -r --dyn-syms --wide "$artifact" >"$source/out/arm-readelf.txt"
LINK
