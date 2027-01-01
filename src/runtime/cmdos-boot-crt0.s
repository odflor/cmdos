.include "c128.inc"
.include "zeropage.inc"

.export __STARTUP__ : absolute = 1
.import zerobss, initlib, _main, _boot_load_shell, _boot_status

.segment "LOADADDR"
        .word $B380

.segment "STARTUP"
        jmp start
        ; KERNEL captures these pointers before SHELL reclaims STARTUP/COLD.
        .addr _boot_load_shell, _boot_status

.segment "LIVE"
.export _boot_live
_boot_live:

.segment "COLD"

start:
        sei
        cld
        ldx #$FF
        txs
        lda #MMU_CFG_CC65
        sta MMU_CR
        lda #0
        sta c_sp
        sta FNAM_BANK
        lda #$C0
        sta c_sp+1
        cli
        jsr zerobss
        jsr initlib
        jmp _main
