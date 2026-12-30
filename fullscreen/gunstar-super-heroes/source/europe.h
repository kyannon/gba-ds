/* Where things are in the Europe release */
#define A_SPLIT   0x02028D00 /* the HUD split: its lines, and which of the two sets is shown (+12) */
#define A_SCROLL  0x03001230 /* the layers' scrolls and rotation, two sets of 48 bytes */
#define A_DISP    0x030011F8 /* DISPCNT: the HUD's, then the scene's */
#define A_OAM     0x02027BD0 /* the sprites, two sets of 2 KB */
#define A_OAMN    0x02025F78 /* how many scene sprites the HUD's icons stand in for */
#define A_OAMR    0x02025D58 /* where the sprite list starts, for each set */
#define A_STATE   0x030007C0 /* the display's state */
#define A_WIN2    0x030005E8 /* the windows' and blending's registers for the scene */
#define A_CNT     0x030005C0 /* the four layers' BGxCNT */
#define A_DMA     0x02028CE0 /* the line tables' DMAs, 0 and 3: source, destination, control */
#define A_CHAIN   0x02028CF8 /* the first line of the scene's own line handlers */
#define A_VEC     0x03000670 /* the interrupt handlers */
#define A_STRIP   0x02028E10 /* the first of those line handlers */
#define A_STAT    0x030006AC /* DISPSTAT to set */
#define A_NEXT    0x020287DC /* the next VCount handler */
#define A_LINE12  0x0800421D /* the game's handler at line 12 */
#define A_LINE14  0x080019F9 /* the game's handler at line 14: the switch to the scene */
#define A_HUDCNT  0x030062BC /* the HUD's BG0CNT */
#define A_AT      0x02025F60 /* which line handler is next */
#define A_STRIPS  0x0802AC0D /* the line handler for scenes in strips (the jungle), which this patch runs over line 14 too */
#define A_AREA    0x02024B70 /* the area the player is in */
