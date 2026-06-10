; =====================================================
; Database Loader
; =====================================================

include "../../develop/libraries/libs-dev/libio/libio.inc"

; Appends '.db' to the current execution path, opens/creates the database
; file, and either loads it into allocated RAM or writes defaults.
; returned values:
; * [db_desc] = file descriptor
; * [db_buf] = pointer to file buffer
load_db:
        mov     edi, path
        xor     al, al
        mov     ecx, 1024
        repne   scasb
        dec     edi             ; points at \0
        mov     [path_end], edi
        mov     esi, str_db
        movsd
        invoke  file.open, path, O_READ + O_WRITE + O_CREATE
        test    eax, eax
        jz      .db_file_err
        mov     [db_desc], eax
        invoke  file.size, path
        cmp     ebx, -1
        jz      .db_size_err
        cmp     ebx, 0
        jz      .file_write

        mov     [db_buf_len], ebx
        mcall   SF_SYS_MISC, SSF_MEM_ALLOC, [db_buf_len]
        test    eax, eax
        jz      .mem_err
        mov     [db_buf], eax
        invoke  file.read, [db_desc], [db_buf], [db_buf_len]
        jmp     .end

  .file_write:
        invoke  file.write, [db_desc], default_db, [default_db_len]

  .end:
        ret


  .db_file_err:
        mov     eax, msg_db_file_err
        call    notify
        jmp     .end

  .db_size_err:
        mov     eax, msg_db_size_err
        call    notify
        jmp     .end

  .mem_err:
        call    mem_err
        jmp     .end

iglobal
str_db          db '.db', 0
msg_db_file_err db '"FeedFlow: Error in Opening DB File" -E', 0
msg_db_size_err db '"FeedFlow: Error in Accessing the Size of the DB File" -E', 0
db_desc         dd ?
db_buf          dd ?
db_buf_len      dd ?
default_db      db 'Ars Technica|http://feeds.arstechnica.com/arstechnica/index|0\n', 0
default_db_len  dd $ - default_db
endg
