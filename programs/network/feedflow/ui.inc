; ==========================================
; User Interface Logic
; ==========================================

RSS_ATTR_COUNT equ 4
FONT_WIDTH = 8
LEFT_PANE_W = 200
BUTTON_BASE_ID = 100

; Renders the main application window, left pane buttons, and dynamically sized right pane.
; Drives the right pane using a state machine to show welcome, loading, or feed content/error.
; For feeds, it uses a two-pass rendering mechanism controlled by [draw_enabled]:
;   Pass 0 (Math pass) - Computes scrollbar bounds and dynamic text wrapping limits.
;   Pass 1 (Draw pass) - Renders the scrollbar and parsed RSS text to the screen.
draw_window:
        mcall   SF_REDRAW, SSF_BEGIN_DRAW
        mcall   SF_STYLE_SETTINGS, SSF_GET_COLORS, win_cols, sizeof.system_colors
        mcall   , SSF_GET_FONT_SIZE
        add     eax, [line_margin]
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
        ; automatic window resizing
        mcall   SF_THREAD_INFO, p_info, -1
        mov     esi, p_info.client_box.left
        mov     edi, WIN
        mov     ecx, 4
        cld
        rep     movsd
        ; right pane
        mov     ebx, LEFT_PANE_W
        shl     ebx, 16
        mov     eax, [WIN.width]
        sub     eax, LEFT_PANE_W
        add     ebx, eax
        mov     ecx, [WIN.height]
        mov     edx, 0xFFFFFF
        mcall   SF_DRAW_RECT, , ,
        ; divider line
        mov     ebx, LEFT_PANE_W
        shl     ebx, 16
        add     ebx, LEFT_PANE_W
        mov     ecx, [WIN.height]
        mov     edx, 0x00000000
        mcall   SF_DRAW_LINE, , ,
        call    draw_buttons

        cmp     [pane_state], 2
        je      .display_feed

        mov     ecx, LEFT_PANE_W
        add     ecx, [text_x]
        mov     edx, [text_y]
        shl     edx, 1
        cmp     [pane_state], 1
        je      .loading
        mcall   SF_DRAW_TEXT, <ecx, edx>, 0xB0000000, initial_text
        jmp     .end

  .loading:
        mcall   SF_DRAW_TEXT, <ecx, edx>, 0xB0000000, loading_text
        jmp     .end

  .display_feed:
        cmp     [err_flag], 0
        jz      .scrollbar
        mov     ecx, LEFT_PANE_W
        add     ecx, [text_x]
        mov     edx, [text_y]
        shl     edx, 1
        mcall   SF_DRAW_TEXT, <ecx, edx>, 0xB0000000, [status_text]
        jmp    .end
  .scrollbar:
        mov     [draw_enabled], 0
        mov     eax, [win_cols.work_button]
        mov     [vscroll.bg_color], eax
        mov     eax, [win_cols.work_button_text]
        mov     [vscroll.front_color], eax
        mov     eax, [win_cols.work_graph]
        mov     [vscroll.line_color], eax
        mov     eax, [WIN.width]
        movzx   ecx, word [vscroll.x_size]
        sub     eax, ecx
        mov     [vscroll.x_pos], ax
        mov     eax, [WIN.height]
        mov     [vscroll.y_size], ax
        mov     [vscroll.cur_area], eax
        mov     [vscroll.type], 2
        ; vscroll.position = min(position, max_area - cur_area)
        mov     eax, [vscroll.max_area]
        sub     eax, [vscroll.cur_area]
        jge     .min
        xor     eax, eax ; if max_area < cur_area
  .min:
        cmp     [vscroll.position], eax
        jl      .position_ok
        mov     [vscroll.position], eax
  .position_ok:

  .draw_enabled:
        cmp     [draw_enabled], 0
        jz      .math_pass
        add     bx, [line_height]
        add     bx, word [text_y]
        mov     word [vscroll.max_area], bx
        mov     dword [vscroll.all_redraw], 1
        stdcall [scrollbar_v_draw], vscroll
  .math_pass:
        mov     ebx, LEFT_PANE_W
        add     ebx, [text_x]
        shl     ebx, 16
        add     ebx, [text_y]
        cmp     [draw_enabled], 0
        jz     .compute_max_chars
        sub     bx, word [vscroll.position]

  .compute_max_chars:
        mov     eax, [WIN.width]
        mov     ecx, [text_x]
        shl     ecx, 1
        add     ecx, LEFT_PANE_W
        sub     eax, ecx
        movzx   ecx, word [vscroll.x_size]
        sub     eax, ecx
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
        mov     edx, [text_y]
        shl     edx, 1
        sub     ecx, edx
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
        cmp     [draw_enabled], 1
        jz      .end
        mov     byte [draw_enabled], 1
        jmp     .draw_enabled
  .end:
        mov     [err_flag], 0
        mcall   SF_REDRAW, SSF_END_DRAW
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
        cmp     bx, word [text_y]
        jl      .skip_draw
        mcall   SF_DRAW_TEXT, , 0x30000000, ,
  .skip_draw:
        mov     ax, [line_height]
        add     bx, ax
        cmp     [draw_enabled], 0
        jz      .skip_check
        mov     eax, [WIN.height]
        mov     ecx, [text_y]
        shl     ecx, 1
        sub     eax, ecx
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
        cmp     bx, word [text_y]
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
proc draw_attribute

locals
        node_ptr        dd ?
        attr_printed    dd ?
        loop_counter    dd ?
endl
        mov     [node_ptr], eax
        mov     [attr_printed], 0
        mov     [loop_counter], 0


  .attr_loop:
        mov     edi, [loop_counter]
        cmp     edi, RSS_ATTR_COUNT
        jge     .end_loop

        mov     eax, [node_ptr]
        mov     ecx, edi
        imul    ecx, sizeof.AXAttribute
        call    extract_text
        jz      .skip_attr

        mov     ax, [line_height]
        add     bx, ax
        cmp     [draw_enabled], 0
        jz      .skip_check
        mov     eax, [WIN.height]
        mov     ecx, [text_y]
        shl     ecx, 1
        sub     eax, ecx
        cmp     bx, ax
        jge     .end_loop
  .skip_check:
        call    draw_bounded_text
        mov     byte [attr_printed], 1
  .skip_attr:
        inc     dword [loop_counter]
        jmp     .attr_loop
  .end_loop:
        mov     eax, [node_ptr]
        mov     dl, byte [attr_printed]
        ret

endp

;---------------------------------------------------------------------

; Draws the clickable UI button in the left pane for
; each feed loaded.
draw_buttons:
        mov     eax, [feed_array_offset]
        xor     edx, edx
        mov     ecx, sizeof.FEED
        div     ecx
        cmp     eax, 0
        je      .end
        mov     ecx, eax        ;loop counter

        mov     ebp, BUTTON_BASE_ID
        mov     edi, [BUTTON.top]

        mov     ebx, [BUTTON.left]
        shl     ebx, 16
        add     ebx, [BUTTON.width]
        mov     esi, [win_cols.work_button]
  .loop:
        push    ecx
        mov     ecx, edi
        shl     ecx, 16
        add     ecx, [BUTTON.height]
        mov     edx, 0
        add     edx, ebp
        mcall   SF_DEFINE_BUTTON, , , ,
        pushad
        call    draw_feed_titles
        popad
        add     edi, [BUTTON.top]
        add     edi, [BUTTON.height]
        add     ebp, sizeof.FEED
        pop     ecx
        loop    .loop
  .end:
        ret

;---------------------------------------------------------------------

; Draws the feed's title string inside its corresponding UI button.
; parameters:
; * edi = Y coordinate of the current button
; * ebp = button ID (feed_array byte offset + BUTTON_BASE_ID)
draw_feed_titles:
        mov     ebx, [BUTTON.left]
        add     ebx, [text_x]
        shl     ebx, 16
        add     ebx, edi
        mov     eax, [BUTTON.height]
        sub     ax, [line_height]
        shr     eax, 1
        add     ebx, eax
        mov     ecx, [win_cols.work_button_text]
        sub     ebp, BUTTON_BASE_ID
        mov     eax, [feed_array]
        add     eax, ebp
        mov     edx, [eax + FEED.title_ptr]
        mov     ecx, 0xB0000000
        add     ecx, [win_cols.work_button_text]
        mcall   SF_DRAW_TEXT, , ,
        ret

;=====================================================================

iglobal
win_cols        system_colors
p_info          process_information
window_title    db 'FeedFlow', 0
max_chars       dd ?
line_height     dw ?
draw_enabled    db ?
WIN             BOX
text_x          dd ?
text_y          dd ?
line_margin     dd ?
BUTTON          BOX 10, 10, 180, 60
initial_text    db 'Choose a feed from the sidebar to view its content.', 0
loading_text    db 'Loading...', 0
endg

uglobal
thread_info     rb 1024
endg
