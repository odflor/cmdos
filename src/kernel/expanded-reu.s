.include "expanded-driver.inc"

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
        pla
        sta $df01
        lda $df00
        and #$60
        cmp #$40
        beq ok
        lda #0
        rts
ok:     lda #1
        rts
