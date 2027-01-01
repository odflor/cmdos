; Fast scalar FOR interpreter. Four byte planes overlay the empty VM
; stack. Never commit an inexact result. fi identifies the retry PC.
.export _fast_batch
.import _basic_scratch, _fc, _fi, _fn
; Match basic_scratch.fast in basic-vm.c (cc65 packs fields).
_fa = _basic_scratch + 4*128
_fb = _fa + 16
_fd = _fb + 16
_fsub = _fd + 16
_narrow = _fsub + 16
.import _flimit, _fstep, _fshort
.segment "BSS"
result: .res 4
ticks:  .res 1
short:  .res 1
.segment "CODE"
.proc _fast_batch
    lda #32
    sta ticks
loop:
    lda #0
    sta _fi
op:
    ldy _fi
    cpy _fn
    bne body
    jmp advance
body:
    ldx _fa,y
    lda _narrow,y
    sta short
    lda _fsub,y
    beq plus
    lda _fb,y
    tay
    sec
    .repeat 4,I
        lda _basic_scratch+128*I,x
        sbc _basic_scratch+128*I,y
        sta result+I
    .endrepeat
    jmp store
plus:
    lda _fb,y
    tay
    clc
    .repeat 4,I
        lda _basic_scratch+128*I,x
        adc _basic_scratch+128*I,y
        sta result+I
    .endrepeat
store:
    ldy _fi
    ldx _fd,y
    jsr checked
    bcc retry
    inc _fi
    jmp op
retry:
    lda #0
    rts
advance:
    lda _fshort
    sta short
    ldx _fc
    clc
    .repeat 4,I
        lda _basic_scratch+128*I,x
        adc _fstep+I
        sta result+I
    .endrepeat
    jsr checked
    bcc retry
    ; Signed comparison via subtraction. Both operands fit in 25 bits.
    lda _fstep+3
    bmi descending
    sec
    .repeat 4,I
        lda _flimit+I
        sbc result+I
    .endrepeat
    jmp test
descending:
    sec
    .repeat 4,I
        lda result+I
        sbc _flimit+I
    .endrepeat
test:
    bmi done
    dec ticks
    beq poll
    jmp loop
poll:
    lda #2
    rts
done:
    lda #1
    rts
checked:
    lda short
    beq wide
    lda result+1
    bmi negative
    lda result+2
    ora result+3
    bne fail
    beq ok
negative:
    lda result+2
    and result+3
    cmp #$ff
    bne fail
    beq ok
wide:
    lda result+3
    beq ok
    cmp #$ff
    bne fail
    lda result
    ora result+1
    ora result+2
    beq fail
ok:
    .repeat 4,I
        lda result+I
        sta _basic_scratch+128*I,x
    .endrepeat
    sec
    rts
fail:
    clc
    rts
.endproc

; cc65 fastcall signed AX -> SINGLE in sreg:AX. Normalize the 16-bit
; magnitude directly. All such values are exactly representable.
.export _single_int
.importzp sreg
.proc _single_int
    sta sreg
    stx sreg+1
    ldy #142
    cpx #$80
    bcc positive
    sec
    lda #0
    sbc sreg
    sta sreg
    lda #0
    sbc sreg+1
    sta sreg+1
    jmp normalize
positive:
    ora sreg+1
    bne normalize
    lda #$80
    sta sreg+1
    lda #0
    rts
normalize:
    lda sreg+1
    bmi pack
    asl sreg
    rol sreg+1
    dey
    bne normalize
pack:
    txa
    and #$80
    sta result
    ldx sreg
    lda sreg+1
    asl
    sta sreg
    tya
    lsr
    ora result
    sta sreg+1
    ror sreg
    lda #0
    rts
.endproc
