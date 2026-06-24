; =====================================================
; .ini Files Loader
; =====================================================

FEEDS_ARRAY_BUF = 4096
FEEDS_STR_BUF = 32768
TITLEMAXLEN = 1024

struct FEED
        title_ptr     dd ?
        title_len     dd ?
        url_ptr       dd ?
ends


; Loads UI user preferences from prefs.ini
load_prefs:
        mov     esi, str_prefs
        call    construct_path

        invoke  ini.get_int, path, str_win, str_win_left, 200
        mov     [WIN.left], eax

        invoke  ini.get_int, path, str_win, str_win_top, 200
        mov     [WIN.top], eax

        invoke  ini.get_int, path, str_win, str_win_width, 500
        mov     [WIN.width], eax

        invoke  ini.get_int, path, str_win, str_win_height, 400
        mov     [WIN.height], eax

        invoke  ini.get_int, path, str_sb, str_sb_sz, 20
        mov     [vscroll.x_size], ax

        invoke  ini.get_int, path, str_sb, str_sb_btn_h, 20
        mov     [vscroll.btn_height], eax

        invoke  ini.get_int, path, str_sb, str_sb_offset, 50
        mov     [vscroll.ar_offset], eax

        invoke  ini.get_int, path, str_txt, str_txt_pad_l, 20
        mov     [text_x], eax

        invoke  ini.get_int, path, str_txt, str_txt_pad_t, 10
        mov     [text_y], eax

        invoke  ini.get_int, path, str_txt, str_line_margin, 5
        mov     [line_margin], eax

        ret


; Allocates initial memory for the FEED struct array and string pool
; and parses 'feeds.ini' to populate the structs via libini.
; returned values:
; * edx = pointer to the FEED array, 0 = error
load_feeds:
        mov     [feed_array_capacity], FEEDS_ARRAY_BUF
        mcall   SF_SYS_MISC, SSF_MEM_ALLOC, FEEDS_ARRAY_BUF
        test    eax, eax
        jz      .mem_err
        mov     [feed_array], eax
        mcall   SF_SYS_MISC, SSF_MEM_ALLOC, FEEDS_STR_BUF
        test    eax, eax
        jz      .mem_err
        mov     [str_pool_ptrs], eax

        mov     esi, str_feeds
        call    construct_path
        invoke  ini.enum_sections, path, build_feed_struct
        mov     edx, [feed_array]
        cmp     [feed_alloc_failed], 1
        je      .feed_alloc_err
        ret

  .mem_err:
        call    mem_err
        xor     eax, eax
        ret

  .feed_alloc_err:
        call    feed_alloc_err
        ret

; Callback for ini.enum_sections that parses a single feed entry and
; populates the FEED struct with the title (section name) and URL.
; Dynamically expands the FEED array and string pool if they fill up.
proc build_feed_struct stdcall uses ebx esi edi, f_name:dword, sec_name:dword

locals
        feed_ptr        dd ?
        title_len       dd ?
endl

        mov     eax, [feed_array_capacity]
        sub     eax, [feed_array_offset]
        cmp     eax, sizeof.FEED
        jge     .title_length
        shl     [feed_array_capacity], 1
        mcall   SF_SYS_MISC, SSF_MEM_REALLOC, [feed_array_capacity], [feed_array]
        test    eax, eax
        jz      .mem_err
        mov     [feed_array], eax

  .title_length:
        mov     esi, [sec_name]
        mov     ecx, TITLEMAXLEN
        call    str_len
        cmp     eax, -1
        jne     @f
        mov     eax, TITLEMAXLEN
  @@:
        mov     edx, [feed_array]
        add     edx, [feed_array_offset]
        mov     [feed_ptr], edx
        mov     [edx + FEED.title_len], eax

        ; title
        inc     eax
        mov     [title_len], eax
        mov     ebx, FEEDS_STR_BUF
        sub     ebx, [str_pool_offset]
        cmp     ebx, eax
        jge     @f
        mcall   SF_SYS_MISC, SSF_MEM_ALLOC, FEEDS_STR_BUF
        test    eax, eax
        jz      .mem_err
        add     [str_pool_ptrs_offset], 4
        mov     ebx, [str_pool_ptrs_offset]
        mov     [str_pool_ptrs + ebx], eax
        mov     [str_pool_offset], 0
  @@:
        mov     ecx, [title_len]
        mov     edi, [str_pool_ptrs_offset]
        mov     edi, [str_pool_ptrs + edi]
        add     edi, [str_pool_offset]
        mov     edx, [feed_ptr]
        mov     [edx + FEED.title_ptr], edi
        call    copy_sz
        mov     ecx, [title_len]
        add     [str_pool_offset], ecx

        ; url
        mov     ebx, FEEDS_STR_BUF
        sub     ebx, [str_pool_offset]
        cmp     ebx, 1024
        jge     @f
        mcall   SF_SYS_MISC, SSF_MEM_ALLOC, FEEDS_STR_BUF
        test    eax, eax
        jz      .mem_err
        add     [str_pool_ptrs_offset], 4
        mov     ebx, [str_pool_ptrs_offset]
        mov     [str_pool_ptrs + ebx], eax
        mov     [str_pool_offset], 0
        mov     ebx, FEEDS_STR_BUF
  @@:
        mov     ecx, [str_pool_ptrs_offset]
        mov     ecx, [str_pool_ptrs + ecx]
        add     ecx, [str_pool_offset]
        mov     edx, [feed_ptr]
        mov     [edx + FEED.url_ptr], ecx
        push    ecx

        invoke  ini.get_str, path, [sec_name], url_str, ecx, ebx, null_term
        mov     edx, [feed_ptr]
        mov     esi, [edx + FEED.url_ptr]
        mov     ecx, ebx
        call    str_len
        pop     ecx
        cmp     eax, -1
        jne     @f
        mov     byte [ecx], 0
        add     [str_pool_offset], 1
        jmp     .inc_feed
  @@:
        inc     eax
        add     [str_pool_offset], eax

  .inc_feed:
        add     [feed_array_offset], sizeof.FEED

        mov     eax, 1
        ret

  .mem_err:
        mov     eax, 0
        mov     [feed_alloc_failed], 1
        ret

endp


; Constructs the file path by searching the last
; '/' and appending the specified string
; parameters:
; * esi = string to append
construct_path:
        mov     edi, path
        xor     al, al
        mov     ecx, PATHMAXLEN
        repne   scasb
        std
        mov     al, '/'
        repne   scasb
        add     edi, 2
        cld
        mov     ecx, PATHMAXLEN
        call    copy_sz
        ret

iglobal
str_prefs               db 'prefs.ini', 0
str_win                 db 'Window', 0
str_sb                  db 'Scrollbar', 0
str_txt                 db 'Text', 0
str_win_left            db 'start_x', 0
str_win_top             db 'start_y', 0
str_win_width           db 'width', 0
str_win_height          db 'height', 0
str_sb_sz               db 'scrollbar_size', 0
str_sb_btn_h            db 'scrollbar_button_height', 0
str_sb_offset           db 'scroll_offset', 0
str_txt_pad_l           db 'text_pad_left', 0
str_txt_pad_t           db 'text_pad_top', 0
str_line_margin         db 'line_margin', 0
str_feeds               db 'feeds.ini', 0
url_str                 db 'url', 0
feed_alloc_failed       db 0
feed_array              dd ?
feed_array_offset       dd 0
feed_array_capacity     dd ?
str_pool_ptrs_offset    dd 0
str_pool_offset         dd 0
null_term           db 0
endg

uglobal
str_pool_ptrs      rd 128
endg
