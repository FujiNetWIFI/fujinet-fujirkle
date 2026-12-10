; rows.inc -- rows 3-13: everything on the screen below the tray.
;
;   row  3      blank: the tray's edge
;   rows 4-9    the seats: '>' on whoever is up, the name, the total (or RDY,
;               in the lobby)
;   row  10     the table
;   rows 11-13  the server's prompt, word-wrapped
;
; RHALFA opens row X and sends its first half; RHALFB sends the rest and ends
; it, a frame later or the same one. Nothing else sends a row while the
; composer runs, so the cartridge holds the half it has.

; RHALFA -- open row X (RROW0..RROW0+NROWS-1) and compose its first half.
RHALFA: stx     FKIDX
        txa
        jsr     FNROWA
        lda     #CWHITE
        sta     FKINK
        lda     #' '
        sta     FNRSEL+FH_TCHR
        ldx     FKIDX
        cpx     #RSEAT0
        bcc     RHA9            ; row 3
        cpx     #RTABLE
        bcc     RHASEAT
        bne     RHAPR
        ldx     #STABLE&$FF
        ldy     #STABLE>>8
        jmp     FNSTRP
; A prompt line: where it breaks. A roll that scored nothing says so in
; yellow.
RHAPR:  lda     FNRPLY+GOSTAT
        and     #STFARK
        beq     RHAPR1
        lda     #CYELLOW
        sta     FKINK
RHAPR1: jmp     PLBRK
; A seat: the marker, then eight columns of the name as the server sent it.
RHASEAT: txa
        sec
        sbc     #RSEAT0
        cmp     FKPCNT
        bcs     RHA9            ; nobody in this seat
        tay
        lda     #' '
        cpy     FKACT
        bne     RHAS1
        lda     #'>'            ; the seat to move
RHAS1:  sta     FNRSEL+FH_TCHR
        ldx     SEATOFF,y
        ldy     #NAMEMAX
        jmp     FNRPLA
RHA9:   rts

; RHALFB -- compose the rest of row X, and end the row.
RHALFB: cpx     #RSEAT0
        bcc     RHBEND          ; row 3
        cpx     #RTABLE
        bcc     RHBSEAT
        bne     RHBPR
        ldx     #GOSRVNM
        ldy     #20
        jsr     FNRPLA
        jmp     FNENDR
RHBPR:  jsr     PLOUT
RHBEND: jmp     FNENDR
; A seat's total, right-aligned to end at column SVAL0+4; RDY in the lobby; and
; nothing at all for a spectator, who has no score.
RHBSEAT: txa
        sec
        sbc     #RSEAT0
        cmp     FKPCNT
        bcs     RHBEND
        sta     FKCIX
        lda     #SVAL0-2-NAMEMAX
        jsr     FNSPC
        ldy     FKCIX
        ldx     SEATOFF,y
        lda     FNRPLY+PLREADY,x
        cmp     #$FE
        beq     RHBEND
        ldy     FKCLS
        cpy     #CLLOBBY
        bne     RHBS1
        cmp     #1
        bne     RHBEND
        ldx     #SRDY&$FF
        ldy     #SRDY>>8
        jsr     FNSTRP
        jmp     FNENDR
RHBS1:  lda     FNRPLY+PLSCORE,x
        sta     FKNUM0
        lda     FNRPLY+PLSCORE+1,x
        sta     FKNUM1
        jsr     DEC5
        jmp     FNENDR

; ---------------------------------------------------------------------------
; PLBRK / PLOUT -- the next line of the server's prompt, from offset FKPOFF,
; in two halves. PLBRK works out how much of it fits in PLINEW columns,
; broken at a space if the rest is longer, into FKPLEN; PLOUT sends that much
; and leaves FKPOFF at the line after, past the space it broke on. At the end
; of the prompt they send nothing, and the row ends blank.
;
; It is the only thing on the wire that names the winner, and breaking at
; spaces is the difference between a sentence and a ransom note.
PLBRK:  ldy     FKPOFF
        ldx     #0
PB1:    lda     FNRPLY+GOPRMPT,y
        beq     PB4             ; the end: what is left fits
        cpx     #PLINEW
        bcs     PB2             ; a full line, and more after it
        iny
        inx
        bne     PB1
; Walk back to the last space in what we were going to take -- unless the
; line ends exactly on one.
PB2:    cmp     #' '
        beq     PB4
PB3:    dey
        dex
        beq     PB5             ; no space at all: take the whole width
        lda     FNRPLY+GOPRMPT,y
        cmp     #' '
        bne     PB3             ; on a space: X is the length before it
PB4:    stx     FKPLEN
        rts
PB5:    ldx     #PLINEW
        bne     PB4             ; always

PLOUT:  ldy     FKPOFF
        ldx     FKPLEN
        beq     PO2
PO1:    lda     FNRPLY+GOPRMPT,y
        sta     FNRSEL+FH_TCHR
        iny
        dex
        bne     PO1
PO2:    lda     FNRPLY+GOPRMPT,y
        cmp     #' '
        bne     PO3
        iny                     ; swallow the space we broke on
PO3:    sty     FKPOFF
        rts

STABLE: DB      "TABLE: ",0
SRDY:   DB      "  RDY",0
