# Isolated PC guest. Resolve each card by block capacity before exposing Sony aliases.
slot_a=
slot_b=
attempt=0
while [ -z "$slot_a" ] || [ -z "$slot_b" ]; do
    slot_a=
    slot_b=
    for disk in /sys/class/block/*; do
        name=${disk##*/}
        case "$name" in mmcblk[0-9]) part=${name}p1 ;; sd[a-z]|vd[a-z]) part=${name}1 ;; *) continue ;; esac
        [ -b "/dev/$part" ] || continue
        sectors=$(cat "$disk/size")
        case "$sectors" in
            1048576) [ -z "$slot_a" ] || exit 1; slot_a=$name; part_a=$part ;;
            2097152) [ -z "$slot_b" ] || exit 1; slot_b=$name; part_b=$part ;;
        esac
    done
    if [ -z "$slot_a" ] || [ -z "$slot_b" ]; then
        attempt=$((attempt + 1))
        if [ "$attempt" -ge 160 ]; then
            echo "A7M3_PC_DUAL_SD_MISSING raw_a=$slot_a raw_b=$slot_b"
            exit 1
        fi
        sleep 0.1
    fi
done
[ "$slot_a" != "$slot_b" ] || exit 1
ln -s "$slot_a" /dev/mmca || exit 1
ln -s "$part_a" /dev/mmcaa || exit 1
ln -s "$slot_b" /dev/mmcb || exit 1
ln -s "$part_b" /dev/mmcba || exit 1
mkdir -p /mnt/a7-pc-card-check || exit 1
for pair in "1:$part_b" "2:$part_a"; do
    number=${pair%%:*}
    device=${pair#*:}
    mount -t vfat -o ro "/dev/$device" /mnt/a7-pc-card-check || exit 1
    [ -d /mnt/a7-pc-card-check/DCIM ] || exit 1
    echo "A7M3_PC_SD_FAT_READ_OK slot=$number device=$device"
    df -k /mnt/a7-pc-card-check
    umount /mnt/a7-pc-card-check || exit 1
done
echo "A7M3_PC_DUAL_SD_READY slot1=$slot_b sectors1=2097152 partition1=$part_b slot2=$slot_a sectors2=1048576 partition2=$part_a"
echo A7M3_PC_VIRTUAL_SD_RAW_ALIASES_READY
