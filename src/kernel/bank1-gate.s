.include "c128.inc"
.include "zeropage.inc"

.export _krnl_bank1_gate, _bank1_gate_size, _krnl_bank1_store, _krnl_bank1_fetch, _krnl_bank1_run
.export _krnl_bank1_capture_context, _krnl_bank1_resume, _cmdosk_context, _bank1_suspend_pending
.export _krnl_aux_fetch, _krnl_aux_store
.import _krnl_service_dispatch

gate = $0E00
target = $0F30
shell_zp = $0F32
app_zp = $0F4C
app_sp = $0F66
app_map = $0F67
request = $0F70
count = request + 4
data = request + 7
bank1 = MMU_CFG_CC65 | $40  ; Same ROM/I/O map, with Bank 1 RAM.

.assert zpspace = 26, error, "Update KRNL_CONTEXT_SIZE for this cc65 zero-page layout"

.segment "VICSTATE"
_cmdosk_context:
context_sp:     .res 1
context_map:    .res 1
context_zp:     .res zpspace
context_stack:  .res 256
                .res 1 ; Active device, filled in by the session manager.
.bss
_bank1_suspend_pending: .res 1
shell_stack:    .res 256
shell_sp:       .res 1
return_a:       .res 1
return_x:       .res 1

.segment "CODE"

_krnl_bank1_store:
        ldy #bank1
store_with_map:
        sta target
        stx target+1
        jmp gate+(store-_krnl_bank1_gate)

_krnl_bank1_run:
        sta target
        stx target+1
        jmp gate+(run-_krnl_bank1_gate)

_krnl_bank1_fetch:
        ldy #bank1
fetch_with_map:
        sta target
        stx target+1
        jmp gate+(fetch-_krnl_bank1_gate)

; Mailbox style gives the RAM bank. Address is fastcall A/X.
_krnl_aux_store:
        ldy request+3
        beq :+
        ldy #MMU_CFG_RAM1
        bne store_with_map
:       ldy #MMU_CFG_RAM0
        bne store_with_map

_krnl_aux_fetch:
        ldy request+3
        beq :+
        ldy #MMU_CFG_RAM1
        bne fetch_with_map
:       ldy #MMU_CFG_RAM0
        bne fetch_with_map

_krnl_bank1_resume:
        jmp gate+(resume-_krnl_bank1_gate)

_krnl_bank1_capture_context:
        php
        sei
        lda app_sp
        sta context_sp
        lda app_map
        sta context_map
        ldx #zpspace-1
capture_zp:
        lda app_zp,x
        sta context_zp,x
        dex
        bpl capture_zp
        ldx app_sp
        inx
capture_stack:
        lda $0100,x
        sta context_stack,x
        inx
        bne capture_stack
        plp
        rts

; Runs under Bank 0 before starting or resuming an application.
save_cpu_stack:
        ldx #0
save_cpu_byte:
        lda $0100,x
        sta shell_stack,x
        inx
        bne save_cpu_byte
        rts

restore_cpu_stack:
        ldx shell_sp
        txs
        inx
restore_cpu_byte:
        lda shell_stack,x
        sta $0100,x
        inx
        bne restore_cpu_byte
        lda return_a
        ldx return_x
        plp
        rts

; Copied to the common sprite reservation before changing the MMU.
_krnl_bank1_gate:
        php
        pha
        txa
        pha
        tya
        pha
        lda MMU_CR
        tax
        and #$40
        bne from_bank1
        pla
        tay
        pla
        tax
        pla
        plp
        jmp _krnl_service_dispatch
from_bank1:
        ; Share hardware stack and zero page, but use the resident C stack
        ; and run ROM interrupts only while Bank 0 is mapped.
        sei
        stx app_map
        tsx
        stx app_sp
        ldx #zpspace-1
save_app:
        lda c_sp,x
        sta app_zp,x
        lda shell_zp,x
        sta c_sp,x
        dex
        bpl save_app
        lda #MMU_CFG_CC65
        sta MMU_CR
        cli
        jsr _krnl_service_dispatch
        sei
        lda _bank1_suspend_pending
        bne suspended
resume_app:
        ldx #zpspace-1
restore_app:
        lda app_zp,x
        sta c_sp,x
        dex
        bpl restore_app
        lda app_map
        sta MMU_CR
        pla
        tay
        pla
        tax
        pla
        plp
        rts
suspended:
        lda #0
        tax
        jmp gate+(return_shell-_krnl_bank1_gate)

store:
        ; The caller supplies a nonzero chunk fitting the common mailbox.
        php
        sei
        lda target
        sta ptr1
        lda target+1
        sta ptr1+1
        sty MMU_CR
        ldy #0
copy:
        lda data,y
        sta (ptr1),y
        iny
        cpy count
        bne copy
        lda #MMU_CFG_CC65
        sta MMU_CR
        plp
        rts

fetch:
        ; Reverse of store: read Bank 1 into the common mailbox.
        php
        sei
        lda target
        sta ptr1
        lda target+1
        sta ptr1+1
        sty MMU_CR
        ldy #0
fetch_byte:
        lda (ptr1),y
        sta data,y
        iny
        cpy count
        bne fetch_byte
        lda #MMU_CFG_CC65
        sta MMU_CR
        plp
        rts

run:
        php
        sei
        jsr save_cpu_stack
        tsx
        stx shell_sp
        lda #0
        sta _bank1_suspend_pending
        jsr gate+(save_shell_context-_krnl_bank1_gate)
        lda #bank1
        sta MMU_CR
        jsr gate+(entry-_krnl_bank1_gate)
return_shell:
        tay
        lda #MMU_CFG_CC65
        sta MMU_CR
        sty return_a
        stx return_x
        ldx #zpspace-1
restore_shell:
        lda shell_zp,x
        sta c_sp,x
        dex
        bpl restore_shell
        jmp restore_cpu_stack

save_shell_context:
        ldx #zpspace-1
save_shell:
        lda c_sp,x
        sta shell_zp,x
        dex
        bpl save_shell
        rts

resume:
        php
        sei
        jsr save_cpu_stack
        tsx
        stx shell_sp
        lda #0
        sta _bank1_suspend_pending
        jsr gate+(save_shell_context-_krnl_bank1_gate)
        ldx #zpspace-1
load_app_zp:
        lda context_zp,x
        sta app_zp,x
        dex
        bpl load_app_zp
        lda context_map
        sta app_map
        ldx context_sp
        stx app_sp
        txs
        inx
load_app_stack:
        lda context_stack,x
        sta $0100,x
        inx
        bne load_app_stack
        jmp gate+(resume_app-_krnl_bank1_gate)
entry:
        jmp (target)

_bank1_gate_size = * - _krnl_bank1_gate
.assert gate + _bank1_gate_size <= target, error, "Bank 1 gate overlaps its state"
.assert shell_zp + zpspace <= app_zp && app_zp + zpspace <= app_sp && app_map < request, error, "Bank 1 gate state overlaps"

; Fletcher-style two-byte check over the linked overlay, including constants.
; The build patches the sizes and checks after the final link.
.import _cmdos_shell_start
.export _ui_valid, _ui_checks, _ui_sizes
.rodata
_ui_sizes:  .word 0,0,0
_ui_checks: .word 0,0,0
.code
_ui_valid:
        asl a
        tax
        lda _ui_sizes,x
        sta ptr2
        lda _ui_sizes+1,x
        sta ptr2+1
        lda ptr2
        bne :+
        dec ptr2+1
:       lda #<_cmdos_shell_start
        sta ptr1
        lda #>_cmdos_shell_start
        sta ptr1+1
        lda #0
        sta tmp1
        tay
@byte:  clc
        adc (ptr1),y
        sta tmp2
        clc
        adc tmp1
        sta tmp1
        lda tmp2
        iny
        bne :+
        inc ptr1+1
:       dec ptr2
        bne @byte
        lda ptr2+1
        beq @done
        dec ptr2+1
        lda tmp2
        jmp @byte
@done:  lda tmp2
        cmp _ui_checks,x
        bne @bad
        lda tmp1
        cmp _ui_checks+1,x
        bne @bad
        lda #1
        rts
@bad:   lda #0
        rts

; Exchange the first 45 pages of the manager with private Bank 0 RAM.
; A second exchange restores the manager even after a short IEC load.
; Only mask IRQs during a single page. Never touch I/O or MMU registers
; through a buffer pointer. Both software stacks lie beyond this range.
.export _viewer_exchange
_viewer_exchange:
        lda #<_cmdos_shell_start
        sta ptr1
        lda #>_cmdos_shell_start
        sta ptr1+1
        lda #0
        sta ptr2
        lda #$c2
        sta ptr2+1
@page:  php
        sei
        lda #MMU_CFG_RAM0
        sta MMU_CR
        ldy #0
@swap:  lda (ptr1),y
        tax
        lda (ptr2),y
        sta (ptr1),y
        txa
        sta (ptr2),y
        iny
        bne @swap
        lda #MMU_CFG_CC65
        sta MMU_CR
        plp
        inc ptr1+1
        inc ptr2+1
        lda ptr2+1
        cmp #$d0
        bne :+
        lda #$e0
        sta ptr2+1
:       cmp #$ff
        bne @page
        rts
