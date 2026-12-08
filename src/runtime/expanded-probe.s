.import _krnl_reu_probe, _geo_probe

.segment "LOADADDR"
        .word $7400
.code
        jsr _krnl_reu_probe
        ldx #1
        cmp #0
        bne done
        jsr _geo_probe
        ldx #2
        cmp #0
        bne done
        ldx #0
done:   rts
