.export _krnl_reu_probe
.export _krnl_reu_transfer, _reu_offset, _reu_buffer, _reu_length

.bss
saved: .res 9
sample: .res 8
low: .res 1
high: .res 2
probe_bank: .res 1
_reu_buffer: .res 2
_reu_offset: .res 3
_reu_length: .res 2

.code
; Capacity in 64 KiB banks. $FF represents 256 banks (16 MiB).
_krnl_reu_probe:
        php
        sei
        lda $df04
        pha
        eor #$ff
        sta $df04
        cmp $df04
        beq present
        pla
        sta $df04
        lda #0
        plp
        rts
present:
        pla
        sta $df04
        ldx #8
save:   lda $df02,x
        sta saved,x
        dex
        bpl save
        lda #0
        sta $df09
        sta $df0a
        tax
        lda #$91
        jsr dma
        lda sample
        sta low
        lda #1
        sta probe_bank
probe_next:
        ldx probe_bank
        lda #$91
        jsr dma
        lda sample
        sta high
        lda sample+1
        sta high+1
        lda low
        sta sample+1
        eor #$ff
        sta sample
        lda #$90
        jsr dma
        ; Check for aliasing with bank zero. Require two distinct bytes
        ; in the candidate bank to reject the 1764's floating bus.
        ldx #0
        lda #$91
        jsr dma
        lda sample
        cmp low
        bne restore_byte
        ldx probe_bank
        lda #$91
        jsr dma
        lda low
        eor #$ff
        cmp sample
        bne restore_byte
        lda low
        cmp sample+1
restore_byte:
        php
        ldx probe_bank
        lda high
        sta sample
        lda high+1
        sta sample+1
        lda #$90
        jsr dma
        plp
        bne restore_registers
        asl probe_bank
        bne probe_next
        dec probe_bank
restore_registers:
        ldx #8
restore:
        lda saved,x
        sta $df02,x
        dex
        bpl restore
        lda probe_bank
        plp
        rts

dma:
        ldy #<sample
        sty $df02
        ldy #>sample
        sty $df03
        ldy #0
        sty $df04
        sty $df05
        stx $df06
        sty $df08
        ldy #2
        sty $df07
        sta $df01
        rts

; Fastcall command: $90 writes, $91 reads. A zero length is a no-op.
; Load the seven contiguous REU registers from the transfer parameters.
_krnl_reu_transfer:
        ldx _reu_length
        bne transfer
        ldx _reu_length+1
        beq no_transfer
transfer:
        pha
        ldx #6
load_register:
        lda _reu_buffer,x
        sta $df02,x
        dex
        bpl load_register
        ldx #0
        stx $df09
        stx $df0a
        pla
        sta $df01
no_transfer:
        rts
