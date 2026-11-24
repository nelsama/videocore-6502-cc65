; vc_zp.inc - Zero Page de la biblioteca.
; La biblioteca NO reserva ZP propia: usa los temporales del runtime de cc65
; (ptr1-ptr3, tmp1-tmp4), que por convenio puede destruir cualquier llamada.
; Desde ensamblador: no guardes nada en ellos a traves de una llamada vc_*.
; popa/popax no los tocan (y popa conserva X; varias rutinas lo aprovechan).
        .importzp ptr1, ptr2, ptr3, tmp1, tmp2, tmp3, tmp4
; --- contrato de oam_write ---
.define VC_SPRIDX  tmp1         ; sprite
.define VC_FIELD   tmp2         ; campo (oam_write lo incrementa)
.define VC_TILE    tmp3         ; libres (los usan los tests)
.define VC_TMP     tmp4
; --- contrato de vc_cellwr ---
.define VC_ROW     tmp2
.define VC_COL     tmp3
