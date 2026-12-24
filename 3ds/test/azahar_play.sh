#!/bin/sh
# Plays an input script in the real gba-ds.3dsx in Azahar, on a virtual display, with the heap a console's Homebrew
# Launcher gives (host.c keeps it to that there): run inside the linuxserver/azahar image, as root, with the repo at
# /repo, one game's ROM in /roms, what goes into sdmc:/3ds/gba-ds at /sd (play.txt, the input script, and the states it
# loads) and /out for the log and the screenshots. .github/workflows/3ds-azahar.yml runs it.
set -u
SD="$HOME/.local/share/azahar-emu/sdmc"
mkdir -p "$SD/3ds/gba-ds" "$SD/roms/gba" /out/fb
cp /roms/* "$SD/roms/gba/"
cp -r /sd/. "$SD/3ds/gba-ds/"
printf 'rom_dir = /roms/gba\nscale = fit\nmap_scale = fit\nrewind = 0\nquick_bar_hint = 0\ninput_script = /3ds/gba-ds/play.txt\n' > "$SD/3ds/gba-ds/gba-ds.cfg"
# (the image has shown its window with Wayland since: an X server of our own, and Mesa's software OpenGL)
if ! command -v Xvfb > /dev/null; then
	. /etc/os-release; echo "image: $PRETTY_NAME"
	if command -v apt-get > /dev/null; then
		(apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends xvfb libxcb-cursor0 libgl1-mesa-dri libglx-mesa0) > /out/install.log 2>&1
	elif command -v pacman > /dev/null; then
		pacman -Sy --noconfirm xorg-server-xvfb xcb-util-cursor mesa > /out/install.log 2>&1
	fi
	command -v Xvfb || { echo "no Xvfb:"; tail -15 /out/install.log; }
fi
Xvfb :1 -screen 0 1280x960x24 -fbdir /out/fb +extension GLX > /out/xvfb.log 2>&1 &
sleep 2
export DISPLAY=:1 LIBGL_ALWAYS_SOFTWARE=1 QT_QPA_PLATFORM=xcb
# (where the image keeps it has changed: on the PATH, or an unpacked AppImage's AppRun or program)
BIN=$(command -v azahar || command -v azahar-emu || find / -xdev \( -path /proc -o -path /sys -o -path /repo \) -prune -o -type f \
	\( -name azahar -o -name azahar-emu -o -name 'azahar*.AppImage' -o -name AppRun \) -perm -u+x -print 2>/dev/null | sort | head -1)
echo "azahar: ${BIN:-not found}"
if [ -z "$BIN" ]; then
	find / -xdev \( -path /proc -o -path /sys -o -path /repo \) -prune -o -iname '*azahar*' -print 2>/dev/null | head -20
	cat /defaults/autostart 2>/dev/null
fi
"$BIN" "/repo/3ds/ctr/gba-ds.3dsx" > /out/azahar.log 2>&1 &
AZ=$!
LOG="$SD/3ds/gba-ds/log.txt"
i=0
seen=0
while [ $i -lt "${LIMIT:-900}" ]; do
	sleep 1; i=$((i + 1))
	# (the 3DS build can't read its screens back: each SHOT of the script says so in the log, and the emulator's window is
	# copied then)
	n=$(grep -c "^screenshot failed" "$LOG" 2>/dev/null)
	if [ "${n:-0}" -gt $seen ]; then
		seen=$n
		cp /out/fb/Xvfb_screen0 "/out/shot$n.xwd"
	fi
	[ -f "$LOG" ] && grep -q "leaving game" "$LOG" && break
	kill -0 $AZ 2>/dev/null || { echo "azahar ended after $i s"; break; }
done
echo "waited $i s"
sleep 5
cp /out/fb/Xvfb_screen0 /out/end.xwd
cp "$LOG" /out/log.txt 2>/dev/null
cp "$HOME"/.local/share/azahar-emu/log/*.txt /out/azahar_log.txt 2>/dev/null
chmod -R a+rwX /out
