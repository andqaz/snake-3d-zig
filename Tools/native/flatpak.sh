#!/bin/bash
# Упаковывает релизный архив Unreal и значок ZIG в автономный Flatpak.
# Использует существующие бинарники каждой архитектуры и ограничивает доступ каталогом профиля.
set -euo pipefail

archive=$(realpath "${1:?Укажите архив Linux}")
icon=$(realpath "${2:?Укажите PNG 256x256}")
case $(basename "$archive") in
    ZIG-Linux-x86_64.tar.gz) arch=x86_64; platform=Linux; machine=x86-64 ;;
    ZIG-Linux-aarch64.tar.gz) arch=aarch64; platform=LinuxArm64; machine=aarch64 ;;
    *) echo 'Неизвестная архитектура архива ZIG' >&2; exit 1 ;;
esac

id=io.github.andqaz.Snake3DZig
runtime=26.08
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
build=$work/build
files=$build/files
mkdir -p "$files/bin" "$build/var"
tar -xzf "$archive" -C "$files"
# При выпуске включаем локализованные заметки из распакованного архива Notes.
if [[ -d notes ]]; then cp -r notes "$files/ZIG/ReleaseNotes"; fi
binary=$files/ZIG/Snake/Binaries/$platform/Snake-$platform-Shipping
test -x "$binary"
test -x "$files/ZIG/Snake.sh"
test -s "$files/ZIG/LICENSE.md"
file "$binary" | grep -F 'ELF 64-bit' | grep -F "$machine"
install -Dm644 "$icon" "$files/share/icons/hicolor/256x256/apps/$id.png"
cat > "$files/bin/zig" <<'LAUNCH'
#!/bin/sh
# Unreal хранит записи и настройки в каталоге приложения Flatpak.
set -eu
exec /app/ZIG/Snake.sh -SaveToUserDir "-UserDir=$XDG_DATA_HOME/ZIG" "$@"
LAUNCH
chmod 755 "$files/bin/zig"
mkdir -p "$files/share/applications"
cat > "$files/share/applications/$id.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=Snake 3D: ZIG
Name[ru]=Змейка 3D: ZIG
Name[kk]=Жылан 3D: ZIG
Exec=zig
Icon=$id
Categories=Game;LogicGame;
Terminal=false
DESKTOP
cat > "$build/metadata" <<METADATA
[Application]
name=$id
runtime=org.freedesktop.Platform/$arch/$runtime
sdk=org.freedesktop.Sdk/$arch/$runtime
METADATA
flatpak build-finish --command=zig --share=ipc --socket=x11 --socket=wayland \
    --socket=pulseaudio --device=dri --device=input "$build"
flatpak build-export --arch="$arch" "$work/repo" "$build" stable
flatpak build-bundle --arch="$arch" --runtime-repo=https://dl.flathub.org/repo/flathub.flatpakrepo \
    "$work/repo" "ZIG-Linux-$arch.flatpak" "$id" stable
