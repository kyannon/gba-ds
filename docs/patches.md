# Known patches

Patches GBA DS knows by their file: color restorations, voice removals,
translations and other romhacks, for the games it supports and for games it
doesn't support yet (so they're known when it does). `tools/make_dumps.py`
builds this table into `src/dumps_data.h` (`knownPatches[]`, and each
patched result as a mod in `knownDumps[]`), and the Patches menu (GEN-9)
uses it to name a patch and to say when an IPS is for another version of
the game (an IPS can't say which ROM it's for; an xdelta can't either, but
its checksums fail on another ROM, so it's made for another one there).

Columns:

- **Code**: the release the patch is made for (blank if not known). A patch
  made for several releases (or dumps) has a row for each.
- **File**: the file's name as it was published, for reference only: GBA
  DS knows a patch by its checksum, so players can name it as they like.
- **Size** and **Patch CRC32**: the file's size and the CRC32 of the file
  without its last four bytes (`tools/patch_id.py`; a UPS or BPS ends with
  its own checksum, so the whole file's CRC32 is the same for all of them).
- **Made for**: the CRC32 of the ROM it's made for (a No-Intro dump, or for
  an optional patch the main patch's result). Blank: any of the release's
  dumps, or not known.
- **Result**: the CRC32 of the patched ROM (from that base: worked out on
  the fixture, or written in the UPS / BPS itself). Blank: not known yet
  (the base isn't among the fixtures).
- **Tested**: "yes" when the game's cases pass on the result (rules and
  pictures checked; a color patch's pictures differ only in color), with
  a note; "no" with what doesn't work; blank for games GBA DS doesn't
  support or results it hasn't run.

To add a patch: `tools/patch_id.py FILE` for its size and checksum; the base
from its readme (a UPS or BPS names it: `tools/romhack.py` says which);
for a supported game, `tools/romhack.py PATCH --base CODE` for the result
and its cases. Then `tools/make_dumps.py --dat DAT`.

The patches are the owner's (Nov 11, 2026); the files themselves aren't in
the repo. Fixtures for the tested ones are in the fixtures repo's
`patches/`, named as here.

| Game | Code | Patch | Kind | File | Size | Patch CRC32 | Made for | Result | Tested |
|---|---|---|---|---|---|---|---|---|---|
| Blackthorne | `AQXP` | Color restoration | color | Blackthorne (Europe) Color restoration.ips | 2532 | `2258fe18` | `e1d36a8c` |  |  |
| Breath of Fire | `ABFE` | Color restoration (081122) | color | 0245 - Breath of Fire (U) 081122.ips | 29931 | `e1c840bc` | `f06422a8` |  |  |
| Breath of Fire II | `AB2E` | Palette fix v1.0 (gukid) | color | bof2gba_palette_fix.ips | 42201 | `4da45fdb` | `6f098da3` |  |  |
| Breath of Fire II | `AB2P` | SNES palette | color | bof2_eu_snes_palette.ips | 42152 | `8c9f2a02` | `ff5e8e39` |  |  |
| Breath of Fire II | `AB2J` | SNES palette | color | bof2_jp_snes_palette.ips | 42152 | `c275ef24` | `8a824a70` |  |  |
| Donkey Kong Country | `A5NP` | Restoration v1.1 (marc_max) | color | dkc_gba_restoration_v1_1.ips | 19955 | `702bd4af` | `41d277fe` |  |  |
| Final Fantasy IV Advance | `BZ4P` | Color improvement and restoration 1.1 | color | Final Fantasy IV Advance Color Improvement and Restoration 1.1.ips | 88348 | `6145799d` | `27f2bc67` |  |  |
| Final Fantasy V Advance | `BZ5P` | Color correction and improvement | color | Final Fantasy V Color Correction and Improvement.ips | 29491 | `9e8bd7d4` | `7197117e` |  |  |
| Final Fantasy VI Advance | `BZ6P` | Color restoration v1.01 | color | ff6_gba_e_color_restoration.ips | 29738 | `44d098f5` | `d15deba5` |  |  |
| Final Fantasy VI Advance | `BZ6J` | Color restoration v1.01 | color | ff6_gba_j_color_restoration.ips | 29790 | `2f796c54` | `d67478fe` |  |  |
| Final Fantasy VI Advance | `BZ6E` | Color restoration v1.01 | color | ff6_gba_u_color_restoration.ips | 29552 | `563ccfa0` | `d708f5ab` |  |  |
| Final Fantasy VI Advance | `BZ6P` | Color restoration: animation (optional) | color | ff6_gba_jue_color_restoration_animation.ips | 119 | `82dfc347` |  |  |  |
| Final Fantasy VI Advance | `BZ6J` | Color restoration: animation (optional) | color | ff6_gba_jue_color_restoration_animation.ips | 119 | `82dfc347` |  |  |  |
| Final Fantasy VI Advance | `BZ6E` | Color restoration: animation (optional) | color | ff6_gba_jue_color_restoration_animation.ips | 119 | `82dfc347` |  |  |  |
| Final Fantasy VI Advance | `BZ6P` | Color restoration: lightning (optional) | color | ff6_gba_jue_color_restoration_lightning.ips | 43 | `1ae6602b` |  |  |  |
| Final Fantasy VI Advance | `BZ6J` | Color restoration: lightning (optional) | color | ff6_gba_jue_color_restoration_lightning.ips | 43 | `1ae6602b` |  |  |  |
| Final Fantasy VI Advance | `BZ6E` | Color restoration: lightning (optional) | color | ff6_gba_jue_color_restoration_lightning.ips | 43 | `1ae6602b` |  |  |  |
| Final Fantasy VI Advance | `BZ6P` | Color restoration: monster (optional) | color | ff6_gba_jue_color_restoration_monster.ips | 1150 | `452e75de` |  |  |  |
| Final Fantasy VI Advance | `BZ6J` | Color restoration: monster (optional) | color | ff6_gba_jue_color_restoration_monster.ips | 1150 | `452e75de` |  |  |  |
| Final Fantasy VI Advance | `BZ6E` | Color restoration: monster (optional) | color | ff6_gba_jue_color_restoration_monster.ips | 1150 | `452e75de` |  |  |  |
| Final Fight One | `AFFJ` | Redux Edition | color | Final Fight One - Redux Edition.ips | 213089 | `62445f39` | `c9e5e223` |  |  |
| Gunstar Super Heroes | `BHGE` | Full screen v1.1 (kyannon/gba-patches) | full screen | Gunstar Super Heroes (USA) (Full screen) v1.1.ips | 6855 | `be4c5805` | `7cd86b02` | `c7e294e9` | yes: the second screen the same, the game screen whole (GSH-6) |
| Gunstar Super Heroes | `BHGP` | Full screen v1.1 (kyannon/gba-patches) | full screen | Gunstar Future Heroes (Europe) (Full screen) v1.1.ips | 6855 | `244b147a` | `8c541d13` | `40756768` | yes: the second screen the same, the game screen whole (GSH-6) |
| Gunstar Super Heroes | `BGXJ` | Full screen v1.1 (kyannon/gba-patches) | full screen | Gunstar Super Heroes (Japan) (Full screen) v1.1.ips | 6848 | `074a7c4d` | `6d4307f7` | `7eebdafb` | yes: the second screen the same, the game screen whole (GSH-6) |
| Klonoa: Empire of Dreams | `AKLE` | Full screen v1.0 (kyannon/gba-patches) | full screen | Klonoa - Empire of Dreams (USA) (Full screen) v1.0.ips | 29293 | `7834ce96` | `f74e1036` | `06fd3982` | yes: the vision's name and the lives on the second screen, the game screen whole (KEOD-8) |
| Klonoa: Empire of Dreams | `AKLP` | Full screen v1.0 (kyannon/gba-patches) | full screen | Klonoa - Empire of Dreams (Europe) (Full screen) v1.0.ips | 29293 | `7834ce96` | `69492530` | `98fa0c84` | yes: the vision's name and the lives on the second screen, the game screen whole (KEOD-8) |
| Klonoa: Empire of Dreams | `AKLJ` | Full screen v1.0 (kyannon/gba-patches) | full screen | Kaze no Klonoa - Yumemiru Teikoku (Japan) (Full screen) v1.0.ips | 29293 | `d1106e6e` | `b51d97de` | `5c096b5a` | yes: the vision's name and the lives on the second screen, the game screen whole (KEOD-8) |
| Pinball Tycoon | `A2TE` | No Confederate Flag (cmyksoda) | romhack | Pinball Tycoon (USA) (No Confederate Flag).ips | 4786 | `61d46b01` | `1c4d3fdf` | `9f177a88` | yes: the table over both screens (`pt-us-gold-rush-bot-patch-noflag`), its pictures as the plain game's but for the flag |
| Pinball Tycoon | `A2TP` | No Confederate Flag (cmyksoda) | romhack | Pinball Tycoon (Europe) (No Confederate Flag).ips | 4786 | `ce17726c` | `5d52be1e` | `0acd6fb8` | yes: the table over both screens (`pt-eu-gold-rush-patch-noflag`), its pictures as the plain game's but for the flag |
| Pokémon FireRed | `BPRE` | FRLG+ 1.5.1 | romhack | frlgPlus.bps | 1549850 | `822a852b` | `dd88761c` | `964763c0` | yes (the Party and the Town Map; the Bag's pockets wrap round, found by their tab) |
| Super Robot Taisen J | `B6JJ` | English translation 1.0 (Romhacking Aerie) | translation | srwjpat.xdelta | 1804520 | `29db45e4` | `c956fd37` | `3b3cd715` | yes (every rule, SRTJ-3) |
| Super Robot Taisen J | `B6JJ` | English translation 1.13 (GameTranslate) | translation | SRWJ_English_v1.13.bps | 6528821 | `359b5206` | `c956fd37` | `7bbf87c3` | yes (every rule; its own window values, SRTJ-3) |
| Super Robot Taisen J | `B6JJ` | English translation 1.14 (GameTranslate) | translation | SRWJ_English_v1.14.bps | 6529244 | `5c45c004` | `c956fd37` | `0f0eec5c` | yes (as 1.13) |
| Super Robot Taisen A | `ASRJ` | English translation 1.1.6 (GameTranslate) | translation | SRWA_English_v1.1.6.bps | 26601268 | `6ae4013e` | `2f6e9788` | `817a0834` | yes (every rule, SRTA-3) |
| Super Robot Taisen A | `ASRJ` | Easier (Gigan) | difficulty | SRW-A_Easier.ips | 7698 | `8acf1f71` | `2f6e9788` | `713c6641` | yes (every rule, SRTA-3) |
| Super Robot Taisen A | `ASRJ` | Easier (Gigan), on GameTranslate's English translation 1.1.6 | difficulty | SRW-A_Easier.ips | 7698 | `8acf1f71` | `817a0834` | `9dcb688b` | yes (every rule, SRTA-3) |
| Super Robot Taisen D | `A6SJ` | English translation 1.3.6 (GameTranslate) | translation | SRWD_English_v1.3.6.ips | 2343206 | `8e581e5a` | `efb45117` | `89f98f8f` | yes (every rule, SRTD-3) |
| Super Robot Taisen D | `A6SJ` | Easier (Gigan) | difficulty | SRW-D_Easier.ips | 11586 | `7a102447` | `efb45117` | `7b02c47d` | yes (every rule, SRTD-3) |
| Super Robot Taisen D | `A6SJ` | Easier (Gigan), on GameTranslate's English translation 1.3.6 | difficulty | SRW-D_Easier.ips | 11586 | `7a102447` | `89f98f8f` | `fa21afe6` | yes (every rule, SRTD-3) |
| Super Robot Taisen D | `A6SJ` | English translation 1.3.6 (GameTranslate), on Easier | translation | SRWD_English_v1.3.6.ips | 2343206 | `8e581e5a` | `7b02c47d` | `fa21afe6` | yes (every rule, SRTD-3) |
| Super Robot Taisen R | `AJ9J` | English translation 1.2.12 (GameTranslate) | translation | SRWR_English_v1.2.12.bps | 1497370 | `9fa42a92` | `df7f91bc` | `38462a17` | yes (every rule, SRTR-3) |
| Super Robot Taisen R | `AJ9J` | Easier (Gigan) | difficulty | SRW-R_Easier.ips | 7016 | `2920688c` | `df7f91bc` | `0791d25e` | yes (every rule, SRTR-3) |
| Super Robot Taisen R | `AJ9J` | Easier (Gigan), on GameTranslate's English translation 1.2.12 | difficulty | SRW-R_Easier.ips | 7016 | `2920688c` | `38462a17` | `e12f59b9` | yes (every rule, SRTR-3) |
| Yoshi Topsy-Turvy | `KYGE` | Full screen v1.0 (kyannon/gba-patches) | full screen | Yoshi Topsy-Turvy (USA) (Full screen) v1.0.ips | 379211 | `8293e01c` | `e64c265c` | `596b9ae2` | yes: the bar off the game screen, the line to tilt on the second screen (YTT-10) |
| Yoshi Topsy-Turvy | `KYGP` | Full screen v1.0 (kyannon/gba-patches) | full screen | Yoshis Universal Gravitation (Europe) (Full screen) v1.0.ips | 379401 | `ed82863f` | `05f4d0aa` | `5d43467c` | yes: the bar off the game screen, the line to tilt on the second screen (YTT-10) |
| Yoshi Topsy-Turvy | `KYGJ` | Full screen v1.0 (kyannon/gba-patches) | full screen | Yoshi no Banyuuinryoku (Japan) (Full screen) v1.0.ips | 379207 | `b7c841c4` | `31594b7a` | `58de3d07` | yes: the bar off the game screen, the line to tilt on the second screen (YTT-10) |
| Taxi 3 | `AXQF` | English v1.0 (kyannon/gba-patches) | translation | Taxi 3 (English) v1.0.ips | 40039 | `07bd72f9` | `2d2b0c11` | `39f2e6fd` | yes: the French game's screens in English, the same logo (TX3-8) |
| Madden NFL 2005 | `BMFE` | 2027 Edition v1.0 (GBA DS's own: kyannon/gba-patches) | romhack | Madden NFL 2005 - 2027 Edition v1.0.ips | 534265 | `d625b252` | `0b79a67b` | `07b30f94` | yes: every rule, with its own logo (MAD-9) |
| The Lost Vikings | `ALVP` | Palette restoration v1.0 | color | Lost Vikings, The (Europe) (En,Fr,De,Es) Palette Restoration v1_0.ips | 3485 | `c4356eb6` | `1c008d32` |  |  |
| Mother 1+2 | `A2UJ` | English v1.01 (fan translation by Jeffman and Tomato) | translation | mother12.ips | 165587 | `4e04ba9e` | `0a44569c` | `7b1ff152` | yes |
| Mother 3 | `A3UJ` | English v1.3a (fan translation) | translation | mother3_1.3a.ups | 1547180 | `d849ce95` | `42ac9cb9` | `e73b0f7d` | yes |
| Mother 3 | `A3UJ` | English v1.3 (fan translation) | translation | mother3_1.3.ups | 1546281 | `89f254f4` | `42ac9cb9` | `8a3bc5a8` | yes |
| Mother 3 | `A3UJ` | HQ audio mix (MusicTheorist) | audio | Mother_3_Default_HQ_Audio_Japan.ups | 2318 | `69c5246a` | `42ac9cb9` | `add15282` | yes |
| Mother 3 | `A3UJ` | HQ audio mix alternative (MusicTheorist) | audio | Mother_3_Alt._HQ_Audio_Japan.ups | 2336 | `f02e4122` | `42ac9cb9` | `b7faa37d` | yes |
| Mother 3 | `A3UJ` | English v1.3 HQ audio mix (MusicTheorist) | audio | Mother_3_EN_v1.3.ups | 2340 | `cc81483c` | `0e013b7b` | `91ac31cb` | yes (made for one build of the English v1.3 ROM, not the published v1.3 UPS's result; a UPS can't follow another patch, so it doesn't go on top of the translation patch) |
| Mother 3 | `A3UJ` | Brazilian Portuguese (fan translation) | translation | MOTHER_3_Brazilian_Portuguese.ups | 1354866 | `c6b824db` | `42ac9cb9` | `00508b53` | yes |
| Mother 3 | `A3UJ` | Italian v1.1.1 (fan translation) | translation | MOTHER_3_Italian_1.1.1.ups | 1462865 | `6607345b` | `42ac9cb9` | `e7185f88` | yes |
| Mother 3 | `A3UJ` | German v1.1 (fan translation) | translation | MOTHER_3_German_1.1.ups | 1960371 | `887ef75e` | `42ac9cb9` | `b0b73624` | yes |
| Mother 3 | `A3UJ` | Simplified Chinese (fan translation) | translation | MOTHER_3_Simplified_Chinese.bps | 1051060 | `d9c06486` | `42ac9cb9` | `21fdf96c` | yes |
| Mother 3 | `A3UJ` | Polish (fan translation) | translation | MOTHER_3_Polish.bps | 1381012 | `074595ff` | `42ac9cb9` | `b439dc34` | yes |
| Mother 3 | `A3UJ` | French (fan translation) | translation | MOTHER_3_French.ups | 1670991 | `af332e9a` | `42ac9cb9` | `3c4f84e9` | yes |
| Mother 3 | `A3UJ` | Catalan v1.0 (fan translation) | translation | MOTHER_3_Catalan_1.0.ups | 1555589 | `231ead71` | `42ac9cb9` | `4f9f87b5` | yes |
| Mother 3 | `A3UJ` | Catalan v1.0.2 (fan translation) | translation | MOTHER_3_Catalan_1.0.2.ups | 1636872 | `d232c9db` | `42ac9cb9` | `5f7919f4` | yes |
| Mother 3 | `A3UJ` | Dutch (fan translation) | translation | MOTHER_3_Dutch.xdelta | 451837 | `d3ee6bc5` | `42ac9cb9` | `8b74324c` | yes |
| Fire Emblem: Fuuin no Tsurugi | `AFEJ` | English (Dark Twilkitri) | translation | fe6.ips | 610179 | `5befafab` | `d38763e1` |  |  |
| Fire Emblem: Fuuin no Tsurugi | `AFEJ` | English v1.2.1 (FE6 Localization fan translation) | translation | FE6Localization_v1.2.1.ups | 914642 | `625aeade` | `d38763e1` | `197de10b` | yes |
| F-Zero Climax | `BFTJ` | English Patch 1.1 (F-Zero Climax Translation Project) | translation | F-Zero Climax English Patch 1.1.ips | 246104 | `4eb16ff2` | `dbdc71e3` | `80366a0a` | yes: the race HUD is the Japanese game's, its own logo (FZC-9) |
| Densetsu no Stafy | `ASTJ` | The Legendary Starfy v1.1 (Starfy Translation Team) | translation | The Legendary Starfy.bps | 464302 | `c9ba8ab0` | `fae94c8b` | `e324050c` | yes: the Japanese game's screens in English, its own logo (STF-6) |
| Densetsu no Stafy | `ASTJ` | Starfy Origins v1.1 (Starfy Translation Team) | translation | Starfy Origins.bps | 462540 | `5b9fe037` | `fae94c8b` | `f7cb8ee3` | yes: as The Legendary Starfy, the logo with ORIGINS (STF-6) |
| Densetsu no Stafy | `ASTJ` | Densetsu no Starfy v1.1 (Starfy Translation Team; Japanese names kept) | translation | Densetsu no Starfy.bps | 470956 | `9b2db629` | `fae94c8b` | `a047b091` | yes: as The Legendary Starfy (STF-6) |
| Densetsu no Stafy 2 | `AVFJ` | The Legendary Starfy 2 English v0.9.9 (Starfy translation patches) | translation | Starfy.2.Eng.v0.9.9.bps | 532448 | `f9d74e31` | `ea73eb54` | `ec61d726` | yes: the Japanese game's screens in English, its own logo (ST2-6) |
| Densetsu no Stafy 3 | `B3DJ` | The Legendary Starfy 3 English v1.0.5 (Starfy translation patches) | translation | Starfy.3.Eng.v1.0.5.bps | 443600 | `0cad4576` | `2d6e4c3b` | `7d5ec993` | yes: the Japanese game's screens in English, its own logo (ST3-6) |
| Rhythm Tengoku | `BRIJ` | Rhythm Heaven Silver beta 13a | translation | Rhythm.Heaven.Silver.-.Beta.13a.ips | 339033 | `be54e107` | `349d7025` | `baf7ffd2` | yes: the Japanese game's screens with English title cards, its own logo (RTG-5) |
| Rhythm Tengoku | `BRIJ` | Rhythm Heaven Silver beta 14 | translation | Rhythm.Heaven.Silver.-.Beta.14.ips | 354017 | `c0bcf478` | `349d7025` | `bf10b2a7` | yes: the Japanese game's screens with English title cards, its own logo (RTG-5) |
| Super Mario Advance 4 | `AX4E` | GBP palette v1.0 (djedditt) | color | AGB-AX4E_(USA)_GBPPalette.ips | 15 | `9fa926ad` | `a44ba79f` | `d4f7d398` | yes (SM4-9's check of the opening's frame color doesn't apply: the frame is there, a shade darker) |
| Super Mario Advance 4 | `AX4E` | GBP palette v1.0 (djedditt) | color | AGB-AX4E_(USA, Australia)_(Rev 1)_GBPPalette.ips | 15 | `a99fb3df` | `88dab27f` | `e6c145c2` | yes |
| Super Mario Advance 4 | `AX4E` | GBP palette v1.0 (djedditt) | color | AGB-AX4E_(USA)_(Rev 1)_(Virtual Console)_GBPPalette.ips | 15 | `a99fb3df` | `d4c13ac3` |  |  |
| Super Mario Advance 4 | `AX4J` | GBP palette v1.0 (djedditt) | color | AGB-AX4J_(Japan)_GBPPalette.ips | 15 | `92c0cb60` | `f3c87306` | `500b180f` | yes |
| Super Mario Advance 4 | `AX4J` | GBP palette v1.0 (djedditt) | color | AGB-AX4J_(Japan)_(Rev 1)_GBPPalette.ips | 15 | `40f08492` | `5a676424` |  |  |
| Super Mario Advance 4 | `AX4J` | GBP palette v1.0 (djedditt) | color | AGB-AX4J_(Japan)_(Rev 2)_GBPPalette.ips | 15 | `dc1dbffc` | `7b1a4c22` |  |  |
| Super Mario Advance 4 | `AX4J` | GBP palette v1.0 (djedditt) | color | AGB-AX4J_(Japan)_(Rev 2)_(Virtual Console)_GBPPalette.ips | 15 | `dc1dbffc` | `4aee9c77` |  |  |
| Super Mario Advance 4 | `AX4P` | GBP palette v1.0 (djedditt) | color | AGB-AX4P_(Europe)_GBPPalette.ips | 15 | `b7be6294` | `37141f32` | `f5362ce8` | yes |
| Super Mario Advance 4 | `AX4P` | GBP palette v1.0 (djedditt) | color | AGB-AX4P_(Europe)_(Rev 1)_GBPPalette.ips | 15 | `95bafd62` | `8d84acfc` | `3996c9e4` | yes |
| Super Mario Advance 4 | `AX4P` | GBP palette v1.0 (djedditt) | color | AGB-AX4P_(Europe)_(Rev 1)_(Virtual Console)_GBPPalette.ips | 15 | `95bafd62` | `d4f45b01` | `60e63e19` | yes |
| Super Mario Advance 4 | `AX4E` | Voice removal v0.2 | voice removal | smb3gba_voice_removal(U)0.2.ips | 15514 | `989a0b35` | `88dab27f` | `ec07d927` | yes |
| Super Mario Advance 4 | `AX4P` | Voice removal v0.2 | voice removal | smb3gba_voice_removal(E)0.2.ips | 15498 | `8eddafdb` | `8d84acfc` | `4da5dd12` | yes |
| Super Mario Advance 4 | `AX4P` | Voice removal v0.2 | voice removal | smb3gba_voice_removal(E)0.2.ips | 15498 | `8eddafdb` | `d4f45b01` | `14d52aef` | yes (on the Virtual Console dump) |
| Super Mario Advance 3 | `A3AE` | Color restoration | color | SMA3 - Yoshi's Island Colour Restoration (U).ips | 19180 | `b1cd1b98` | `40a48276` | `954c2cfe` | yes |
| Super Mario Advance 3 | `A3AP` | Color restoration | color | SMA3 - Yoshi's Island Colour Restoration (E).ips | 19210 | `386e3f75` | `639e9d3b` | `7323e988` | yes |
| Super Mario Advance 3 | `A3AE` | Voice removal v0.1 | voice removal | smw2yigba_voice_removal(U)0.1.ips | 43358 | `ee1f43b9` | `40a48276` | `6cda3e7d` | yes |
| Super Mario Advance 3 | `A3AP` | Voice removal v0.1 | voice removal | smw2yigba_voice_removal(E)0.1.ips | 43361 | `3458036c` | `639e9d3b` | `84ae96c9` | yes |
| Super Mario Advance 2 | `AA2E` | Super Mario World Color Restoration v0.91 | color | smwcr091u.ips | 5975 | `0161e91a` | `5206880a` | `18301d3b` | yes |
| Super Mario Advance 2 | `AA2P` | Super Mario World Color Restoration v0.91 | color | smwcr091e.ips | 16670 | `8c054cb5` | `fcfef343` | `df232c46` | yes |
| Super Mario Advance 2 | `AA2E` | Voice removal v1.0 | voice removal | smwgba_voices_removed(U)1.0.ips | 456 | `586584dd` | `5206880a` | `c8ebf77b` | yes |
| Super Mario Advance 2 | `AA2P` | Voice removal v1.0 | voice removal | smwgba_voices_removed(E)1.0.ips | 456 | `de50ae9d` | `fcfef343` | `9111275f` | yes |
| Super Mario Advance | `AMAE` | SNES color restoration v1.2 (Mister Man) | color | SMA_USA.ips | 28032 | `5ecbe2cc` | `1e4c6d6a` | `21f4b076` | yes |
| Super Mario Advance | `AMAE` | SNES color restoration v1.2 (Mister Man) | color | SMA_USA.ips | 28032 | `5ecbe2cc` | `5251f2bf` |  |  |
| Super Mario Advance | `AMAJ` | SNES color restoration v1.2 (Mister Man) | color | SMA_JPN.ips | 27976 | `23fed75d` | `b993b92f` | `7d4b7cf8` | yes |
| Super Mario Advance | `AMAJ` | SNES color restoration v1.2 (Mister Man) | color | SMA_JPN.ips | 27976 | `23fed75d` | `49684d37` |  |  |
| Super Mario Advance | `AMAC` | SNES color restoration v1.2 (Mister Man) | color | SMA_CHN.ips | 32214 | `bb477387` | `14a87b75` |  |  |
| Super Mario Advance |  | SNES color restoration v1.2 (Mister Man) | color | SMA_USA_KIOSK.ips | 28034 | `692fedb4` |  |  |  |
| Super Mario Advance | `AMAE` | Color restoration: GBA-style player palettes (optional) | color | GBA-Style Player Palettes_USA.ips | 721 | `8b8d7e00` | `21f4b076` | `5c0dec72` | yes |
| Super Mario Advance | `AMAJ` | Color restoration: GBA-style player palettes (optional) | color | GBA-Style Player Palettes_JPN.ips | 721 | `ceba7723` | `7d4b7cf8` | `95ec1d90` | yes |
| Super Mario Advance | `AMAC` | Color restoration: GBA-style player palettes (optional) | color | GBA-Style Player Palettes_CHN.ips | 721 | `a5d3b381` |  |  |  |
| Super Mario Advance |  | Color restoration: GBA-style player palettes (optional) | color | GBA-Style Player Palettes_USA_KIOSK.ips | 721 | `55811324` |  |  |  |
| Super Mario Advance | `AMAE` | Color restoration: original enemy colors (optional) | color | Original Enemy Colors_USA.ips | 74 | `3a24187e` | `21f4b076` | `37f01824` | yes |
| Super Mario Advance | `AMAJ` | Color restoration: original enemy colors (optional) | color | Original Enemy Colors_JPN.ips | 74 | `43568774` | `7d4b7cf8` | `269e759b` | yes |
| Super Mario Advance | `AMAC` | Color restoration: original enemy colors (optional) | color | Original Enemy Colors_CHN.ips | 74 | `6aed9b89` |  |  |  |
| Super Mario Advance |  | Color restoration: original enemy colors (optional) | color | Original Enemy Colors_USA_KIOSK.ips | 74 | `6fa53b0e` |  |  |  |
| Super Mario Advance | `AMAE` | Voice removal v1.0 | voice removal | smb2gba_voice_removal(UE)1.0.ips | 29795 | `5f77d74e` | `1e4c6d6a` | `074f757e` | yes |
| Castlevania: Aria of Sorrow | `A2CE` | Recolor v1.02 (JonataGuitar) | color | Castlevania - AoS (USA) - Recolor by Jonata Guitar v1.02.ips | 211500 | `8158a3bf` | `35536183` | `47a42f0e` | yes |
| Castlevania: Aria of Sorrow | `A2CE` | Recolor v1.02 (JonataGuitar) | color | Castlevania - AoS (USA) - Recolor by Jonata Guitar v1.02.bps | 209893 | `b4aecf06` | `35536183` | `47a42f0e` | yes |
| Castlevania: Aria of Sorrow | `A2CE` | Symphony of the Colors v1.0 (JonataGuitar) | color | Castlevania - AoS (USA) - Symphony of the Colors by JonataGuitar v1.0.ips | 142985 | `d79af16f` | `35536183` | `00d0fddf` | yes |
| Castlevania: Aria of Sorrow | `A2CE` | Symphony of the Colors v1.0 (JonataGuitar) | color | Castlevania - AoS (USA) - Symphony of the Colors by Jonata Guitar v1.0.bps | 141702 | `f3235cb8` | `35536183` | `00d0fddf` | yes |
| Castlevania: Harmony of Dissonance | `ACHE` | Recolor v1.0 (JonataGuitar and sorrow) | color | Castlevania HoD Recolor by JonataGuitar and sorrow v1.0.ips | 480701 | `328ddf8c` | `88c1b562` | `5b8c3e50` | yes |
| Mario Kart: Super Circuit | `AMKE` | Better colors (N.Dpendent) | color | Mario Kart Super Circuit (Better Colors).ips | 276 | `91a2b71e` | `ed316e37` | `68841f3a` | yes (the cases don't show the recoloured drivers) |
| Mario Kart: Super Circuit | `AMKP` | Better colors (N.Dpendent) | color | Mario Kart Super Circuit (Better Colors).ips | 276 | `91a2b71e` | `20025842` | `a5b7294f` | yes (the cases don't show the recoloured drivers) |
| Metroid Fusion | `AMTE` | Color improvement v1.0 | color | Metroid Fusion Color Improvement.ips | 25355 | `04198374` | `6c75479c` | `9ea6ec8e` | yes |
| Metroid: Zero Mission | `BMXE` | Color improvement v1 | color | Metroid Zero Mission - Color Improvement v1.ips | 20959 | `01369813` | `5c61a844` | `70409097` | yes (its pause screen's colors swapped in the profile) |
| Metroid: Zero Mission | `BMXE` | Color improvement v2 | color | Metroid Zero Mission - Color Improvement v2.ips | 23869 | `02f9f58b` | `5c61a844` | `4c0e3216` | yes (its pause screen's colors swapped in the profile) |
| Wario Land 4 | `AWAE` | Color palette enhancement 1.1 (Piggy Chan!) | color | Wario Land 4 Color Palette Enhancement 1.1.ips | 42658 | `e6ae60dd` | `d6141609` | `c0ce2370` | yes |
| The Legend of Zelda: A Link to the Past | `AZLE` | Voice removal v0.1 | voice removal | lozalttpgba_voice removal(U)0.1.ips | 3850 | `18ef1718` | `8e91cd13` | `abd1a38b` | yes |
| The Legend of Zelda: A Link to the Past | `AZLP` | Voice removal v0.1 | voice removal | lozalttpgba_voice removal(E)0.1.ips | 3850 | `58129d2d` | `5a164321` | `72e519b7` | yes |
| Boktai 3: Sabata's Counterattack | `U33J` | English v0.7b | translation | shinbok_e_0.7b.ips | 419111 | `302a2191` | `af453162` | `1266101a` | yes: the Japanese game's screens in English, its own logo (SSC-9) |
| Shin Megami Tensei | `AAUJ` | English v1.3b iOS Localized (Gymzatan; made from the translated ROM: the published patch isn't in hand) | translation | SMT_T-En_Gymzatan_v1.3b_iOS_Localized.bps | 1145166 | `3d110b00` | `b857c3c5` | `f74db49f` | yes |
| Shin Megami Tensei | `AAUJ` | English v1.3b font hack (Gymzatan; optional, on the translation; made from the font hack ROM) | font | SMT_T-En_Gymzatan_v1.3b_Font_Hack.ips | 732 | `2986ea39` | `f74db49f` | `2050b471` | yes |
| Shin Megami Tensei II | `A5TJ` | English (port of the Super Famicom translation) | translation | smt2gbaengfontfix.xdelta | 527881 | `fd05f8c5` | `af40cc99` | `7e4b4978` | yes: the Japanese game's screens in English, the same logo (SMT2-9) |
| Pokemon Card GB 2: GR Dan Sanjou! | `cbav` | English translation (made for the Japanese ROM) | translation | PokemonTCG2-FullTrans.ips | 523851 | `65297053` | `6c933a14` | `d880dfc1` | yes: the same rules, its own logo (TCG2-9) |
