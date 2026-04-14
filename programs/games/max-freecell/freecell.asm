; SPDX-License-Identifier: GPL-2.0-only
;
; Program - Freecell card game
; Copyright (C) 2026 KolibriOS team
;
; Authors: Max <snapemax@wp.pl>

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

NUM_CARDS       = 52
NUM_COLS        = 8
NUM_SLOTS       = 4
NUM_SUITS       = 4
NUM_VALUES      = 13

BORDER          = 5
PADDING         = 16
OFFSET          = 28

CARD_W          = 72
CARD_H          = 96

SPACING         = PADDING + CARD_W
TABLEAU_Y       = PADDING * 2 + CARD_H
FC_X            = PADDING
FOUNDATION_X    = PADDING + 4 * SPACING

SCREEN_W        = PADDING * 9 + CARD_W * 8
SCREEN_H        = PADDING * 3 + CARD_H * 2 + OFFSET * 11
SCREEN_BYTES    = SCREEN_W * SCREEN_H * 4

COL_TABLE       = 0x207020
COL_WHITE       = 0xFFFFFF
COL_RED         = 0xCC0000
COL_BLACK       = 0x000000
COL_SLOT        = 0x185018

TEXT_BUF        = 0x88000000   ; A=1, font=6x9 cp866, C=1

CARD_STRUCT_SIZE = 12
CARD_VALUE       = 0
CARD_SUIT        = 1
CARD_STATE       = 2            ; 0: Tableau, 1: FreeCell, 2: Foundation
CARD_SLOT_ID     = 3
CARD_X           = 4
CARD_Y           = 6
CARD_OLD_X       = 8
CARD_OLD_Y       = 10

start:
        cld
        mcall   SF_SET_EVENTS_MASK, EVM_REDRAW or EVM_BUTTON or EVM_MOUSE or EVM_MOUSE_FILTER
        call    init_game_state
        call    shuffle_deck
        jmp     draw_base

event_loop:
        mcall   SF_WAIT_EVENT
        cmp     al, EV_REDRAW
        je      draw_base
        cmp     al, EV_BUTTON
        je      quit_app
        cmp     al, EV_MOUSE
        jne     redraw_if_needed
        cmp     byte [game_won], 1
        je      redraw_if_needed
        call    handle_mouse
        jmp     redraw_if_needed

draw_base:
        mcall   SF_REDRAW, SSF_BEGIN_DRAW
        mcall   SF_STYLE_SETTINGS, SSF_GET_SKIN_HEIGHT
        mov     [skin_h], eax
        lea     ecx, [eax + SCREEN_H + BORDER]
        or      ecx, 100 shl 16
        mcall   SF_CREATE_WINDOW, <100, SCREEN_W + BORDER * 2>, , 0x34000000 or COL_TABLE, 0, title
        mcall   SF_REDRAW, SSF_END_DRAW
        mov     byte [force_redraw], 1

redraw_if_needed:
        cmp     byte [force_redraw], 0
        je      event_loop

draw_update:
        mov     byte [force_redraw], 0
        call    prepare_buffer
        mcall   SF_PUT_IMAGE_EXT, screen_pixels, <SCREEN_W, SCREEN_H>, 0, 32, 0, 0
        jmp     event_loop

quit_app:
        mcall   SF_TERMINATE_PROCESS

; --- GRAPHICS ENGINE ---

prepare_buffer:
        pushad
        mov     edi, screen_pixels
        mov     eax, COL_TABLE
        mov     ecx, SCREEN_W * SCREEN_H
        rep     stosd

        cmp     byte [game_won], 1
        je      .draw_victory

        call    draw_slots
        xor     ecx, ecx
        mov     esi, deck_data

        .draw_deck:
        mov     eax, [active_count]
        test    eax, eax
        jz      .draw_one
        xor     edx, edx
        .chk_active:
        cmp     ecx, [active_indices + edx*4]
        je      .skip
        inc     edx
        cmp     edx, eax
        jl      .chk_active
        .draw_one:
        call    draw_card_to_buffer

        .skip:
        inc     ecx
        add     esi, CARD_STRUCT_SIZE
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
        mov     ebx, (SCREEN_W - 192) / 2
        shl     ebx, 16
        or      ebx, (SCREEN_H - 72) / 2
        mov     ecx, COL_BLACK or 0x8F000000   ; A=1, 6x9, C=1, size x8
        mov     edx, won_text
        mcall   SF_DRAW_TEXT, , , , , screen_buffer

        .done:
        popad
        ret

; in: ebx=x, ecx=y, edx=color, edi=w, ebp=h
fill_rect_buf:
        pushad
        add     ebp, ecx        ; ebp = y_end
        add     edi, ebx        ; edi = x_end

        .ly:
        cmp     ecx, ebp
        jge     .done
        cmp     ecx, 0
        jl      .ny
        cmp     ecx, SCREEN_H
        jge     .done
        mov     eax, ecx
        imul    eax, SCREEN_W * 4
        add     eax, screen_pixels
        mov     esi, ebx

        .lx:
        cmp     esi, edi
        jge     .ny
        cmp     esi, 0
        jl      .sx
        cmp     esi, SCREEN_W
        jge     .ny
        mov     [eax + esi*4], edx

        .sx:
        inc     esi
        jmp     .lx

        .ny:
        inc     ecx
        jmp     .ly

        .done:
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
        push    esi
        movzx   eax, byte [esi+CARD_VALUE]
        dec     eax
        mov     esi, [rank_ptrs + eax*4]
        add     ebx, 7
        cmp     eax, 9                  ; "10"
        jne     .rank_x_done
        sub     ebx, 3
        .rank_x_done:
        add     ecx, 4
        pushad
        shl     ebx, 16
        movzx   eax, cx
        or      ebx, eax
        mov     ecx, edx
        or      ecx, TEXT_BUF
        mov     edx, esi
        mcall   SF_DRAW_TEXT, , , , , screen_buffer
        popad
        pop     esi
        movzx   ebx, word [esi+CARD_X]
        add     ebx, 7
        movzx   esi, byte [esi+CARD_SUIT]
        add     ecx, 12
        call    draw_suit_to_buf
        popad
        ret

draw_suit_to_buf:
        pushad
        imul    esi, 7
        add     esi, suit_7x7
        mov     edi, ebx                ; base x
        mov     ebx, edx                ; color
        mov     ebp, 7                  ; rows

        .cy:
        mov     eax, ecx
        imul    eax, SCREEN_W * 4
        add     eax, screen_pixels
        lea     eax, [eax + edi*4]
        mov     edx, 01000000b          ; mask

        .cx:
        test    byte [esi], dl
        jz      .s

        mov     [eax], ebx

        .s:
        add     eax, 4
        shr     edx, 1
        jnz     .cx

        .next_row:
        inc     esi
        inc     ecx
        dec     ebp
        jnz     .cy
        popad
        ret

; in:  eax = card index
; out: eax = pointer to card struct in deck_data
card_ptr_from_eax:
        imul    eax, CARD_STRUCT_SIZE
        add     eax, deck_data
        ret

; --- MOUSE AND GAME LOGIC ---

handle_mouse:
        pushad
        mcall   SF_MOUSE_GET, SSF_WINDOW_POSITION
        mov     ebp, eax
        sar     ebp, 16
        movsx   edi, ax
        sub     edi, [skin_h]
        mcall   SF_MOUSE_GET, SSF_BUTTON
        test    eax, 1
        jz      handle_mouse_release
        cmp     [active_count], 0
        je      handle_mouse_press
        jmp     handle_mouse_drag

handle_mouse_release:
        cmp     [active_count], 0
        je      handle_mouse_exit
        mov     eax, [active_indices]
        call    card_ptr_from_eax
        mov     [active_card_ptr], eax
        movzx   edx, word [eax+CARD_Y]
        cmp     edx, TABLEAU_Y-10
        jle     .top_drop
        movzx   esi, word [eax+CARD_X]
        add     esi, CARD_W/2
        mov     eax, esi
        sub     eax, PADDING
        jl      .return_all
        xor     edx, edx
        mov     ecx, SPACING
        div     ecx
        cmp     eax, NUM_COLS
        jae     .return_all
        mov     ebx, eax
        call    find_last_in_col        ; eax=target, edx=max_y
        mov     esi, [active_card_ptr]
        cmp     eax, -1
        jne     .has_target
        mov     ebp, TABLEAU_Y - OFFSET ; no target: first slot is TABLEAU_Y
        jmp     .move_ok

        .has_target:
        mov     ebp, edx                ; base y = max_y (first iter adds OFFSET)
        call    card_ptr_from_eax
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
        mov     edx, ebx
        imul    edx, SPACING
        add     edx, PADDING            ; target x for whole moved stack
        xor     ecx, ecx
        mov     edi, [active_count]

        .move_loop:
        mov     eax, [active_indices + ecx*4]
        call    card_ptr_from_eax
        mov     byte [eax+CARD_STATE], 0
        mov     [eax+CARD_SLOT_ID], bl
        mov     [eax+CARD_X], dx
        add     ebp, OFFSET
        mov     [eax+CARD_Y], bp
        inc     ecx
        cmp     ecx, edi
        jl      .move_loop
        call    restack_deck
        jmp     .reset_all

        .top_drop:
        cmp     [active_count], 1
        jne     .return_all
        mov     eax, [active_card_ptr]
        movzx   esi, word [eax+CARD_X]
        add     esi, CARD_W/2
        movzx   edi, word [eax+CARD_Y]
        add     edi, CARD_H/2
        call    find_top_zone_slot
        test    eax, eax
        js      .return_all
        cmp     bl, 1
        je      .drop_fc
        mov     ebx, eax

        .dfn:
        mov     edx, [active_card_ptr]
        movzx   ecx, byte [edx+CARD_SUIT]
        cmp     cl, bl
        jne     .return_all
        movzx   edi, byte [edx+CARD_VALUE]
        xor     eax, eax
        mov     esi, deck_data
        mov     edx, NUM_CARDS

        .gftl:
        cmp     byte [esi+CARD_STATE], 2
        jne     .gftn
        cmp     byte [esi+CARD_SLOT_ID], bl
        jne     .gftn
        movzx   ecx, byte [esi+CARD_VALUE]
        cmp     ecx, eax
        jbe     .gftn
        mov     eax, ecx

        .gftn:
        add     esi, CARD_STRUCT_SIZE
        dec     edx
        jnz     .gftl
        mov     ecx, edi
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
        mov     dl, 2
        mov     ecx, FOUNDATION_X
        call    place_active_to_slot
        call    restack_deck
        call    check_victory
        jmp     .reset_all

        .drop_fc:
        mov     ebx, eax
        mov     esi, deck_data
        mov     ecx, NUM_CARDS

        .fc_l:
        cmp     byte [esi+CARD_STATE], 1
        jne     .fc_n
        cmp     byte [esi+CARD_SLOT_ID], bl
        je      .return_all

        .fc_n:
        add     esi, CARD_STRUCT_SIZE
        loop    .fc_l
        mov     dl, 1
        mov     ecx, FC_X
        call    place_active_to_slot
        call    restack_deck
        jmp     .reset_all

        .return_all:
        xor     ecx, ecx
        mov     ebx, [active_count]
        .ret_l:
        mov     eax, [active_indices + ecx*4]
        call    card_ptr_from_eax
        mov     dx, [eax+CARD_OLD_X]
        mov     [eax+CARD_X], dx
        mov     dx, [eax+CARD_OLD_Y]
        mov     [eax+CARD_Y], dx
        inc     ecx
        cmp     ecx, ebx
        jl      .ret_l

        .reset_all:
        mov     [active_count], 0
        mov     byte [force_redraw], 1
        jmp     handle_mouse_exit

handle_mouse_press:
        mov     ecx, NUM_CARDS-1
        mov     edx, deck_data + (NUM_CARDS-1) * CARD_STRUCT_SIZE

        .find:
        movzx   esi, word [edx+CARD_X]
        movzx   eax, word [edx+CARD_Y]
        mov     ebx, ebp
        sub     ebx, esi
        cmp     ebx, CARD_W
        jae     .next
        mov     [drag_off_x], bx
        mov     esi, edi
        sub     esi, eax
        cmp     esi, CARD_H
        jae     .next
        mov     [drag_off_y], si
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
        mov     eax, edx                ; below card ptr (from find_card_below)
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
        call    count_move_limit
        pop     ecx
        cmp     [active_count], eax
        jbe     .grab
        mov     [active_count], 0
        jmp     .next

        .grab:
        xor     ecx, ecx
        mov     ebx, [active_count]
        .save:
        mov     eax, [active_indices+ecx*4]
        call    card_ptr_from_eax
        mov     dx, [eax+CARD_X]
        mov     [eax+CARD_OLD_X], dx
        mov     dx, [eax+CARD_Y]
        mov     [eax+CARD_OLD_Y], dx
        inc     ecx
        cmp     ecx, ebx
        jl      .save
        jmp     handle_mouse_exit

        .next:
        sub     edx, CARD_STRUCT_SIZE
        dec     ecx
        jns     .find
        jmp     handle_mouse_exit

handle_mouse_drag:
        mov     ebx, ebp
        movsx   edx, word [drag_off_x]
        sub     ebx, edx
        cmp     ebx, 0
        jge     .x_min_ok
        xor     ebx, ebx

        .x_min_ok:
        cmp     ebx, SCREEN_W - CARD_W
        jle     .x_max_ok
        mov     ebx, SCREEN_W - CARD_W

        .x_max_ok:
        mov     ebp, ebx        ; ebp = final_x
        mov     ebx, edi
        movsx   edx, word [drag_off_y]
        sub     ebx, edx
        cmp     ebx, 0
        jge     .y_min_ok
        xor     ebx, ebx

        .y_min_ok:
        mov     edx, [active_count]
        dec     edx
        imul    edx, OFFSET
        mov     ecx, SCREEN_H - CARD_H
        sub     ecx, edx
        add     ecx, BORDER
        cmp     ebx, ecx
        jle     .y_max_ok
        mov     ebx, ecx

        .y_max_ok:
        mov     edx, ebx        ; current y
        xor     ecx, ecx        ; ebp = final_x
        mov     edi, [active_count]

        .m_upd:
        mov     eax, [active_indices+ecx*4]
        call    card_ptr_from_eax
        mov     [eax+CARD_X], bp
        mov     [eax+CARD_Y], dx
        add     edx, OFFSET
        inc     ecx
        cmp     ecx, edi
        jl      .m_upd
        mov     byte [force_redraw], 1

handle_mouse_exit:
        popad
        ret

find_slot_by_x:
        mov     eax, esi
        sub     eax, edx
        jl      .not_found
        xor     edx, edx
        mov     ecx, SPACING
        div     ecx                     ; eax = slot, edx = offset in spacing
        cmp     eax, NUM_SLOTS
        jae     .not_found
        cmp     edx, CARD_W
        jb      .found

        .not_found:
        mov     eax, -1

        .found:
        ret

; in: esi = mouse x, edi = mouse y
; out: eax = slot index or -1, bl = 1 (freecell) / 2 (foundation)
find_top_zone_slot:
        cmp     edi, PADDING
        jl      .none
        cmp     edi, PADDING + CARD_H
        jge     .none
        mov     edx, FC_X
        call    find_slot_by_x
        test    eax, eax
        js      .try_found
        mov     bl, 1
        ret

        .try_found:
        mov     edx, FOUNDATION_X
        call    find_slot_by_x
        test    eax, eax
        js      .none
        mov     bl, 2
        ret

        .none:
        mov     eax, -1
        xor     bl, bl
        ret

place_active_to_slot:
        mov     eax, [active_card_ptr]
        mov     [eax+CARD_STATE], dl
        mov     [eax+CARD_SLOT_ID], bl
        imul    ebx, SPACING
        add     ebx, ecx
        mov     [eax+CARD_X], bx
        mov     word [eax+CARD_Y], PADDING
        ret

restack_deck:
        pushad
        cmp     dword [active_count], 0
        jle     .done
        xor     ebx, ebx

        .loop_act:
        mov     eax, [active_indices + ebx*4]
        call    move_to_last
        inc     ebx
        cmp     ebx, [active_count]
        jl      .loop_act
        .done:
        popad
        ret

move_to_last:
        pushad
        mov     edx, eax
        imul    esi, eax, CARD_STRUCT_SIZE
        add     esi, deck_data
        mov     eax, [esi]
        mov     ebx, [esi+4]
        mov     ebp, [esi+8]
        mov     edi, esi
        lea     esi, [edi + CARD_STRUCT_SIZE]
        mov     ecx, NUM_CARDS-1
        sub     ecx, edx
        jz      .is_last
        lea     ecx, [ecx + ecx*2]      ; cards * 3 dwords
        rep     movsd

        .is_last:
        mov     edi, deck_data + (NUM_CARDS-1) * CARD_STRUCT_SIZE
        mov     [edi], eax
        mov     [edi+4], ebx
        mov     [edi+8], ebp
        cmp     dword [active_count], 1
        jle     .done
        xor     ebx, ebx

        .upd:
        mov     eax, [active_indices + ebx*4]
        cmp     eax, edx
        jb      .skip_u         ; < moved idx: unchanged
        je      .was_moved      ; == moved idx: now at NUM_CARDS-1
        dec     eax             ; > moved idx: shifted down by 1
        jmp     .store

        .was_moved:
        mov     eax, NUM_CARDS-1

        .store:
        mov     [active_indices + ebx*4], eax

        .skip_u:
        inc     ebx
        cmp     ebx, [active_count]
        jl      .upd
        .done:
        popad
        ret

find_card_below:
        push    esi
        imul    esi, CARD_STRUCT_SIZE
        add     esi, deck_data
        mov     bl, [esi+CARD_SLOT_ID]
        mov     dx, [esi+CARD_Y]
        add     dx, OFFSET
        xor     ecx, ecx
        mov     eax, deck_data

        .fbl:
        cmp     byte [eax+CARD_STATE], 0
        jne     .fbn
        cmp     byte [eax+CARD_SLOT_ID], bl
        jne     .fbn
        cmp     word [eax+CARD_Y], dx
        je      .fbf

        .fbn:
        add     eax, CARD_STRUCT_SIZE
        inc     ecx
        cmp     ecx, NUM_CARDS
        jl      .fbl
        pop     esi
        mov     eax, -1
        ret

        .fbf:
        mov     edx, eax                ; pointer to found card
        mov     eax, ecx
        pop     esi
        ret

; out: eax = (free_slots + 1) << empty_cols
count_move_limit:
        xor     edx, edx                ; occupied freecells bitmask (dl)
        xor     ebx, ebx                ; occupied tableau columns bitmask (bl)
        lea     edi, [slot_bits]
        mov     esi, deck_data
        mov     ecx, NUM_CARDS

        .scan:
        movzx   eax, byte [esi+CARD_SLOT_ID]
        cmp     byte [esi+CARD_STATE], 1
        je      .fc
        cmp     byte [esi+CARD_STATE], 0
        jne     .next
        or      bl, [edi+eax]
        jmp     .next

        .fc:
        or      dl, [edi+eax]

        .next:
        add     esi, CARD_STRUCT_SIZE
        loop    .scan

        ; eax = free_slots
        mov     eax, NUM_SLOTS
        mov     ecx, NUM_SLOTS
        .bits_fc:
        shr     dl, 1
        sbb     eax, 0
        loop    .bits_fc

        ; ecx = empty_cols
        mov     ecx, NUM_COLS
        mov     edx, NUM_COLS
        .bits_cols:
        shr     bl, 1
        sbb     ecx, 0
        dec     edx
        jnz     .bits_cols

        ; eax = (free_slots + 1) << empty_cols
        inc     eax
        shl     eax, cl
        ret

; in:  ebx = col index
; out: eax = target card idx (-1 if none), edx = max_y
find_last_in_col:
        mov     edi, -1         ; target
        xor     ebp, ebp        ; max_y
        xor     ecx, ecx
        mov     eax, deck_data

        .fli:
        cmp     byte [eax+CARD_STATE], 0
        jne     .flin
        cmp     byte [eax+CARD_SLOT_ID], bl
        jne     .flin
        movzx   edx, word [eax+CARD_Y]
        cmp     edx, ebp
        jl      .flin
        mov     ebp, edx
        mov     edi, ecx

        .flin:
        add     eax, CARD_STRUCT_SIZE
        inc     ecx
        cmp     ecx, NUM_CARDS
        jl      .fli
        mov     eax, edi
        mov     edx, ebp
        ret

check_victory:
        pushad
        xor     edx, edx
        mov     ecx, NUM_CARDS
        mov     esi, deck_data

        .loop:
        cmp     byte [esi+CARD_STATE], 2
        jne     .next
        inc     edx

        .next:
        add     esi, CARD_STRUCT_SIZE
        dec     ecx
        jnz     .loop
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
        mov     ebx, FC_X

        .slot:
        mov     edx, COL_SLOT
        mov     ecx, PADDING
        call    fill_rect_buf
        cmp     esi, NUM_SLOTS
        jl      .next
        push    esi
        sub     esi, NUM_SLOTS
        mov     edx, COL_RED
        cmp     esi, 2
        jb      .draw_suit
        mov     edx, COL_BLACK

        .draw_suit:
        push    ebx ecx
        add     ebx, 32
        add     ecx, 44
        call    draw_suit_to_buf
        pop     ecx ebx
        pop     esi

        .next:
        add     ebx, SPACING
        inc     esi
        cmp     esi, NUM_SLOTS * 2
        jl      .slot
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
        imul    ebx, SPACING
        add     ebx, PADDING
        mov     ecx, TABLEAU_Y
        mov     eax, 6
        cmp     edx, NUM_SLOTS
        jge     .cards
        inc     eax

        .cards:
        mov     [edi+CARD_X], bx
        mov     [edi+CARD_Y], cx
        mov     [edi+CARD_SLOT_ID], dl
        mov     [edi+CARD_OLD_X], bx
        mov     [edi+CARD_OLD_Y], cx
        add     edi, CARD_STRUCT_SIZE
        add     ecx, OFFSET
        dec     eax
        jnz     .cards
        inc     edx
        cmp     edx, NUM_COLS
        jl      .cols
        ret

; --- DATA SECTION ---
title           db "FreeCell 1.0", 0
won_text        db "WON!", 0

rank_ptrs       dd rank_a, rank_2, rank_3, rank_4, rank_5, rank_6, rank_7
                dd rank_8, rank_9, rank_10, rank_j, rank_q, rank_k
slot_bits       db 1, 2, 4, 8, 16, 32, 64, 128

rank_a          db "A", 0
rank_2          db "2", 0
rank_3          db "3", 0
rank_4          db "4", 0
rank_5          db "5", 0
rank_6          db "6", 0
rank_7          db "7", 0
rank_8          db "8", 0
rank_9          db "9", 0
rank_10         db "10", 0
rank_j          db "J", 0
rank_q          db "Q", 0
rank_k          db "K", 0

suit_7x7:
        db 0110110b, \ ; Hearts
           1111111b, \
           1111111b, \
           1111111b, \
           0111110b, \
           0011100b, \
           0001000b

        db 0001000b, \ ; Diamonds
           0011100b, \
           0111110b, \
           1111111b, \
           0111110b, \
           0011100b, \
           0001000b

        db 0011100b, \ ; Clubs
           0011100b, \
           1101011b, \
           1111111b, \
           0110110b, \
           0001000b, \
           0011100b

        db 0001000b, \ ; Spades
           0011100b, \
           0111110b, \
           1111111b, \
           0110110b, \
           0001000b, \
           0011100b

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

align   16
screen_buffer   dd SCREEN_W, SCREEN_H
screen_pixels   rb SCREEN_BYTES

align   16
rb      4096            ; stack
stacktop:
mem_end:
