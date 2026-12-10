; fktail.asm -- the fixed half: the trampoline, the shared transport, the
; frame engine's shared half, and the cold stub. See fkcore.inc for why each
; of them has to live at an address that does not move.

        CPU     6502
        INCLUDE "vcs.inc"
        INCLUDE "fujinet.inc"
        INCLUDE "fkdefs.inc"
; The tail has no bank identity -- it IS the shared copy -- but it is
; assembled next to the same equates every bank uses.
FKBANK  EQU     BANKLOB

        INCLUDE "fkcore.inc"

        END
