; FreeCell v1.0
; Program - Freecell card game
; Copyright (C) 2026 KolibriOS team
; Author: Max <snapemax@wp.pl>

use32
org 0x0

db      "MENUET01"
dd      0x01
dd      start
dd      i_end
dd      mem_end
dd      stacktop
dd      0, 0

include "../../macros.inc"
include "../../KOSfuncs.inc"

; --- CONSTANTS ---
NUM_CARDS        equ 52
NUM_COLS         equ 8
NUM_SLOTS        equ 4
NUM_SUITS        equ 4
NUM_VALUES       equ 13
WIN_W            equ 780
WIN_H            equ 560
CARD_W           equ 72
CARD_H           equ 100
STACK_OFFSET     equ 25
COL_SPACING      equ 95
SLOT_SPACING     equ 85
TABLEAU_X        equ 15
TABLEAU_Y        equ 150
SLOT_Y           equ 25
FC_X             equ 25
FOUNDATION_X     equ 440

COL_TABLE        equ 0x207020
COL_WHITE        equ 0xFFFFFF
COL_RED          equ 0xCC0000
COL_BLACK        equ 0x000000
COL_SLOT         equ 0x185018

BORDER           equ 5
MOUSE_Y_FIX      equ 25   ; empirical correction for mouse-to-client Y

; 24bpp fill pattern: 4 pixels (12 bytes) as 3 dwords
CLR_B            equ (COL_TABLE and 0xFF)
CLR_G            equ ((COL_TABLE shr 8) and 0xFF)
CLR_R            equ ((COL_TABLE shr 16) and 0xFF)
CLR_DWORD0       equ (CLR_B or (CLR_G shl 8) or (CLR_R shl 16) or (CLR_B shl 24))
CLR_DWORD1       equ (CLR_G or (CLR_R shl 8) or (CLR_B shl 16) or (CLR_G shl 24))
CLR_DWORD2       equ (CLR_R or (CLR_B shl 8) or (CLR_G shl 16) or (CLR_R shl 24))

CARD_STRUCT_SIZE equ 12
CARD_VALUE       equ 0
CARD_SUIT        equ 1
CARD_STATE       equ 2    ; 0: Tableau, 1: FreeCell, 2: Foundation
CARD_SLOT_ID     equ 3
CARD_X           equ 4
CARD_Y           equ 6
CARD_OLD_X       equ 8
CARD_OLD_Y       equ 10

start:
        mcall   SF_STYLE_SETTINGS, SSF_GET_SKIN_HEIGHT
        mov     [skin_h], eax
        call    init_game_state
        call    shuffle_deck

event_loop:
        mcall   SF_CHECK_EVENT
        cmp     eax, 1
        je      on_redraw
        cmp     eax, 3
        je      on_button

        ; Disable mouse interaction if game is won
        cmp     byte [game_won], 1
        je      .skip_mouse
        call    handle_mouse

        .skip_mouse:

        cmp     byte [force_redraw], 1
        je      update_screen

        mcall   SF_SLEEP, 1
        jmp     event_loop

on_redraw:
        call    draw_main_window
        mov     byte [force_redraw], 1

update_screen:
        mov     byte [force_redraw], 0
        call    prepare_buffer
        mcall   SF_PUT_IMAGE, screen_buffer, <WIN_W, WIN_H>, 0
        jmp     event_loop

on_button:
        mcall   SF_GET_BUTTON
        shr     eax, 8
        cmp     eax, 1
        jne     event_loop
        mcall   SF_TERMINATE_PROCESS


; --- GRAPHICS ENGINE ---

prepare_buffer:
        pushad
        mov     edi, screen_buffer
        mov     ecx, WIN_W * WIN_H / 4

        .clr:
        mov     dword [edi], CLR_DWORD0
        mov     dword [edi+4], CLR_DWORD1
        mov     dword [edi+8], CLR_DWORD2
        add     edi, 12
        dec     ecx
        jnz     .clr

        cmp     byte [game_won], 1
        je      .draw_victory

        call    draw_slots

        xor     ecx, ecx

        .draw_deck:
        push    ecx
        call    is_card_active
        test    al, al
        jnz     .skip
        imul    esi, ecx, CARD_STRUCT_SIZE
        add     esi, deck_data
        call    draw_card_to_buffer

        .skip:
        pop     ecx
        inc     ecx
        cmp     ecx, NUM_CARDS
        jl      .draw_deck

        xor     ebx, ebx
        cmp     [active_count], 0
        je      .done

        .draw_act:
        mov     eax, [active_indices + ebx*4]
        imul    esi, eax, CARD_STRUCT_SIZE
        add     esi, deck_data
        call    draw_card_to_buffer
        inc     ebx
        cmp     ebx, [active_count]
        jl      .draw_act
        jmp     .done

        .draw_victory:
        call    draw_big_won

        .done:
        popad
        ret

draw_spade_block:
        pushad
        mov     esi, 16  ; Spade symbol from font
        call    draw_char_to_buf
        add     ebx, 8
        call    draw_char_to_buf
        sub     ebx, 8
        add     ecx, 10
        call    draw_char_to_buf
        add     ebx, 8
        call    draw_char_to_buf
        popad
        ret

draw_big_won:
        pushad
        mov     edx, COL_BLACK

        ; --- LETTER W (SHARP & TALL) ---
        mov     ebx, 150
        mov     ecx, 180
        call    .draw_tall_col     ; Left pillar
        add     ebx, 16
        add     ecx, 120
        call    draw_spade_block   ; Sharp tip 1
        add     ebx, 16
        sub     ecx, 60
        call    .draw_mid_col      ; Middle pillar
        add     ebx, 16
        add     ecx, 60
        call    draw_spade_block   ; Sharp tip 2
        add     ebx, 16
        sub     ecx, 120
        call    .draw_tall_col     ; Right pillar

        ; --- LETTER O ---
        add     ebx, 60
        call    .draw_tall_col
        push    ebx
        mov     edi, 4

        .o_h:
        add     ebx, 20
        push    ecx
        call    draw_spade_block
        add     ecx, 120            ; Bottom edge
        call    draw_spade_block
        pop     ecx
        dec     edi
        jnz     .o_h
        pop     ebx
        add     ebx, 100
        call    .draw_tall_col

        ; --- LETTER N ---
        add     ebx, 60
        call    .draw_tall_col
        push    ebx ecx
        mov     edi, 5

        .n_diag:
        add     ebx, 18
        add     ecx, 22
        call    draw_spade_block
        dec     edi
        jnz     .n_diag
        pop     ecx ebx
        add     ebx, 108
        call    .draw_tall_col

        ; --- EXCLAMATION MARK ! (ALIGNED) ---
        add     ebx, 60
        push    ecx
        mov     edi, 5                  ; Main stem

        .ex:
        call    draw_spade_block
        add     ecx, 20
        dec     edi
        jnz     .ex
        add     ecx, 20                 ; Gap reduced to align dot with bottom of O/N
        call    draw_spade_block        ; Dot
        pop     ecx
        popad
        ret

        .draw_tall_col: ; Draws vertical line of 7 blocks (140px total)
        push    ecx
        mov     edi, 7

        .tcl:
        call    draw_spade_block
        add     ecx, 20
        dec     edi
        jnz     .tcl
        pop     ecx
        ret

        .draw_mid_col: ; Center of W
        push    ecx
        mov     edi, 3

        .mcl:
        call    draw_spade_block
        add     ecx, 20
        dec     edi
        jnz     .mcl
        pop     ecx
        ret

is_card_active:
        xor     edx, edx

        .l:
        cmp     edx, [active_count]
        jae     .no
        cmp     ecx, [active_indices + edx*4]
        je      .yes
        inc     edx
        jmp     .l

        .yes:
        mov     al, 1
        ret

        .no:
        xor     al, al
        ret

fill_rect_buf:
        pushad
        mov     [temp_x], ebx
        mov     [temp_y], ecx
        mov     [temp_w], edi
        mov     [temp_h], ebp
        mov     [temp_color], edx

        .ly:
        mov     eax, [temp_y]
        cmp     eax, 0
        jl      .ny
        cmp     eax, WIN_H
        jae     .ny
        imul    eax, WIN_W * 3
        add     eax, screen_buffer
        mov     ecx, [temp_w]
        mov     edx, [temp_x]

        .lx:
        cmp     edx, 0
        jl      .sx
        cmp     edx, WIN_W
        jae     .sx
        lea     esi, [edx + edx*2]
        add     esi, eax
        push    eax
        mov     eax, [temp_color]
        mov     [esi], al
        mov     [esi+1], ah
        shr     eax, 16
        mov     [esi+2], al
        pop     eax

        .sx:
        inc     edx
        dec     ecx
        jnz     .lx

        .ny:
        inc     dword [temp_y]
        dec     dword [temp_h]
        jnz     .ly
        popad
        ret

draw_card_to_buffer:
        pushad
        movzx   ebx, word [esi+CARD_X]
        movzx   ecx, word [esi+CARD_Y]
        mov     edx, COL_BLACK
        mov     edi, CARD_W
        mov     ebp, CARD_H
        call    fill_rect_buf
        inc     ebx
        inc     ecx
        mov     edx, COL_WHITE
        mov     edi, CARD_W-2
        mov     ebp, CARD_H-2
        call    fill_rect_buf
        mov     edx, COL_RED
        cmp     byte [esi+CARD_SUIT], 2
        jb      .red
        mov     edx, COL_BLACK

        .red:
        push    edx esi
        movzx   eax, byte [esi+CARD_VALUE]
        dec     eax
        mov     esi, eax
        add     ebx, 4
        add     ecx, 4
        call    draw_char_to_buf
        pop     esi edx
        movzx   eax, byte [esi+CARD_SUIT]
        add     eax, 13
        mov     esi, eax
        add     ecx, 12
        call    draw_char_to_buf
        popad
        ret

draw_char_to_buf:
        pushad
        imul    esi, 7
        add     esi, font_5x7
        mov     dword [temp_h], 7

        .cy:
        push    ebx ecx
        mov     al, [esi]
        mov     ah, 10000000b
        mov     dword [temp_counter], 5

        .cx:
        test    al, ah
        jz      .s
        push    eax
        mov     eax, ecx
        cmp     eax, 0
        jl      .skip_p
        cmp     eax, WIN_H
        jae     .skip_p
        imul    eax, WIN_W * 3
        lea     edi, [ebx + ebx*2]
        add     edi, eax
        add     edi, screen_buffer
        mov     eax, edx
        mov     [edi], al
        mov     [edi+1], ah
        shr     eax, 16
        mov     [edi+2], al

        .skip_p:
        pop     eax

        .s:
        shr     ah, 1
        inc     ebx
        dec     dword [temp_counter]
        jnz     .cx
        pop     ecx ebx
        inc     esi
        inc     ecx
        dec     dword [temp_h]
        jnz     .cy
        popad
        ret

; --- MOUSE AND GAME LOGIC ---

handle_mouse:
        pushad
        mcall   SF_MOUSE_GET, SSF_WINDOW_POSITION
        mov     ebx, eax
        shr     ebx, 16
        movsx   ebp, bx
        movsx   edi, ax
        sub     edi, [skin_h]
        mcall   SF_MOUSE_GET, SSF_BUTTON
        test    eax, 1
        jnz     .is_dragging
        cmp     [active_count], 0
        je      .exit
        mov     eax, [active_indices]
        imul    eax, CARD_STRUCT_SIZE
        add     eax, deck_data
        mov     [active_card_ptr], eax
        movzx   edx, word [eax+CARD_Y]
        cmp     edx, TABLEAU_Y-10
        jle     .top_drop
        movzx   esi, word [eax+CARD_X]
        add     esi, CARD_W/2
        xor     ebx, ebx

        .f_col:
        mov     edx, ebx
        imul    edx, COL_SPACING
        add     edx, TABLEAU_X
        cmp     esi, edx
        jb      .n_col
        add     edx, COL_SPACING
        cmp     esi, edx
        jb      .f_found

        .n_col:
        inc     ebx
        cmp     ebx, NUM_COLS
        jl      .f_col
        jmp     .return_all

        .f_found:
        push    ebx
        call    find_last_in_col
        pop     ebx
        mov     esi, [active_card_ptr]
        mov     eax, [temp_target]
        cmp     eax, -1
        je      .move_ok
        imul    eax, CARD_STRUCT_SIZE
        add     eax, deck_data
        movzx   ecx, byte [esi+CARD_VALUE]
        movzx   edx, byte [eax+CARD_VALUE]
        dec     edx
        cmp     ecx, edx
        jne     .return_all
        movzx   ecx, byte [esi+CARD_SUIT]
        shr     ecx, 1
        movzx   edx, byte [eax+CARD_SUIT]
        shr     edx, 1
        cmp     ecx, edx
        je      .return_all

        .move_ok:
        xor     ecx, ecx

        .move_loop:
        push    ecx ebx
        mov     eax, [active_indices + ecx*4]
        imul    eax, CARD_STRUCT_SIZE
        add     eax, deck_data
        mov     byte [eax+CARD_STATE], 0
        imul    edx, ebx, COL_SPACING
        add     edx, TABLEAU_X
        mov     [eax+CARD_X], dx
        mov     edx, [temp_max_y]
        cmp     dword [temp_target], -1
        je      .f_m
        add     edx, STACK_OFFSET
        jmp     .s_y

        .f_m:
        mov     edx, TABLEAU_Y

        .s_y:
        mov     [eax+CARD_Y], dx
        mov     [temp_max_y], edx
        mov     dword [temp_target], 1
        pop     ebx ecx
        inc     ecx
        cmp     ecx, [active_count]
        jl      .move_loop
        call    restack_deck
        jmp     .reset_all

        .top_drop:
        cmp     [active_count], 1
        jne     .return_all
        mov     eax, [active_card_ptr]
        movzx   esi, word [eax+CARD_X]
        cmp     esi, 360
        jl      .drop_fc
        xor     ebx, ebx
        cmp     esi, 485
        jl      .dfn
        inc     ebx
        cmp     esi, 570
        jl      .dfn
        inc     ebx
        cmp     esi, 655
        jl      .dfn
        inc     ebx

        .dfn:
        mov     eax, [active_card_ptr]
        movzx   edx, byte [eax+CARD_SUIT]
        cmp     dl, bl
        jne     .return_all
        push    ebx
        call    get_foundation_top
        pop     ebx
        mov     edx, [active_card_ptr]
        movzx   ecx, byte [edx+CARD_VALUE]
        test    eax, eax
        jnz     .n_e_f
        cmp     ecx, 1
        jne     .return_all
        jmp     .dfn_ok

        .n_e_f:
        inc     eax
        cmp     ecx, eax
        jne     .return_all

        .dfn_ok:
        mov     eax, [active_card_ptr]
        mov     byte [eax+CARD_STATE], 2
        mov     byte [eax+CARD_SLOT_ID], bl
        imul    ebx, SLOT_SPACING
        add     ebx, FOUNDATION_X
        mov     [eax+CARD_X], bx
        mov     word [eax+CARD_Y], SLOT_Y
        call    restack_deck
        call    check_victory
        jmp     .reset_all

        .drop_fc:
        xor     ebx, ebx
        cmp     esi, 70
        jl      .dfc
        inc     ebx
        cmp     esi, 155
        jl      .dfc
        inc     ebx
        cmp     esi, 240
        jl      .dfc
        inc     ebx

        .dfc:
        call    is_fc_empty
        test    al, al
        jz      .return_all
        mov     eax, [active_card_ptr]
        mov     byte [eax+CARD_STATE], 1
        mov     byte [eax+CARD_SLOT_ID], bl
        imul    ebx, SLOT_SPACING
        add     ebx, FC_X
        mov     [eax+CARD_X], bx
        mov     word [eax+CARD_Y], SLOT_Y
        call    restack_deck
        jmp     .reset_all

        .return_all:
        xor     ecx, ecx

        .ret_l:
        mov     eax, [active_indices + ecx*4]
        imul    eax, CARD_STRUCT_SIZE
        add     eax, deck_data
        mov     dx, [eax+CARD_OLD_X]
        mov     [eax+CARD_X], dx
        mov     dx, [eax+CARD_OLD_Y]
        mov     [eax+CARD_Y], dx
        inc     ecx
        cmp     ecx, [active_count]
        jl      .ret_l

        .reset_all:
        mov     [active_count], 0
        mov     byte [force_redraw], 1
        jmp     .exit

        .is_dragging:
        cmp     [active_count], 0
        jne     .do_move
        add     edi, MOUSE_Y_FIX
        mov     ecx, NUM_CARDS-1

        .find:
        mov     edx, ecx
        imul    edx, CARD_STRUCT_SIZE
        add     edx, deck_data
        movzx   esi, word [edx+CARD_X]
        movzx   eax, word [edx+CARD_Y]
        cmp     ebp, esi
        jl      .next
        add     esi, CARD_W
        cmp     ebp, esi
        jge     .next
        cmp     edi, eax
        jl      .next
        add     eax, CARD_H
        cmp     edi, eax
        jge     .next
        movzx   esi, word [edx+CARD_X]
        mov     eax, ebp
        sub     eax, esi
        mov     [drag_off_x], ax
        movzx   esi, word [edx+CARD_Y]
        mov     eax, edi
        sub     eax, esi
        mov     [drag_off_y], ax
        mov     [active_indices], ecx
        mov     dword [active_count], 1
        cmp     byte [edx+CARD_STATE], 0
        jne     .grab
        mov     esi, ecx

        .build:
        call    find_card_below
        cmp     eax, -1
        je      .limit
        push    eax esi
        imul    eax, CARD_STRUCT_SIZE
        add     eax, deck_data
        imul    esi, CARD_STRUCT_SIZE
        add     esi, deck_data
        movzx   ebx, byte [eax+CARD_VALUE]
        movzx   edx, byte [esi+CARD_VALUE]
        dec     edx
        cmp     ebx, edx
        jne     .inv
        movzx   ebx, byte [eax+CARD_SUIT]
        shr     ebx, 1
        movzx   edx, byte [esi+CARD_SUIT]
        shr     edx, 1
        cmp     ebx, edx
        je      .inv
        pop     esi eax
        mov     ebx, [active_count]
        mov     [active_indices+ebx*4], eax
        inc     [active_count]
        mov     esi, eax
        jmp     .build

        .inv:
        pop     esi eax
        mov     [active_count], 0
        jmp     .next

        .limit:
        push    ecx
        call    count_free_slots
        inc     eax
        push    eax
        call    count_empty_cols
        mov     ecx, eax
        pop     eax
        shl     eax, cl
        pop     ecx
        cmp     [active_count], eax
        jbe     .grab
        mov     [active_count], 0
        jmp     .next

        .grab:
        xor     ecx, ecx

        .save:
        mov     eax, [active_indices+ecx*4]
        imul    eax, CARD_STRUCT_SIZE
        add     eax, deck_data
        mov     dx, [eax+CARD_X]
        mov     [eax+CARD_OLD_X], dx
        mov     dx, [eax+CARD_Y]
        mov     [eax+CARD_OLD_Y], dx
        inc     ecx
        cmp     ecx, [active_count]
        jl      .save
        jmp     .exit

        .next:
        dec     ecx
        jns     .find
        jmp     .exit

        .do_move:
        add     edi, MOUSE_Y_FIX
        mov     eax, [active_indices]
        imul    eax, CARD_STRUCT_SIZE
        add     eax, deck_data
        mov     ebx, ebp
        movsx   edx, word [drag_off_x]
        sub     ebx, edx
        cmp     ebx, 0
        jge     .x_min_ok
        xor     ebx, ebx

        .x_min_ok:
        cmp     ebx, WIN_W - CARD_W
        jle     .x_max_ok
        mov     ebx, WIN_W - CARD_W

        .x_max_ok:
        mov     [temp_x], ebx
        mov     ebx, edi
        movsx   edx, word [drag_off_y]
        sub     ebx, edx
        cmp     ebx, 0
        jge     .y_min_ok
        xor     ebx, ebx

        .y_min_ok:
        mov     edx, [active_count]
        dec     edx
        imul    edx, STACK_OFFSET
        mov     ecx, WIN_H - CARD_H
        sub     ecx, edx
        add     ecx, BORDER
        cmp     ebx, ecx
        jle     .y_max_ok
        mov     ebx, ecx

        .y_max_ok:
        mov     [temp_y], ebx
        xor     ecx, ecx

        .m_upd:
        mov     eax, [active_indices+ecx*4]
        imul    eax, CARD_STRUCT_SIZE
        add     eax, deck_data
        mov     edx, [temp_x]
        mov     [eax+CARD_X], dx
        mov     edx, [temp_y]
        imul    esi, ecx, STACK_OFFSET
        add     edx, esi
        mov     [eax+CARD_Y], dx
        inc     ecx
        cmp     ecx, [active_count]
        jl      .m_upd
        mov     byte [force_redraw], 1

        .exit:
        popad
        ret

restack_deck:
        pushad
        xor     ebx, ebx

        .loop_act:
        mov     eax, [active_indices + ebx*4]
        push    ebx
        call    move_to_last
        pop     ebx
        inc     ebx
        cmp     ebx, [active_count]
        jl      .loop_act
        popad
        ret

move_to_last:
        pushad
        imul    esi, eax, CARD_STRUCT_SIZE
        add     esi, deck_data
        mov     edi, temp_card_buf
        mov     ecx, CARD_STRUCT_SIZE
        rep     movsb
        mov     edi, eax
        imul    edi, CARD_STRUCT_SIZE
        add     edi, deck_data
        lea     esi, [edi + CARD_STRUCT_SIZE]
        mov     ecx, NUM_CARDS-1
        sub     ecx, eax
        jz      .is_last
        imul    ecx, CARD_STRUCT_SIZE
        rep     movsb

        .is_last:
        mov     esi, temp_card_buf
        mov     edi, deck_data + (NUM_CARDS-1) * CARD_STRUCT_SIZE
        mov     ecx, CARD_STRUCT_SIZE
        rep     movsb
        mov     edx, eax
        xor     ebx, ebx

        .upd:
        mov     eax, [active_indices + ebx*4]
        cmp     eax, edx
        jbe     .skip_u
        dec     eax
        mov     [active_indices + ebx*4], eax

        .skip_u:
        inc     ebx
        cmp     ebx, [active_count]
        jl      .upd
        popad
        ret

find_card_below:
        push    ecx edx esi
        imul    esi, CARD_STRUCT_SIZE
        add     esi, deck_data
        mov     bx, [esi+CARD_X]
        mov     dx, [esi+CARD_Y]
        add     dx, STACK_OFFSET
        xor     ecx, ecx

        .fbl:
        mov     eax, ecx
        imul    eax, CARD_STRUCT_SIZE
        add     eax, deck_data
        cmp     byte [eax+CARD_STATE], 0
        jne     .fbn
        cmp     [eax+CARD_X], bx
        jne     .fbn
        cmp     [eax+CARD_Y], dx
        je      .fbf

        .fbn:
        inc     ecx
        cmp     ecx, NUM_CARDS
        jl      .fbl
        pop     esi edx ecx
        mov     eax, -1
        ret

        .fbf:
        mov     eax, ecx
        pop     esi edx ecx
        ret

count_free_slots:
        xor     eax, eax
        xor     ecx, ecx

        .csl:
        push    ecx eax
        xor     ebx, ebx
        xor     esi, esi

        .csi:
        imul    edx, esi, CARD_STRUCT_SIZE
        add     edx, deck_data
        cmp     byte [edx+CARD_STATE], 1
        jne     .css
        cmp     byte [edx+CARD_SLOT_ID], cl
        jne     .css
        inc     ebx

        .css:
        inc     esi
        cmp     esi, NUM_CARDS
        jl      .csi
        pop     eax ecx
        test    ebx, ebx
        jnz     .csn
        inc     eax

        .csn:
        inc     ecx
        cmp     ecx, NUM_SLOTS
        jl      .csl
        ret

count_empty_cols:
        xor     eax, eax
        xor     ecx, ecx

        .col:
        push    ecx eax
        mov     ebx, ecx
        imul    ebx, COL_SPACING
        add     ebx, TABLEAU_X
        xor     esi, esi

        .card:
        imul    edx, esi, CARD_STRUCT_SIZE
        add     edx, deck_data
        cmp     byte [edx+CARD_STATE], 0
        jne     .next_card
        cmp     [edx+CARD_X], bx
        je      .not_empty

        .next_card:
        inc     esi
        cmp     esi, NUM_CARDS
        jl      .card
        pop     eax ecx
        inc     eax
        jmp     .next_col

        .not_empty:
        pop     eax ecx

        .next_col:
        inc     ecx
        cmp     ecx, NUM_COLS
        jl      .col
        ret

find_last_in_col:
        mov     dword [temp_target], -1
        mov     dword [temp_max_y], 0
        xor     ecx, ecx

        .fli:
        mov     edx, ecx
        imul    edx, CARD_STRUCT_SIZE
        add     edx, deck_data
        cmp     byte [edx+CARD_STATE], 0
        jne     .flin
        movzx   eax, word [edx+CARD_X]
        mov     esi, ebx
        imul    esi, COL_SPACING
        add     esi, TABLEAU_X
        cmp     eax, esi
        jne     .flin
        movzx   eax, word [edx+CARD_Y]
        cmp     eax, [temp_max_y]
        jl      .flin
        mov     [temp_max_y], eax
        mov     [temp_target], ecx

        .flin:
        inc     ecx
        cmp     ecx, NUM_CARDS
        jl      .fli
        ret

is_fc_empty:
        xor     esi, esi

        .ifcl:
        imul    edx, esi, CARD_STRUCT_SIZE
        add     edx, deck_data
        cmp     byte [edx+CARD_STATE], 1
        jne     .ifcl_next
        cmp     byte [edx+CARD_SLOT_ID], bl
        je      .ifcno

        .ifcl_next:
        inc     esi
        cmp     esi, NUM_CARDS
        jl      .ifcl
        mov     al, 1
        ret

        .ifcno:
        xor     al, al
        ret

get_foundation_top:
        xor     eax, eax
        xor     esi, esi

        .gftl:
        imul    edx, esi, CARD_STRUCT_SIZE
        add     edx, deck_data
        cmp     byte [edx+CARD_STATE], 2
        jne     .gftn
        cmp     byte [edx+CARD_SLOT_ID], bl
        jne     .gftn
        movzx   ecx, byte [edx+CARD_VALUE]
        cmp     ecx, eax
        jbe     .gftn
        mov     eax, ecx

        .gftn:
        inc     esi
        cmp     esi, NUM_CARDS
        jl      .gftl
        ret

check_victory:
        pushad
        xor     ecx, ecx
        xor     edx, edx

        .loop:
        imul    esi, ecx, CARD_STRUCT_SIZE
        add     esi, deck_data
        cmp     byte [esi+CARD_STATE], 2
        jne     .next
        inc     edx

        .next:
        inc     ecx
        cmp     ecx, NUM_CARDS
        jl      .loop
        cmp     edx, NUM_CARDS
        jne     .done
        mov     byte [game_won], 1
        mov     byte [force_redraw], 1

        .done:
        popad
        ret

draw_slots:
        pushad
        mov     edi, CARD_W
        mov     ebp, CARD_H
        xor     esi, esi

        .fc:
        mov     edx, COL_SLOT
        mov     ebx, esi
        imul    ebx, SLOT_SPACING
        add     ebx, FC_X
        mov     ecx, SLOT_Y
        call    fill_rect_buf
        inc     esi
        cmp     esi, NUM_SLOTS
        jl      .fc
        xor     esi, esi

        .fn:
        mov     edx, COL_SLOT
        mov     ebx, esi
        imul    ebx, SLOT_SPACING
        add     ebx, FOUNDATION_X
        mov     ecx, SLOT_Y
        call    fill_rect_buf
        push    esi
        mov     edx, COL_RED
        cmp     esi, 2
        jb      .fnd
        mov     edx, COL_BLACK

        .fnd:
        mov     eax, esi
        add     eax, 13
        mov     esi, eax
        add     ebx, 33
        add     ecx, 45
        call    draw_char_to_buf
        pop     esi
        inc     esi
        cmp     esi, NUM_SLOTS
        jl      .fn
        popad
        ret

shuffle_deck:
        pushad
        mcall   SF_GET_SYS_TIME
        mov     [rand_seed], eax
        mov     ecx, NUM_CARDS-1

        .sh:
        call    get_random
        and     eax, 0xFFFF
        xor     edx, edx
        mov     ebx, ecx
        inc     ebx
        div     ebx
        imul    esi, ecx, CARD_STRUCT_SIZE
        add     esi, deck_data
        imul    edi, edx, CARD_STRUCT_SIZE
        add     edi, deck_data
        mov     ax, [esi]
        mov     bx, [edi]
        mov     [esi], bx
        mov     [edi], ax
        loop    .sh
        call    init_card_positions
        popad
        ret

get_random:
        mov     eax, [rand_seed]
        imul    eax, 1103515245
        add     eax, 12345
        mov     [rand_seed], eax
        ret

init_game_state:
        mov     edi, deck_data
        xor     eax, eax
        mov     byte [game_won], 0

        .s:
        xor     ebx, ebx

        .v:
        inc     ebx
        mov     byte [edi+CARD_VALUE], bl
        mov     byte [edi+CARD_SUIT], al
        mov     byte [edi+CARD_STATE], 0
        mov     byte [edi+CARD_SLOT_ID], 0
        add     edi, CARD_STRUCT_SIZE
        cmp     ebx, NUM_VALUES
        jne     .v
        inc     eax
        cmp     eax, NUM_SUITS
        jne     .s
        ret

init_card_positions:
        mov     edi, deck_data
        xor     edx, edx

        .cols:
        mov     ebx, edx
        imul    ebx, COL_SPACING
        add     ebx, TABLEAU_X
        mov     ecx, TABLEAU_Y
        mov     dword [temp_counter], 6
        cmp     edx, NUM_SLOTS
        jge     .cards
        inc     dword [temp_counter]

        .cards:
        mov     [edi+CARD_X], bx
        mov     [edi+CARD_Y], cx
        mov     [edi+CARD_OLD_X], bx
        mov     [edi+CARD_OLD_Y], cx
        add     edi, CARD_STRUCT_SIZE
        add     ecx, STACK_OFFSET
        dec     dword [temp_counter]
        jnz     .cards
        inc     edx
        cmp     edx, NUM_COLS
        jl      .cols
        ret

draw_main_window:
        mcall   SF_REDRAW, SSF_BEGIN_DRAW
        mov     ecx, [skin_h]
        add     ecx, WIN_H + BORDER
        or      ecx, 100 shl 16
        mcall   SF_CREATE_WINDOW, <100, WIN_W + BORDER * 2>, , 0x34000000 or COL_TABLE, 0, title
        mcall   SF_REDRAW, SSF_END_DRAW
        ret

; --- DATA SECTION ---
title   db "FreeCell v1.0", 0

font_5x7:
        db 01110000b,10001000b,10001000b,11111000b,10001000b,10001000b,10001000b ; A
        db 11110000b,00001000b,00010000b,00100000b,01000000b,10000000b,11111000b ; 2
        db 11110000b,00001000b,00001000b,01110000b,00001000b,00001000b,11111000b ; 3
        db 10001000b,10001000b,10001000b,11111000b,00001000b,00001000b,00001000b ; 4
        db 11111000b,10000000b,10000000b,11110000b,00001000b,00001000b,11111000b ; 5
        db 01110000b,10000000b,10000000b,11110000b,10001000b,10001000b,01110000b ; 6
        db 11111000b,00001000b,00010000b,00100000b,01000000b,01000000b,01000000b ; 7
        db 01110000b,10001000b,10001000b,01110000b,10001000b,10001000b,01110000b ; 8
        db 01110000b,10001000b,10001000b,01111000b,00001000b,10001000b,01110000b ; 9
        db 10111000b,10101000b,10101000b,10101000b,10101000b,10101000b,10111000b ; 10
        db 00011000b,00001000b,00001000b,00001000b,00001000b,10001000b,01110000b ; J
        db 01110000b,10001000b,10001000b,10001000b,10101000b,10010000b,01101000b ; Q
        db 10001000b,10010000b,10100000b,11000000b,10100000b,10010000b,10001000b ; K

        db 01010000b,\  ; Hearts
           11111000b,\
           11111000b,\
           01110000b,\
           00100000b,\
           00000000b,\
           00000000b

        db 00100000b,\  ; Diamonds
           01110000b,\
           11111000b,\
           11111000b,\
           01110000b,\
           00100000b,\
           00000000b

        db 00100000b,\  ; Clubs
           00100000b,\
           11111000b,\
           11111000b,\
           00100000b,\
           00100000b,\
           01110000b

        db 00100000b,\  ; Spades
           01110000b,\
           11111000b,\
           11111000b,\
           01110000b,\
           00100000b,\
           01110000b

i_end:

align 4
deck_data       rb NUM_CARDS * CARD_STRUCT_SIZE
game_won        rb 1
active_indices  rd 13
active_count    rd 1
active_card_ptr rd 1
force_redraw    rb 1
skin_h          rd 1
rand_seed       rd 1
drag_off_x      rw 1
drag_off_y      rw 1
temp_x          rd 1
temp_y          rd 1
temp_w          rd 1
temp_h          rd 1
temp_color      rd 1
temp_counter    rd 1
temp_max_y      rd 1
temp_target     rd 1
temp_card_buf   rb CARD_STRUCT_SIZE

align 16
stack_bottom:
        rb      16384
stacktop:
screen_buffer:
        rb      WIN_W * WIN_H * 3 + 4096
mem_end:
