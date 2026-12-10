; url.inc -- building the devicespec, streamed straight into the TX page a
; character at a time.
;
; NOTHING IS ASSEMBLED IN RAM, because there is no RAM to assemble it in: the
; cartridge counts the payload itself, so nothing here tracks a length. The
; worst case is /roll/MMMMMM with the query, about 90 bytes against the
; 320-byte TX ceiling.
;
; The table id and the player name never enter console RAM at all. They live
; in the cartridge's own path buffers and are streamed out with FP_TXRAW --
; "raw", not FP_TX, because FP_TX pads to exactly 256 bytes and padding in the
; middle of a URL is not a URL.
;
; THE PICK MASK IS EXPANDED HERE AND NOWHERE ELSE. FKPICK is one byte, a bit
; per pool die, set = set that die aside. The server wants one ascii '0'/'1'
; per die IN THE POOL -- exactly the pool's length, or it ignores the move --
; so the expansion is a bit test and a character, and no buffer exists
; anywhere in the program.

; UTXS -- append the NUL-terminated string at FNPTRL/H to the TX stream.
UTXS:   ldy     #0
UTXS1:  lda     (FNPTRL),y
        beq     UTXS2
        sta     FNTX
        iny
        bne     UTXS1
UTXS2:  rts

; UTXP -- point at the string whose address is X (lo) / Y (hi) and stream it.
UTXP:   stx     FNPTRL
        sty     FNPTRH
        jmp     UTXS

; UTXB -- stream the selected cartridge path buffer exactly as it stands.
UTXB:   sta     FNRSEL+FH_PATHO ; select
        lda     #FP_TXRAW
        sta     FNRSEL+FH_PATHO
        rts

; ---------------------------------------------------------------------------
; BLDURL -- stream the devicespec for request FKREQ.
BLDURL: lda     #'N'
        sta     FNTX
        lda     #':'
        sta     FNTX
; The server, from the cartridge's third path buffer: fkname puts the lobby's
; there when the lobby joined us to a table, the baked-in one when it did not.
        lda     #PBROOM
        jsr     UTXB

        lda     FKREQ
        cmp     #RQTABLE
        bne     BURL1
; /tables carries its own query and takes neither a table nor a player: the
; whole point of it is that we have not joined one yet.
        ldx     #UTABLS&$FF
        ldy     #UTABLS>>8
        jmp     UTXP

BURL1:  cmp     #RQSTATE
        bne     BURL2
        ldx     #USTATE&$FF
        ldy     #USTATE>>8
        jsr     UTXP
        jmp     BURLQ

BURL2:  cmp     #RQREADY
        bne     BURL3
; A BARE /ready TOGGLES, matching every other client in the family: the lobby
; reads the seat's own ready flag back out of its record rather than tracking
; what it thinks it sent.
        ldx     #UREADY&$FF
        ldy     #UREADY>>8
        jsr     UTXP
        jmp     BURLQ

BURL3:  cmp     #RQROLL
        bne     BURL4
        ldx     #UROLL&$FF
        ldy     #UROLL>>8
        bne     BURL4A          ; always: the strings are not in page zero
BURL4:  cmp     #RQBANK
        bne     BURL5
        ldx     #UBANK&$FF
        ldy     #UBANK>>8
BURL4A: jsr     UTXP
        ldx     #0
BURL4B: cpx     FKNPOOL
        bcs     BURLQ
        lda     BITTAB,x
        and     FKPICK
        beq     BURL4C
        lda     #'1'            ; set aside
        bne     BURL4D
BURL4C: lda     #'0'            ; stays in the pool
BURL4D: sta     FNTX
        inx
        bne     BURL4B          ; always

BURL5:  ldx     #ULEAVE&$FF
        ldy     #ULEAVE>>8
        jsr     UTXP

BURLQ:  ldx     #UQTAB&$FF
        ldy     #UQTAB>>8
        jsr     UTXP
        lda     #PBTABLE
        jsr     UTXB
        ldx     #UQPLR&$FF
        ldy     #UQPLR>>8
        jsr     UTXP
        lda     #PBNAME
        jsr     UTXB
        ldx     #UQBIN&$FF
        ldy     #UQBIN>>8
        jmp     UTXP

UTABLS: DB      "tables?bin=1",0
USTATE: DB      "state",0
UREADY: DB      "ready",0
UROLL:  DB      "roll/",0
UBANK:  DB      "bank/",0
ULEAVE: DB      "leave",0
UQTAB:  DB      "?table=",0
UQPLR:  DB      "&player=",0
UQBIN:  DB      "&bin=1",0
