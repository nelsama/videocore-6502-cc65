; compat_ptr.s - simbolo historico 'ptr' (2 B de ZP libres).
; Lo importan juegos con su propio text.s. Solo se enlaza si alguien lo usa.
        .exportzp ptr
        .segment "ZEROPAGE"
ptr:    .res 2
