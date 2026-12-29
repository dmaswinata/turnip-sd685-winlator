#!/system/bin/sh
# Thermal unlock + CPU clock limit for Snapdragon 685 (Adreno 610)

# 1) Clear cooling device states (stop forced thermal throttling)
for d in /sys/class/thermal/cooling_device*; do
    [ -e "$d/cur_state" ] && echo 0 > "$d/cur_state"
done

# 2) Apply CPU clock limits from cpu_clock_limit.conf
CONF="$MODPATH/cpu_clock_limit.conf"
[ -f "$CONF" ] || CONF="/data/adb/sd685_cpu_clock_limit.conf"
if [ -f "$CONF" ]; then
    while read policy value; do
        [ -z "$policy" ] && continue
        for f in /sys/devices/system/cpu/cpu*/cpufreq/policy*; do
            [ -e "$f" ] || continue
            [ "$(basename "$f")" = "$policy" ] || continue
            echo "$value" > "$f/scaling_max_freq"
        done
    done < "$CONF"
fi
