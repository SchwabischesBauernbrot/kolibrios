; ==========================================
; User Interface Logic
; ==========================================

RSS_ATTR_COUNT equ 4

FONT_WIDTH = 8
LINE_MARGIN = 5
SCROLLBAR_SZ = 20
FORCE = 50
TEXT.X = 20
TEXT.Y = 10

WIN     BOX 200, 200, 500, 400

; Renders the main application window, scrollbar, and parsed RSS text.
; Uses a two-pass rendering mechanism controlled by [draw_enabled]:
;   Pass 0 (Math pass) - Computes scrollbar bounds and text wrapping limits.
;   Pass 1 (Draw pass) - Renders the UI elements and text to the screen.
draw_window:
        cmp     [first_draw], 0
        jz      .first_draw
        mcall   SF_THREAD_INFO, thread_info, -1
        movzx   ecx, word [thread_info + 4]     ; position of the window of thread
        mcall   SF_THREAD_INFO, thread_info,
        movzx   ecx, word [thread_info + 6]     ; number of thread slot
        mcall   SF_SYSTEM, SSF_GET_ACTIVE_WINDOW
        cmp     eax, ecx
        jnz     .skip_redraw
  .first_draw:
        mcall   SF_REDRAW, SSF_BEGIN_DRAW
        mcall   SF_STYLE_SETTINGS, SSF_GET_COLORS, win_cols, sizeof.system_colors
        mcall   , SSF_GET_FONT_SIZE
        add     eax, LINE_MARGIN
        mov     [line_height], ax
        mcall   SF_STYLE_SETTINGS, SSF_GET_SKIN_HEIGHT
        mov     ecx, eax
        mov     eax, [WIN.top]
        shl     eax, 16
        add     eax, [WIN.height]
        add     ecx, eax
        mov     ebx, [WIN.left]
        shl     ebx, 16
        add     ebx, [WIN.width]
        mov     edx, [win_cols.work]
        add     edx, 0x33000000
        mcall   SF_CREATE_WINDOW, , , , , window_title
        cmp     [parsed_ok], 1
        jz      .get_window_size
        mcall   SF_DRAW_TEXT, <TEXT.X, TEXT.Y*2>, 0xB0000000, [status_text]
        jmp    .end_draw

  .get_window_size:
        mcall   SF_THREAD_INFO, p_info, -1
        mov     esi, p_info.client_box.left
        mov     edi, WIN
        mov     ecx, 4
        cld
        rep     movsd

        mov     [draw_enabled], 0

        mov     eax, [win_cols.work_button]
        mov     [hscroll.bg_color], eax
        mov     eax, [win_cols.work_button_text]
        mov     [hscroll.front_color], eax
        mov     eax, [win_cols.work_graph]
        mov     [hscroll.line_color], eax
        mov     eax, [WIN.width]
        sub     eax, SCROLLBAR_SZ
        mov     [hscroll.x_pos], ax
        mov     eax, [WIN.height]
        mov     [hscroll.y_size], ax
        mov     [hscroll.cur_area], eax
        mov     [hscroll.type], 2
        ; hscroll.position = min(position, max_area - cur_area)
        mov     eax, [hscroll.max_area]
        sub     eax, [hscroll.cur_area]
        jge     .min
        xor     eax, eax ; if max_area < cur_area
  .min:
        cmp     [hscroll.position], eax
        jl      .position_ok
        mov     [hscroll.position], eax
  .position_ok:

  .draw_enabled:
        cmp     [draw_enabled], 0
        jz      .math_pass
        add     bx, [line_height]
        add     bx, TEXT.Y
        mov     word [hscroll.max_area], bx
        mov     dword [hscroll.all_redraw], 1
        stdcall [scrollbar_v_draw], hscroll
  .math_pass:
        mov     ebx, (TEXT.X shl 16) + TEXT.Y
        cmp     [draw_enabled], 0
        jz     .compute_max_chars
        sub     bx, word [hscroll.position]

  .compute_max_chars:
        mov     eax, [WIN.width]
        sub     eax, TEXT.X*2
        sub     eax, SCROLLBAR_SZ
        xor     edx, edx
        mov     ecx, FONT_WIDTH
        div     ecx
        mov     [max_chars], eax

         ; climb the parsed tree and extract the text
        mov     eax, [parseContext + AXParseContext.root]
        test    eax, eax
        je      .empty_error

        mov     eax, [eax + AXElement.firstChild]
        test    eax, eax
        je      .empty_error

        call    draw_attribute

  .loop:
        mov     ecx, [eax + AXElement.firstChild]
        test    ecx, ecx
        je      .next_sibling
        mov     eax, ecx
        jmp     .process_node

  .next_sibling:
        mov     eax, [eax + AXElement.nextSibling]
        test    eax, eax
        je      .end_draw

  .process_node:
        test    dl, dl          ; if no attribute has been printed
        je      .skip_spacing
        mov     cx, [line_height]
        add     bx, cx
        cmp     [draw_enabled], 0
        jz      .skip_check
        mov     ecx, [WIN.height]
        sub     ecx, TEXT.Y*2
        cmp     bx, cx
        jge     .end_draw
  .skip_check:
  .skip_spacing:
        call    draw_attribute
        jmp     .loop

  .empty_error:
        mov     ax, [line_height]
        shl     eax, 1
        add     bx, ax
        mcall   SF_DRAW_TEXT, , 0xB0000000, msg_empty_err
  .end_draw:
        cmp     [parsed_ok], 0
        jz      .end
        cmp     [draw_enabled], 1
        jz      .end
        mov     byte [draw_enabled], 1
        jmp     .draw_enabled
  .end:
        mcall   SF_REDRAW, SSF_END_DRAW
  .skip_redraw:
        ret

;---------------------------------------------------------------------
; Extracts the memory pointer and length of a specific text
; attribute from a parsed XML node.
; parameters:
; * eax = XML node pointer
; * ecx = attribute offset
; returned values:
; * edx = pointer to the beginning of the string
; * esi = string length
; * zf = set if text attribute is empty, clear otherwise
extract_text:
        mov     edx, [eax + AXElement.attributes + ecx + AXAttribute.begin]
        mov     esi, [eax + AXElement.attributes + ecx + AXAttribute.limit]
        sub     esi, edx
        ret

;---------------------------------------------------------------------
; Draws text to the screen with horizontal text-wrapping
; and vertical bounds checking.
; parameters:
; * ebx = X*65536+Y, coordinates in the window
; * edx = pointer to the beginning of the string
; * esi = string length
; returned values:
; * ebx = coordinates, Y advanced if wrapping occurred
; Note: edx and esi are consumed during execution
draw_bounded_text:
        cmp     esi, [max_chars]
        jle     .draw
  .draw_max_chars:
        push    esi
        mov     esi, [max_chars]
        cmp     [draw_enabled], 0
        jz      .skip_draw
        cmp     bx, TEXT.Y
        jl      .skip_draw
        mcall   SF_DRAW_TEXT, , 0x30000000, ,
  .skip_draw:
        mov     ax, [line_height]
        add     bx, ax
        cmp     [draw_enabled], 0
        jz      .skip_check
        mov     eax, [WIN.height]
        sub     eax, TEXT.Y*2
        cmp     bx, ax
        jge     .stack_cleanup
  .skip_check:
        add     edx, [max_chars]
        pop     esi
        sub     esi, [max_chars]
        cmp     esi, [max_chars]
        jg      .draw_max_chars
        jmp     .draw

  .stack_cleanup:
        pop     esi
        jmp     .end

  .draw:
        test    esi, esi
        jz      .end
        cmp     [draw_enabled], 0
        jz      .end
        cmp     bx, TEXT.Y
        jl      .end
        mcall   SF_DRAW_TEXT, , 0x30000000, ,
  .end:
        ret

;---------------------------------------------------------------------
; Extracts and draws up to RSS_ATTR_COUNT attributes for a given node.
; parameters:
; * eax = XML node pointer
; * ebx = X*65536+Y, coordinates in the window at which start drawing
; returned values:
; * eax = XML node pointer
; * dl = attribute_printed flag
; * ebx = X*65536+Y, with Y coordinate updated
draw_attribute:
        push    ebp
        mov     ebp, esp
        sub     esp, 12
        mov     dword [ebp-4], eax
        mov     dword [ebp-8], 0      ; attribute_printed flag
        mov     dword [ebp-12], 0
  .attr_loop:
        mov     edi, [ebp-12]
        cmp     edi, RSS_ATTR_COUNT
        jge     .end_loop

        mov     eax, [ebp-4]
        mov     ecx, edi
        imul    ecx, sizeof.AXAttribute
        call    extract_text
        jz      .skip_attr

        mov     ax, [line_height]
        add     bx, ax
        cmp     [draw_enabled], 0
        jz      .skip_check
        mov     eax, [WIN.height]
        sub     eax, TEXT.Y*2
        cmp     bx, ax
        jge     .end_loop
  .skip_check:
        call    draw_bounded_text
        mov     byte [ebp-8], 1   ; set attribute_printed flag
  .skip_attr:
        inc     dword[ebp-12]
        jmp     .attr_loop
  .end_loop:
        mov     eax, [ebp-4]
        mov     dl, [ebp-8]
        mov     esp, ebp
        pop     ebp
        ret

;=====================================================================

iglobal
win_cols        system_colors
p_info          process_information
window_title    db 'FeedFlow', 0
max_chars       dd ?
line_height     dw ?
draw_enabled    db ?
endg

uglobal
thread_info     rb 1024
endg
