#!/bin/bash
# Собирает пакет Ubuntu из архива Unreal Shipping, созданного package.py.
# Назначает рабочий каталог для профиля игрока, проверяет ELF и устанавливает значок.
set -euo pipefail
archive=$(realpath "${1:?Укажите архив Linux}")
icon=$(realpath "${2:?Укажите значок PNG}")
version=${3:?Укажите версию игры}
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
root=$work/deb
name=snake-3d-zig
mkdir -p "$root"/{opt,DEBIAN,usr/bin,usr/share/applications,usr/share/icons/hicolor/256x256/apps}
tar -xzf "$archive" -C "$root/opt"
# При выпуске включаем локализованные заметки из распакованного архива Notes.
if [[ -d notes ]]; then cp -r notes "$root/opt/ZIG/ReleaseNotes"; fi
arch=amd64
platform=Linux
machine=x86-64
if [[ -d $root/opt/ZIG/Snake/Binaries/LinuxArm64 ]]; then
    arch=arm64
    platform=LinuxArm64
    machine=aarch64
fi
binary=$root/opt/ZIG/Snake/Binaries/$platform/Snake-$platform-Shipping
test -x "$binary"
test -x "$root/opt/ZIG/Snake.sh"
file "$binary" | grep -F 'ELF 64-bit' | grep -F "$machine"
test -s "$root/opt/ZIG/LICENSE.md"
install -m644 "$icon" "$root/usr/share/icons/hicolor/256x256/apps/$name.png"
cat > "$root/usr/bin/$name" <<'LAUNCH'
#!/bin/sh
# Исполняемые файлы в /opt неизменяемы. Настройки Unreal хранятся в профиле игрока.
set -eu
exec /opt/ZIG/Snake.sh -SaveToUserDir "$@"
LAUNCH
chmod 755 "$root/usr/bin/$name"
cat > "$root/usr/share/applications/$name.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=Snake 3D: ZIG
Name[ru]=Змейка 3D: ZIG
Name[kk]=Жылан 3D: ZIG
Exec=$name
Icon=$name
Categories=Game;LogicGame;
Terminal=false
DESKTOP
cat > "$root/DEBIAN/control" <<CONTROL
Package: $name
Version: $version
Section: games
Priority: optional
Architecture: $arch
Maintainer: Andrey Komarov <138860524+andqaz@users.noreply.github.com>
Installed-Size: $(du -sk "$root/opt" | cut -f1)
Depends: libc6, libstdc++6, libvulkan1, libx11-6, libxrandr2, libxi6, libxcursor1, libxinerama1, libpulse0, libasound2t64 | libasound2
Homepage: https://andqaz.github.io/snake-3d-zig/
Description: Snake 3D: ZIG for Linux on Unreal Engine
 Guide a snake through five living habitats and collect 35 fruits.
 Includes local records and 21 languages.
 Requires a Vulkan graphics driver.
CONTROL
dpkg-deb --root-owner-group -Zxz -z5 --build "$root" "$work/native.deb"
dpkg-deb -I "$work/native.deb"
mv "$work/native.deb" ZIG-Ubuntu-$arch.deb
sha256sum ZIG-Ubuntu-$arch.deb > ZIG-Ubuntu-$arch.deb.sha256
