#!/bin/sh
# Собирает строго изолированный Snap из проверенного DEB для Ubuntu amd64 и arm64.
# Требуются snapd, dpkg и значок из каталога play дистрибутива.
set -eu
deb=$(realpath "$1")
icon=$(realpath "$2")
arch=$(dpkg-deb -f "$deb" Architecture)
case "$arch" in
    amd64) platform=Linux ;;
    arm64) platform=LinuxArm64 ;;
    *) exit 1 ;;
esac
test "$(dpkg-deb -f "$deb" Package)" = snake-3d-zig
version=$(dpkg-deb -f "$deb" Version)
src=$(dirname "$(realpath "$0")")
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
dpkg-deb -x "$deb" "$work/deb"
root=$work/root
mkdir -p "$root/bin" "$root/meta/gui" "$root/gnome-platform" "$root/gpu-2404" "$root/data-dir"
mv "$work/deb/opt/ZIG" "$root/app"
test -x "$root/app/Snake/Binaries/$platform/Snake-$platform-Shipping"
test -x "$root/app/Snake.sh"
chmod -R u-s,g-s "$root/app"
install -m755 "$src/start" "$root/bin/start"
install -m644 "$icon" "$root/meta/gui/icon.png"
sed "s/@VERSION@/$version/g;s/@ARCH@/$arch/g" "$src/snap.yaml.in" > "$root/meta/snap.yaml"
cat > "$root/meta/gui/snake-3d-zig.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Snake 3D: ZIG
Name[ru]=Змейка 3D: ZIG
Name[kk]=Жылан 3D: ZIG
Exec=snake-3d-zig
Icon=${SNAP}/meta/gui/icon.png
Categories=Game;LogicGame;
Terminal=false
DESKTOP
snap pack --compression=xz "$root" .
