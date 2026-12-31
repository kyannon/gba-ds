#include "patchlist.h"
#include "i18n.h"
#include "patch.h"
#include "update.h"

#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

uint32_t doCrc32(const void* buf, size_t size); /* (libmgba's: its header wants zlib.h) */

PatchChoice patchChoice, patchStarted;
char patchDir[1024];
int nPatchRows, patchSel;
static const char* plRom = "";
static char plCode[5];
static uint32_t plFileCrc;
static int plShape[2][2], nPlShapes;
static bool lookAgain = true; /* patchlist_available's answer is to be worked out again */

void patchlist_set(const char* rom, const char* code, uint32_t fileCrc) {
	plRom = rom;
	snprintf(plCode, sizeof(plCode), "%s", code);
	plFileCrc = fileCrc;
}
void patchlist_shapes(int shape[][2], int n) {
	n = n < 2 ? n : 2;
	if (n == nPlShapes && !memcmp(plShape, shape, sizeof(plShape[0]) * (size_t) n)) return;
	nPlShapes = n;
	memcpy(plShape, shape, sizeof(plShape[0]) * (size_t) n);
	lookAgain = true; /* (WS-6: another widescreen patch may fit) */
}

PatchInfo patchInfo[PATCH_ROWS];
int nPatchInfo;
bool patchBesideAt0; /* patchInfo[0] is the file beside the ROM */
PatchRow patchRows[PATCH_ROWS_ALL];

static PatchRow* patch_row_add(int kind, const char* file, const char* label, const char* note, bool usable) {
	if (nPatchRows >= PATCH_ROWS_ALL) return NULL;
	PatchRow* r = &patchRows[nPatchRows++];
	memset(r, 0, sizeof(*r));
	r->kind = kind;
	r->order = -1;
	snprintf(r->file, sizeof(r->file), "%s", file ? file : "");
	snprintf(r->label, sizeof(r->label), "%s", label);
	snprintf(r->note, sizeof(r->note), "%s", note ? note : "");
	r->usable = usable;
	return r;
}

static int patch_name_cmp(const void* a, const void* b) {
	return strcasecmp((const char*) a, (const char*) b);
}

static uint8_t* patch_file_read(const char* path, size_t* n) {
	*n = 0;
	uint8_t* p = NULL;
	FILE* f = fopen(path, "rb");
	if (!f) return NULL;
	fseek(f, 0, SEEK_END);
	long len = ftell(f);
	rewind(f);
	if (len > 0 && len <= 64L * 1024 * 1024 && (p = malloc((size_t) len)) && fread(p, 1, (size_t) len, f) == (size_t) len)
		*n = (size_t) len;
	else {
		free(p);
		p = NULL;
	}
	fclose(f);
	return p;
}

/* the bytes out changes from rom (gaps under 16 bytes joined; past rom's end, all) */
static void patch_ranges(const uint8_t* rom, size_t romN, const uint8_t* out, size_t outN, PatchInfo* pi) {
	int cap = 0;
	size_t n = romN < outN ? romN : outN;
	for (size_t i = 0; i < n;) {
		if (rom[i] == out[i]) {
			++i;
			continue;
		}
		size_t j = i + 1, same = 0;
		while (j < n && same < 16) {
			same = rom[j] == out[j] ? same + 1 : 0;
			++j;
		}
		ByteRange br = { (uint32_t) i, (uint32_t) (j - same) };
		if (pi->nRanges == cap) {
			cap = cap ? cap * 2 : 64;
			ByteRange* nr = realloc(pi->ranges, sizeof(ByteRange) * (size_t) cap);
			if (!nr) return;
			pi->ranges = nr;
		}
		pi->ranges[pi->nRanges++] = br;
		i = j;
	}
	if (outN > romN) {
		ByteRange* nr = realloc(pi->ranges, sizeof(ByteRange) * (size_t) (pi->nRanges + 1));
		if (!nr) return;
		pi->ranges = nr;
		pi->ranges[pi->nRanges++] = (ByteRange) { (uint32_t) romN, (uint32_t) outN };
	}
}

static bool patch_overlap(const PatchInfo* a, const PatchInfo* b) {
	int i = 0, j = 0;
	while (i < a->nRanges && j < b->nRanges) {
		if (a->ranges[i].to <= b->ranges[j].from) ++i;
		else if (b->ranges[j].to <= a->ranges[i].from) ++j;
		else return true;
	}
	return false;
}

/* what a ROM the patches made is ("Tested romhack: ..." / "Untested ...") */
static void patch_result_text(const uint8_t* out, size_t outN, char* note, size_t size) {
	const char* name = NULL;
	switch (profile_dump(plCode, doCrc32(out, outN), &name)) {
	case DUMP_MOD_TESTED: snprintf(note, size, tr("Tested romhack (%s)"), name); break;
	case DUMP_MOD: snprintf(note, size, tr("Known romhack (%s), untested"), name); break;
	case DUMP_TESTED:
	case DUMP_OFFICIAL: snprintf(note, size, tr("Turns this ROM into another official release (%s)"), name ? name : ""); break;
	default: snprintf(note, size, tr("Untested, so the second screen may not work with it")); break;
	}
}

/* a known patch's kind (docs/patches.md's first column), in the interface's language */
static const char* patch_kind(const KnownPatch* k) {
	if (!strcmp(k->kind, "audio")) return trc("patch kind", "audio");
	if (!strcmp(k->kind, "color")) return trc("patch kind", "color");
	if (!strcmp(k->kind, "difficulty")) return trc("patch kind", "difficulty");
	if (!strcmp(k->kind, "font")) return trc("patch kind", "font");
	if (!strcmp(k->kind, "full screen")) return trc("patch kind", "full screen");
	if (!strcmp(k->kind, "romhack")) return trc("patch kind", "romhack");
	if (!strcmp(k->kind, "translation")) return trc("patch kind", "translation");
	if (!strcmp(k->kind, "voice removal")) return trc("patch kind", "voice removal");
	return k->kind;
}

/* a known patch's note when it goes on the ROM it's made for */
static void patch_known_text(const KnownPatch* k, const uint8_t* out, size_t outN, char* note, size_t size) {
	const char* name = NULL;
	DumpKind d = out ? profile_dump(plCode, doCrc32(out, outN), &name) : DUMP_MODIFIED;
	if (d == DUMP_MOD_TESTED) snprintf(note, size, tr("Known %s patch, tested (%s)"), patch_kind(k), k->name);
	else snprintf(note, size, tr("Known %s patch, untested (%s). The second screen may not work with it"), patch_kind(k), k->name);
}

/* what a patch does to this ROM, on its own */
static void patch_describe(const uint8_t* rom, size_t romN, uint32_t romCrc, const char* path, PatchInfo* pi) {
	size_t pn = 0;
	uint8_t* p = patch_file_read(path, &pn);
	uint8_t* out = NULL;
	size_t outN = 0;
	int r = pn && rom ? patch_apply(p, pn, rom, romN, &out, &outN) : PATCH_UNREADABLE;
	/* known (docs/patches.md)? Made for this ROM? */
	pi->known = NULL;
	pi->nBases = 0;
	pi->baseOk = false;
	const KnownPatch* k;
	for (int i = 0; pn && (k = profile_patch(p, pn, i)); ++i) {
		if (strncmp(k->code, plCode, 4) && k->code[0]) continue; /* (another game's, with the same file) */
		if (!pi->known) pi->known = k;
		if (!k->base || k->base == romCrc) pi->baseOk = true, pi->known = k;
		else if (pi->nBases < 8) pi->bases[pi->nBases++] = k->base;
	}
	bool compressed = pn && patch_xdelta_compressed(p, pn);
	free(p);
	pi->usable = r == PATCH_APPLIED;
	if (pi->known && r == PATCH_APPLIED) patch_known_text(pi->known, out, outN, pi->okNote, sizeof(pi->okNote));
	const char* has = NULL; /* (GEN-9: what a known patched ROM file already has in it) */
	const DumpKind hasKind = r == PATCH_WRONG_ROM && pi->known ? profile_dump(plCode, romCrc, &has) : DUMP_UNLISTED;
	if (r == PATCH_WRONG_ROM && pi->known && has && (hasKind == DUMP_MOD || hasKind == DUMP_MOD_TESTED)) {
		snprintf(pi->note, sizeof(pi->note),
		         tr("Known %s patch (%s), made for %s, and this ROM file already has %s in it. To have both, use the unchanged ROM and switch "
		            "both on here"),
		         patch_kind(pi->known), pi->known->name, pi->known->baseName, has);
		fprintf(stderr, "patches: %s: made for %s, and this ROM file already has %s in it\n", pi->file, pi->known->baseName, has);
	} else if (r == PATCH_WRONG_ROM && pi->known) {
		snprintf(pi->note, sizeof(pi->note), tr("Known %s patch (%s), made for %s, so it can't be switched on for this ROM"), patch_kind(pi->known),
		         pi->known->name, pi->known->baseName);
	} else if (r == PATCH_WRONG_ROM) {
		snprintf(pi->note, sizeof(pi->note), tr("Made for another version of the game, so it can't be switched on for this ROM"));
	} else if (r != PATCH_APPLIED && compressed) {
		snprintf(pi->note, sizeof(pi->note),
		         tr("This xdelta is compressed, which GBA DS can't read. Patch the ROM with it first, or make it again without compression (xdelta3 -S none)"));
	} else if (r != PATCH_APPLIED) {
		snprintf(pi->note, sizeof(pi->note), tr("Can't be read. It's not a patch, or it's damaged"));
	} else if (pi->known && !pi->baseOk) {
		/* an IPS can't say which ROM it's for: the list knows */
		snprintf(pi->note, sizeof(pi->note), tr("Known %s patch (%s), made for %s. This ROM is another version, so it may break the game"),
		         patch_kind(pi->known), pi->known->name, pi->known->baseName);
	} else if (pi->known) {
		snprintf(pi->note, sizeof(pi->note), "%s", pi->okNote);
	} else {
		patch_result_text(out, outN, pi->note, sizeof(pi->note));
	}
	if (r == PATCH_APPLIED) patch_ranges(rom, romN, out, outN, pi);
	memset(&pi->wide, 0, sizeof(pi->wide));
	if (r == PATCH_APPLIED && emu_wide_parse(out, outN, &pi->wide) && !pi->known) {
		snprintf(pi->note, sizeof(pi->note), tr("GBA DS widescreen patch, the game at %d:%d (%d x %d). Only one widescreen patch can be on at a time"),
		         pi->wide.num, pi->wide.den, pi->wide.w, pi->wide.h);
	}
	free(out);
}

PatchInfo* patch_info(const char* file) {
	for (int i = patchBesideAt0 ? 1 : 0; i < nPatchInfo; ++i)
		if (!strcmp(patchInfo[i].file, file)) return &patchInfo[i];
	return NULL;
}

void patch_title_type(const char* file, char* out, size_t size) {
	char title[256], type[8] = "";
	patch_title(file, title, sizeof(title));
	const char* ext = strrchr(file, '.');
	if (ext && (!strcasecmp(ext, ".xdelta") || !strcasecmp(ext, ".vcdiff"))) snprintf(type, sizeof(type), "xdelta");
	else
		for (int k = 0; ext && ext[k + 1] && k < 3; ++k) type[k] = (char) toupper((unsigned char) ext[k + 1]);
	snprintf(out, size, "%s (%s)", title, type);
}

/* the name in the list: with "widescreen 16:9" for a GBA DS widescreen patch (WS-1) */
void patch_label(const char* file, const PatchInfo* pi, char* out, size_t size) {
	patch_title_type(file, out, size);
	size_t n = strlen(out);
	if (pi && pi->wide.found && n && out[n - 1] == ')')
		snprintf(out + n - 1, size - (n - 1), tr(", widescreen %d:%d)"), pi->wide.num, pi->wide.den);
}

/* WS-6: GBA DS's widescreen patches for this game, at the screens' shapes, not here yet */
PatchEntry wideOffer[2];
int nWideOffer;

/* the one nearest the screen's shape (w x h), within 2%; NULL if none */
static const PatchEntry* wide_nearest(const PatchEntry* e, int n, int w, int h) {
	const PatchEntry* best = NULL;
	double bestD = 0.02;
	if (w <= 0 || h <= 0) return NULL;
	double screen = (double) w / h;
	for (int i = 0; i < n; ++i) {
		double r = (double) e[i].num / e[i].den, d = r > screen ? r / screen - 1 : screen / r - 1;
		if (d <= bestD) best = &e[i], bestD = d;
	}
	return best;
}

/* the widescreen patches to offer for this ROM file into out: the one for each screen's shape, unless the player
 * has it (what "Patch available!" and the Patches page both go by); *listed: how many the list has, any shape */
static int wide_offers(const char* code, uint32_t fileCrc, const char* dir, const char* rom, PatchEntry out[2], int* listed) {
	PatchEntry all[16];
	int n = patchdl_wide(code, fileCrc, all, 16), k = 0;
	for (int i = 0; i < nPlShapes && n; ++i) {
		const PatchEntry* e = wide_nearest(all, n, plShape[i][0], plShape[i][1]);
		if (!e || (k == 1 && !strcmp(out[0].file, e->file)) || patchdl_have(e, dir, rom)) continue;
		out[k++] = *e;
	}
	if (listed) *listed = n;
	return k;
}

/* GEN-39: the patch collection's for this ROM file, not here yet */
static PatchEntry getOffer[PATCH_OFFERS];
static int nGetOffer;

void patchlist_look(const Config* cfg) {
	lookAgain = true;
	bool automatic = cfg->updateCheck;
#ifdef GBADS_UPDATES
	UpdateInfo u;
	update_info(&u);
	automatic = u.autoOn; /* (Settings > System > Updates > Automatic checks) */
#endif
	if (automatic) patchdl_refresh(cfg->stateDir, false);
	else patchdl_cached(cfg->stateDir); /* (as it was when Patches was last opened) */
}

bool patchlist_available(const Config* cfg, const char* rom, const char* code, uint32_t fileCrc) {
	static char forCode[5];
	static uint32_t forCrc;
	static int gen = -1;
	static bool available;
	int g = patchdl_generation();
	if (!lookAgain && g == gen && forCrc == fileCrc && !strncmp(forCode, code, 4)) return available;
	lookAgain = false;
	gen = g;
	forCrc = fileCrc;
	snprintf(forCode, sizeof(forCode), "%.4s", code);
	char dir[1100];
	PatchEntry one, wide[2];
	patch_folder(cfg, rom, code, dir, sizeof(dir), false);
	available = patchdl_offers(code, fileCrc, dir, rom, &one, 1) > 0 || wide_offers(code, fileCrc, dir, rom, wide, NULL) > 0;
	return available;
}

bool patchlist_download(const PatchRow* r, char* file, size_t fileSize, char* err, size_t errSize) {
	snprintf(file, fileSize, "%s", r->file);
	snprintf(err, errSize, "%s", N_("Couldn't download it"));
	for (int i = 0; r->kind == PR_DOWNLOAD && i < nWideOffer; ++i)
		if (!strcmp(wideOffer[i].file, file)) return patchdl_fetch(&wideOffer[i], patchDir, err, errSize);
	for (int i = 0; r->kind == PR_GET && i < nGetOffer; ++i)
		if (!strcmp(getOffer[i].file, file)) return patchdl_fetch(&getOffer[i], patchDir, err, errSize);
	return false;
}

/* WS-1: switching a widescreen patch on switches the others off */
void patch_wide_alone(const char* file) {
	for (int i = 0; i < patchChoice.nOn;) {
		const PatchInfo* pi = strcmp(patchChoice.on[i], file) ? patch_info(patchChoice.on[i]) : NULL;
		if (pi && pi->wide.found) {
			for (int k = i; k + 1 < patchChoice.nOn; ++k) memcpy(patchChoice.on[k], patchChoice.on[k + 1], sizeof(patchChoice.on[0]));
			--patchChoice.nOn;
		} else {
			++i;
		}
	}
}

/* The rows, from patchInfo and the choice; the selection kept on the same
 * row. With more than one patch to apply, they're tried together. */
void patchlist_rebuild(void) {
	int selKind = patchSel >= 0 && patchSel < nPatchRows ? patchRows[patchSel].kind : PR_SAVE;
	char selFile[256];
	snprintf(selFile, sizeof(selFile), "%s", patchSel >= 0 && patchSel < nPatchRows ? patchRows[patchSel].file : "");
	nPatchRows = 0;
	if (!patch_choice_same(&patchChoice, &patchStarted))
		patch_row_add(PR_RESTART, NULL, "Patches changed since the game started",
		              "The patches have changed since the game started. Restart to play with them, or they're used from the next start", true);
	/* GEN-39: what the patch collection has for this ROM, first; its widescreen ones for the screens' shapes (WS-6) after the others */
	lookAgain = true;
	nGetOffer = patchdl_offers(plCode, plFileCrc, patchDir, plRom, getOffer, PATCH_OFFERS);
	int listed = 0;
	nWideOffer = wide_offers(plCode, plFileCrc, patchDir, plRom, wideOffer, &listed);
	if (nGetOffer || nWideOffer) patch_row_add(PR_HEADER, NULL, tr("Patch available!"), NULL, false);
	for (int i = 0; i < nGetOffer; ++i) {
		char label[300];
		snprintf(label, sizeof(label), tr("Download %s"), getOffer[i].name);
		patch_row_add(PR_GET, getOffer[i].file, label, tr("Made for this copy of the game. Press A to download it and switch it on"), true);
	}
	for (int i = 0; i < nWideOffer; ++i) {
		const PatchEntry* e = &wideOffer[i];
		char label[300], note[600];
		bool here = nPlShapes && wide_nearest(e, 1, plShape[0][0], plShape[0][1]); /* (the game's screen, or the other) */
		snprintf(label, sizeof(label), tr("Download widescreen %d:%d"), e->num, e->den);
		snprintf(note, sizeof(note),
		         here ? tr("GBA DS's widescreen patch for this game, at the game screen's shape (%d:%d). Press A to download it, enable it and restart if needed")
		              : tr("GBA DS's widescreen patch for this game, at the other screen's shape (%d:%d). Press A to download it, enable it and restart if needed"),
		         e->num, e->den);
		patch_row_add(PR_DOWNLOAD, e->file, label, note, true);
	}
	static char lastOffers[200] = "-";
	char offers[200] = "";
	for (int i = 0; i < nWideOffer; ++i)
		snprintf(offers + strlen(offers), sizeof(offers) - strlen(offers), "%s%d:%d", i ? ", " : "", wideOffer[i].num, wideOffer[i].den);
	if (strcmp(offers, lastOffers)) {
		fprintf(stderr, "widescreen: %d in the list for this game, offered: %s\n", listed, offers[0] ? offers : "none");
		snprintf(lastOffers, sizeof(lastOffers), "%s", offers);
	}
	patch_row_add(PR_SAVE, NULL, "Separate battery save",
	              "With a patch on, the game keeps a separate battery save (\"<game> + <patch>\"). Off, it shares the original's", true);
	patch_row_add(PR_STATES, NULL, "Separate save states",
	              "With a patch on, the game keeps separate save states. Off, it shares the original's (a state can come out garbled in the other)", true);
	char folder[300];
	const char* slash = strrchr(patchDir, '/');
	snprintf(folder, sizeof(folder), tr("In patches/%s"), slash ? slash + 1 : patchDir);
	patch_row_add(PR_HEADER, NULL, folder, NULL, false);
	int summaryAt = nPatchRows;
	int nApply = (patchBesideAt0 ? 1 : 0) + patchChoice.nOn;
	if (nApply > 1) patch_row_add(PR_SUMMARY, NULL, "", NULL, false);
	if (patchBesideAt0) {
		PatchInfo* pi = &patchInfo[0];
		char label[300], full[600];
		snprintf(label, sizeof(label), tr("%s (beside the ROM)"), pi->file);
		snprintf(full, sizeof(full), tr("Always on and applied first, RetroArch's way (a patch with the ROM's name). %s"), pi->note);
		patch_row_add(PR_BESIDE, pi->file, label, full, false);
	}
	/* the ones on, in order */
	for (int i = 0; i < patchChoice.nOn; ++i) {
		PatchInfo* pi = patch_info(patchChoice.on[i]);
		char label[300], t[280];
		patch_label(patchChoice.on[i], pi, t, sizeof(t));
		if (nApply > 1) snprintf(label, sizeof(label), "%d. %s", i + 1, t);
		else snprintf(label, sizeof(label), "%s", t);
		PatchRow* r = patch_row_add(PR_PATCH, patchChoice.on[i], label,
		                            pi ? pi->note : "No longer in the folder, so it's left out", pi && pi->usable);
		if (r) r->order = i;
	}
	/* the rest, by name */
	int first = patchBesideAt0 ? 1 : 0;
	for (int i = first; i < nPatchInfo; ++i) {
		if (patch_choice_find(&patchChoice, patchInfo[i].file) >= 0) continue;
		char t[280];
		patch_label(patchInfo[i].file, &patchInfo[i], t, sizeof(t));
		patch_row_add(PR_PATCH, patchInfo[i].file, t, patchInfo[i].note, patchInfo[i].usable);
	}
	if (nPatchInfo == first) {
		char note[1300];
		snprintf(note, sizeof(note), tr("Put .ips, .ups, .bps or .xdelta files in %s"), patchDir);
		patch_row_add(PR_EMPTY, NULL, "No patches here yet", note, false);
	}
	/* together, in order, as the game will apply them */
	if (nApply > 1) {
		size_t romN = 0;
		uint8_t* rom = emu_rom_read_all(plRom, &romN);
		const PatchInfo* appliedInfo[PATCH_ON_MAX + 1];
		const char* appliedName[PATCH_ON_MAX + 1];
		int nApplied = 0;
		for (int k = 0; rom && k < nApply; ++k) {
			bool beside = patchBesideAt0 && k == 0;
			const char* file = beside ? patchInfo[0].file : patchChoice.on[k - (patchBesideAt0 ? 1 : 0)];
			PatchInfo* pi = beside ? &patchInfo[0] : patch_info(file);
			PatchRow* row = NULL;
			for (int j = 0; j < nPatchRows; ++j)
				if ((patchRows[j].kind == (beside ? PR_BESIDE : PR_PATCH)) && !strcmp(patchRows[j].file, file)) row = &patchRows[j];
			char path[1400];
			if (beside) patch_find(plRom, path, sizeof(path));
			else snprintf(path, sizeof(path), "%s/%s", patchDir, file);
			size_t pn = 0;
			uint8_t* p = pi ? patch_file_read(path, &pn) : NULL;
			uint8_t* out = NULL;
			size_t outN = 0;
			int r = pn ? patch_apply(p, pn, rom, romN, &out, &outN) : PATCH_UNREADABLE;
			free(p);
			/* a known patch made for another patch's result (an optional one, after its main patch): fine here, and the two
			 * are listed and tested together, so no note that they change the same bytes (their areas can still meet) */
			bool madeForHere = false;
			if (r == PATCH_APPLIED && row && pi && pi->known && pi->nBases) {
				uint32_t here = doCrc32(rom, romN);
				for (int b = 0; b < pi->nBases; ++b)
					if (pi->bases[b] == here) snprintf(row->note, sizeof(row->note), "%s", pi->okNote), madeForHere = true;
			}
			if (r == PATCH_APPLIED) {
				free(rom);
				rom = out, romN = outN;
				for (int a = 0; pi && row && !madeForHere && a < nApplied; ++a) {
					if (!appliedInfo[a] || !patch_overlap(pi, appliedInfo[a])) continue;
					row->chain = 1;
					char other[280];
					if (appliedName[a]) patch_title_type(appliedName[a], other, sizeof(other));
					else snprintf(other, sizeof(other), tr("the patch beside the ROM"));
					snprintf(row->note, sizeof(row->note),
					         tr("Changes some of the same bytes as %s and overwrites it there, so they may not work together"), other);
					break;
				}
				appliedInfo[nApplied] = pi;
				appliedName[nApplied++] = beside ? NULL : patchChoice.on[k - (patchBesideAt0 ? 1 : 0)];
			} else {
				free(out);
				if (row && pi && pi->usable) {
					row->chain = 2;
					snprintf(row->note, sizeof(row->note),
					         tr("Left out here. It's made for the unchanged ROM, so it has to be first (only one such patch "
					         "can be on). Move it up with LEFT"));
				} else if (row) {
					row->chain = 2;
				}
			}
		}
		char res[300] = "";
		if (rom) patch_result_text(rom, romN, res, sizeof(res));
		free(rom);
		snprintf(patchRows[summaryAt].label, sizeof(patchRows[0].label), tr("Together with %s"), res);
		snprintf(patchRows[summaryAt].note, sizeof(patchRows[0].note), "%s", res);
	}
	/* the selection where it was */
	patchSel = -1;
	for (int i = 0; i < nPatchRows && patchSel < 0; ++i)
		if (patchRows[i].kind == selKind && !strcmp(patchRows[i].file, selFile)) patchSel = i;
	for (int i = 0; i < nPatchRows && patchSel < 0; ++i)
		if (patchRows[i].kind == PR_SAVE) patchSel = i;
}


void patchlist_scan(const Config* cfg) {
	for (int i = 0; i < nPatchInfo; ++i) free(patchInfo[i].ranges);
	memset(patchInfo, 0, sizeof(patchInfo));
	nPatchInfo = 0;
	nPatchRows = 0;
	patchSel = 0;
	size_t romN = 0;
	uint8_t* rom = emu_rom_read_all(plRom, &romN);
	uint32_t romCrc = rom ? doCrc32(rom, romN) : 0;
	if (!plFileCrc) plFileCrc = romCrc; /* (from the game list: not known until now) */
	char beside[1024];
	patchBesideAt0 = patch_find(plRom, beside, sizeof(beside));
	if (patchBesideAt0) {
		PatchInfo* pi = &patchInfo[nPatchInfo++];
		snprintf(pi->file, sizeof(pi->file), "%s", patch_name(beside));
		patch_describe(rom, romN, romCrc, beside, pi);
	}
	char names[PATCH_ROWS][256];
	int n = 0;
	DIR* d = opendir(patchDir);
	struct dirent* e;
	while (d && (e = readdir(d)) && n < PATCH_ROWS - 2) {
		const char* ext = strrchr(e->d_name, '.');
		if (e->d_name[0] != '.' && ext &&
		    (!strcasecmp(ext, ".ips") || !strcasecmp(ext, ".ups") || !strcasecmp(ext, ".bps") || !strcasecmp(ext, ".xdelta") ||
		     !strcasecmp(ext, ".vcdiff")))
			snprintf(names[n++], sizeof(names[0]), "%s", e->d_name);
	}
	if (d) closedir(d);
	qsort(names, (size_t) n, sizeof(names[0]), patch_name_cmp);
	for (int i = 0; i < n; ++i) {
		char path[1300];
		snprintf(path, sizeof(path), "%s/%s", patchDir, names[i]);
		PatchInfo* pi = &patchInfo[nPatchInfo++];
		snprintf(pi->file, sizeof(pi->file), "%s", names[i]);
		patch_describe(rom, romN, romCrc, path, pi);
	}
	free(rom);
	patchdl_refresh(cfg->stateDir, true); /* (GEN-39, WS-6) */
}
