; Private overlay loader. Use the kernel's system-root SEQ reader (unit 255).
; Keep a pristine copy in Bank 1 under KERNAL ROM between NAVI invocations.
; The normal Bank 1 entry gate maps ROM and I/O, so execute a working copy
; at $1000 and let NAVI rebuild its temporary directory on return.
.export _ultimate
.import _krnl_aux_store, _krnl_aux_fetch, _krnl_bank1_store, _krnl_bank1_run
.include "ultimate-size.inc"
.assert chunks <= 62, error, "1541u2.drv exceeds $E000-$FEFF"
req = $0f70
buf = req+7
.segment "DATA"
cached: .byte 0
.segment "BSS"
handle: .res 1
block: .res 1
sum: .res 2
.segment "RODATA"
filename: .byte "1541u2.drv",0
.segment "CODE"
service:
        sta req
        jsr $0e00
        lda req+5
        rts
address:
        lda block
        lsr
        tax
        lda #0
        ror
        rts
aux:
        jsr address
        pha
        txa
        ora #$e0
        tax
        pla
        rts
_ultimate:
        lda #0
        sta block
        sta sum
        sta sum+1
        lda cached
        bne copy
        ldx #10
:       lda filename,x
        sta buf,x
        dex
        bpl :-
        stx req+2
        lda #$10
        sta req+3
        lda #$40
        jsr service
        lda req+1
        sta handle
        bne :+
        jmp bad
:
copy:   lda #128
        sta req+4
        lda #1
        sta req+3
        lda cached
        beq read
        jsr aux
        jsr _krnl_aux_fetch
        jmp verify
read:   lda handle
        sta req+1
        lda #$42
        jsr service
        cmp #128
        bne close
        jsr aux
        jsr _krnl_aux_store
verify: ldy #127
        lda sum
:       clc
        adc buf,y
        bcc :+
        inc sum+1
:       dey
        bpl :--
        sta sum
        jsr address
        pha
        txa
        clc
        adc #$10
        tax
        pla
        jsr _krnl_bank1_store
        inc block
        lda block
        cmp #chunks
        bne copy
        lda cached
        bne check
close:  lda handle
        sta req+1
        lda #0
        sta req+4
        lda #$44
        jsr service
        lda block
        cmp #chunks
        bne bad
check:  lda sum
        cmp #<checksum
        bne bad
        lda sum+1
        cmp #>checksum
        bne bad
        lda #1
        sta cached
        lda #0
        ldx #$10
        jmp _krnl_bank1_run
bad:    lda #0
        sta cached
        lda #$ff
        rts

; Build the variable Disk group directly before the static File and Help
; groups. action_map maps visible Disk rows back to NAVI action numbers.
.export _disk_menu
.import _definition, _menu_bytes, _disk_image, _can_mkdir, _subdir
.import pushax, _tui_menu
.segment "BSS"
action_map: .res 8
.segment "RODATA"
drive:  .byte "Change drive          F1",0,"Refresh           Ctrl+R",0
parent: .byte "Parent              Left",0
mkdir:  .byte "New folder            F2",0
leave:  .byte "Leave image         Left",0
item:   .byte "1541U2+",0
.segment "CODE"
.macro prepend label, len
.local loop
        ldx #len-1
loop:   lda label,x
        dey
        sta _definition,y
        dex
        bpl loop
.endmacro
_disk_menu:
        ldy #111
        lda #0
        sta action_map
        lda #1
        sta action_map+1
        asl
        sta action_map+2
        lda #5
        sta action_map+3
        lda #6
        sta action_map+4
        lda #4
        sta req+3
        lda $df1d
        and #$7f
        cmp #$49
        bne folders
        prepend item,8
        lda #255
        jsr insert
folders:
        lda _disk_image
        beq normal
        prepend leave,25
        jmp up
normal: lda _can_mkdir
        beq finish
        prepend mkdir,25
        lda #4
        jsr insert
        lda _subdir
        beq finish
        prepend parent,25
up:     lda #3
        jsr insert
finish: prepend drive,50
        dey
        lda req+3
        sta _definition,y
        sta disk_count
        dey
        lda #0
        sta _definition,y
        dey
        lda #3
        sta _definition,y
        sty skip
        tya
        clc
        adc #<_definition
        ldx #>_definition
        bcc :+
        inx
:       jsr pushax
        sec
        lda _menu_bytes
        sbc skip
        pha
        lda _menu_bytes+1
        sbc #0
        tax
        pla
        jsr pushax
        lda #1
        sta req+2
        lda #26
        sta req+3
        ldx #0
        txa
        jsr _tui_menu
        lda req+5
        sec
        sbc disk_count
        beq mapped
        bcc mapped
        clc
        adc #6
        rts
mapped: ldx req+5
        lda action_map,x
        rts
insert: ldx req+3
:       pha
        lda action_map,x
        sta action_map+1,x
        pla
        dex
        cpx #2
        bne :-
        sta action_map+3
        inc req+3
        rts
.bss
skip: .res 1
disk_count: .res 1
