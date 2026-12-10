; fkedge.asm -- bank 7: what the reply CHANGED.
;
; Entered from the network bank the moment a reply has landed and validated.
; Every edge in the game is decided here, once, in one vblank: whether the
; server took your move, whether somebody else's set-aside is shown before
; their roll lands, whether the pool rattles, where the cursor goes, which
; seat is lit, and which cue plays. It draws nothing: the composer (bank 5)
; and the tray (bank 1) draw what this decides.
;
; THE WIRE HAS NO "LAST MOVE" FIELD beyond keepRoll, so every edge is a
; comparison with the reply before: the seat that was up, its status, and the
; turn's score -- which every set-aside raises and a no-score zeroes, so it
; moves on every move there is.

        CPU     6502
        INCLUDE "vcs.inc"
        INCLUDE "fujinet.inc"
        INCLUDE "fkdefs.inc"
        INCLUDE "../build/tail.inc"
FKBANK  EQU     BANKEDG
FKHASUI EQU     1               ; the diff
FKHASSCR EQU    0
FKHASPICK EQU   0
FKHASCLS EQU    0
FKHASSTR EQU    0
FKHASRPL EQU    0
FKHASED EQU     0
FKHASDEC EQU    0
FKHASNET EQU    0
FKHASHL EQU     0               ; it decides FKHL; the game bank applies it
FKHASCUE EQU    1               ; this bank starts cues
SNDLAST EQU     SN_BANK         ; every cue there is

        ORG     $1000

; Entered BETWEEN frames, after the network bank has spent part of this
; vblank reading and checking the reply. So the frame in hand is drawn without
; a hook, and the edges get the whole of the next one.
EENTRY: lda     #0
        sta     FKREDRW
        jsr     DFRUN
        jmp     DLOOP

APPVBL: jsr     SNDSTEP
        lda     FKREDRW
        bne     EDONE
        inc     FKREDRW
        jmp     CEDGE

EDONE:  lda     #ENGAME
        sta     FKENT
        lda     #BANKROW
        jmp     FKGOTO

; ---------------------------------------------------------------------------
; CEDGE -- everything this reply says has changed.
;
; FKCIX collects WHAT MOVED: bit 0 the turn passed, bit 1 the turn's score
; changed, bit 2 a no-score came up. Any of them means a new pool is on the
; table. FKCMOD is 1 after a full clear, when there was no reply before this
; one to compare with.
CEDGE:  jsr     FINSCAN
; A reveal still up when a reply lands -- RESET, the clock, the menu -- is cut
; short, and the screen catches up with this reply instead. FKPRVP is still
; the pool it was drawing, not the last reply's, so this reply reveals
; nothing: FKCMOD 2.
        ldx     #0
        lda     FKREVL
        beq     CE0
        stx     FKREVL
        jsr     ROLLANM
        ldx     #2
CE0:    stx     FKCMOD

; ---- the full clear ----
; A class change or a seat count change: whatever the last reply was, it was
; not this game as it stands, so nothing is compared with it -- whoever is up
; is starting a turn, and there is no old pool to reveal anything on.
        lda     FKPCNT
        cmp     FKPRVPC
        bne     CECLR
        lda     FKCLS
        cmp     FKPRVCL
        beq     CE1
CECLR:  lda     #1
        sta     FKCMOD
        lda     #$FF
        sta     FKPRVAC
        lda     #0
        sta     FKPRVST
        sta     FKPICK
        sta     FKPRVP
        sta     FKPRVP+1
        sta     FKPRVP+2
        lda     #RQSTATE        ; nor is there a move of ours to judge
        sta     FKREQ
        lda     FKCLS
        cmp     #CLOVER
        bne     CE1
        lda     FKPRVCL         ; over FROM PLAY, not a rejoin at the end
        cmp     #CLPLAY
        bne     CE1
        lda     #SN_OVER
        jsr     SNDCUE
CE1:    lda     FKPCNT
        sta     FKPRVPC
        lda     FKCLS
        sta     FKPRVCL

; ---- what moved ----
        lda     #0
        sta     FKCIX
        lda     FKACT
        cmp     FKPRVAC
        beq     CE2
        lda     #1
        sta     FKCIX
CE2:    lda     FNRPLY+GOTURN
        cmp     FKPRVT0
        bne     CE2A
        lda     FNRPLY+GOTURN+1
        cmp     FKPRVT1
        beq     CE3
CE2A:   lda     FKCIX
        ora     #2
        sta     FKCIX
CE3:    lda     FNRPLY+GOSTAT
        and     #STFARK
        beq     CE4
        lda     FKPRVST
        and     #STFARK
        bne     CE4
        lda     FKCIX
        ora     #4
        sta     FKCIX
CE4:

; ---- the reveal: somebody else's set-aside, on the pool they took it from ----
;
; keepRoll is the mask of the last set-aside, and it applies to the pool
; BEFORE it -- the one the last reply had, which FKPRVP kept. So for one
; second the tray shows that pool with their picks barred, and then their
; roll lands. Only when it is that one move: by somebody else, after a reply
; this one can be compared with, and not the turn passing off a no-score,
; which set nothing aside. A mask whose length is not that pool's means they
; made two moves between polls, and the roll just lands.
        lda     FKCMOD
        bne     CE6
        lda     FKCLS
        cmp     #CLPLAY
        bne     CE6
        lda     FKCIX
        beq     CE6             ; nothing moved
        ldx     FKPRVAC
        beq     CE6             ; ours: we watched it go
        inx
        beq     CE6             ; nobody was up
        lda     FKPRVST
        and     #STFARK
        bne     CE6
        jsr     PRVLEN
        beq     CE6
        stx     FKTMP
        ldx     #0
CE5A:   lda     FNRPLY+GOKROLL,x
        beq     CE5B
        inx
        cpx     #NDICE
        bne     CE5A
CE5B:   cpx     FKTMP
        bne     CE6
        lda     #REVFRM         ; the game bank counts it down, and the roll
        sta     FKREVL          ;   lands when it runs out (REVTICK)
        lda     #SN_BOT
        jsr     SNDCUE
        jmp     CE7
; No reveal: the new pool rattles in now.
CE6:    lda     FKCIX
        beq     CE7
        lda     FKCLS
        cmp     #CLPLAY
        bne     CE7
        jsr     ROLLANM

; ---- the verdict on your move ----
; The server ignores a set-aside it does not like and sends the state back as
; it was, so NOTHING MOVING is the refusal. Your picks stay up to be put right.
CE7:    lda     FKREQ
        ldx     #RQSTATE
        stx     FKREQ
        cmp     #RQROLL
        beq     CE7A
        cmp     #RQBANK
        bne     CE8
CE7A:   ldx     FKCIX
        bne     CE7B
        lda     #SN_BAD
        jsr     SNDCUE
        jmp     CE8
CE7B:   cmp     #RQBANK
        bne     CE8
        lda     #SN_BANK
        jsr     SNDCUE

; ---- the rest of the cues, least important first: a cue replaces the last ----
CE8:    lda     FKCIX
        and     #1
        beq     CE8A
        lda     FKMYTRN         ; your turn has come round
        beq     CE8A
        lda     #SN_TURN
        jsr     SNDCUE
CE8A:   lda     FKCIX
        beq     CE8B
        jsr     HOTDICE
        bcc     CE8B
        lda     #SN_HOT
        jsr     SNDCUE
CE8B:   lda     FKCIX
        and     #4
        beq     CE9
        lda     #SN_FARK
        jsr     SNDCUE

; ---- your picks, and the cursor ----
; Not your turn: none. Your turn and something moved -- it has just come
; round, or your roll has landed -- a fresh pool: none, and the cursor on the
; first die that can score, or on ROLL when none can. Your turn and nothing
; moved: a poll, or a refusal, and the picks stand.
CE9:    lda     FKMYTRN
        bne     CE9A
        lda     #0
        sta     FKPICK
        beq     CE10            ; always
CE9A:   lda     FKCIX
        beq     CE10
        lda     #0
        sta     FKPICK
        ldx     #0
CE9B:   cpx     FKNPOOL
        bcs     CE9C
        lda     FNRPLY+GOSEL,x
        cmp     #'1'
        beq     CE9D
        inx
        bne     CE9B            ; always
CE9C:   ldx     #CROLL
CE9D:   stx     FKDCUR

; ---- the seat that is up, lit ----
CE10:   lda     #$FF
        ldx     FKCLS
        cpx     #CLPLAY
        bne     CE10A
        ldx     FKACT
        cpx     #NSEATR
        bcs     CE10A           ; nobody, or a seat past the six shown
        txa
        clc
        adc     #RSEAT0
CE10A:  sta     FKHL
        lda     #CCURSOR
        sta     FKHLC

; ---- this reply, for the next one to be compared with ----
; The pool too, unless a reveal is drawing the old one: REVTICK packs this
; reply's when it runs out.
        lda     FKACT
        sta     FKPRVAC
        lda     FNRPLY+GOSTAT
        sta     FKPRVST
        lda     FNRPLY+GOTURN
        sta     FKPRVT0
        lda     FNRPLY+GOTURN+1
        sta     FKPRVT1
        lda     FKREVL
        bne     CEX
        jmp     PRVPACK
CEX:    rts

        INCLUDE "fklib.inc"
        INCLUDE "state.inc"
        INCLUDE "dice.inc"
        INCLUDE "sound.inc"
        INCLUDE "fkdisp36.inc"

        END
