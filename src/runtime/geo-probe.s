.export _geo_probe

.bss
saved:  .res 1
other:  .res 1
.code
; 16 KiB frames. Check both window readback and aliasing with frame zero.
; Restore every byte touched, including when a frame mirrors frame zero.
_geo_probe:
        php
        sei
        ldx #0
        stx $dffe
        stx $dfff
        ldy $de00
        lda $de7f
        sta other
        lda #$35
        sta $de00
        lda #$ca
        sta $de7f
        lda #$35
        cmp $de00
        bne restore
        lda #$ca
        cmp $de7f
restore:
        php
        sty $de00
        lda other
        sta $de7f
        plp
        bne absent
        ldx #1
frame:
        stx $dfff
        lda $de00
        sta saved
        tya
        eor #$ff
        sta $de00
        cmp $de00
        bne failed
        lda #0
        sta $dfff
        cpy $de00
        php
        stx $dfff
        lda saved
        sta $de00
        plp
        bne found
        cpx #1
        bne next
        ldx #16
next:   txa
        asl a
        tax
        bne frame
        lda #64
        bne done
failed: lda saved
        sta $de00
        ; Unpopulated chips may return an open bus instead of mirroring.
found:  txa
        lsr a
        lsr a
        bne done
absent: lda #0
done:   ldx #0
        stx $dfff
        plp
        rts
