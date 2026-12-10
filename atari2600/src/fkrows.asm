; fkrows.asm -- bank 5: rows 3-13, the seats, the table and the prompt.
;
; Entered from the edge bank's hook with everything already decided. It
; composes each row in TWO HALVES (rows.inc) -- a seat's name, then its total;
; a prompt line's break, then its text -- because a whole one is more than is
; safe in what is left of a vblank: the cartridge holds a row it has been sent
; half of, and nothing else sends one while this bank runs.
;
; As many halves a frame as the vblank has room for, which is usually two, so
; the eleven rows take about eleven frames. Then the tray is the game bank's,
; and it goes back there.

        CPU     6502
        INCLUDE "vcs.inc"
        INCLUDE "fujinet.inc"
        INCLUDE "fkdefs.inc"
        INCLUDE "../build/tail.inc"
FKBANK  EQU     BANKROW
FKHASUI EQU     0               ; the edges are bank 7's
FKHASSCR EQU    1               ; the seats' records
FKHASPICK EQU   0
FKHASCLS EQU    0
FKHASSTR EQU    1
FKHASRPL EQU    1               ; names and the table, out of the reply
FKHASED EQU     0
FKHASDEC EQU    1
FKHASNET EQU    0
FKHASHL EQU     0
FKHASCUE EQU    0               ; this bank starts cues

CSDONE  EQU     2*NROWS         ; the step after the last half
; Ticks of the timer a half needs before it may start. A seat's total is about
; 850 cycles, 14 ticks, and a prompt line's break about as much at worst; this
; is generous, because the cost of being wrong is a frame that stays blank.
CSROOM  EQU     16

        ORG     $1000

; ENTERED MID-FRAME, from the edge bank's vblank hook, so this bank finishes
; that frame before starting one of its own.
CENTRY: lda     #0
        sta     FKREDRW
        sta     FKPOFF
        jsr     DFRUN
CLOOP:  jsr     DFRAME
        lda     FKREDRW
        cmp     #CSDONE
        bcc     CLOOP
; Composed. The tray is the game bank's to draw, a row a frame from the
; first one it is back.
        lda     #TDALL
        sta     FKTRAYD
        lda     #ENGRUN
        sta     FKENT
        lda     #BANKGAM
        jmp     FKGOTO

; ---------------------------------------------------------------------------
; APPVBL -- halves, while there is room.
APPVBL: jsr     SNDSTEP         ; a cue begun in the last bank keeps playing
CA1:    lda     FKREDRW
        cmp     #CSDONE
        bcs     CAX
        jsr     CDROOM
        bcc     CAX
        lda     FKREDRW
        lsr     a               ; the row's index; the half in the carry
        php
        clc
        adc     #RROW0
        tax
        plp
        bcs     CA2
        jsr     RHALFA
        jmp     CA3
CA2:    jsr     RHALFB
CA3:    inc     FKREDRW
        jmp     CA1
CAX:    rts

; CDROOM -- is there room for one more half before the mark? C set if so.
;
; TIMINT is tested BEFORE INTIM is read, because reading INTIM clears the
; latch DFRUN waits on, and clearing it past zero loses the mark: the timer
; free-runs, the latch is not set again until it wraps 256 ticks later, and
; the frame runs 213 scanlines on with no VSYNC. So the read is checked too:
; more than the timer was loaded with is a wrap. The latch it cleared is set
; again, and there is no room.
CDROOM: bit     TIMINT
        bmi     CDRNO
        lda     INTIM
        cmp     #VBTIM+1
        bcs     CDRWRAP
        cmp     #CSROOM
        rts
CDRWRAP: lda    #0
        sta     TIM1T           ; expires at once: the latch is set again
CDRNO:  clc
        rts

        INCLUDE "fklib.inc"
        INCLUDE "state.inc"
        INCLUDE "rows.inc"
        INCLUDE "sound.inc"
        INCLUDE "fkdisp36.inc"

        END
