; fkdefs.inc -- banks, entry codes, the wire format, the RAM ledger, colours.
;
; EQUATES ONLY, like fujinet.inc: included before the ORG.

; ---------------- banks ----------------
; Fifteen 2K banks and the fixed half: 32768 bytes, one of the four sizes
; MAME's cart slot accepts. A bank switch replaces every byte of $1000-$17FF,
; so each bank carries its own copy of every module it calls; only zero page,
; the cartridge's text rows, the reply window and the path buffers cross.
;
; BANK NUMBERS $0F AND UP ARE THE KERNEL'S. The cartridge serves the 36-column
; kernel's code as banks K36BK0 ($10) on, and $0F is how its last bank hands a
; frame back (fkdisp36.inc), so a client bank is 0-14.
BANKLOB EQU     0               ; the cold start and the table list
BANKGAM EQU     1               ; the tray, the cursors, the clock, the cues
BANKNET EQU     2               ; one request, with the picture up, and back
BANKMNU EQU     3               ; the SELECT menu: resume, help, leave
BANKNAM EQU     4               ; the keyboard and the shared username
BANKROW EQU     5               ; compose rows 3-13: the seats and the prompt
BANKSTB EQU     6               ; a stub, like 8-14
BANKEDG EQU     7               ; what the reply CHANGED: the edges, the
                                ;   reveal, the cursor, the cues
NBANKS  EQU     15              ; the image is (N+1)*2048 and MAME's cart slot
                                ;   takes only 4K, 8K, 16K and 32K. Seven are
                                ;   real and the rest are stubs back to bank 0

; The bank trampoline. Not a label: fkcore.inc ORGs to this, so the address
; here and the code there cannot drift. It must be the FIRST thing in the
; tail, because it is the one address a bank has to know before
; build/tail.inc -- which is generated from the tail's own listing -- exists.
FKGOTO  EQU     FNTAIL

; ---------------- entry codes ----------------
; What the bank being entered should do. FKENT is read once on entry and the
; bank dispatches on it; a bank reached by the trampoline never returns.
ENCOLD  EQU     0               ; bank 0: power-on
ENLOBBY EQU     1               ; bank 0: the table list is in the window
ENGAME  EQU     3               ; bank 5: back from a poll: recompose
ENFETCH EQU     4               ; bank 2: /state, or the staged request
ENTABLE EQU     5               ; bank 2: /tables, then the lobby
ENMENU  EQU     6               ; bank 3: the SELECT menu
ENLEAVE EQU     7               ; bank 2: /leave, /tables, then the lobby
ENNAME  EQU     8               ; bank 4: the keyboard
ENGRUN  EQU     9               ; bank 1: composed: finish the frame, run
ENGNEXT EQU     10              ; bank 1: a poll failed: run
ENEDIT  EQU     11              ; bank 4: the keyboard, from the table list
ENEDGE  EQU     16              ; bank 7: what the reply changed
ENCLRK  EQU     14              ; bank 4: clear the lobby's server key, then ENLEAVE

; ---------------- requests ----------------
RQTABLE EQU     0               ; /tables
RQSTATE EQU     1               ; /state
RQREADY EQU     2               ; /ready -- TOGGLES
RQROLL  EQU     3               ; /roll/MMMMMM: set aside, roll the rest
RQBANK  EQU     4               ; /bank/MMMMMM: set aside, bank the turn
RQLEAVE EQU     5               ; /leave

; ---------------- the cartridge's path buffers ----------------
; Where the strings console RAM cannot hold live. They SURVIVE A CONSOLE
; RESET, so the cold start empties all four.
PBTABLE EQU     FP_SEL0         ; the joined table's id
PBNAME  EQU     FP_SEL1         ; the player name
PBROOM  EQU     FP_SEL2         ; "<endpoint>?table=<id>" for lobby appkey 9
PBEDIT  EQU     FP_SEL3         ; what the keyboard is typing into

; ---------------- the wire ( ?bin=1 ) ----------------
; /state, /ready, /roll/.., /bank/.. and /leave all return the SAME state
; blob; a staged move rides the next request in place of /state and its reply
; IS the next state. /tables returns Tables. All strings are lowercased and
; NUL-padded, one byte longer than their content width. A move the server
; does not like -- a mask the wrong length, a die that cannot score -- is
; IGNORED: the reply is simply the state as it was.
;
; Header, always present (99 bytes):
GOPC    EQU     0               ; playerCount (spectators appended)
GOSRVNM EQU     1               ; serverName[21]
GOPRMPT EQU     22              ; prompt[41]
GORND   EQU     63              ; round: 0 lobby, 1 up in play, 99 gameover
GOACTPL EQU     64              ; signed; $FF = -1 nobody, 0 = your turn
                                ;   (the server rotates you to index 0)
GOMVTIM EQU     65              ; seconds left, 0-255
GOVIEW  EQU     66              ; 1 = YOU are a spectator: input disabled
GOMOVES EQU     67              ; validMoves: 3 = roll or bank, 0 = neither
GOSTAT  EQU     68              ; bit 0: the roll on the table scored nothing
GOTURN  EQU     69              ; turnScore, u16 LE: the turn's running total
GODICE  EQU     71              ; the POOL: ascii '1'-'6', NUL after the last
GOKEPT  EQU     78              ; set aside this turn, the same way
GOSEL   EQU     85              ; '1' where a pool die can be part of a score
GOKROLL EQU     92              ; the mask of the last set-aside, '1' = that
                                ;   pool die went. It applies to the pool
                                ;   BEFORE that move, and survives the bank
                                ;   that ends a turn
NDICE   EQU     6               ; each of those four is NDICE + a NUL
GOPLYRS EQU     99              ; playerCount x 13-byte records
PLSTRID EQU     13
PLNAME  EQU     0               ; name[9]
PLALIAS EQU     9               ; index of the highlight char in name
PLREADY EQU     10              ; 1 ready, 0 not, $FE a spectator
PLSCORE EQU     11              ; the total, u16 LE

STFARK  EQU     $01             ; GOSTAT: no score in the roll, turn lost
TARGETH EQU     10000>>8        ; a total this high starts the last round:
TARGETL EQU     10000&$FF       ;   the server's TARGET_SCORE, not on the wire

; Round values.
RNLOBBY EQU     0
RNOVER  EQU     99

; /tables -- byte-identical to the card games' Tables struct.
TBSTRID EQU     36
TBID    EQU     0               ; table[9]
TBNAME  EQU     9               ; name[21]
TBPLYRS EQU     30              ; players[6], literal "cur / max"

GMINLEN EQU     99              ; the fixed header
GMAXLEN EQU     255             ; 99 + 12*13, the NREAD clamp
TMAXLEN EQU     361
PCMAX   EQU     12              ; the serializer's seat + spectator cap
; Twelve records end at offset 255, so EVERY field of every seat is in reach
; of a one-byte X index: no pointer and no slice paging.
NAMEMAX EQU     8               ; the wire field is nine with the NUL

; ---------------- zero page ----------------
; $80-$CF, and the stack must stay above $D3. $80-$8B is the transport's, as
; is $A8/$A9 (fujinet.inc); $81, $82 and $8C are the frame engine's; the rest
; is ours.
;
; THE STACK MOVES. The older 2600 siblings put variables in $80-$BF and gave
; the stack 64 bytes for a measured depth of about sixteen. This client
; carries the keyboard's cells and the last pool on top, which will not fit in
; 51 bytes. 44 bytes of stack is still twenty-two levels.
K36PAR  EQU     $81             ; the frame's parity: 0 or 4 (fkdisp36.inc)
SAVSP   EQU     $82             ; the stack pointer, parked across the kernel
FKIDX   EQU     $84             ; a render loop's index. Its own cell: FKTMP
                                ;   is not safe across a call
FKTMP   EQU     $85             ; scratch; any routine you call may clobber it
; THE FRAME ENGINE (NEWFRM and FNFCHK, in the fixed tail; DFRAME in
; fkdisp36.inc). VBTIM is TIM64T from the end of VSYNC to the end of line 39
; (the unblank is the WSYNC after it, on line 40). The timer is run to a MARK,
; VBTMIN short of the picture: work that is done by then gets its picture,
; work that is not keeps the frame blank (FNFCHK) and the picture waits for
; the next one. The picture is never late and VSYNC never stops.
FRMPH   EQU     $8C             ; 1 while a blank frame runs out (FNFCHK)
VBTIM   EQU     43              ; TIM64T from line 3 to the end of line 39
VBTMIN  EQU     9               ; its last stretch, kept for DFRAME: the mark
BLKT    EQU     17              ; T1024T from the mark to a blank frame's end
INRPT   EQU     $8D             ; INREPT's auto-repeat countdown
FKDGT   EQU     $8E             ; FKDEC's digit and leading-zero latch
FKREQ   EQU     $8F             ; the request in flight (RQ*)
FKTRIES EQU     $90             ; the settle loop's bound
FKDLY   EQU     $91             ; its inter-poll delay, in memory because
                                ;   NFRAME clobbers X and Y on both its paths
FKCIX   EQU     $90             ; a composer loop's index, and
FKCMOD   EQU    $91             ;   a second one.
                                ;   THE SETTLE LOOP'S TWO CELLS: a compose
                                ;   never runs inside a transaction
FKINP   EQU     $92             ; THIS FRAME'S input mask
FKAVL0  EQU     $92             ; NET_STATUS bytes waiting -- only ever live
FKAVL1  EQU     $93             ;   inside a transaction, when no input runs
FKPRV0  EQU     $94             ; the settle loop's previous reading
FKPRV1  EQU     $95
FKNUM0  EQU     $94             ; FKDEC's 16-bit number: never live with the
FKNUM1  EQU     $95             ;   settle loop, which composes nothing
FKRXL0  EQU     $96             ; the READ's reply length, captured at once
FKRXL1  EQU     $97
FKMIN0  EQU     $98             ; the length this request will settle for
FKMIN1  EQU     $99
FKERR   EQU     $9A             ; the last failure
SNDCNT  EQU     $9B             ; frames left on a cue. ITS OWN CELL: it was $AB,
                                ;   which is also FKCNT and FKNLEN, and every cue
                                ;   the lobby or the keyboard fired zeroed one of
                                ;   them -- and LCOUNT kept the cue from ever ending
FKERR2  EQU     $9C             ; APICALL's result, parked across a switch
; The text colour FNENDR gives the row it ends. Never 0, which the cartridge
; reads as "keep the row's colour". Set it before the first row of a screen.
FKINK   EQU     $9D
FKHL    EQU     $9E             ; the row to highlight, $FF for none, and
FKHLC   EQU     $9F             ;   its background. THESE TWO SERVE the seat
                                ;   that is up and the list and menu cursors,
                                ;   and HLSYNC (fklib.inc) puts them on the
                                ;   screen.
FKHLA   EQU     $A0             ; the row HLSYNC last highlighted, $FF none.
                                ;   Row backgrounds are cartridge state and
                                ;   survive a bank switch, so every bank that
                                ;   moves the bar knows what to put back
FKTRAYD EQU     $A1             ; the tray rows the game bank must redraw:
                                ;   TDPOOL, TDKEPT, TDTURN
FKGEN   EQU     $A2             ; FNENDR's wait: FNBTXG (or FNBGEN) before
FKGCNT  EQU     $A3             ;   the row went, and the polls left
FKFRAME EQU     $A4             ; a free-running frame counter
FKENT   EQU     $A5             ; EN*: what the bank being entered should do
FKPOLL  EQU     $A6             ; frames until the next request
FKCLS   EQU     $A7             ; the screen class (CL*)
FKSEL   EQU     $AA             ; list cursor / menu item
FKCNT   EQU     $AB             ; rows on the table list  -- LOBBY BANK ONLY
SNDPTR  EQU     $AC             ; the sound script step, 0 = silent
FKPCNT  EQU     $AD             ; playerCount from the last reply
FKRND   EQU     $AE             ; round: 0 lobby, 1 up, 99 over
FKACT   EQU     $AF             ; activePlayer, $FF = nobody
FKMYTRN EQU     $B0             ; ...and whether it is ours
FKNKEPT EQU     $B1             ; dice set aside this turn, from the wire
FKFINAL EQU     $B2             ; nonzero: somebody has 10000, last round
FKDCUR  EQU     $B3             ; the tray cursor: 0-5 a pool die, CROLL,
                                ;   CBANK
FKREVL  EQU     $B4             ; frames left on a REVEAL: somebody else's
                                ;   set-aside, drawn on the pool they picked
                                ;   it from (FKPRVP), before their roll lands
FKPICK  EQU     $B5             ; YOUR picks, bit i = pool die i is set aside
                                ;   on the next roll or bank. The button owns
                                ;   it; expanded to ascii only into the URL
FKNPOOL EQU     $B6             ; dice in the pool, from the wire
FKCLK   EQU     $B7             ; the local move clock, in seconds
FKTICK  EQU     $B8             ; frames until it ticks
FKPRVAC EQU     $B9             ; previous activePlayer -- the TURN edge
FKPRVST EQU     $BA             ; previous status -- the no-score edge
FKPRVPC EQU     $BB             ; previous playerCount -- the full-clear watch
FKPRVCL EQU     $BC             ; previous class
FKPRVT0 EQU     $BD             ; previous turnScore -- the MOVE edge: every
FKPRVT1 EQU     $BE             ;   set-aside raises it, a no-score zeroes it
FKANM   EQU     $C0             ; roll-animation frames left, 0 = the dice on
                                ;   screen are the truth
FKRSD0  EQU     $C1             ; the LFSR the animation shakes them with
FKRSD1  EQU     $C2
FKPLEN  EQU     $C3             ; the prompt line being composed: how many
                                ;   characters its second half sends
FKREQ2  EQU     $C4             ; the request staged for the next fetch
FKREDRW EQU     $C5             ; the composer's step
FKNLEN  EQU     $C6             ; the name's length, for AKWRITE and a
                                ;   re-edit. Its own cell: it has to survive
                                ;   the table list, whose bank uses $AB
FKPOFF  EQU     $C7             ; where the prompt's next line starts: each
                                ;   prompt row picks up where the last one
                                ;   broke
; The keyboard's -- NAME BANK ONLY, and dead across a bank switch.
EDCOL   EQU     $C8             ; the grid cursor's column, 0-31
EDROW   EQU     $C9             ; ...and row, 0-2
EDLEN   EQU     $CA             ; characters in the edit scratch
EDMENU  EQU     $CB             ; nonzero: ACCEPT / CANCEL / CLEAR is open
EDBEEP  EQU     $CC             ; frames left on the refusal's beep
; The pool the LAST reply had, a face a nibble (die 2i low, 2i+1 high, 0 =
; none): what a reveal draws somebody's set-aside on. Three bytes, where the
; wire's string is seven.
FKPRVP  EQU     $CD             ; $CD-$CF
FKILAT  EQU     $D2             ; THE INPUT LATCH: newly-pressed bits, OR'd in
                                ;   once a frame by DFRAME -- in EVERY bank --
                                ;   and drained by whichever hook cares.
                                ;   Nothing else keeps input alive while a
                                ;   poll or a compose is mapped, and those run
                                ;   for up to twenty frames at a stretch.
STKLOW  EQU     $D3             ; the stack must never reach below this

; ---------------- the dice, and the glyphs that draw them ----------------
; A die is ONE GLYPH: a 7x12 picture the cartridge draws over a column pair
; (FB_K36GLY in fujinet.inc). The pictures are src/diceglyph.inc, generated by
; tools/mkdice.py, and the cold start hands them to the cartridge once; they
; are its until the kernel goes off. A die goes in a pair's EVEN column and
; the odd column stays a space.
;
; Picked is a SHAPE, not a colour, because a row has one ink: a die in the
; pool is solid with the pips punched through, one you have picked to set
; aside a bar above and below with the pips in ink -- and somebody else's
; picks show the same way, in a reveal. The dice already set aside this turn
; have a row of their own, so they are solid dice in that row's dimmer ink.
; The tray's cursor is a pair of tall brackets, each a layer in the cell
; beside the die: '[' in the odd column before it, ']' in the even one after.
GLDIE   EQU     K36USER         ; $80-$85: faces 1-6
GLHELD  EQU     K36USER+6       ; $86-$8B: faces 1-6, picked
GLBLANK EQU     K36USER+12      ; $8C: a die with no face (unused here)
GLLB    EQU     K36USER+13      ; $8D: '[', the odd column's layer
GLRB    EQU     K36USER+14      ; $8E: ']', the even column's layer
NGLYPH  EQU     15

; ---------------- colours (NTSC) ----------------
; Blue page, and the inks that read against it. A row has ONE ink.
CBLACK  EQU     $00
CWHITE  EQU     $0E
CBG     EQU     $82             ; the page: blue
CTRAY   EQU     $84             ; row 0, the pool: a lighter blue
CKEPT   EQU     $0A             ; row 1, the dice set aside: out of play
CYELLOW EQU     $1E             ; the prompt when a roll scored nothing
CCURSOR EQU     $44             ; the highlight: the seat that is up, a list
                                ;   or menu selection. Dark enough that white
                                ;   reads on it
CRED    EQU     $34             ; no cartridge at all

; ---------------- the screen ----------------
; 14 rows x 36 columns on the cartridge's kernel. Rows 0-2 are the TRAY, which
; the game bank draws: the pool with ROLL beside it, the dice set aside with
; BANK beside them, and the turn's score and clock. Rows 3-13 are the
; composer's: the seats, the table and the server's prompt.
;
;   r0    [ROLL]     [1]  2   3   4   5   6
;   r1     BANK       5   5   5
;   r2    TURN  1250   0:42      FINAL ROUND
;   r4   >alice        4350                    the seat up: a red background
;   r10   TABLE: bar
;   r11   your turn                            the prompt, r11-13
RPOOL   EQU     0
RKEPT   EQU     1
RTURN   EQU     2
RROW0   EQU     3               ; the composer's rows: 3-13
NROWS   EQU     11
RSEAT0  EQU     4               ; six seat rows: 4-9
NSEATR  EQU     6
RTABLE  EQU     10
RPRMPT0 EQU     11              ; the prompt, wrapped over rows 11-13
; The tray. A die is a pair at TDIE0 + 4*i; its brackets sit in the cell
; either side, so TDIE0-1 is where the dice's columns start and ROLL / BANK
; and their brackets have the eleven before it.
TDIE0   EQU     12
TTILEW  EQU     TDIE0-1         ; the tile column: " [ROLL]    "
CROLL   EQU     NDICE           ; the cursor's stops past the dice
CBANK   EQU     NDICE+1
; FKTRAYD's bits: which tray row is stale.
TDPOOL  EQU     1
TDKEPT  EQU     2
TDTURN  EQU     4
TDALL   EQU     7
; A seat: a marker, eight of name, and the total right-aligned to SVAL0+4.
SVAL0   EQU     14
PLINEW  EQU     34              ; a prompt line, after its leading space

; ---------------- screen classes ----------------
CLLOBBY EQU     0
CLPLAY  EQU     1
CLOVER  EQU     2

; ---------------- timing, in frames ----------------
POLLFRM EQU     90              ; between /state polls in play, ~1.5s
LOBFRM  EQU     120             ; in the lobby, ~2s
OVERFRM EQU     180             ; at game over, ~3s: the server resets
MYFRM   EQU     240             ; on your own turn, ~4s: see NGOOD
FAILFRM EQU     150             ; after a failed poll
REVFRM  EQU     60              ; how long somebody's set-aside is shown on
                                ;   their old pool before their roll lands.
                                ;   Under POLLFRM, so no poll lands mid-reveal
ANMFRM  EQU     24              ; the roll animation: 8 flickers of 3 frames
ANMSTEP EQU     3
