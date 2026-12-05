        .export _hook_linea, _n_lin
        .bss
_n_lin: .res 2
        .code
_hook_linea:
        inc _n_lin
        bne :+
        inc _n_lin+1
:       rts
