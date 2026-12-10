; dice.inc -- the tray, rows 0-2: the pool, the dice set aside, the turn.
;
; A die on screen is one glyph code (fkdefs.inc GLDIE, GLHELD) in a tray row,
; which the game bank writes. The edge bank decides what the dice ARE when a
; reply lands -- a roll to rattle, somebody's set-aside to show first -- and
; the game bank draws them, and animates them, from that.
;
; ONE ROW A FRAME. FKTRAYD says which of the three is stale and TRAYDO sends
; the first of them: the cartridge has one row buffer and FNENDR waits for it,
; so three rows in one vblank is a frame that runs blank.

        IF      FKHASUI|(FKBANK=BANKGAM)
; PRVFACE -- A = the face of die X in the LAST reply's pool, 0 if it had none.
; Keeps X; clobbers Y.
PRVFACE: txa
        lsr     a
        tay
        lda     FKPRVP,y
        bcc     PRVF1           ; an even die is the low nibble
        lsr     a
        lsr     a
        lsr     a
        lsr     a
PRVF1:  and     #$0F
        rts

; PRVPACK -- this reply's pool into FKPRVP, for the next reply's reveal. A
; NUL is a nibble of 0, and the wire pads the string with NULs.
;
; NOT WHILE A REVEAL IS UP: FKPRVP is the pool it is drawing. The edge bank
; skips it when it starts one, and REVTICK packs the pool that came with it
; when it runs out -- no reply can land in between without cutting it short.
PRVPACK: ldx   #0
        ldy     #0
PRVP1:  lda     FNRPLY+GODICE+1,x
        and     #$0F
        asl     a
        asl     a
        asl     a
        asl     a
        sta     FKTMP
        lda     FNRPLY+GODICE,x
        and     #$0F
        ora     FKTMP
        sta     FKPRVP,y
        inx
        inx
        iny
        cpy     #NDICE/2
        bne     PRVP1
        rts
        ENDIF

        IF      FKHASUI|FKHASPICK
; HOTDICE -- carry SET if the table shows hot dice: every die scored, so the
; turn rolls six fresh ones and keeps its score. The server's prompt says so
; to everybody but the player it happened to, so it is worked out here.
HOTDICE: lda    FKNKEPT
        bne     HOTN
        lda     FKNPOOL
        cmp     #NDICE
        bne     HOTN
        lda     FNRPLY+GOSTAT
        and     #STFARK
        bne     HOTN
        lda     FNRPLY+GOTURN
        ora     FNRPLY+GOTURN+1
        beq     HOTN            ; a turn's first roll: six dice and nothing yet
        sec
        rts
HOTN:   clc
        rts
        ENDIF

        IF      FKHASUI
; ---------------------------------------------------------------------------
; ROLLANM -- arm the roll animation, seeded from the frame counter so two
; consoles watching the same table do not rattle in step.
ROLLANM: lda   #ANMFRM
        sta     FKANM
        lda     FKFRAME
        ora     #1
        sta     FKRSD0
        rts

; PRVLEN -- X = how many dice the last reply's pool had; Z set if none.
PRVLEN: ldx     #0
PRVL1:  jsr     PRVFACE
        beq     PRVL2
        inx
        cpx     #NDICE
        bne     PRVL1
PRVL2:  txa
        rts
        ENDIF

        IF      FKBANK=BANKGAM
; ---------------------------------------------------------------------------
; ANMTICK -- one frame of the roll animation, from the vblank hook.
;
; The display loop IS the program, so the animation is a countdown the hook
; steps, and every ANMSTEP frames the pool is redrawn with new faces on every
; die in it. The last frame redraws it with the truth.
ANMTICK: lda   FKANM
        beq     ANMT9
        dec     FKANM
        beq     ANMT8           ; the last frame: put the truth back
ANMT1:  sec                     ; every ANMSTEP frames, not every frame:
        sbc     #ANMSTEP        ;   eight flickers, not twenty-four, or the
        bcs     ANMT1           ;   dice are a grey blur
        adc     #ANMSTEP
        bne     ANMT9           ; not on a step boundary
ANMT8:  lda     FKTRAYD
        ora     #TDPOOL
        sta     FKTRAYD
ANMT9:  rts

; REVTICK -- one frame of a reveal. When it runs out the tray catches up with
; the reply: the new pool rattles in, and the rows the reveal held go too.
REVTICK: lda   FKREVL
        beq     REVT9
        dec     FKREVL
        bne     REVT9
        lda     #ANMFRM
        sta     FKANM
        lda     FKTRAYD
        ora     #TDALL
        sta     FKTRAYD
        jmp     PRVPACK
REVT9:  rts

; DRAND -- a 16-bit LFSR. Seeded from the frame counter at each roll.
DRAND:  lda     FKRSD1
        lsr     a
        ror     FKRSD0
        bcc     DRND1
        lda     FKRSD1
        eor     #$B4
        sta     FKRSD1
        lda     FKRSD0
        eor     #$01
        sta     FKRSD0
DRND1:  lda     FKRSD0
        ora     FKRSD1
        bne     DRND2
        lda     #$A5            ; never let it reach zero and stop
        sta     FKRSD0
DRND2:  lda     FKRSD0
        rts

; ---------------------------------------------------------------------------
; TRAYDO -- send the first stale tray row. While a reveal is up, only the
; pool: rows 1 and 2 still show the set-aside and the score from BEFORE the
; move being revealed, which is what the pool on screen goes with.
TRAYDO: lda     FKTRAYD
        beq     TRD9
        lsr     a
        bcs     TRAY0
        ldx     FKREVL
        bne     TRD9
        lsr     a
        bcc     TRD1
        jmp     TRAY1
TRD1:   lsr     a
        bcc     TRD9
        jmp     TRAY2
TRD9:   rts

; ---------------------------------------------------------------------------
; TRAY0 -- row 0. In play, the ROLL tile and the pool:
;
;   col  0      space
;   col  1      '[' when the cursor is on ROLL
;   cols 2-5    ROLL
;   col  6      ']' when the cursor is on ROLL
;   col  11+4i  '[' when the cursor is on die i
;   col  12+4i  die i, a glyph over the pair 12+4i / 13+4i
;   col  14+4i  ']' when the cursor is on die i
;
; so the pair after die i holds its ']' and die i+1's '[' at once: they are
; layers on opposite sides of the pair, and the cartridge draws the two as one.
; Elsewhere, what the screen is.
TRAY0:  lda     FKTRAYD
        and     #$FF-TDPOOL
        sta     FKTRAYD
        lda     #CWHITE
        sta     FKINK
        lda     #RPOOL
        jsr     FNROWA
        lda     #' '
        sta     FNRSEL+FH_TCHR
        lda     FKCLS
        cmp     #CLPLAY
        beq     TP0
        ldx     #SFIRE&$FF
        ldy     #SFIRE>>8
        cmp     #CLLOBBY
        beq     TP0A
        ldx     #SGOVER&$FF
        ldy     #SGOVER>>8
TP0A:   jsr     FNSTRP
        jmp     FNENDR
TP0:    ldx     #CROLL
        ldy     #0              ; "ROLL"
        jsr     TTILE
        ldx     #0
TP1:    stx     FKIDX
        jsr     TRLB
        ldx     FKIDX
        jsr     TRFACE
        sta     FNRSEL+FH_TCHR
        lda     #' '
        sta     FNRSEL+FH_TCHR
        ldx     FKIDX
        jsr     TRRB
        ldx     FKIDX
        inx
        cpx     #NDICE
        bne     TP1
        jmp     FNENDR

; TRAY1 -- row 1, in the dimmer ink: the BANK tile and the dice set aside
; this turn, at the pool's columns. Hot dice empty it, and it says so.
TRAY1:  lda     FKTRAYD
        and     #$FF-TDKEPT
        sta     FKTRAYD
        lda     #CKEPT
        sta     FKINK
        lda     #RKEPT
        jsr     FNROWA
        lda     FKCLS
        cmp     #CLPLAY
        bne     TK9             ; elsewhere the row is blank
        lda     #' '
        sta     FNRSEL+FH_TCHR
        ldx     #CBANK
        ldy     #4              ; "BANK"
        jsr     TTILE
        jsr     HOTDICE
        bcc     TK1
        lda     #CYELLOW
        sta     FKINK
        ldx     #SHOT&$FF
        ldy     #SHOT>>8
        jsr     FNSTRP
        jmp     FNENDR
TK1:    ldx     #0
TK2:    cpx     FKNKEPT
        bcs     TK9
        lda     #' '            ; no cursor on this row's dice
        sta     FNRSEL+FH_TCHR
        lda     FNRPLY+GOKEPT,x
        and     #$0F
        clc
        adc     #GLDIE-1
        sta     FNRSEL+FH_TCHR
        lda     #' '
        sta     FNRSEL+FH_TCHR
        sta     FNRSEL+FH_TCHR
        inx
        bne     TK2             ; always
TK9:    jmp     FNENDR

; TRAY2 -- row 2: the turn's score, your clock, and the last round.
;
;   cols 1-4    TURN
;   cols 6-10   the turn score of whoever is up
;   cols 14-17  m:ss, on your turn only
;   cols 25-35  FINAL ROUND, once anybody has the target
TRAY2:  lda     FKTRAYD
        and     #$FF-TDTURN
        sta     FKTRAYD
        lda     #CWHITE
        sta     FKINK
        lda     #RTURN
        jsr     FNROWA
        lda     FKCLS
        cmp     #CLPLAY
        bne     TT9
        ldx     #STURN&$FF
        ldy     #STURN>>8
        jsr     FNSTRP
        lda     FNRPLY+GOTURN
        sta     FKNUM0
        lda     FNRPLY+GOTURN+1
        sta     FKNUM1
        jsr     DEC5
        lda     #3
        jsr     FNSPC
; The clock, m:ss. Never more than 255 seconds. Only yours: anybody else's is
; reseeded a poll at a time and would only jump about.
        lda     FKMYTRN
        beq     TC0
        lda     FKCLK
        bne     TC1
TC0:    lda     #4
        jsr     FNSPC
        jmp     TF0
TC1:    ldx     #'0'
TC2:    cmp     #60
        bcc     TC3
        sbc     #60             ; carry is set
        inx
        bne     TC2
TC3:    stx     FNRSEL+FH_TCHR
        ldx     #':'
        stx     FNRSEL+FH_TCHR
        ldx     #'0'
TC4:    cmp     #10
        bcc     TC5
        sbc     #10
        inx
        bne     TC4
TC5:    stx     FNRSEL+FH_TCHR
        ora     #'0'
        sta     FNRSEL+FH_TCHR
TF0:    lda     FKFINAL
        beq     TT9
        lda     #7
        jsr     FNSPC
        ldx     #SFINAL&$FF
        ldy     #SFINAL>>8
        jsr     FNSTRP
TT9:    jmp     FNENDR

; TTILE -- a tile: cursor stop X's brackets round the four letters at STILES+Y,
; then spaces out to where the dice start. Opens no row and ends none.
TTILE:  stx     FKIDX
        sty     FKTMP
        jsr     TRLB
        ldy     FKTMP
        ldx     #4
TTL1:   lda     STILES,y
        sta     FNRSEL+FH_TCHR
        iny
        dex
        bne     TTL1
        ldx     FKIDX
        jsr     TRRB
        lda     #TTILEW-7
        jmp     FNSPC

; TRLB / TRRB -- append the cursor's '[' or ']' if it is on stop X, else a
; space. The cursor is shown only on your own turn, and not over a reveal.
TRLB:   lda     #GLLB
        bne     TRB1            ; always
TRRB:   lda     #GLRB
TRB1:   cpx     FKDCUR
        bne     TRB2
        ldx     FKMYTRN
        beq     TRB2
        ldx     FKREVL
        bne     TRB2
        ldx     FNRPLY+GOVIEW   ; a spectator has no cursor
        beq     TRB3
TRB2:   lda     #' '
TRB3:   sta     FNRSEL+FH_TCHR
        rts

; TRFACE -- A = what goes in pool place X: a die, a picked die, or a space.
;
; Over a reveal it is the LAST reply's pool, with the set-aside the wire's
; keepRoll names picked out on it. Otherwise it is the pool, with your picks;
; and while the animation runs, every die in it shows a random face.
TRFACE: lda     FKREVL
        beq     TRF5
        jsr     PRVFACE
        beq     TRFSP
        tay
        lda     FNRPLY+GOKROLL,x
        cmp     #'1'
        beq     TRFPK
        bne     TRFON           ; always
TRF5:   cpx     FKNPOOL
        bcs     TRFSP
        lda     FKANM
        beq     TRF6
        jsr     DRAND
        and     #7
        cmp     #6
        bcc     TRF0
        and     #3
TRF0:   clc
        adc     #GLDIE
        rts
TRF6:   lda     FNRPLY+GODICE,x
        and     #$0F            ; ascii '1'-'6' is $31-$36
        tay
        lda     BITTAB,x
        and     FKPICK
        bne     TRFPK
TRFON:  tya
        clc
        adc     #GLDIE-1
        rts
TRFPK:  tya
        clc
        adc     #GLHELD-1
        rts
TRFSP:  lda     #' '
        rts

STILES: DB      "ROLLBANK"
SFIRE:  DB      "FIRE: READY UP",0
SGOVER: DB      "GAME OVER",0
STURN:  DB      " TURN ",0
SFINAL: DB      "FINAL ROUND",0
SHOT:   DB      "HOT DICE! ROLL ALL SIX",0
        ENDIF
