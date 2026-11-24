; void vc_write(uint8_t area_dir_hi, uint16_t addr, uint8_t data)
;   area_dir_hi ya viene formado; de addr solo se usa el byte bajo.
        .include "vc.inc"
        .export _vc_write
_vc_write:
        pha
        jsr popax
        sta VID_ADDR_LO
        jsr popa
        sta VID_ADDR_HI
        pla
        sta VID_DATA
        rts
