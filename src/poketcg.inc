/* Pokemon Trading Card Game (docs/games/pokemon-trading-card-game.md, TCG-n) and its sequel, Pokemon Card GB 2: GR Dan
 * Sanjou! (docs/games/pokemon-card-gb-2.md, TCG2-n), for the Game Boy Color. Part of profiles.c.
 *
 * The second screen: the card page of the card under the player's cursor, the game's own full screen for a card (an
 * overview, each attack's text, the Pokedex text; a Trainer's or an Energy's text), every page of it in turn. One button
 * opens it nearly everywhere (START in a duel, A in the lists out of one), so the hidden copy presses that and walks the
 * pages with RIGHT.
 *
 * Which screen is up is read from where the game's program is, not from a mode byte: every screen waits for the
 * buttons in a loop of its own, `call DoFrame`, and DoFrame ends each frame in WaitForVBlank. So at a frame's end the
 * return address of DoFrame is on the stack, and says which loop it is (TcgSite). A moment when the game is busy
 * instead (drawing a list, a card's picture loading) has none, and changes nothing. The two games are one engine: a
 * release is a table of addresses (names from the pret/poketcg and pret/poketcg2 disassemblies; Europe's found by
 * matching the code). */
#define TCG_V_LIVE 0xF0000400 /* a card's under a cursor, or its page open: taken */
#define TCG_V_IDLE 0xF0000401 /* no card's turn: the logo, the card forgotten */
#define TCG_V_ROOM 0xF0000402 /* which card: the screen, its cursor and what's under it */
enum {
	TCG_BUSY, /* the game isn't waiting for the buttons: as it was */
	TCG_ELSE, /* waiting, on no screen of the table (the row of card types over a list, too: no card is selected, TCG-7) */
	TCG_KEEP, /* PLAY and CHECK, over a duel's card list: the last card stays */
	TCG_PAGE, /* a card page, open in the game */
	TCG_ATK,  /* an attack's page (from the Attack menu) */
	TCG_LIST, /* a duel's card list (hand, discard pile, cards to choose from), a booster pack's */
	TCG_MENU, /* the duel's menu: the player's Active Pokemon */
	TCG_FIGHT, /* the Attack menu: the attack under the cursor */
	TCG_AREA, /* a play area's list of Pokemon; the one for a Pokemon Power */
	TCG_INPLAY, /* In Play Area: both sides' Pokemon at once */
	TCG_DECK, /* a list out of a duel: temp, the cards shown (wFilteredCardList, wTempCardList) */
	TCG_UNIQ, /* ... a deck's cards, one of each (wUniqueDeckCardList) */
	TCG_GOT   /* a card just received, its tune playing: the game opens its page by itself after */
};
typedef struct {
	uint8_t kind, bank;
	uint16_t at; /* the return address of its loop's call of DoFrame */
} TcgSite;
typedef struct {
	uint16_t wait[2];            /* the return addresses of DoFrame's calls of WaitForVBlank */
	uint16_t setup, turn;        /* of StartDuel's calls of HandleDuelSetup and HandleTurn */
	uint16_t turnCode;           /* where HandleTurn starts (StartDuel's end) */
	uint16_t duelStack;          /* wDuelReturnAddress: the stack pointer as the duel began */
	uint16_t duelist, finished;  /* wDuelistType (0: the player's turn), wDuelFinished (0: under way) */
	uint16_t item, listScroll;   /* wCurMenuItem, a menu's or a duel list's cursor as it moves; wListScrollOffset, the cards
	                              * above it that the list has scrolled past */
	uint16_t whose;              /* hWhoseTurn (0xC2 the player's variables, 0xC3 the opponent's) */
	uint16_t page, atkPage;      /* wCardPageNumber, wAttackPageNumber */
	uint16_t card;               /* wLoadedCard1ID */
	uint16_t inPlay;             /* wInPlayAreaCurPosition */
	uint16_t cursor, scroll;     /* the lists out of a duel: wCardListCursorPos, wCardListVisibleOffset */
	uint16_t temp, uniq;         /* their cards */
	uint8_t idBytes;             /* a card number's bytes in them */
	uint16_t got;                /* the return address of that screen's wait for its tune, which draws no frames */
	uint32_t song;               /* wCurSongID: 0x80 once a tune is over */
	TcgSite sites[26];
} TcgRelease;
#define TCG_TEMPLIST 0xC510 /* wDuelTempList: the cards of a duel's list, 0xFF at its end (every release) */
static const TcgRelease tcgUS = {
	{ 0x054C, 0x0561 }, 0x40ED, 0x40FB, 0x4225, 0xCBE5, 0xCC0D, 0xCC07, 0xCD10, 0xCD19, 0xFF97, 0xCBC7, 0xCC04, 0xCC2B, 0xCE52, 0xCEA4, 0xCEA1, 0xCEDA, 0xCF68, 1, 0x6683, GB_BANK(1, 0xDD80),
	{ { TCG_PAGE, 1, 0x57B2 }, { TCG_ATK, 1, 0x47D7 }, { TCG_LIST, 1, 0x560E }, { TCG_MENU, 1, 0x42AF }, { TCG_FIGHT, 1, 0x4739 },
	  { TCG_AREA, 1, 0x604F }, { TCG_AREA, 1, 0x644A }, { TCG_INPLAY, 6, 0x4106 },
	  { TCG_DECK, 2, 0x53D7 }, { TCG_UNIQ, 2, 0x5E7E }, { TCG_DECK, 2, 0x6311 }, { TCG_DECK, 2, 0x698F }, { TCG_DECK, 2, 0x6C07 },
	  { TCG_UNIQ, 2, 0x6E60 }, { TCG_DECK, 2, 0x6FE5 },
	  { TCG_KEEP, 1, 0x56F0 } }
};
/* Europe's four (English, French, German; English, Spanish, Italian; the first print and Rev 1 of each): the same
 * program in both languages' ROMs, Rev 1's play area code 8 bytes further on */
#define TCG_EUR(area, power) { \
	{ 0x053C, 0x0551 }, 0x40F1, 0x40FF, 0x4229, 0xCBE4, 0xCC0D, 0xCC07, 0xCD16, 0xCD1F, 0xFF97, 0xCBC6, 0xCC03, 0xCC2B, 0xCE59, 0xCEAB, 0xCEA8, 0xCEE1, 0xCF6F, 1, 0x6702, GB_BANK(1, 0xDD80), \
	{ { TCG_PAGE, 1, 0x57B4 }, { TCG_ATK, 1, 0x47DB }, { TCG_LIST, 1, 0x5610 }, { TCG_MENU, 1, 0x42B3 }, { TCG_FIGHT, 1, 0x473D }, \
	  { TCG_AREA, 1, area }, { TCG_AREA, 1, power }, { TCG_INPLAY, 6, 0x414B }, \
	  { TCG_DECK, 2, 0x5402 }, { TCG_UNIQ, 2, 0x5EA9 }, { TCG_DECK, 2, 0x632A }, { TCG_DECK, 2, 0x698F }, { TCG_DECK, 2, 0x6C23 }, \
	  { TCG_UNIQ, 2, 0x6E7C }, { TCG_DECK, 2, 0x6FEA }, \
	  { TCG_KEEP, 1, 0x56F2 } } }
static const TcgRelease tcgEU = TCG_EUR(0x606C, 0x646C);
static const TcgRelease tcgEU1 = TCG_EUR(0x6074, 0x6474);
/* the sequel (Japan; the English translation leaves this code where it is) */
static const TcgRelease tcg2JP = {
	{ 0x051F, 0x0534 }, 0x4116, 0x4124, 0x4292, 0xCBDD, 0xCC08, 0xCBFF, 0xD00C, 0xD015, 0xFF99, 0xCBC0, 0xCBFC, 0xCC3A, 0xD0C1, 0xD0E4, 0xD0E1, 0xD122, 0xD266, 2, 0x6D61, GB_BANK(7, 0xD002),
	{ { TCG_PAGE, 1, 0x542D }, { TCG_ATK, 1, 0x4876 }, { TCG_LIST, 1, 0x529E }, { TCG_MENU, 1, 0x4323 }, { TCG_FIGHT, 1, 0x47E4 },
	  { TCG_AREA, 1, 0x5ABB }, { TCG_AREA, 1, 0x5F25 }, { TCG_INPLAY, 6, 0x403C },
	  { TCG_DECK, 2, 0x566C }, { TCG_UNIQ, 2, 0x62E2 }, { TCG_DECK, 2, 0x680F }, { TCG_DECK, 2, 0x7089 }, { TCG_DECK, 2, 0x7378 },
	  { TCG_UNIQ, 2, 0x75F0 }, { TCG_DECK, 2, 0x777A }, { TCG_UNIQ, 2, 0x7998 },
	  { TCG_KEEP, 1, 0x5377 } }
};
/* work RAM as the game has it in play: 0xD000 on is its bank 1 */
static uint32_t tcg_ram(uint16_t a) {
	return a >= 0xD000 && a < 0xE000 ? GB_BANK(1, a) : a;
}
static uint8_t tcg8(Emu* e, uint16_t a) {
	return emu_read8(e, tcg_ram(a));
}
static uint16_t tcg16(Emu* e, uint16_t a) {
	return (uint16_t) (tcg8(e, a) | tcg8(e, (uint16_t) (a + 1)) << 8);
}
/* the screen the game waits on: a TCG_ kind (see above) */
static int tcg_at(const TcgRelease* r, Emu* e) {
	uint16_t sp = emu_gb_sp(e);
	if (sp < 0xC000 || sp >= 0xE000) return TCG_BUSY;
	/* (an interrupt's own pushes may be over WaitForVBlank's: the sound's, which runs every few frames; DoFrame has
	 * pushed af, hl, de and bc) */
	for (int o = 0; o < 64 && sp + o + 11 < 0xE000; o += 2) {
		uint16_t w = tcg16(e, (uint16_t) (sp + o));
		if (w != r->wait[0] && w != r->wait[1]) continue;
		uint16_t at = tcg16(e, (uint16_t) (sp + o + 10));
		for (int i = 0; i < (int) COUNT(r->sites) && r->sites[i].at; ++i) {
			if (r->sites[i].at != at) continue;
			/* the code's bank: hBankROM, or in the sound's interrupt, which switches to its own, the one it has
			 * kept on the stack (push af, a the bank) */
			if (emu_read8(e, 0xFF80) == r->sites[i].bank) return r->sites[i].kind;
			for (int b = 0; b < o; b += 2)
				if (tcg8(e, (uint16_t) (sp + b + 1)) == r->sites[i].bank) return r->sites[i].kind;
			return o > 2 ? TCG_BUSY : TCG_ELSE;
		}
		return TCG_ELSE;
	}
	for (int o = 0; o < 24 && sp + o + 1 < 0xE000; o += 2)
		if (tcg16(e, (uint16_t) (sp + o)) == r->got) return TCG_GOT;
	return TCG_BUSY;
}
/* in a duel, and it's the player's: the stack where the duel began still has StartDuel's own call under it */
static bool tcg_my_duel(const TcgRelease* r, Emu* e) {
	uint16_t top = tcg16(e, r->duelStack), sp = emu_gb_sp(e);
	if (top < 0xC002 || top >= 0xE000 || sp >= top) return false;
	uint16_t at = tcg16(e, (uint16_t) (top - 2));
	if (at < 0x4000 || at >= r->turnCode) return false;
	if (at == r->setup) return true; /* (choosing the first Pokemon: no turn yet, and the last duel's in wDuelistType) */
	if (tcg8(e, r->finished)) return false;
	/* (MainDuelLoop before the turn: whose turn it is now, its banner up; wDuelistType is still the last one's) */
	if (at > r->setup && at < r->turn) return tcg8(e, r->whose) == 0xC2;
	return !tcg8(e, r->duelist);
}
/* the opponent's turn, from its start: the game is mostly busy in it (it "thinks", and draws) */
static bool tcg_their_turn(const TcgRelease* r, Emu* e) {
	uint16_t top = tcg16(e, r->duelStack), sp = emu_gb_sp(e);
	if (top < 0xC002 || top >= 0xE000 || sp < 0xC000 || sp >= top) return false;
	return tcg16(e, (uint16_t) (top - 2)) == r->turn && tcg8(e, r->duelist);
}
static uint32_t tcg_mix(uint32_t h, uint32_t v) {
	return (h ^ v) * 16777619u;
}
/* the list's cards have run out (an empty one): nothing under the cursor */
static bool tcg_empty(Emu* e, int k) {
	return k == TCG_LIST && tcg8(e, TCG_TEMPLIST) == 0xFF;
}
static uint32_t tcg_room(const TcgRelease* r, Emu* e, int k) {
	uint32_t h = tcg_mix(2166136261u, (uint32_t) k);
	uint8_t item = (uint8_t) (tcg8(e, r->item) + (k == TCG_LIST ? tcg8(e, r->listScroll) : 0)), whose = tcg8(e, r->whose);
	switch (k) {
	case TCG_PAGE:
	case TCG_ATK:
	case TCG_GOT:
		h = tcg_mix(h, tcg16(e, r->card));
		return k == TCG_ATK ? tcg_mix(h, tcg8(e, r->atkPage) >> 1) : h;
	case TCG_LIST:
		return tcg_mix(tcg_mix(h, whose), (uint32_t) item << 8 | tcg8(e, (uint16_t) (TCG_TEMPLIST + item)));
	case TCG_FIGHT:
		h = tcg_mix(h, item); /* fall through */
	case TCG_MENU:
		return tcg_mix(tcg_mix(h, whose), tcg8(e, (uint16_t) (whose << 8 | 0xBB)));
	case TCG_AREA:
		h = tcg_mix(tcg_mix(h, item), whose);
		for (int i = 0; i < 6; ++i) h = tcg_mix(h, tcg8(e, (uint16_t) (whose << 8 | (0xBB + i))));
		return h;
	case TCG_INPLAY:
		h = tcg_mix(h, tcg8(e, r->inPlay));
		for (int i = 0; i < 6; ++i) h = tcg_mix(h, (uint32_t) tcg8(e, (uint16_t) (0xC2BB + i)) << 8 | tcg8(e, (uint16_t) (0xC3BB + i)));
		return h;
	default: {
		uint16_t at = (uint16_t) ((k == TCG_UNIQ ? r->uniq : r->temp) + (tcg8(e, r->cursor) + tcg8(e, r->scroll)) * r->idBytes);
		return tcg_mix(h, r->idBytes == 2 ? tcg16(e, at) : tcg8(e, at));
	}
	}
}
static uint32_t tcg_virt_for(const TcgRelease* r, Emu* e, uint32_t addr) {
	int k = tcg_at(r, e);
	bool on = k >= TCG_PAGE && !tcg_empty(e, k);
	if (addr == TCG_V_LIVE) return on;
	if (addr == TCG_V_IDLE) return (k == TCG_ELSE && !tcg_my_duel(r, e)) || (k < TCG_PAGE && tcg_their_turn(r, e));
	if (addr == TCG_V_ROOM) return on ? tcg_room(r, e, k) : 0;
	return 0;
}
/* runs frames until a card page (or an attack's) waits for the buttons and has for 3 frames: it's drawn whole, and the
 * screen has shown it */
static int tcg_wait_page(const TcgRelease* r, Emu* s, int max) {
	int held = 0;
	for (int f = 0; f < max && !emu_cancelled(s); ++f) {
		emu_frame(s, 0);
		int k = tcg_at(r, s);
		held = k == TCG_PAGE || k == TCG_ATK ? held + 1 : 0;
		if (held >= 3) return k;
	}
	return 0;
}
/* an attack's page with no text, which says nothing the overview doesn't: one colour from under the picture to the
 * frame's bottom line (the GBA frame's pixels) */
static bool tcg_no_text(Emu* s) {
	const uint32_t* fb = emu_fb(s);
	uint32_t c = fb[96 * GBA_W + 50];
	for (int y = 96; y < 144; ++y)
		for (int x = 50; x < 190; ++x)
			if (fb[y * GBA_W + x] != c) return false;
	return true;
}
/* An open page's whole set into out from *n on, from its first page (opened in the game, it may be on any): RIGHT turns
 * to the next, and from the last to the first. Left out: an attack's page with no text, and the pages lo to hi */
static const char* tcg_walk(const TcgRelease* r, Emu* s, int k, int lo, int hi, uint32_t* const* out, int* n, int most, int w, int h) {
	uint16_t number = k == TCG_ATK ? r->atkPage : r->page;
	int first = tcg8(s, number);
	for (int i = 0; i < 8; ++i) {
		int was = tcg8(s, number);
		aw_tap(s, K_RIGHT, 1);
		if (!tcg_wait_page(r, s, 60)) return "the card page closed";
		if (tcg8(s, number) < first) first = tcg8(s, number);
		if (tcg8(s, number) <= was) break;
	}
	if (tcg8(s, number) != first) return "the card's first page didn't come";
	for (int i = 0; i < 8 && *n < most && !emu_cancelled(s); ++i) {
		int at = tcg8(s, number);
		/* (a card's pages 2 to 5 are its attacks') */
		bool attack = k == TCG_ATK || (at >= 2 && at <= 5);
		if (!(at >= lo && at <= hi) && !(attack && tcg_no_text(s))) fb_out(s, out[(*n)++], w, h);
		aw_tap(s, K_RIGHT, 1);
		if (!tcg_wait_page(r, s, 60) || tcg8(s, number) <= at) break;
	}
	return emu_cancelled(s) ? "called off" : NULL;
}
static const char* tcg_compose_for(const TcgRelease* r, Emu* s, const void* state, uint32_t* const* out, int* nOut, int* step, int w, int h) {
	int n = 0, most = *nOut, lo = 0, hi = -1;
	const char* err;
	*step = 300; /* (five seconds a page: TCG-2) */
	if (!emu_state_load(s, state)) return "state load failed";
	emu_frame(s, 0);
	/* (the state may be of a busy frame: on to the next that waits) */
	for (int f = 0; f < 10 && tcg_at(r, s) == TCG_BUSY && !emu_cancelled(s); ++f) emu_frame(s, 0);
	int from = tcg_at(r, s), k = from;
	if (from < TCG_PAGE) return "not a card screen";
	if (from == TCG_GOT) {
		emu_write8(s, r->song, 0x80); /* (the tune's wait over: TCG-1) */
		if (!(k = tcg_wait_page(r, s, 90))) return "the received card's page didn't come";
	} else if (from != TCG_PAGE && from != TCG_ATK) {
		aw_tap(s, from == TCG_DECK || from == TCG_UNIQ ? K_A : K_START, 1);
		/* (none comes where the cursor is on a pile, the hand or a card not owned) */
		if (!(k = tcg_wait_page(r, s, 90))) return "map button did nothing";
	}
	if (k == TCG_ATK) {
		/* the attack's own text first, then its card's other pages: B back to the Attack menu, B to the duel's, START
		 * (TCG-4) */
		if ((err = tcg_walk(r, s, k, lo, hi, out, &n, most, w, h))) return err;
		if (n) lo = tcg8(s, r->atkPage) < 2 ? 2 : 4, hi = lo + 1;
		for (int want = TCG_FIGHT; want >= TCG_MENU; --want) {
			aw_tap(s, K_B, 1);
			for (int f = 0; f < 60 && tcg_at(r, s) != want && !emu_cancelled(s); ++f) emu_frame(s, 0);
			if (tcg_at(r, s) != want) return "the duel's menu didn't come back";
			/* (it reads no buttons while it draws: a frame or two for it to see B let go, or the next press isn't one) */
			aw_run(s, 0, 4);
		}
		aw_tap(s, K_START, 1);
		if (!(k = tcg_wait_page(r, s, 90))) return "map button did nothing";
	}
	if ((err = tcg_walk(r, s, k, lo, hi, out, &n, most, w, h))) return err;
	*nOut = n;
	return n ? NULL : "no page";
}
#define TCG_RELEASE(name, table) \
	static uint32_t name##_virt(Emu* e, uint32_t addr) { \
		return tcg_virt_for(&table, e, addr); \
	} \
	static const char* name##_compose(Emu* s, const void* state, uint32_t* const* out, int* n, int* step, int w, int h) { \
		return tcg_compose_for(&table, s, state, out, n, step, w, h); \
	}
TCG_RELEASE(tcg, tcgUS)
TCG_RELEASE(tcg_eu, tcgEU)
TCG_RELEASE(tcg_eu1, tcgEU1)
TCG_RELEASE(tcg2, tcg2JP)
static const MacroStep tcgEurLogo[3] = { { 0, 200 }, { K_A, 4 }, { 0, 700 } }; /* (a language menu first: A) */
static void tcg_eur(MapProfile* p) {
	memcpy(p->logo.steps, tcgEurLogo, sizeof(tcgEurLogo));
	p->virt = tcg_eu_virt;
	p->composePages = tcg_eu_compose;
}
static void tcg_eur1(MapProfile* p) {
	memcpy(p->logo.steps, tcgEurLogo, sizeof(tcgEurLogo));
	p->virt = tcg_eu1_virt;
	p->composePages = tcg_eu1_compose;
}
/* the sequel's English translation switched on in GBA DS (the Japanese ROM's code stays): its own title */
static const LogoFor tcg2Logos[] = {
	{ 0xD880DFC1, "English translation", { .steps = { { 0, 500 }, { K_START, 4 }, { 0, 200 } }, .layer = 0, .mask = &logoMaskTCG2E, .rim = { 1, { 0xFFFFFF } } } },
};
/* ... already in the ROM file (a code of its own) */
static void tcg2_eng(MapProfile* p) {
	p->logo.mask = &logoMaskTCG2E;
}
