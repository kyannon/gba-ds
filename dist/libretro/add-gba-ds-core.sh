#!/bin/bash
# Adds the GBA DS libretro core (gba_ds) to EmulationStation's GBA cores on
# ROCKNIX, by writing es_systems_gbadscore.cfg: a copy of the GBA system's
# command and emulator list with gba_ds added to RetroArch's cores, which
# EmulationStation merges into its GBA system. Delete that file to undo.
ES=/storage/.config/emulationstation
SRC="$ES/es_systems.cfg"
[ -f "$SRC" ] || SRC=/usr/config/emulationstation/es_systems.cfg
OUT="$ES/es_systems_gbadscore.cfg"
if [ -f "$ES/es_systems_gbads.cfg" ]; then
	echo "GBA DS's own EmulationStation file ($ES/es_systems_gbads.cfg) is there: add the core to it instead." >&2
	exit 1
fi
awk -v src="$SRC" '
/<system>/ { inSys = 1; n = 0 }
inSys { lines[++n] = $0 }
/<\/system>/ && inSys {
	inSys = 0
	isGba = 0
	for (i = 1; i <= n; i++) if (lines[i] ~ /<name>gba<\/name>/) isGba = 1
	if (!isGba || done) next
	done = 1
	print "<?xml version=\"1.0\"?>"
	print "<!-- The GBA DS libretro core (gba_ds) in RetroArch'"'"'s GBA cores, from " src ". Delete this file to undo. -->"
	print "<systemList>"
	print "\t<system>"
	print "\t\t<name>gba</name>"
	inCmd = 0; inEmus = 0; inRa = 0; added = 0
	for (i = 1; i <= n; i++) {
		l = lines[i]
		if (l ~ /<command>/) inCmd = 1
		if (inCmd) print l
		if (l ~ /<\/command>/) inCmd = 0
		if (l ~ /<emulators>/) inEmus = 1
		if (inEmus) {
			if (l ~ /<core[ >]/ && l ~ />gba_ds</) added = 1
			print l
			if (l ~ /<emulator / && l ~ /name="retroarch"/) inRa = 1
			if (inRa && l ~ /<cores>/ && !added) { print "\t\t\t\t\t<core>gba_ds</core>"; added = 1 }
			if (l ~ /<\/emulator>/) inRa = 0
		}
		if (l ~ /<\/emulators>/) inEmus = 0
	}
	print "\t</system>"
	print "</systemList>"
}
END { if (!done) exit 2 }
' "$SRC" > "$OUT.new"
rc=$?
if [ $rc -ne 0 ] || ! grep -q "<core>gba_ds</core>" "$OUT.new" || ! grep -q "<command>" "$OUT.new"; then
	echo "Couldn't find a GBA system with RetroArch cores in $SRC; nothing written." >&2
	rm -f "$OUT.new"
	exit 1
fi
mv "$OUT.new" "$OUT"
echo "Wrote $OUT from $SRC:"
cat "$OUT"
echo "Restart EmulationStation, then pick retroarch / gba_ds as a GBA game's emulator and core."
