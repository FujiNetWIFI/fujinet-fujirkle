; fkmenu.asm -- bank 3: the SELECT menu, and the help behind it.
;
; SELECT is a SWITCH on this console -- a bit in a RIOT register the program
; reads -- and what it means is the client's to choose. Here it opens the
; menu, because RESET is worth more as "poll now" than as anything else: a
; player who thinks the game has stalled wants the screen to catch up, and
; that is one switch away.
;
; LEAVE sends /leave and then a fresh /tables, so the seat is GIVEN UP rather
; than abandoned. An abandoned seat is held by the server until its clock runs
; out, and everyone else at the table waits for it.

        CPU     6502
        INCLUDE "vcs.inc"
        INCLUDE "fujinet.inc"
        INCLUDE "fkdefs.inc"
        INCLUDE "../build/tail.inc"
FKBANK  EQU     BANKMNU
FKHASUI EQU     0
FKHASSCR EQU    0
FKHASPICK EQU   0
FKHASCLS EQU    1
FKHASSTR EQU    1
FKHASRPL EQU    0
FKHASED EQU     0
FKHASDEC EQU    0
FKHASNET EQU    0
FKHASHL EQU     1               ; the selection bar
FKHASCUE EQU    1               ; this bank starts cues
SNDLAST EQU     SN_SEL

NITEMS  EQU     3
RITEM0  EQU     4               ; the items: rows 4, 6 and 8
RHELP0  EQU     2               ; the help: rows 2-12

        ORG     $1000

; Entered from the game bank's hook: finish that frame, then draw.
UENTRY: jsr     DFRUN
        lda     #0
        sta     FKSEL
        sta     FKCMOD          ; 0 = the menu, 1 = the help page
        jsr     UDRAW
        jmp     DLOOP

; UDRAW -- the whole menu, with the bar on the item. Moving the bar after this
; redraws nothing.
UDRAW:  lda     #CWHITE
        sta     FKINK
        jsr     FNCLS
        lda     #RPOOL
        ldx     #SMENUT&$FF
        ldy     #SMENUT>>8
        jsr     FNSROW
        lda     #0
        sta     FKCIX
UDR1:   lda     FKCIX
        asl     a
        tax
        lda     UITEMS+0,x
        ldy     UITEMS+1,x
        tax
        lda     FKCIX
        asl     a
        clc
        adc     #RITEM0
        jsr     FNSROW
        inc     FKCIX
        lda     FKCIX
        cmp     #NITEMS
        bne     UDR1
; USEL -- the bar on item FKSEL.
USEL:   lda     FKSEL
        asl     a
        clc
        adc     #RITEM0
        sta     FKHL
        lda     #CCURSOR
        sta     FKHLC
        jmp     HLSYNC

; UHELP -- the help page, which any press closes.
UHELP:  lda     #$FF            ; no bar on the help
        sta     FKHL
        jsr     HLSYNC
        jsr     FNCLS
        lda     #RPOOL
        ldx     #SHELPT&$FF
        ldy     #SHELPT>>8
        jsr     FNSROW
        lda     #0
        sta     FKCIX
UHL1:   lda     FKCIX
        asl     a
        tax
        lda     UHELPL+0,x
        ldy     UHELPL+1,x
        tax
        lda     FKCIX
        clc
        adc     #RHELP0
        jsr     FNSROW
        inc     FKCIX
        lda     FKCIX
        cmp     #NHELPL
        bne     UHL1
        rts

; ---------------------------------------------------------------------------
APPVBL: jsr     SNDSTEP
; Drain the latch DFRAME filled in. Not a scan: the scan already happened
; this frame, in this bank or in whichever one was mapped when the button
; actually went down.
        lda     FKILAT
        ldx     #0
        stx     FKILAT
        sta     FKTMP
        lda     FKCMOD
        beq     UA0
; In the help, any press goes back to the menu.
        lda     FKTMP
        beq     UAR
        lda     #0
        sta     FKCMOD
        lda     #SN_CLICK
        jsr     SNDCUE
        jmp     UDRAW
UA0:    lda     FKTMP
        and     #IN_UP
        beq     UA1
        lda     FKSEL
        beq     UAR
        dec     FKSEL
        jmp     UARD
UA1:    lda     FKTMP
        and     #IN_DOWN
        beq     UA2
        lda     FKSEL
        cmp     #NITEMS-1
        bcs     UAR
        inc     FKSEL
        jmp     UARD
UA2:    lda     FKTMP
        and     #IN_SEL         ; SELECT again closes it, unchanged
        bne     UARES
        lda     FKTMP
        and     #IN_FIRE
        beq     UAR
        lda     FKSEL
        beq     UARES           ; RESUME
        cmp     #1
        beq     UAHELP          ; HOW TO PLAY
        jmp     ULEAVE          ; LEAVE
UAR:    rts
UARD:   lda     #SN_CLICK
        jsr     SNDCUE
        jmp     USEL

UAHELP: lda     #1
        sta     FKCMOD
        lda     #SN_CLICK
        jsr     SNDCUE
        jmp     UHELP

; Resuming is a full recompose, because the menu has overwritten every row
; the game was using -- the rows are the cartridge's and survive a bank
; switch, so a screen that simply switched back would show the menu under the
; seats. It goes back through the edge bank, which finds the reply it already
; judged and so changes nothing -- your picks and the cursor stand -- and puts
; the seat's bar back. The menu's bar comes off first.
UARES:  lda     #SN_SEL
        jsr     SNDCUE
        jsr     UHLOFF
        lda     #ENEDGE
        sta     FKENT
        lda     #BANKEDG
        jmp     FKGOTO

ULEAVE: lda     #SN_SEL
        jsr     SNDCUE
        jsr     UHLOFF
        lda     #ENCLRK         ; the lobby's server key first, or a reboot
        sta     FKENT           ;   would sit us back down at this table
        lda     #BANKNAM
        jmp     FKGOTO

UHLOFF: lda     #$FF
        sta     FKHL
        jmp     HLSYNC

SMENUT: DB      "MENU",0
SHELPT: DB      "HOW TO PLAY",0
UITEMS: DW      SRESUME,SHELPI,SLEAVE
SRESUME: DB     "RESUME",0
SHELPI: DB      "HOW TO PLAY",0
SLEAVE: DB      "LEAVE TABLE",0

NHELPL  EQU     11
UHELPL: DW      SH0,SH1,SH2,SH3,SH4,SH5,SH6,SH7,SH8,SH9,SH10
SH0:    DB      "PICK DICE THAT SCORE, THEN ROLL",0
SH1:    DB      "THE REST OR BANK THE TURN. A ROLL",0
SH2:    DB      "THAT SCORES NOTHING LOSES IT ALL.",0
SH3:    DB      "10000 STARTS THE LAST ROUND.",0
SH4:    DB      0
SH5:    DB      "1S 100  5S 50  3 ALIKE: FACE X 100",0
SH6:    DB      "THREE 1S 1000  4/5/6 ALIKE: X2,4,8",0
SH7:    DB      "STRAIGHT OR THREE PAIRS: 1500",0
SH8:    DB      0
SH9:    DB      "FIRE PICKS. UP: ROLL  DOWN: BANK",0
SH10:   DB      "RESET ASKS THE SERVER NOW.",0

        INCLUDE "fklib.inc"
        INCLUDE "sound.inc"
        INCLUDE "fkdisp36.inc"

        END
