.include "zeropage.inc"
.export _row_end, _byte_at, _length
.import _head, _tail, _document, _edit_capacity

.code
; The document has two spans, [0,head) and [tail,capacity).
.proc _length
        lda _edit_capacity
        sec
        sbc _tail
        tay
        lda _edit_capacity+1
        sbc _tail+1
        tax
        tya
        clc
        adc _head
        pha
        txa
        adc _head+1
        tax
        pla
        rts
.endproc

; Convert a logical offset in A/X to a pointer in ptr1.
; ptr2 holds the original offset. Carry set means the second span.
.proc locate
        sta ptr2
        stx ptr2+1
        sec
        sbc _head
        tay
        txa
        sbc _head+1
        bcc first
        tax
        tya
        clc
        adc _tail
        tay
        txa
        adc _tail+1
        tax
        tya
        sec
        bcs address
first:  lda ptr2
address:
        php
        clc
        adc #<_document
        sta ptr1
        txa
        adc #>_document
        sta ptr1+1
        plp
        rts
.endproc

.proc _byte_at
        jsr locate
        ldy #0
        lda (ptr1),y
        ldx #0
        rts
.endproc

; Return the logical position of CR, the soft wrap or the document end.
; Limit each scan to the bytes in its span. Empty rows beyond EOF keep
; their input offset, as required by the viewport renderer.
.proc _row_end
        jsr locate
        ; Default to no gap crossing within this row.
        ldy #$ff
        sty tmp1
        bcs remaining
        lda _head
        sec
        sbc ptr2
        tay
        lda _head+1
        sbc ptr2+1
        bne remaining
        sty tmp1
remaining:
        jsr _length
        sec
        sbc ptr2
        tay
        txa
        sbc ptr2+1
        bcc empty
        bne full
        cpy #80
        bcs full
        tya
        beq empty
        tax
        bne start
full:   ldx #80
start:  ldy #0
loop:   cpy tmp1
        bne read
        ; Rebase the pointer without changing the current column.
        lda ptr1
        sec
        sbc _head
        sta ptr1
        lda ptr1+1
        sbc _head+1
        sta ptr1+1
        lda ptr1
        clc
        adc _tail
        sta ptr1
        lda ptr1+1
        adc _tail+1
        sta ptr1+1
read:   lda (ptr1),y
        cmp #13
        beq done
        iny
        dex
        bne loop
done:   tya
        clc
        adc ptr2
        ldx ptr2+1
        bcc :+
        inx
:       rts
empty:  lda ptr2
        ldx ptr2+1
        rts
.endproc

; Moving the gap by swaps is reversible. A cut leaves its bytes in the
; gap until the next edit. Returning to the same position restores them
; in order even after scrolling or searching far beyond the gap.
.export _move_to
.proc _move_to
        sta ptr4
        stx ptr4+1
        sec
        sbc _head
        sta ptr3
        txa
        sbc _head+1
        sta ptr3+1
        ora ptr3
        beq finish
        lda #<_document
        clc
        adc _head
        sta ptr1
        lda #>_document
        adc _head+1
        sta ptr1+1
        lda #<_document
        clc
        adc _tail
        sta ptr2
        lda #>_document
        adc _tail+1
        sta ptr2+1
        lda ptr4
        sta _head
        lda ptr4+1
        sta _head+1
        lda _tail
        clc
        adc ptr3
        sta _tail
        lda _tail+1
        adc ptr3+1
        sta _tail+1
        ldy #0
        ldx ptr3
        bit ptr3+1
        bmi back
        cpx #0
        beq right
        inc ptr3+1
right:  jsr swap
        iny
        bne :+
        inc ptr1+1
        inc ptr2+1
:       dex
        bne right
        dec ptr3+1
        bne right
finish: rts
back:   cpy #0
        bne :+
        dec ptr1+1
        dec ptr2+1
:       dey
        jsr swap
        inx
        bne back
        inc ptr3+1
        bne back
        rts
swap:   lda (ptr1),y
        pha
        lda (ptr2),y
        sta (ptr1),y
        pla
        sta (ptr2),y
        rts
.endproc
