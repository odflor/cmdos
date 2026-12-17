.include "zeropage.inc"
.include "c128.inc"
.include "expanded-driver.inc"

direct = $0F77                  ; Common ABI buffer, unused by direct swap.

        sta tmp3
        lda buffer
        sta ptr1
        lda buffer+1
        sta ptr1+1
        lda offset+1
        and #$3f
        sta tmp1
        sta $dffe
        lda offset+1
        rol a
        rol a
        rol a
        and #3
        sta tmp2
        lda offset+2
        asl a
        asl a
        ora tmp2
        sta tmp2
        sta $dfff
        lda tmp3
        and #$08
        bne prepare_direct
        ldx offset
        ldy #0
next:   lda tmp3
        cmp #$90
        beq write
        lda $de00,x
        sta (ptr1),y
        jmp advance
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
        lda tmp1
        clc
        adc #1
        and #$3f
        sta tmp1
        sta $dffe
        bne next
        inc tmp2
        lda tmp2
        sta $dfff
        jmp next
done:   lda #1
        rts

; Direct swap uses page-aligned GeoRAM offsets. The CPU copies each page
; straight to/from bank 1 while I/O stays mapped.
prepare_direct:
        ldx #direct_end-direct_code-1
:       lda direct_code,x
        sta direct,x
        dex
        bpl :-
        lda length
        sta ptr2
        lda length+1
        sta ptr2+1
        lda tmp3
        lsr a
        php                     ; Carry selects read from GeoRAM.
        sei
        jmp direct

direct_code:
        lda #MMU_CFG_CC65 | $40
        sta MMU_CR
        ldy #0
page_loop:
        ldx #0
        lda ptr2+1
        bne choose
        ldx ptr2
choose:
        bcs read_loop
write_loop:
        lda (ptr1),y
        sta $de00,y
        iny
        dex
        bne write_loop
        beq page_done
read_loop:
        lda $de00,y
        sta (ptr1),y
        iny
        dex
        bne read_loop
page_done:
        lda ptr2+1
        beq direct_done
        dec ptr2+1
        lda ptr2
        ora ptr2+1
        beq direct_done
        inc ptr1+1
        inc tmp1
        lda tmp1
        and #$3f
        sta tmp1
        sta $dffe
        bne page_loop
        inc tmp2
        lda tmp2
        sta $dfff
        jmp direct+(page_loop-direct_code)
direct_done:
        lda #MMU_CFG_CC65
        sta MMU_CR
        plp
        lda #1
        rts
direct_end:
.assert direct_end-direct_code <= 128, error, "GeoRAM transfer exceeds common buffer"
