; Application that draws 3 rectangles, sized 1x, 2x and 4x
; of the available space and resize as the window does

; Assembler directives
format binary as ""
use32
org 0

; The header
db 'MENUET01'
dd 1
dd START
dd I_END
dd MEM_END
dd MEM_END
dd 0
dd 0

; Symbolic constants
starting_x_coord = 100
starting_x_size  = 300
starting_y_coord = 100
starting_y_size  = 300

include '../../macros.inc'
include '../../KOSfuncs.inc'

START:
draw:
        mcall   SF_REDRAW, SSF_BEGIN_DRAW

        xor     eax, eax; define and draw the window
        mov     ebx, starting_x_coord * 65536 + starting_x_size
        mov     ecx, starting_y_coord * 65536 + starting_y_size
        mov     edx, 0x73000000
        ; I don't really understand why it's 7 and not C
        mov     edi, title
        mcall

        mcall   SF_THREAD_INFO, info_buf, -1
        window_width  = dword info_buf + 62
        window_height = dword info_buf + 66

        xor     edx, edx
        mov     eax, [window_width]
        mov     ebx, 7
        div     ebx
        mov     ebx, eax
        mov     [w1], ax
        mov     ecx, [window_height]
        mov     edx, 0xFF0000
        mcall   SF_DRAW_RECT

        shl     ebx, 16
        mov      bx, [w1]
        shl      bx, 1
        mov     edx, 0x00FF00
        mcall

        shr     ebx, 15
        add      bx, [w1]
        mov     edx, [window_width]
        sub     edx, ebx
        shl     ebx, 16
        add     ebx, edx
        mov     edx, 0x0000FF
        mcall

        mcall SF_REDRAW, SSF_END_DRAW

event_loop:
        mcall   SF_WAIT_EVENT

        dec     eax
        jz      draw    ; redraw request

        dec     eax
        jz      key     ; key pressed

        dec     eax     ; button pressed
        jnz     event_loop
        mcall   SF_GET_BUTTON
        cmp     ah, 1
        jne     event_loop
        mcall   SF_TERMINATE_PROCESS

key:
        mcall   SF_GET_KEY
        jmp     event_loop


; Data
title:   db 'Proportional Rectangles', 0

I_END:

w1:     rw 1

info_buf: rb 1024

MEM_END:
