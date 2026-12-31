#!/bin/sh
# Общая точка входа архивной игры, DEB и Snap. В VMware без проброшенной
# видеокарты Unreal требует явного разрешения программного Vulkan и SM5.
set -eu
root=$(dirname "$(readlink -f "$0")")
vmware=false
for vendor in /sys/class/drm/card[0-9]*/device/vendor; do
    [ -r "$vendor" ] || continue
    if ! read -r id < "$vendor" || [ "$id" != '0x15ad' ]; then
        vmware=false
        break
    fi
    vmware=true
done
if [ "$vmware" = true ]; then
    set -- -AllowSoftwareRendering -sm5 "$@"
fi
platform=Linux
if [ -d "$root/Snake/Binaries/LinuxArm64" ]; then platform=LinuxArm64; fi
exec "$root/Snake/Binaries/$platform/Snake-$platform-Shipping" "$@"
