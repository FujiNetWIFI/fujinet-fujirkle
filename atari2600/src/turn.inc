; turn.inc -- your turn: where the cursor is, and what a press of it means.
;
; The cursor has eight stops: the six places of the pool, and the ROLL and
; BANK tiles to their left, one above the other. Left and right walk the pool
; and off its left end onto ROLL; up is ROLL and down is BANK from anywhere.
; Fire on a die picks it to set aside, or puts it back; fire on ROLL or BANK
; sets the picks aside and rolls the rest, or banks the turn.
;
; A pick the server would refuse is refused HERE, with a tone: it ignores a
; bad set-aside without a word, so the turn would simply sit there. A die
; that cannot score at all (selectable '0') cannot be picked, and LEGAL
; (state.inc) checks the picks as a set before they go.
;
; Nothing here draws. The tray redraws what FKTRAYD says is stale.

; TURNIN -- one frame of your turn. A = the newly-pressed mask.
; Leaves FKREQ2 set when a move has been staged, so the poll that follows
; carries it INSTEAD of /state and there is never a second round trip.
TURNIN: sta     FKTMP
        lda     FKMYTRN
        beq     TIN0
        lda     FNRPLY+GOVIEW   ; a spectator watches and does not play
        bne     TIN0
        lda     FKREVL          ; the pool on screen is somebody else's
        beq     TIN1            ;   old one until the reveal runs out
TIN0:   rts
TIN1:   lda     FKTMP
        and     #IN_UP
        beq     TI1
        lda     #CROLL
        bne     TISET           ; always
TI1:    lda     FKTMP
        and     #IN_DOWN
        beq     TI2
        lda     #CBANK
TISET:  cmp     FKDCUR
        beq     TIN9
        sta     FKDCUR
        jmp     TIMOVE
TI2:    lda     FKTMP
        and     #IN_LEFT
        beq     TI3
        lda     FKDCUR
        cmp     #CROLL
        bcs     TIN9            ; on a tile: nothing to the left
        tax
        beq     TI2A
        dex
        stx     FKDCUR
        jmp     TIMOVE
TI2A:   lda     #CROLL          ; off the left of the pool
        sta     FKDCUR
        jmp     TIMOVE
TI3:    lda     FKTMP
        and     #IN_RIGHT
        beq     TI4
        lda     FKDCUR
        cmp     #CROLL
        bcc     TI3A
        lda     FKNPOOL         ; from a tile onto the pool's first die
        beq     TIN9
        lda     #0
        sta     FKDCUR
        jmp     TIMOVE
TI3A:   clc
        adc     #1
        cmp     FKNPOOL
        bcs     TIN9            ; the pool's last die
        sta     FKDCUR
        jmp     TIMOVE
TI4:    lda     FKTMP
        and     #IN_FIRE
        beq     TIN9
        ldx     FKDCUR
        cpx     #CROLL
        bcs     TIGO
        cpx     FKNPOOL
        bcs     TIBAD
        lda     FNRPLY+GOSEL,x
        cmp     #'1'
        bne     TIBAD           ; that die is in no score at all
        lda     BITTAB,x
        eor     FKPICK
        sta     FKPICK
        lda     FKTRAYD
        ora     #TDPOOL
        sta     FKTRAYD
        lda     #SN_HOLD
        jmp     SNDCUE
TIN9:   rts

; ROLL or BANK. Both set the picks aside first, so both need some, and a set
; the server will take.
TIGO:   lda     FNRPLY+GOMOVES
        beq     TIBAD           ; a no-score: the turn is already lost
        jsr     LEGAL
        bcs     TIBAD
        lda     #RQROLL
        ldx     FKDCUR
        cpx     #CROLL
        beq     TIGO1
        lda     #RQBANK
TIGO1:  sta     FKREQ2
        lda     #SN_ROLL
        jmp     SNDCUE
TIBAD:  lda     #SN_BAD
        jmp     SNDCUE

; TIMOVE -- the cursor moved: its brackets are on row 0 or row 1, and it
; clicks.
TIMOVE: lda     FKTRAYD
        ora     #TDPOOL|TDKEPT
        sta     FKTRAYD
        lda     #SN_CLICK
        jmp     SNDCUE
