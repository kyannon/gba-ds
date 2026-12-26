# Super Robot Taisen: Original Generation's stress test (Dec 25, 2026)

Scripts that played the game from the owner's endgame save (docs/games/super-robot-taisen-original-generation.md,
"Not covered yet"). Session scratch, kept for the next session: the paths at the top of `h.py`, `run.py` and
`app.py` are the session's (`/home/claude/srw/...`): change them.

- `h.py`: the harness driven line by line (stdin), with a log of every key held, to replay in the app.
- `scr.py`: the picture probes of `profiles.c` in Python (colours as RGB: the C code's are 0xBBGGRR), and the
  preparation menus (Team Select: every unit it lets through, Proceed: Yes).
- `adv.py`: A through a scenario's story to the first free cursor.
- `bot.py`, `run.py SCENARIO [TURNS]`: from the intermission after episode 41 (`0x02019B62`: the next
  scenario's number), the story, then turns: the cursor over units (their squares from the sprites), an
  empty square, an enemy's range and status screen, the minimap, attacks or moves, End Phase, the enemy's turn.
  Writes `runs/NN/run.json`: segments (a state and the keys after it).
- `app.py RUN.json SEGMENT`: a segment in the app, both screens every N frames, `GBADS_DEBUG`'s `srtog:`
  lines (what the composer showed and why) in `dbg.txt`; `ana.py` counts them over every run.
