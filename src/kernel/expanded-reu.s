.include "c128.inc"
.include "expanded-driver.inc"

direct = $0F77

        php
        sei
        pha
        lda $d030
        pha
        and #$fe
        sta $d030               ; The original REC requires 1 MHz.
        lda $d506
        pha
        lda $df00
        ldx #6
loop:   lda buffer,x
        sta $df02,x
        dex
        bpl loop
        ldx #0
        stx $df09
        stx $df0a
        tsx
        lda $0103,x
        and #$08
        beq transfer
        lda $d506
        and #$3f
        ora #$40                ; C128 VIC/DMA bank 1 (RCR bit 6).
        sta $d506
        ldy #direct_end-direct_code-1
:       lda direct_code,y
        sta direct,y
        dey
        bpl :-
        lda $0103,x
        and #$f7
        jsr direct
        jmp status
transfer:
        lda $0103,x
        and #$f7
        sta $df01
status:
        lda $df00
        tay
        pla
        sta $d506
        pla
        sta $d030
        pla
        plp
        tya
        and #$60
        cmp #$40
        beq ok
        lda #0
        rts
ok:     lda #1
        rts

; VICE versions that select the CPU bank for DMA see the same bank as
; the hardware's VIC/DMA selector. Both maps keep I/O enabled.
direct_code:
        ldx #MMU_CFG_CC65 | $40
        stx MMU_CR
        sta $df01
        ldx #MMU_CFG_CC65
        stx MMU_CR
        rts
direct_end:
