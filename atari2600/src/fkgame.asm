; fkgame.asm -- bank 1: the tray, the cursor, the clock and the cues. The
; bank the program sits in whenever it is not talking or composing.
;
; It owns ROWS 0-2, the tray, outright: the pool, your picks and the cursor on
; them, the dice set aside, the turn's score and the clock are all made of
; things the player just did or that tick here, so they are drawn here the
; frame they change. Rows 3-13 are the composer's (bank 5), redrawn when a
; reply lands; the seat that is up is a row background (HLSYNC), so moving it
; redraws nothing.

        CPU     6502
        INCLUDE "vcs.inc"
        INCLUDE "fujinet.inc"
        INCLUDE "fkdefs.inc"
        INCLUDE "../build/tail.inc"
FKBANK  EQU     BANKGAM
FKHASUI EQU     0               ; the diff is the edge bank's
FKHASSCR EQU    0
FKHASPICK EQU   1               ; picking, and checking the picks
FKHASCLS EQU    0
FKHASSTR EQU    1
FKHASRPL EQU    0
FKHASED EQU     0
FKHASDEC EQU    1               ; the turn's score
FKHASNET EQU    0
FKHASHL EQU     1               ; the seat that is up
FKHASCUE EQU    1               ; this bank starts cues
SNDLAST EQU     SN_BAD          ; every cue a press can start

        ORG     $1000

; Entered from the composer's vblank hook (ENGRUN), or between frames after a
; poll that failed (ENGNEXT). Either way DFRUN finishes or draws the frame in
; hand, and the program runs from here.
GENTRY: jsr     DFRUN
        jmp     DLOOP

; ---------------------------------------------------------------------------
; APPVBL -- the per-frame hook, inside the vblank.
APPVBL: jsr     SNDSTEP
        jsr     ANMTICK
        jsr     REVTICK
        jsr     HLSYNC
; Drain the latch DFRAME filled in. Not a scan: the scan already happened
; this frame, in this bank or in whichever one was mapped when the button
; actually went down.
        lda     FKILAT
        ldx     #0
        stx     FKILAT
        sta     FKINP

        and     #IN_SEL
        beq     GA2
        lda     #ENMENU
        sta     FKENT
        lda     #BANKMNU
        jmp     FKGOTO

GA2:    lda     FKINP
        and     #IN_RST
        beq     GA3
        lda     #0              ; RESET is a SWITCH on this console and it
        sta     FKPOLL          ;   restarts nothing: poll now
        jmp     GA4

; READYING UP IS SAMPLED HERE, EVERY FRAME, and not in the lobby's own screen:
; the lobby is a panel the composer draws once a poll, so a press made between
; two polls would simply be dropped. Every port in this family ended up
; sampling the toggle in the wait loop for the same reason.
GA3:    lda     FKCLS
        cmp     #CLLOBBY
        bne     GA3B
        lda     FKINP
        and     #IN_FIRE
        beq     GA4
        lda     #RQREADY        ; a BARE /ready toggles; the seat's own flag
        sta     FKREQ2          ;   comes back in its record
        lda     #SN_SEL
        jsr     SNDCUE
        jmp     GA4
GA3B:   lda     FKINP
        jsr     TURNIN

GA4:    jsr     GCLOCK
; The tray, when something on it moved. LAST, so a press this frame is in it.
        jsr     TRAYDO
; The poll clock stops AT zero and the switch is taken here, INSIDE the
; vblank, so the network bank finishes this frame. The test comes before the
; decrement, or a due poll would wrap the clock to 255.
GA5:    lda     FKREQ2
        bne     GAFETCH
        lda     FKPOLL
        beq     GAFETCH
        dec     FKPOLL
        rts
GAFETCH: lda    #ENFETCH
        sta     FKENT
        lda     #BANKNET
        jmp     FKGOTO

; ---------------------------------------------------------------------------
; GCLOCK -- the move clock, counted down LOCALLY.
;
; The reply window belongs to the cartridge, so counting down in place would
; go nowhere; and when it reaches zero the server has already banked for you
; and moved on, so the clock POLLS rather than waiting for a button that will
; never come.
GCLOCK: lda     FKMYTRN
        beq     GCL9
        lda     FKCLK
        beq     GCL9
        dec     FKTICK
        bne     GCL9
        lda     #60
        sta     FKTICK
        lda     FKTRAYD         ; row 2 shows it
        ora     #TDTURN
        sta     FKTRAYD
        dec     FKCLK
        bne     GCL1
        lda     #0              ; time up: find out where the game went
        sta     FKPOLL
        rts
GCL1:   lda     FKCLK           ; a click on the last few seconds
        cmp     #6
        bcs     GCL9
        lda     #SN_CLICK
        jmp     SNDCUE
GCL9:   rts

        INCLUDE "fklib.inc"
        INCLUDE "state.inc"
        INCLUDE "dice.inc"
        INCLUDE "turn.inc"
        INCLUDE "sound.inc"
        INCLUDE "fkdisp36.inc"

        END
