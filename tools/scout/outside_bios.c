/* A state saved while the game waits inside the real GBA BIOS (a run matched with HARNESS_BIOS, docs/TESTING.md) can't
 * be loaded without that BIOS: mGBA's own stand-in is laid out differently. This runs it on, instruction by
 * instruction, to the first moment the game's own code runs with nothing of the BIOS's on the stacks (no interrupt
 * and no BIOS call under way), and saves it there: such a state loads on either.
 *   GBADS_BIOS=gba_bios.bin outside_bios ROM IN.ss OUT.ss
 * What GBA DS keeps for the second screen in a state saved by the app goes along.
 * Built as the others here (docs/PINBALL.md). */
#include <mgba/flags.h>
#include <mgba/core/core.h>
#include <mgba/internal/arm/arm.h>
#include <mgba/internal/gba/gba.h>
#include <stdio.h>
#include "emu.h"

int main(int argc, char** argv) {
	Emu e = { 0 };
	if (argc != 4 || !emu_open(&e, argv[1], NULL, false) || !emu_state_load_file(&e, argv[2])) {
		fprintf(stderr, "usage: GBADS_BIOS=FILE %s ROM IN.ss OUT.ss (or IN.ss doesn't load)\n", argv[0]);
		return 1;
	}
	size_t n2 = 0;
	void* second = emu_state_file_get_extra(&e, argv[2], &n2);
	const struct ARMCore* cpu = ((struct GBA*) e.core->board)->cpu;
	for (long n = 0; n < 4000000; ++n) { /* (a few frames) */
		const int mode = cpu->cpsr.packed & 0x1F;
		if ((mode == MODE_SYSTEM || mode == MODE_USER) && (uint32_t) cpu->gprs[ARM_PC] >= 0x02000000 &&
		    (uint32_t) cpu->bankedRegisters[BANK_IRQ][0] == 0x03007FA0 && (uint32_t) cpu->bankedRegisters[BANK_SUPERVISOR][0] == 0x03007FE0) {
			printf("%ld instructions on, at 0x%08X\n", n, (unsigned) cpu->gprs[ARM_PC]);
			return !emu_state_save_file_as(&e, argv[3], second, n2, STATE_FORMAT_MGBA);
		}
		e.core->step(e.core);
	}
	fprintf(stderr, "%s: the BIOS is always on a stack\n", argv[2]);
	return 1;
}
