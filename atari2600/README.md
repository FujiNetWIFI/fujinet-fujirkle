# Fujirkle for the Atari 2600

A 6502 client for the [Fujirkle server](https://fujirkle.carr-designs.com/),
running over the FujiNet cartridge mailbox, in the server's `?bin=1` wire
format. It is Fujitzee's 2600 client (`fujinet-fujitzee/atari2600`) with the
Yahtzee game layer replaced by a Farkle one: the frame engine, the transport,
the table list, the name keyboard and the menu are Fujitzee's.

The picture is the cartridge's: it writes Omegamatrix's 36-character kernel as
code, with this client's rows as its operands (`fujinet-firmware` #2641). The
dice are this client's own pictures, loaded into the cartridge once (#2646).

```sh
make                # build/fujirkle.bin, 32768 bytes
```

`build.sh` needs Macroassembler AS and the firmware tree, and the image needs
firmware with `FN_BLIT_K36`, `FN_BLIT_K36BG` and `FN_BLIT_K36GLYPH`
(`fujinet-firmware` master from bddc0aa42, the Go 2600 desktop from v0.13.0).
On older firmware the first frame jumps into a kernel bank that is not there.
`ENDPOINT=http://127.0.0.1:8080/` builds it for a local server.

**Test it in Stella**, the Go 2600 desktop's core. MAME's TIA mis-draws this
kernel.

## The screen

Fourteen rows of thirty-six columns, one ink colour and one background a row:

```
 [ROLL]     [1]  2   3   4   5   6     row 0: the pool
  BANK       5   5   5                 row 1: set aside this turn, dimmer
 TURN  1250   0:42      FINAL ROUND    row 2: the turn's score, your clock

>alice        4350                     rows 4-9: the seats; '>' and a red
 bob          2100                       background on whoever is up
 1ai clyd     3700
 thom          950

 TABLE: kitchen table                  row 10
 your turn                             rows 11-13: the server's prompt
```

The tray (rows 0-2) is the game bank's and is redrawn the frame something on
it changes, one row a frame. Rows 3-13 are the composer's, redrawn when a
reply lands.

- **Hot dice** say so on row 1, in yellow, where the dice set aside were.
- **A roll that scores nothing** turns the prompt yellow.
- **FINAL ROUND** shows once any seat has 10000. The wire does not say so;
  the C clients work it out the same way.
- The lobby shows `RDY` against the seats that are ready, and row 0 reads
  FIRE: READY UP. Game over shows the final totals, and the prompt names the
  winner.

## The dice

A die is ONE GLYPH: a 7x12 picture over a column pair, from `tools/mkdice.py`,
which the cold start hands to the cartridge with `FN_BLIT_K36GLYPH`.

**A row has one ink, so picked is a SHAPE.** A die in the pool is solid with
the pips punched through; one you have picked to set aside is a bar above and
below with the pips in ink. The dice already set aside this turn have row 1
to themselves, in a dimmer ink. The cursor is a pair of tall brackets in the
cells either side of a die or a tile.

**Somebody else's set-aside is shown before their roll lands.** keepRoll is
the mask of the last set-aside and applies to the pool before it, which the
client keeps, packed a face a nibble, from the reply before. For one second
the tray shows that pool with their picks barred, and rows 1-2 as they were;
then the new pool rattles in. Two moves between polls make a mask that does
not fit the kept pool, and the roll just lands.

## Controls

| | table list | lobby | your turn | waiting |
|---|---|---|---|---|
| stick | up/down the tables | -- | left/right the pool and onto ROLL; up ROLL, down BANK | -- |
| FIRE | join | ready up (a toggle) | pick a die / roll / bank | -- |
| SELECT | change your name | the menu | the menu | the menu |
| RESET | list the tables again | poll now | poll now | poll now |

A roll or a bank sets the picked dice aside first, so both need some. A pick
the server would refuse is refused here, with a tone, because the server
ignores a bad set-aside without a word: a die that cannot score at all
(`selectable` '0') cannot be picked, and the picks are checked as a set
(`LEGAL`, the server's rule: every picked 2, 3, 4 or 6 three or more of a
kind, unless all six make a straight or three pairs). If the server ignores a
move anyway, nothing moves, the client says so with the same tone, and the
picks stay up to be put right.

When the turn comes round, or your roll lands, the cursor parks on the first
die that can score.

## Banks

**Fifteen 2K banks and the fixed half, 32768 bytes; seven of them are real.**
Bank numbers `$0F` and up are the kernel's.

| | bank | |
|---|---|---|
| 0 | `fklobby` | the cold start (the kernel on, the colours, the dice) and the table list |
| 1 | `fkgame` | the tray (rows 0-2), the cursor, the clock, the cues |
| 2 | `fknet` | one request, with the picture up, and back |
| 3 | `fkmenu` | the SELECT menu and the help |
| 4 | `fkname` | the keyboard, the shared username, the lobby's room key (appkey 9) |
| 5 | `fkrows` | rows 3-13: the seats, the table and the prompt, half a row at a time |
| 6 | stub | |
| 7 | `fkedge` | what the reply CHANGED: the moves, the reveal, the verdict on yours, the cues |

Every bank that draws ends in `fkdisp36.inc`, which ORGs `$17FD`: that is
where the kernel hands each frame back, so the code must stop before it.

## Traps

Fujitzee's README has the ones this client inherits -- one row buffer, input
scanned in every bank, a compose budget that must cover the worst half, the
cart's ACKSEQ surviving a RESET, row backgrounds being cartridge state. New
here:

- **`^` in Macroassembler AS is a power, not an exclusive or.** `and
  #TDPOOL^$FF` assembled to `and #1` and quietly cleared every other stale-row
  bit: rows 1 and 2 were never drawn and still showed the table list.
  `$FF-TDPOOL` is the mask.
- **The pool a reveal draws must not be overwritten by the reply that
  started it.** The edge bank keeps the last reply's pool for the next one to
  be compared with, and packing it at the end of every pass replaced the pool
  being revealed with the one after it: the picks were drawn on the wrong
  dice. It is skipped while a reveal is up, and the game bank packs the
  pool when the reveal runs out. A reply that lands during one cuts it short
  and reveals nothing.
- **A pointer table is data, and `checkrom.py` scans linearly**: an address
  byte of `$81` decodes as `STA (zp,X)`. `build.sh` passes the menu's and the
  keyboard's tables as `--data`, from where the listings say they landed.
- **The turn score is the edge.** The wire has no "last move" field beyond
  keepRoll, but every set-aside raises the turn score and a roll that scores
  nothing zeroes it, so a reply where the turn, the turn score and the
  no-score bit are all unchanged is one where nothing moved -- which is also
  what a refused move looks like.

## Not here

- **PAL.** The line counts are NTSC.
- **More than seven tables in the list, or six seats on the screen.** The
  server seats six; spectators past them are not shown.
