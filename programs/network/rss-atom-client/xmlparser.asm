use32
org     0

db      'MENUET01'
dd      1
dd      START
dd      I_END
dd      MEM
dd      STACKTOP
dd      0, 0

include "../../macros.inc"
include "../../KOSfuncs.inc"
include "./asm-xml.asm"

;---------------------------------------------------------------------

START:
        mcall   SF_SET_EVENTS_MASK, 5
        mcall   SF_SYS_MISC, SSF_HEAP_INIT

        ; load test.xml
        mcall   SF_FILE, xml_file_info
        cmp     eax, 0
        jne     .xml_error
        mov     ecx, [file_info_buffer + 32]
        mov     [xml_bytes], ecx
        mcall   SF_SYS_MISC, SSF_MEM_ALLOC,
        cmp     eax, 0
        je      .mem_error
        mov     [xml_ptr], eax

        mcall   SF_FILE, xml_file
        cmp     eax, 0
        jne     .xml_error

        ; load schema.xml
        mcall   SF_FILE, xml_schema_info
        cmp     eax, 0
        jne     .schema_error
        mov     ecx, [schema_info_buffer + 32]
        mov     [schema_bytes], ecx
        mcall   SF_SYS_MISC, SSF_MEM_ALLOC,
        cmp     eax, 0
        je      .mem_error
        mov     [schema_ptr], eax
        mcall   SF_FILE, xml_schema
        cmp     eax, 0
        jne     .schema_error
        mov     [status_text], msg_ok

        ; initialize asm-xml
        mov     eax, mem_alloc
        mov     ebx, mem_free
        call    initialize

        ; build custom xml schema
        mov     ebp, class_context
        call    initializeClassParser
        jnz     .parse_error

        mov     ebp, class_context
        mov     esi, [schema_ptr]
        call    classFromString
        jnz     .parse_error
        mov     eax, [class_context + CreateClassContext.rootClass]
        mov     [custom_xml_schema], eax

        ; parse
        mov     ebp, parse_context
        mov     ecx, 4096
        call    initializeParser
        jnz     .parse_error

        mov     edx, [custom_xml_schema]
        mov     esi, [xml_ptr]
        mov     edi, 0
        mov     ebp, parse_context
        call    parse

        jnz     .parse_error
        mov     [status_text], msg_ok

        ; attributes:
        ; * +0: id
        ; * +8: managerId
        ; * +16: firstName
        ; * +24: lastName

        ; climb the parsed tree and extract the text
        mov     eax, [parse_context + ParseContext.root]    ; <employees>
        mov     eax, [eax + Element.firstChild]             ; <employee> 1

        push    16
        call    extract_text
        mov     [emp_1_first], ecx
        mov     [emp_1_first_length], edx
        push    24
        call    extract_text
        mov     [emp_1_last], ecx
        mov     [emp_1_last_length], edx

        mov     eax, [eax + Element.nextSibling]            ; <employee> 2

        push    16
        call    extract_text
        mov     [emp_2_first], ecx
        mov     [emp_2_first_length], edx
        push    24
        call    extract_text
        mov     [emp_2_last], ecx
        mov     [emp_2_last_length], edx

        jmp     event_loop

;---------------------------------------------------------------------

.mem_error:
        mov     [status_text], msg_mem_err
        jmp event_loop

.xml_error:
        mov     [status_text], msg_xml_err
        jmp event_loop

.schema_error:
        mov     [status_text], msg_schema_err
        jmp event_loop

.parse_error:
        mov     [status_text], msg_parse_err
        jmp event_loop

;---------------------------------------------------------------------

; parameters:
; * eax = pointer to the xml tag
; * attribute offset pushed to the stack
; returned values:
; * ecx = pointer to the beginning of the string
; * edx = string length
extract_text:
        push    ebx
        mov     ebx, [esp+8]
        mov     ecx, [eax + Element.sizeof + ebx + Attribute.begin]
        mov     edx, [eax + Element.sizeof + ebx + Attribute.limit]
        sub     edx, ecx
        pop     ebx
        ret     4

;---------------------------------------------------------------------

; parameters:
; * requested size pushed to the stack
; returned values:
; * eax = pointer to the allocated block
; note: follows cdecl because it's what asmXml follows
mem_alloc:
        push    ebx
        mcall   SF_SYS_MISC, SSF_MEM_ALLOC, [esp+8]
        pop     ebx
        ret

; parameters:
; * pointer to the memory block pushed to the stack
; returned values:
;  * eax = 1 - success
;  * eax = 0 - failed
mem_free:
        push    ebx
        mcall   SF_SYS_MISC, SSF_MEM_FREE, [esp+8]
        pop     ebx
        ret

;---------------------------------------------------------------------

event_loop:
        mcall   SF_WAIT_EVENT
        cmp     eax, 1
        je      redraw
        cmp     eax, 3
        je      button
        jmp     event_loop

redraw:
        call    draw_window
        jmp     event_loop

button:
        mcall   SF_GET_BUTTON
        cmp     ah, 1
        jne     event_loop
        mcall   SF_TERMINATE_PROCESS

;---------------------------------------------------------------------

draw_window:
        mcall   SF_REDRAW, SSF_BEGIN_DRAW
        mcall   SF_CREATE_WINDOW, <200, 300>, <200, 400>, 0x34EEEEEE, 0x80000000, window_title
        mcall   SF_DRAW_TEXT, <20, 40>, 0x80000000, [status_text]
        mcall   , <20, 60>, 0x00000000, [emp_1_first], [emp_1_first_length]
        mcall   , <20, 70>, , [emp_1_last], [emp_1_last_length]
        mcall   , <20, 80>, , [emp_2_first], [emp_2_first_length]
        mcall   , <20, 90>, , [emp_2_last], [emp_2_last_length]
        mcall   SF_REDRAW, SSF_END_DRAW
        ret

;---------------------------------------------------------------------

window_title       db 'XML Parser',0
msg_ok             db 'XML Parsed Successfully', 0
msg_mem_err        db 'Error: Memory Allocation Failed', 0
msg_xml_err        db 'Error: Could not load the xml file', 0
msg_schema_err     db 'Error: Could not load the schema file', 0
msg_parse_err      db 'Error: XML Parsing Failed', 0

status_text             dd      0

emp_1_first             dd      0
emp_1_first_length      dd      0
emp_1_last              dd      0
emp_1_last_length       dd      0
emp_2_first             dd      0
emp_2_first_length      dd      0
emp_2_last              dd      0
emp_2_last_length       dd      0

custom_xml_schema       dd      0

        align   4
xml_schema:
        dd      0
        dd      0
        dd      0
schema_bytes:
        dd      0
schema_ptr:
        dd      0
        db      './employees_schema.xml', 0

        align   4
xml_schema_info:
        dd      5
        dd      0
        dd      0
        dd      0
        dd      schema_info_buffer
        db      './employees_schema.xml', 0

        align   4
xml_file:
        dd      0
        dd      0
        dd      0
xml_bytes:
        dd      0
xml_ptr:
        dd      0
        db      './test.xml', 0

        align   4
xml_file_info:
        dd      5
        dd      0
        dd      0
        dd      0
        dd      file_info_buffer
        db      './test.xml', 0


I_END:
        align   4

file_info_buffer:
        rb      40
schema_info_buffer:
        rb      40
parse_context:
        rb      ParseContext.sizeof
class_context:
        rb      CreateClassContext.sizeof

        rb      4096
STACKTOP:
MEM:
