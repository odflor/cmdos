; Fastcall, A/X points to a terminated IEC leaf or tracked path in bank 0.
; Fold PETSCII letters without modifying the name used for OPEN.
.importzp ptr1
.export _krnl_image_name
.segment "CODE"
.proc _krnl_image_name
        sta ptr1
        stx ptr1+1
        ldy #0
scan:   lda (ptr1),y
        beq suffix
        iny
        bne scan
suffix: tya
        sec
        sbc #4
        bcc no
        tay
        lda (ptr1),y
        cmp #$2e
        bne no
        iny
        ldx #0
try:    lda (ptr1),y
        and #$7f
        cmp first,x
        bne next
        iny
        lda (ptr1),y
        and #$7f
        cmp second,x
        bne back
        iny
        lda (ptr1),y
        and #$7f
        cmp third,x
        beq yes
        dey
back:   dey
next:   inx
        cpx #8
        bne try
no:     lda #0
        rts
yes:    lda #1
        rts
; D64 D71 D81 D80 D82 G64 G71 NIB
first:  .byte $44,$44,$44,$44,$44,$47,$47,$4e
second: .byte $36,$37,$38,$38,$38,$36,$37,$49
third:  .byte $34,$31,$31,$30,$32,$34,$31,$42
.endproc
