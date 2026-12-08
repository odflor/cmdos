.include "zeropage.inc"
.include "expanded-driver.inc"

        sta command
        lda buffer
        sta ptr1
        lda buffer+1
        sta ptr1+1
        lda offset+1
        and #$3f
        sta page
        sta $dffe
        lda offset+1
        rol a
        rol a
        rol a
        and #3
        sta frame
        lda offset+2
        asl a
        asl a
        ora frame
        sta frame
        sta $dfff
        ldx offset
        ldy #0
next:   lda command
        cmp #$90
        beq write
        cmp #$93
        lda $de00,x
        bcs compare
        sta (ptr1),y
        jmp advance
compare:
        cmp (ptr1),y
        beq advance
        lda #0
        rts
write:  lda (ptr1),y
        sta $de00,x
advance:
        lda length
        bne :+
        dec length+1
:       dec length
        lda length
        ora length+1
        beq done
        inc ptr1
        bne :+
        inc ptr1+1
:       inx
        bne next
        lda page
        clc
        adc #1
        and #$3f
        sta page
        sta $dffe
        bne next
        inc frame
        lda frame
        sta $dfff
        jmp next
done:   lda #1
        rts
command: .byte 0
page:    .byte 0
frame:   .byte 0
