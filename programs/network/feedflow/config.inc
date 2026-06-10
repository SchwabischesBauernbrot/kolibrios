; =====================================================
; feedflow.ini Configs Loader
; =====================================================

; Constructs the configuration file path by appending '.ini' to the
; current execution path, loads preferences from it and restores the
; path
load_ini_configs:
        mov     edi, path
        xor     al, al
        mov     ecx, 1024
        repne   scasb
        dec     edi             ; points at \0
        mov     [path_end], edi
        mov     esi, str_ini
        mov     ecx, 5
        call    copy_sz

        invoke  ini.get_int, path, str_win, str_win_left, 200
        mov     [WIN.left], eax

        invoke  ini.get_int, path, str_win, str_win_top, 200
        mov     [WIN.top], eax

        invoke  ini.get_int, path, str_win, str_win_width, 500
        mov     [WIN.width], eax

        invoke  ini.get_int, path, str_win, str_win_height, 400
        mov     [WIN.height], eax

        invoke  ini.get_int, path, str_sb, str_sb_sz, 20
        mov     [hscroll.x_size], ax

        invoke  ini.get_int, path, str_sb, str_sb_btn_h, 20
        mov     [hscroll.btn_height], eax

        invoke  ini.get_int, path, str_sb, str_sb_offset, 50
        mov     [hscroll.ar_offset], eax

        invoke  ini.get_int, path, str_txt, str_txt_pad_l, 20
        mov     [text_x], eax

        invoke  ini.get_int, path, str_txt, str_txt_pad_t, 10
        mov     [text_y], eax

        invoke  ini.get_int, path, str_txt, str_line_margin, 5
        mov     [line_margin], eax

        mov     eax, [path_end]
        mov     byte [eax], 0
        ret

iglobal
str_ini         db '.ini', 0
str_win         db 'Window', 0
str_sb          db 'Scrollbar', 0
str_txt         db 'Text', 0
str_win_left    db 'start_x', 0
str_win_top     db 'start_y', 0
str_win_width   db 'width', 0
str_win_height  db 'height', 0
str_sb_sz       db 'scrollbar_size', 0
str_sb_btn_h    db 'scrollbar_button_height', 0
str_sb_offset   db 'scroll_offset', 0
str_txt_pad_l   db 'text_pad_left', 0
str_txt_pad_t   db 'text_pad_top', 0
str_line_margin db 'line_margin', 0
path_end        dd ?
endg
