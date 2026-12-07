.include "zeropage.inc"
.import popax
.export _sid_read_byte, _sid_write_byte

FETCH_VECTOR = $02AA
STORE_VECTOR = $02B9
INDFET = $FF74
INDSTA = $FF77
STAGING_PAGE = $20

; PLAY is in Bank 0. The KERNAL performs the brief bank switch in common RAM.
_sid_read_byte:
        sta ptr1
        txa
        clc
        adc #STAGING_PAGE
        sta ptr1+1
        php
        sei
        lda FETCH_VECTOR
        pha
        lda #ptr1
        ldx #1
        ldy #0
        jsr INDFET
        tay
        pla
        sta FETCH_VECTOR
        tya
        ldx #0
        plp
        rts

_sid_write_byte:
        pha
        jsr popax
        sta ptr1
        txa
        clc
        adc #STAGING_PAGE
        sta ptr1+1
        pla
        tay
        php
        sei
        lda STORE_VECTOR
        pha
        lda #ptr1
        sta STORE_VECTOR
        tya
        ldx #1
        ldy #0
        jsr INDSTA
        pla
        sta STORE_VECTOR
        plp
        rts
