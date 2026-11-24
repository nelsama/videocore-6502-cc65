; vc_fill: A = valor, X = area|pagina inicial, Y = paginas de 256 bytes
        .include "vc.inc"
        .export vc_fill
vc_fill:
        sty tmp1
        ldy #0
@page:  stx VID_ADDR_HI
@loop:  sty VID_ADDR_LO
        sta VID_DATA
        iny
        bne @loop
        inx
        dec tmp1
        bne @page
        rts
