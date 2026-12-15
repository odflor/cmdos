.import _krnl_reu_probe, _geo_probe
.import __SHELL_START__

.segment "LOADADDR"
        .word __SHELL_START__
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
