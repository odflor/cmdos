.segment "LOADADDR"
        .word $1300
.code
; Parameters at $1300, entry at $1307. A = $90 write, $91 read.
; Add $08 for an aligned direct transfer against bank 1 during swap.
buffer: .word 0
offset: .byte 0, 0, 0
length: .word 0
