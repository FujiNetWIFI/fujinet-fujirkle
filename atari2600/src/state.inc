; state.inc -- reading the reply where it lies.
;
; NOTHING IS BUFFERED. The reply stays painted in the cartridge's window until
; the next transaction, so every name, prompt and score is read straight out of
; it; the only strings ever copied anywhere are the two that ride out in a URL,
; and those go into the cartridge's own path buffers rather than console RAM.
;
; A record is 13 bytes at GOPLYRS + PLSTRID*i, and twelve of them end at
; offset 255: every field of every seat is one absolute,X load, with X out of
; SEATOFF.

; Bit N of a byte, by N. UNGATED, because url.inc wants it to expand the pick
; mask and the tray and the edges want it too, and those live in different
; banks.
BITTAB: DB      1,2,4,8,16,32,64,128

; ---------------------------------------------------------------------------
; GHDR -- cache the header fields the whole program reads every frame.
;
; UNGATED, because the network bank caches them the moment a reply lands and
; the URL it builds next wants the pool's length out of them.
GHDR:   lda     FNRPLY+GOPC
        sta     FKPCNT
        lda     FNRPLY+GORND
        sta     FKRND
        lda     FNRPLY+GOACTPL
        sta     FKACT
; The move clock is RESEEDED from the wire every poll and counted down
; locally in between, so it self-corrects rather than drifting.
        lda     FNRPLY+GOMVTIM
        sta     FKCLK
        lda     #60
        sta     FKTICK
; The pool and the dice set aside: strings, so their lengths are where the
; first NUL is. The lobby sends both empty.
        ldx     #0
GHD1:   lda     FNRPLY+GODICE,x
        beq     GHD2
        inx
        cpx     #NDICE
        bne     GHD1
GHD2:   stx     FKNPOOL
        ldx     #0
GHD3:   lda     FNRPLY+GOKEPT,x
        beq     GHD4
        inx
        cpx     #NDICE
        bne     GHD3
GHD4:   stx     FKNKEPT
; Your turn: the server rotates you to index 0, so "activePlayer is 0" is the
; whole test -- unless you are a spectator, who has no turn to take.
        lda     #0
        sta     FKMYTRN
        lda     FNRPLY+GOVIEW
        bne     GHDR9
        lda     FKACT
        bne     GHDR9
        lda     #1
        sta     FKMYTRN
GHDR9:  rts

; GSETCLS -- the screen class, from the round.
GSETCLS: lda   FKRND
        bne     GSC2
        lda     #CLLOBBY
        sta     FKCLS
        rts
GSC2:   cmp     #RNOVER
        bne     GSC3
        lda     #CLOVER
        sta     FKCLS
        rts
GSC3:   lda     #CLPLAY
        sta     FKCLS
        rts

        IF      FKHASUI|FKHASSCR
; SEATOFF -- seat i's record, as an offset into the reply window.
SEATOFF: DB     GOPLYRS+0*PLSTRID,GOPLYRS+1*PLSTRID,GOPLYRS+2*PLSTRID
        DB      GOPLYRS+3*PLSTRID,GOPLYRS+4*PLSTRID,GOPLYRS+5*PLSTRID
        DB      GOPLYRS+6*PLSTRID,GOPLYRS+7*PLSTRID,GOPLYRS+8*PLSTRID
        DB      GOPLYRS+9*PLSTRID,GOPLYRS+10*PLSTRID,GOPLYRS+11*PLSTRID
        ENDIF

        IF      FKHASUI
; ---------------------------------------------------------------------------
; FINSCAN -- FKFINAL nonzero if any seat has reached the target. The wire
; does not say it is the last round; the C clients work it out the same way.
FINSCAN: ldy    #0
        sty     FKFINAL
FS1:    cpy     FKPCNT
        bcs     FS9
        ldx     SEATOFF,y
        lda     FNRPLY+PLSCORE+1,x
        cmp     #TARGETH
        bcc     FS2
        bne     FS3
        lda     FNRPLY+PLSCORE,x
        cmp     #TARGETL
        bcc     FS2
FS3:    lda     #1
        sta     FKFINAL
        rts
FS2:    iny
        cpy     #PCMAX
        bne     FS1
FS9:    rts
        ENDIF

        IF      FKHASPICK
; ---------------------------------------------------------------------------
; LEGAL -- would the server take FKPICK as a set-aside? Carry CLEAR if so.
;
; The server IGNORES a set-aside it does not like and sends the state back
; unchanged, so a bad one is refused here, with a tone, before it costs a
; round trip. The rule is scoring.go's: every picked die must be part of a
; score. A 1 or a 5 always is; a 2, 3, 4 or 6 only three or more of a kind --
; unless all six are picked and they are a straight or three pairs.
;
; FKCMOD collects what the counts rule out: bit 0, a 2/3/4/6 picked once or
; twice; bit 1, a face whose count is not one (no straight); bit 2, a face
; whose count is neither none nor two (no three pairs). FKCIX counts the
; picks. Clobbers FKIDX, X and Y.
LEGAL:  lda     #0
        sta     FKCMOD
        sta     FKCIX
        lda     #1              ; the face being counted
        sta     FKIDX
LG1:    ldy     #0              ; how many of it are picked
        ldx     #0
LG2:    cpx     FKNPOOL
        bcs     LG4
        lda     BITTAB,x
        and     FKPICK
        beq     LG3
        lda     FNRPLY+GODICE,x
        and     #$0F            ; ascii '1'-'6' is $31-$36
        cmp     FKIDX
        bne     LG3
        iny
LG3:    inx
        bne     LG2             ; always
LG4:    tya
        clc
        adc     FKCIX
        sta     FKCIX
        cpy     #1
        beq     LG5
        lda     FKCMOD          ; not one of this face: no straight
        ora     #2
        sta     FKCMOD
LG5:    tya
        beq     LG6
        cpy     #2
        beq     LG6
        lda     FKCMOD          ; neither none nor two: no three pairs
        ora     #4
        sta     FKCMOD
LG6:    lda     FKIDX
        cmp     #1
        beq     LG7
        cmp     #5
        beq     LG7
        tya
        beq     LG7
        cpy     #3
        bcs     LG7
        lda     FKCMOD          ; a 2, 3, 4 or 6 short of three
        ora     #1
        sta     FKCMOD
LG7:    inc     FKIDX
        lda     FKIDX
        cmp     #7
        bne     LG1
        lda     FKCIX
        beq     LGBAD           ; nothing picked
        lda     FKCMOD
        lsr     a
        bcc     LGOK            ; every picked die scores on its own terms
        lda     FKCIX
        cmp     #NDICE
        bne     LGBAD
        lda     FKCMOD          ; all six: a straight or three pairs?
        and     #6
        cmp     #6
        beq     LGBAD
LGOK:   clc
        rts
LGBAD:  sec
        rts
        ENDIF

        IF      FKHASNET
; ---------------------------------------------------------------------------
; VALID8 -- is the reply long enough to be believed?
;
; MINIMUM, NOT EXACT: a longer reply is harmless, but a SHORTER one means
; every fixed offset below would be reading whatever the previous, bigger
; reply left behind -- and the window is not cleared between transactions, so
; that is real data from a real game and looks entirely plausible.
;
; Returns 0 if the reply may be used, FNEBADL if not.
VALID8: lda     FKREQ
        cmp     #RQTABLE
        bne     V8GAME
        lda     FKRXL1          ; a Tables: any nonzero length, and a count
        ora     FKRXL0
        beq     V8BAD
        lda     #0              ; and RETURN ZERO, not the length that proved
        rts                     ;   it: every caller reads this as an error
                                ;   code, and a 145-byte listing came back as
                                ;   error $91
V8GAME: lda     FKRXL1          ; at least the fixed header
        bne     V8G1
        lda     FKRXL0
        cmp     #GMINLEN
        bcc     V8BAD
V8G1:   lda     FNRPLY+GOPC
        beq     V8BAD           ; a table with nobody at it is not a state
        cmp     #PCMAX+1
        bcs     V8BAD
        tax
        lda     FNRPLY+GORND    ; any round, or 99
        cmp     #RNOVER+1
        bcs     V8BAD
        lda     FKRXL1          ; 256 and up is longer than any state
        bne     V8OK
        lda     FKRXL0          ; ...and at least 99 + 13*playerCount
        cmp     EXPGAM,x
        bcc     V8BAD
V8OK:   lda     #0
        rts
V8BAD:  lda     #FNEBADL
        rts

; The minimum lengths, GMINLEN + PLSTRID*pc for pc = 0..12. All under 256.
EXPGAM: DB      GMINLEN+0*PLSTRID,GMINLEN+1*PLSTRID,GMINLEN+2*PLSTRID
        DB      GMINLEN+3*PLSTRID,GMINLEN+4*PLSTRID,GMINLEN+5*PLSTRID
        DB      GMINLEN+6*PLSTRID,GMINLEN+7*PLSTRID,GMINLEN+8*PLSTRID
        DB      GMINLEN+9*PLSTRID,GMINLEN+10*PLSTRID,GMINLEN+11*PLSTRID
        DB      GMINLEN+12*PLSTRID
        ENDIF
