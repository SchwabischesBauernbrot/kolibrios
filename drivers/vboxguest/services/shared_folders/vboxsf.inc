; =============================================================================
; Module      : VBox SharedFolder FS Callbacks
; Purpose     : DiskAdd DISKFUNC + FsAdd UserFuncs for VBox Shared Folders FS
; File        : services/shared_folders/vboxsf.inc
;
; Architecture:
;   FsAdd registers FS type "vboxsf" with create_partition callback.
;   DiskAdd creates virtual disk "vbox".
;   Kernel calls create_partition - we set our UserFuncs.
;   ReadFolder serves directory listing via SHFL HGCM.
;
; Access path: /vbox/1/FolderName/path/to/file
;   FolderName = shared folder name from VirtualBox
;   path/to/file = path within shared folder
; =============================================================================

; --- Strings ---
sz_vboxsf_diskname  db 'vbox', 0
sz_vboxsf_fsname    db 'vboxsf', 0

; DISKFUNC table for DiskAdd
align 4
vboxsf_disk_functions:
    dd  vboxsf_disk_functions_end - vboxsf_disk_functions
    dd  vboxsf_disk_close          ; close
    dd  0                           ; closemedia
    dd  vboxsf_querymedia           ; querymedia
    dd  vboxsf_read_sectors         ; read
    dd  vboxsf_write_sectors        ; write
    dd  0                           ; flush
    dd  vboxsf_adjust_cache         ; adjust_cache_size
vboxsf_disk_functions_end:

; UserFuncs table for FsAdd (FS callbacks, dispatch by subfn number)
align 4
vboxsf_user_functions:
    dd  vboxsf_fs_free
    dd  (vboxsf_user_functions_end - vboxsf_user_functions - 8) / 4
    dd  vboxsf_fs_Read              ; subfn 0
    dd  vboxsf_fs_ReadFolder        ; subfn 1
    dd  vboxsf_fs_CreateFile        ; subfn 2
    dd  vboxsf_fs_Write             ; subfn 3
    dd  vboxsf_fs_SetFileEnd        ; subfn 4
    dd  vboxsf_fs_GetFileInfo       ; subfn 5
    dd  0                           ; subfn 6: SetFileInfo
    dd  0                           ; subfn 7: reserved
    dd  vboxsf_fs_Delete            ; subfn 8
    dd  vboxsf_fs_CreateFolder      ; subfn 9
    dd  vboxsf_fs_Rename            ; subfn 10
vboxsf_user_functions_end:

; FS buffers allocated dynamically in shfl_init, pointers in sf_state.fs_*_ptr

; Spinlock for FS operation serialization (HGCM buffers are shared)
align 4
vboxsf_fs_lock      dd 0

; Days in month table (for timestamp conversion)
vboxsf_month_days   db 31,28,31,30,31,30,31,31,30,31,30,31

; vboxsf_lock_fs / vboxsf_unlock_fs - simple spinlock
vboxsf_lock_fs:
    lock bts dword [vboxsf_fs_lock], 0
    jc vboxsf_lock_fs
    ret

vboxsf_unlock_fs:
    mov dword [vboxsf_fs_lock], 0
    ret

; --- DISKFUNC CALLBACKS ---

; vboxsf_querymedia - virtual disk information
proc vboxsf_querymedia stdcall, userdata:dword, info:dword
    mov ecx, [info]
    mov dword [ecx + DISKMEDIAINFO.flags], 0
    mov dword [ecx + DISKMEDIAINFO.sectorsize], 512
    ; Virtual capacity - 1 sector (we don't need real sectors)
    mov dword [ecx + DISKMEDIAINFO.capacity], 1
    mov dword [ecx + DISKMEDIAINFO.capacity + 4], 0
    xor eax, eax
    ret
endp

; vboxsf_read_sectors - read sectors (returns zeros so kernel creates raw partition)
proc vboxsf_read_sectors stdcall uses edi, userdata:dword, buffer:dword, \
                         startsector_lo:dword, startsector_hi:dword, numsectors:dword
    ; Fill buffer with zeros - kernel won't find MBR and will create raw partition
    ; IMPORTANT: numsectors is int* (pointer), not value!
    mov edi, [buffer]
    mov ecx, [numsectors]          ; ecx = pointer to sector count
    mov ecx, [ecx]                 ; ecx = actual sector count
    shl ecx, 7                     ; * 128 = 512/4 dwords per sector
    xor eax, eax
    rep stosd
    xor eax, eax
    ret
endp

; vboxsf_write_sectors - write sectors (not supported)
proc vboxsf_write_sectors stdcall, userdata:dword, buffer:dword, \
                          startsector_lo:dword, startsector_hi:dword, numsectors:dword
    mov eax, -1                     ; error: read-only
    ret
endp

; vboxsf_disk_close - close disk
proc vboxsf_disk_close stdcall, userdata:dword
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] disk_close\n"
    xor eax, eax
    ret
endp

; vboxsf_adjust_cache - cache adjustment (not used)
proc vboxsf_adjust_cache stdcall, userdata:dword, suggested:dword
    xor eax, eax
    ret
endp

; --- FsAdd CREATE_PARTITION CALLBACK ---

; vboxsf_create_partition - check if this is our disk and set UserFuncs
vboxsf_create_partition:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] create_partition CALLED: ebp=0x%x ebx=0x%x\n", ebp, ebx

    ; Check ebp != 0
    test ebp, ebp
    jz .bad_ebp

    ; Check: PARTITION.Disk -> DISK.UserData == vboxsf_data?
    mov eax, [ebp + KPARTITION_OFS_DISK]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] create_partition: PARTITION.Disk=0x%x\n", eax

    test eax, eax
    jz .bad_disk

    mov eax, [eax + KDISK_OFS_USERDATA]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] create_partition: UserData=0x%x (want 0x%x)\n", eax, vboxsf_data

    cmp eax, vboxsf_data
    jne .not_ours

    ; This is our virtual disk - set FS callbacks
    mov dword [ebp + KPARTITION_OFS_FSUSERFUNCTIONS], vboxsf_user_functions
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] create_partition: OUR disk! partition=0x%x\n", ebp
    mov eax, ebp
    ret

.not_ours:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] create_partition: not ours, skip\n"
    xor eax, eax
    ret

.bad_ebp:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] create_partition: ERROR ebp=0!\n"
    xor eax, eax
    ret

.bad_disk:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] create_partition: ERROR Disk ptr=0!\n"
    xor eax, eax
    ret

; --- FS USERFUNCS CALLBACKS ---

; vboxsf_fs_free - cleanup callback (UserFuncs[0])
vboxsf_fs_free:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] fs_free called\n"
    ret

; Guard: if HGCM disconnected - return ERROR_DEVICE (safety net)
; Called BEFORE register push, so just ret.
vboxsf_not_connected:
    DEBUGF 2, "[VBoxGuest] [SF] FS callback: HGCM not connected!\n"
    mov eax, ERROR_DEVICE
    xor ebx, ebx
    ret

; vboxsf_fs_ReadFolder - directory listing (subfn 1)
vboxsf_fs_ReadFolder:
    cmp dword [sf_state.connected], 0
    je vboxsf_not_connected
    push ebp edi esi

    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] ReadFolder: path='%s'\n", esi

    ; ebx = params ptr (save in edx for safety)
    mov edx, ebx

    ; Determine path type
    cmp byte [esi], 0
    je .rf_root
    cmp byte [esi], '/'
    jne .rf_subdir
    cmp byte [esi + 1], 0
    je .rf_root

    ; Skip leading '/'
    inc esi

.rf_subdir:
    ; --- Subdirectory listing via SHFL ---
    ; Find shared folder name (first path component)
    mov edi, esi
    xor ecx, ecx
.rf_find_slash:
    cmp byte [edi + ecx], '/'
    je .rf_has_subpath
    cmp byte [edi + ecx], 0
    je .rf_folder_root
    inc ecx
    cmp ecx, 256
    jb .rf_find_slash
    jmp .rf_error_notfound

.rf_folder_root:
    ; Path = "FolderName" (shared folder root)
    stdcall vboxsf_find_folder_by_name, esi, ecx
    test eax, eax
    jz .rf_error_notfound

    ; eax = SF_FOLDER*, list "/"
    push dword [edx + 16]          ; buffer
    push dword [edx + 12]          ; count
    push dword [edx + 4]           ; start
    push 0                          ; subpath = NULL (root)
    push dword [eax + SF_FOLDER.root_handle]
    call vboxsf_do_list
    jmp .rf_done

.rf_has_subpath:
    ; Path = "FolderName/sub/path"
    push ecx                        ; save name_len
    stdcall vboxsf_find_folder_by_name, esi, ecx
    pop ecx
    test eax, eax
    jz .rf_error_notfound

    lea esi, [esi + ecx + 1]       ; subpath after '/'
    push dword [edx + 16]          ; buffer
    push dword [edx + 12]          ; count
    push dword [edx + 4]           ; start
    push esi                        ; subpath
    push dword [eax + SF_FOLDER.root_handle]
    call vboxsf_do_list
    jmp .rf_done

.rf_root:
    ; --- Root listing: shared folders list ---
    stdcall vboxsf_list_root_folders, [edx + 4], [edx + 12], [edx + 16]
    ; eax = error, ebx = count
    jmp .rf_done

.rf_error_notfound:
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx

.rf_done:
    ; eax = error code, ebx = count (set by called functions)
    pop esi edi ebp
    ret

; vboxsf_list_root_folders - list shared folders as directories
proc vboxsf_list_root_folders stdcall uses ecx edx esi edi, \
        start:dword, count:dword, buffer:dword
locals
    written     dd ?
endl
    mov dword [written], 0

    mov edi, [buffer]

    ; Header (32 bytes)
    mov dword [edi + BDFE_HEADER.version], 1
    mov dword [edi + BDFE_HEADER.entries_placed], 0    ; update later
    mov eax, [vboxsf_data.count]
    mov dword [edi + BDFE_HEADER.total_entries], eax
    ; Reserved 20 bytes
    xor eax, eax
    mov dword [edi + BDFE_HEADER.reserved + 0], eax
    mov dword [edi + BDFE_HEADER.reserved + 4], eax
    mov dword [edi + BDFE_HEADER.reserved + 8], eax
    mov dword [edi + BDFE_HEADER.reserved + 12], eax
    mov dword [edi + BDFE_HEADER.reserved + 16], eax
    add edi, BDFE_HEADER_SIZE

    mov ecx, [count]
    test ecx, ecx
    jz .done

    mov esi, [start]

.next:
    cmp esi, [vboxsf_data.count]
    jae .done
    test ecx, ecx
    jz .done

    ; Get SF_FOLDER*
    mov eax, [vboxsf_data.folders + esi*4]
    test eax, eax
    jz .skip

    ; --- Fill BDFE entry (304 bytes) ---
    ; Attributes = FA_FOLDER (0x10)
    mov dword [edi + BDFE_OFS_ATTR], FA_FOLDER
    ; Encoding = CP866 (0)
    mov dword [edi + BDFE_OFS_ENCODING], 0
    ; Timestamps = 0 (virtual folders, date unknown)
    push edi
    add edi, BDFE_OFS_CTIME
    xor eax, eax
    stosd
    stosd
    stosd
    stosd
    stosd
    stosd
    stosd
    stosd
    pop edi

    ; Name: convert UTF-8 -> CP866
    push ecx esi
    mov esi, [vboxsf_data.folders + esi*4]
    lea esi, [esi + SF_FOLDER.name]
    ; Determine UTF-8 name length
    xor ecx, ecx
.namelen:
    cmp byte [esi + ecx], 0
    je .namelen_done
    inc ecx
    cmp ecx, 255
    jb .namelen
.namelen_done:
    lea eax, [edi + BDFE_OFS_NAME]
    stdcall sf_utf8_to_cp866, esi, eax, ecx
    pop esi ecx

    add edi, BDFE_SIZE
    inc dword [written]
    dec ecx

.skip:
    inc esi
    jmp .next

.done:
    ; Update entry count in header
    mov eax, [buffer]
    mov edx, [written]
    mov [eax + BDFE_HEADER.entries_placed], edx

    mov ebx, edx                            ; return count in ebx
    xor eax, eax                            ; ERROR_SUCCESS
    ret
endp

; vboxsf_do_list - directory listing via SHFL HGCM
proc vboxsf_do_list stdcall uses ecx edx esi edi, \
        root:dword, subpath:dword, start:dword, count:dword, buffer:dword
locals
    dir_handle_lo   dd ?
    dir_handle_hi   dd ?
    list_bytes      dd ?
    list_files      dd ?
    cur_index       dd ?
    written         dd ?
    resume_pt       dd ?
endl

    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] do_list: root=%d subpath=0x%x start=%d count=%d\n", \
        [root], [subpath], [start], [count]

    call vboxsf_lock_fs

    mov dword [cur_index], 0
    mov dword [written], 0
    mov dword [resume_pt], 0

    ; --- Fill buffer header ---
    mov edi, [buffer]
    mov dword [edi + BDFE_HEADER.version], 1
    mov dword [edi + BDFE_HEADER.entries_placed], 0
    mov dword [edi + BDFE_HEADER.total_entries], 0    ; update later
    xor eax, eax
    mov dword [edi + BDFE_HEADER.reserved + 0], eax
    mov dword [edi + BDFE_HEADER.reserved + 4], eax
    mov dword [edi + BDFE_HEADER.reserved + 8], eax
    mov dword [edi + BDFE_HEADER.reserved + 12], eax
    mov dword [edi + BDFE_HEADER.reserved + 16], eax

    ; --- Build SHFLSTRING for path ---
    cmp dword [subpath], 0
    je .build_root_path

    ; Path = "/" + subpath
    mov edi, [sf_state.fs_pathbuf_ptr]
    mov word [edi + 0], 0                   ; u16Size (fill later)
    mov word [edi + 2], 0                   ; u16Length (fill later)
    lea edi, [edi + 4]
    mov byte [edi], '/'
    inc edi

    ; Copy subpath (ASCII portion of CP866 == UTF-8 for ASCII)
    mov esi, [subpath]
    xor ecx, ecx
.copy_subpath:
    lodsb
    cmp al, 0
    je .subpath_done
    stosb
    inc ecx
    cmp ecx, 1000
    jb .copy_subpath
.subpath_done:
    mov byte [edi], 0
    inc ecx                                 ; +1 for '/'
    mov edx, [sf_state.fs_pathbuf_ptr]
    mov word [edx + 2], cx                  ; u16Length
    inc ecx                                 ; +1 for null
    mov word [edx + 0], cx                  ; u16Size
    jmp .open_dir

.build_root_path:
    ; Path = "/"
    mov edx, [sf_state.fs_pathbuf_ptr]
    mov word [edx + 0], 2                   ; u16Size
    mov word [edx + 2], 1                   ; u16Length
    mov byte [edx + 4], '/'
    mov byte [edx + 5], 0

.open_dir:
    ; --- SHFL_FN_CREATE - open directory ---
    mov edi, [sf_state.fs_cparms_ptr]
    xor eax, eax
    mov ecx, 128/4
    rep stosd
    ; SHFL_CF_DIRECTORY | SHFL_CF_ACT_FAIL_IF_NEW | SHFL_CF_ACCESS_READ
    mov ecx, [sf_state.fs_cparms_ptr]
    mov dword [ecx + 12], 0x00001104

    ; Build HGCM CREATE packet
    mov edi, [sf_state.fs_packet_ptr]
    xor eax, eax
    mov ecx, 512/4
    rep stosd

    mov edi, [sf_state.fs_packet_ptr]
    mov dword [edi + 0], 112
    mov dword [edi + 4], 0x00010001
    mov dword [edi + 8], 62
    mov dword [edi + 12], 0xFFFFFFFF
    mov dword [edi + 16], 0
    mov dword [edi + 20], 0x00000081
    mov dword [edi + 24], 0
    mov dword [edi + 28], 0
    mov eax, [sf_state.client_id]
    mov dword [edi + 32], eax
    mov dword [edi + 36], SHFL_FN_CREATE
    mov dword [edi + 40], 3

    ; parm[0]: root
    mov dword [edi + 44], 1
    mov eax, [root]
    mov dword [edi + 48], eax
    mov dword [edi + 52], 0

    ; parm[1]: path (PageList)
    mov dword [edi + 56], 10
    mov edx, [sf_state.fs_pathbuf_ptr]
    movzx eax, word [edx + 0]
    add eax, 4                              ; + SHFLSTRING header
    mov dword [edi + 60], eax
    mov dword [edi + 64], 80

    ; parm[2]: createparms (PageList)
    mov dword [edi + 68], 10
    mov dword [edi + 72], 108
    mov dword [edi + 76], 96

    ; PLI for path @ +80
    push edi
    mov eax, [sf_state.fs_pathbuf_ptr]
    and eax, PAGE_BASE_MASK
    invoke GetPhysAddr
    mov ebx, eax
    pop edi
    mov dword [edi + 80], 3
    mov eax, [sf_state.fs_pathbuf_ptr]
    and eax, PAGE_OFFSET_MASK
    mov word [edi + 84], ax
    mov word [edi + 86], 1
    mov dword [edi + 88], ebx
    mov dword [edi + 92], 0

    ; PLI for cparms @ +96
    push edi
    mov eax, [sf_state.fs_cparms_ptr]
    and eax, PAGE_BASE_MASK
    invoke GetPhysAddr
    mov ebx, eax
    pop edi
    mov dword [edi + 96], 3
    mov eax, [sf_state.fs_cparms_ptr]
    and eax, PAGE_OFFSET_MASK
    mov word [edi + 100], ax
    mov word [edi + 102], 1
    mov dword [edi + 104], ebx
    mov dword [edi + 108], 0

    stdcall hgcm_send_request, edi

    mov eax, dword [edi +28]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] do_list: CREATE result=%d\n", eax
    test eax, eax
    jnz .create_failed

    ; Save dir handle
    mov ecx, [sf_state.fs_cparms_ptr]
    mov eax, dword [ecx + 0]
    mov [dir_handle_lo], eax
    mov eax, dword [ecx + 4]
    mov [dir_handle_hi], eax
    mov ebx, dword [ecx + 8]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] do_list: handle=%d:%d create_result=%d\n", [dir_handle_hi], [dir_handle_lo], ebx

    ; --- SHFL_FN_LIST - build base packet ---
    mov edi, [sf_state.fs_packet_ptr]
    xor eax, eax
    mov ecx, 512/4
    rep stosd

    mov edi, [sf_state.fs_packet_ptr]
    mov dword [edi + 0], 172
    mov dword [edi + 4], 0x00010001
    mov dword [edi + 8], 62
    mov dword [edi + 12], 0xFFFFFFFF
    mov dword [edi + 16], 0
    mov dword [edi + 20], 0x00000081
    mov dword [edi + 24], 0
    mov dword [edi + 28], 0
    mov eax, [sf_state.client_id]
    mov dword [edi + 32], eax
    mov dword [edi + 36], SHFL_FN_LIST
    mov dword [edi + 40], 8

    ; parm[0]: root
    mov dword [edi + 44], 1
    mov eax, [root]
    mov dword [edi + 48], eax
    mov dword [edi + 52], 0

    ; parm[1]: handle (64bit)
    mov dword [edi + 56], 2
    mov eax, [dir_handle_lo]
    mov dword [edi + 60], eax
    mov eax, [dir_handle_hi]
    mov dword [edi + 64], eax

    ; parm[2]: flags = 0
    mov dword [edi + 68], 1
    mov dword [edi + 72], 0
    mov dword [edi + 76], 0

    ; parm[3]: cb = 4096
    mov dword [edi + 80], 1
    mov dword [edi + 84], 4096
    mov dword [edi + 88], 0

    ; parm[4]: filter (empty)
    mov dword [edi + 92], 10
    mov dword [edi + 96], 0
    mov dword [edi + 100], 140

    ; parm[5]: buffer OUT
    mov dword [edi + 104], 10
    mov dword [edi + 108], 4096
    mov dword [edi + 112], 156

    ; parm[6]: resumePoint
    mov dword [edi + 116], 1
    mov dword [edi + 120], 0
    mov dword [edi + 124], 0

    ; parm[7]: cFiles
    mov dword [edi + 128], 1
    mov dword [edi + 132], 0
    mov dword [edi + 136], 0

    ; PLI for filter @ +140
    mov dword [edi + 140], 1
    mov word  [edi + 144], 0
    mov word  [edi + 146], 1
    mov dword [edi + 148], 0
    mov dword [edi + 152], 0

    ; PLI for buffer @ +156
    push edi
    mov eax, [sf_state.fs_listbuf_ptr]
    and eax, PAGE_BASE_MASK
    invoke GetPhysAddr
    mov ebx, eax
    pop edi
    mov dword [edi + 156], 2
    mov eax, [sf_state.fs_listbuf_ptr]
    and eax, PAGE_OFFSET_MASK
    mov word  [edi + 160], ax
    mov word  [edi + 162], 1
    mov dword [edi + 164], ebx
    mov dword [edi + 168], 0

    ; --- LIST pagination loop ---
.list_page:
    ; Clear listbuf
    push edi
    mov edi, [sf_state.fs_listbuf_ptr]
    xor eax, eax
    mov ecx, 4096/4
    rep stosd
    pop edi

    ; Update packet
    mov edi, [sf_state.fs_packet_ptr]
    mov dword [edi + 12], 0xFFFFFFFF
    mov dword [edi + 24], 0
    mov dword [edi + 28], 0
    mov dword [edi + 84], 4096
    mov eax, [resume_pt]
    mov dword [edi + 120], eax
    mov dword [edi + 132], 0

    stdcall hgcm_send_request, edi

    ; edi = fs_packet_ptr (preserved by stdcall)
    mov eax, dword [edi + 28]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] do_list: LIST rc=0x%x result=%d cb=%d files=%d\n", \
        [edi + 12], eax, [edi + 84], [edi + 132]

    ; VERR_NO_MORE_FILES = -18 or -201 (VBox 7.x variant)
    cmp eax, -18
    je .list_end
    cmp eax, -201
    je .list_end

    test eax, eax
    js .list_error

    ; Read results (edi still = packet ptr)
    mov eax, dword [edi + 84]
    mov [list_bytes], eax
    mov eax, dword [edi + 132]
    mov [list_files], eax

    test eax, eax
    jz .list_end

    ; --- Parse SHFLDIRINFO entries, convert to BDFE ---
    mov esi, [sf_state.fs_listbuf_ptr]
    xor ecx, ecx                            ; entry index in page

.parse_entry:
    cmp ecx, [list_files]
    jae .page_done

    ; Bounds check
    mov eax, esi
    sub eax, [sf_state.fs_listbuf_ptr]
    cmp eax, [list_bytes]
    jae .page_done

    ; Check: cur_index >= start && written < count?
    mov eax, [cur_index]
    cmp eax, [start]
    jb .skip_entry

    mov eax, [written]
    cmp eax, [count]
    jae .skip_entry                         ; enough entries, but continue counting total

    ; --- Convert SHFLDIRINFO to BDFE ---
    ; Calculate BDFE address in output buffer
    mov edi, [buffer]
    add edi, BDFE_HEADER_SIZE
    mov eax, [written]
    imul eax, BDFE_SIZE
    add edi, eax

    ; Attributes
    mov eax, dword [esi + SHFLDIRINFO_OFS_FMODE]
    test eax, S_IFDIR
    jnz .entry_is_dir
    ; Regular file
    mov dword [edi + BDFE_OFS_ATTR], FA_ARCHIVED
    jmp .entry_attr_done
.entry_is_dir:
    mov dword [edi + BDFE_OFS_ATTR], FA_FOLDER
.entry_attr_done:

    ; Encoding = CP866
    mov dword [edi + BDFE_OFS_ENCODING], 0

    ; Timestamps: BirthTime -> ctime, ModificationTime -> mtime, AccessTime -> atime
    push ecx                                ; save entry loop counter
    push esi                                ; save SHFLDIRINFO ptr
    lea eax, [esi + SHFLOBJINFO_OFS_BTIME_LO]
    lea ecx, [edi + BDFE_OFS_CTIME]
    lea edx, [edi + BDFE_OFS_CDATE]
    stdcall vboxsf_ns_to_bdfe, eax, ecx, edx

    mov esi, [esp]                          ; restore esi without pop
    lea eax, [esi + SHFLOBJINFO_OFS_ATIME_LO]
    lea ecx, [edi + BDFE_OFS_ATIME]
    lea edx, [edi + BDFE_OFS_ADATE]
    stdcall vboxsf_ns_to_bdfe, eax, ecx, edx

    pop esi
    lea eax, [esi + SHFLOBJINFO_OFS_MTIME_LO]
    lea ecx, [edi + BDFE_OFS_MTIME]
    lea edx, [edi + BDFE_OFS_MDATE]
    stdcall vboxsf_ns_to_bdfe, eax, ecx, edx
    pop ecx                                 ; restore entry loop counter

    ; File size
    mov eax, dword [esi + SHFLDIRINFO_OFS_SIZE_LO]
    mov [edi + BDFE_OFS_SIZE_LO], eax
    mov eax, dword [esi + SHFLDIRINFO_OFS_SIZE_HI]
    mov [edi + BDFE_OFS_SIZE_HI], eax

    ; Name: UTF-8 -> CP866
    push ecx esi
    movzx ecx, word [esi + SHFLDIRINFO_OFS_NAME_LENGTH]
    lea esi, [esi + SHFLDIRINFO_OFS_NAME_STRING]
    lea eax, [edi + BDFE_OFS_NAME]
    stdcall sf_utf8_to_cp866, esi, eax, ecx
    pop esi ecx

    inc dword [written]

.skip_entry:
    inc dword [cur_index]

    ; Move to next entry
    movzx eax, word [esi + SHFLDIRINFO_OFS_NAME_SIZE]
    add eax, SHFLDIRINFO_OFS_NAME_STRING
    add esi, eax

    inc ecx
    jmp .parse_entry

.page_done:
    ; Reload packet ptr (edi was used for BDFE output in parse loop)
    mov edi, [sf_state.fs_packet_ptr]

    ; Update resume point
    mov eax, dword [edi + 120]
    mov [resume_pt], eax

    ; Always continue pagination for total_entries count
    ; (file manager probes with count=0 to get total)
    mov eax, dword [edi + 28]
    test eax, eax
    jg .list_page                           ; VINF_BUFFER_OVERFLOW -> more available

    mov eax, [list_files]
    test eax, eax
    jnz .list_page                          ; files exist -> continue

.list_end:
    ; Update header
    mov edi, [buffer]
    mov eax, [written]
    mov [edi + BDFE_HEADER.entries_placed], eax
    mov eax, [cur_index]
    mov [edi + BDFE_HEADER.total_entries], eax

    ; Close directory
    stdcall vboxsf_close_handle, [root], [dir_handle_lo], [dir_handle_hi]

    call vboxsf_unlock_fs

    mov ebx, [written]
    xor eax, eax
    ret

.create_failed:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] do_list: CREATE failed, result=%d\n", eax
    call vboxsf_unlock_fs
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx
    ret

.list_error:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] do_list: LIST failed, result=%d\n", eax
    stdcall vboxsf_close_handle, [root], [dir_handle_lo], [dir_handle_hi]
    call vboxsf_unlock_fs
    mov eax, ERROR_DEVICE
    xor ebx, ebx
    ret
endp

; vboxsf_fs_Read - read file (subfn 0)
vboxsf_fs_Read:
    cmp dword [sf_state.connected], 0
    je vboxsf_not_connected
    push ebp edi esi

    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Read: path='%s'\n", esi

    mov edx, ebx

    cmp byte [esi], '/'
    jne .rd_parse
    inc esi
.rd_parse:
    cmp byte [esi], 0
    je .rd_error_notfound

    mov edi, esi
    xor ecx, ecx
.rd_find_slash:
    cmp byte [edi + ecx], '/'
    je .rd_has_subpath
    cmp byte [edi + ecx], 0
    je .rd_folder_only
    inc ecx
    cmp ecx, 256
    jb .rd_find_slash
    jmp .rd_error_notfound

.rd_folder_only:
    ; Can't read a folder as a file
    mov eax, ERROR_ACCESS_DENIED
    xor ebx, ebx
    jmp .rd_done

.rd_has_subpath:
    push ecx
    stdcall vboxsf_find_folder_by_name, esi, ecx
    pop ecx
    test eax, eax
    jz .rd_error_notfound

    lea esi, [esi + ecx + 1]
    push dword [edx + 16]          ; user_buffer
    push dword [edx + 12]          ; req_size
    push dword [edx + 8]           ; offset_hi
    push dword [edx + 4]           ; offset_lo
    push esi                        ; subpath
    push dword [eax + SF_FOLDER.root_handle]
    call vboxsf_do_read
    jmp .rd_done

.rd_error_notfound:
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx

.rd_done:
    pop esi edi ebp
    ret

; vboxsf_fs_GetFileInfo - get file information (subfn 5)
vboxsf_fs_GetFileInfo:
    cmp dword [sf_state.connected], 0
    je vboxsf_not_connected
    push ebp edi esi

    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] GetFileInfo: path='%s'\n", esi

    mov edx, ebx

    cmp byte [esi], '/'
    jne .gfi_parse
    inc esi
.gfi_parse:
    cmp byte [esi], 0
    je .gfi_volume

    mov edi, esi
    xor ecx, ecx
.gfi_find_slash:
    cmp byte [edi + ecx], '/'
    je .gfi_has_subpath
    cmp byte [edi + ecx], 0
    je .gfi_folder_only
    inc ecx
    cmp ecx, 256
    jb .gfi_find_slash
    jmp .gfi_error_notfound

.gfi_folder_only:
    ; GetFileInfo on folder root -> LOOKUP "/"
    stdcall vboxsf_find_folder_by_name, esi, ecx
    test eax, eax
    jz .gfi_error_notfound
    push dword [edx + 16]
    push 0
    push dword [eax + SF_FOLDER.root_handle]
    call vboxsf_do_getfileinfo
    jmp .gfi_done

.gfi_has_subpath:
    push ecx
    stdcall vboxsf_find_folder_by_name, esi, ecx
    pop ecx
    test eax, eax
    jz .gfi_error_notfound
    lea esi, [esi + ecx + 1]
    push dword [edx + 16]
    push esi
    push dword [eax + SF_FOLDER.root_handle]
    call vboxsf_do_getfileinfo
    jmp .gfi_done

.gfi_volume:
    ; Empty path = partition root, no file
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx
    jmp .gfi_done

.gfi_error_notfound:
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx

.gfi_done:
    pop esi edi ebp
    ret

; vboxsf_fs_CreateFile - create/overwrite file (subfn 2)
vboxsf_fs_CreateFile:
    cmp dword [sf_state.connected], 0
    je vboxsf_not_connected
    push ebp edi esi

    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] CreateFile: path='%s'\n", esi

    mov edx, ebx

    cmp byte [esi], '/'
    jne .cf_parse
    inc esi
.cf_parse:
    cmp byte [esi], 0
    je .cf_error_notfound

    mov edi, esi
    xor ecx, ecx
.cf_find_slash:
    cmp byte [edi + ecx], '/'
    je .cf_has_subpath
    cmp byte [edi + ecx], 0
    je .cf_error_notfound           ; Cannot create file at root level
    inc ecx
    cmp ecx, 256
    jb .cf_find_slash
    jmp .cf_error_notfound

.cf_has_subpath:
    push ecx
    stdcall vboxsf_find_folder_by_name, esi, ecx
    pop ecx
    test eax, eax
    jz .cf_error_notfound

    lea esi, [esi + ecx + 1]
    ; CreateFile: CREATE_IF_NEW | REPLACE_IF_EXISTS | ACCESS_READWRITE
    push dword [edx + 16]          ; user_buffer
    push dword [edx + 12]          ; req_size
    push 0                          ; offset_hi = 0
    push 0                          ; offset_lo = 0
    push SHFL_CF_ACT_REPLACE_IF_EXISTS or SHFL_CF_ACCESS_READWRITE
    push esi                        ; subpath
    push dword [eax + SF_FOLDER.root_handle]
    call vboxsf_do_write_common
    jmp .cf_done

.cf_error_notfound:
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx

.cf_done:
    pop esi edi ebp
    ret

; vboxsf_fs_Write - write to file (subfn 3)
vboxsf_fs_Write:
    cmp dword [sf_state.connected], 0
    je vboxsf_not_connected
    push ebp edi esi

    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Write: path='%s'\n", esi

    mov edx, ebx

    cmp byte [esi], '/'
    jne .wr_parse
    inc esi
.wr_parse:
    cmp byte [esi], 0
    je .wr_error_notfound

    mov edi, esi
    xor ecx, ecx
.wr_find_slash:
    cmp byte [edi + ecx], '/'
    je .wr_has_subpath
    cmp byte [edi + ecx], 0
    je .wr_folder_only
    inc ecx
    cmp ecx, 256
    jb .wr_find_slash
    jmp .wr_error_notfound

.wr_folder_only:
    ; Cannot write to folder
    mov eax, ERROR_ACCESS_DENIED
    xor ebx, ebx
    jmp .wr_done

.wr_has_subpath:
    push ecx
    stdcall vboxsf_find_folder_by_name, esi, ecx
    pop ecx
    test eax, eax
    jz .wr_error_notfound

    lea esi, [esi + ecx + 1]
    ; Write: OPEN_IF_EXISTS | FAIL_IF_NEW | ACCESS_READWRITE
    push dword [edx + 16]          ; user_buffer
    push dword [edx + 12]          ; req_size
    push dword [edx + 8]           ; offset_hi
    push dword [edx + 4]           ; offset_lo
    push SHFL_CF_ACT_FAIL_IF_NEW or SHFL_CF_ACCESS_READWRITE
    push esi                        ; subpath
    push dword [eax + SF_FOLDER.root_handle]
    call vboxsf_do_write_common
    jmp .wr_done

.wr_error_notfound:
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx

.wr_done:
    pop esi edi ebp
    ret

; vboxsf_fs_CreateFolder - create folder (subfn 9)
vboxsf_fs_CreateFolder:
    cmp dword [sf_state.connected], 0
    je vboxsf_not_connected
    push ebp edi esi

    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] CreateFolder: path='%s'\n", esi

    cmp byte [esi], '/'
    jne .mkdir_parse
    inc esi
.mkdir_parse:
    cmp byte [esi], 0
    je .mkdir_error_notfound

    mov edi, esi
    xor ecx, ecx
.mkdir_find_slash:
    cmp byte [edi + ecx], '/'
    je .mkdir_has_subpath
    cmp byte [edi + ecx], 0
    je .mkdir_error_notfound         ; Cannot create folder at root level
    inc ecx
    cmp ecx, 256
    jb .mkdir_find_slash
    jmp .mkdir_error_notfound

.mkdir_has_subpath:
    push ecx
    stdcall vboxsf_find_folder_by_name, esi, ecx
    pop ecx
    test eax, eax
    jz .mkdir_error_notfound

    lea esi, [esi + ecx + 1]
    push esi                        ; subpath
    push dword [eax + SF_FOLDER.root_handle]
    call vboxsf_do_createfolder
    jmp .mkdir_done

.mkdir_error_notfound:
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx

.mkdir_done:
    pop esi edi ebp
    ret

; vboxsf_fs_Delete - delete file/directory (subfn 8)
vboxsf_fs_Delete:
    cmp dword [sf_state.connected], 0
    je vboxsf_not_connected
    push ebp edi esi

    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Delete: path='%s'\n", esi

    cmp byte [esi], '/'
    jne .del_parse
    inc esi
.del_parse:
    cmp byte [esi], 0
    je .del_error_notfound

    mov edi, esi
    xor ecx, ecx
.del_find_slash:
    cmp byte [edi + ecx], '/'
    je .del_has_subpath
    cmp byte [edi + ecx], 0
    je .del_error_notfound           ; Cannot delete shared folder
    inc ecx
    cmp ecx, 256
    jb .del_find_slash
    jmp .del_error_notfound

.del_has_subpath:
    push ecx
    stdcall vboxsf_find_folder_by_name, esi, ecx
    pop ecx
    test eax, eax
    jz .del_error_notfound

    lea esi, [esi + ecx + 1]
    push esi
    push dword [eax + SF_FOLDER.root_handle]
    call vboxsf_do_delete
    jmp .del_done

.del_error_notfound:
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx

.del_done:
    pop esi edi ebp
    ret

; vboxsf_fs_Rename - rename file/directory (subfn 10)
vboxsf_fs_Rename:
    cmp dword [sf_state.connected], 0
    je vboxsf_not_connected
    push ebp edi esi

    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Rename: src='%s'\n", esi

    mov edx, ebx

    ; Skip leading '/' in source
    cmp byte [esi], '/'
    jne .ren_parse_src
    inc esi
.ren_parse_src:
    cmp byte [esi], 0
    je .ren_error_notfound

    ; Find folder name in source
    mov edi, esi
    xor ecx, ecx
.ren_find_slash_src:
    cmp byte [edi + ecx], '/'
    je .ren_has_src_subpath
    cmp byte [edi + ecx], 0
    je .ren_error_notfound
    inc ecx
    cmp ecx, 256
    jb .ren_find_slash_src
    jmp .ren_error_notfound

.ren_has_src_subpath:
    push ecx
    stdcall vboxsf_find_folder_by_name, esi, ecx
    pop ecx
    test eax, eax
    jz .ren_error_notfound

    ; eax = SF_FOLDER*, save it and src subpath
    push eax                        ; [esp+4] = SF_FOLDER*
    lea esi, [esi + ecx + 1]       ; src subpath after "FolderName/"
    push esi                        ; [esp] = src_subpath

    ; --- Parse destination path from [edx+16] ---
    ; Destination may be:
    ;   a) "FolderName/newpath"           (kernel-stripped)
    ;   b) "/vbox/1/FolderName/newpath"   (full absolute path)
    ;   c) "newname"                      (just a name, no slashes)
    ; Strategy: skip components until we find the shared folder name,
    ; then use the rest as dst subpath. If no folder name found, use as-is.
    mov esi, [edx + 16]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Rename: dst='%s'\n", esi

    ; Skip leading '/'
    cmp byte [esi], '/'
    jne .ren_dst_scan
    inc esi

.ren_dst_scan:
    ; Find next '/' or end of string
    mov edi, esi
    xor ecx, ecx
.ren_dst_find_slash:
    cmp byte [edi + ecx], '/'
    je .ren_dst_try_folder
    cmp byte [edi + ecx], 0
    je .ren_dst_no_slash
    inc ecx
    cmp ecx, 512
    jb .ren_dst_find_slash
    jmp .ren_dst_use_asis              ; overflow - use whatever we have

.ren_dst_try_folder:
    ; Component before '/' has length ecx. Check if it's a shared folder name.
    push ecx
    stdcall vboxsf_find_folder_by_name, esi, ecx
    pop ecx
    test eax, eax
    jnz .ren_dst_found_folder

    ; Not a folder name - skip this component ("vbox/", "1/", etc.) and try next
    lea esi, [esi + ecx + 1]
    jmp .ren_dst_scan

.ren_dst_found_folder:
    ; Found the folder name. Subpath is everything after "FolderName/"
    lea edi, [esi + ecx + 1]          ; edi = dst subpath
    jmp .ren_dst_ready

.ren_dst_no_slash:
    ; No more slashes - treat entire remaining string as subpath
    ; (handles case where dest is just "newname")
    mov edi, esi
    jmp .ren_dst_ready

.ren_dst_use_asis:
    mov edi, esi

.ren_dst_ready:
    ; edi = dst subpath
    pop esi                            ; src_subpath
    pop eax                            ; SF_FOLDER*

    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Rename: src_sub='%s' dst_sub='%s'\n", esi, edi

    push edi                           ; dst_subpath
    push esi                           ; src_subpath
    push dword [eax + SF_FOLDER.root_handle]
    call vboxsf_do_rename
    jmp .ren_done

.ren_error_notfound:
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx

.ren_done:
    pop esi edi ebp
    ret

; vboxsf_fs_SetFileEnd - set file size (subfn 4)
vboxsf_fs_SetFileEnd:
    cmp dword [sf_state.connected], 0
    je vboxsf_not_connected
    push ebp edi esi

    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] SetFileEnd: path='%s'\n", esi

    mov edx, ebx

    cmp byte [esi], '/'
    jne .sfe_parse
    inc esi
.sfe_parse:
    cmp byte [esi], 0
    je .sfe_error_notfound

    mov edi, esi
    xor ecx, ecx
.sfe_find_slash:
    cmp byte [edi + ecx], '/'
    je .sfe_has_subpath
    cmp byte [edi + ecx], 0
    je .sfe_error_notfound
    inc ecx
    cmp ecx, 256
    jb .sfe_find_slash
    jmp .sfe_error_notfound

.sfe_has_subpath:
    push ecx
    stdcall vboxsf_find_folder_by_name, esi, ecx
    pop ecx
    test eax, eax
    jz .sfe_error_notfound

    lea esi, [esi + ecx + 1]
    push dword [edx + 8]           ; size_hi
    push dword [edx + 4]           ; size_lo
    push esi                        ; subpath
    push dword [eax + SF_FOLDER.root_handle]
    call vboxsf_do_setfileend
    jmp .sfe_done

.sfe_error_notfound:
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx

.sfe_done:
    pop esi edi ebp
    ret

; vboxsf_do_getfileinfo - SHFL_FN_CREATE with SHFL_CF_LOOKUP to get attributes
proc vboxsf_do_getfileinfo stdcall uses ecx edx esi edi, \
        root:dword, subpath:dword, buffer:dword

    call vboxsf_lock_fs

    ; --- Build SHFLSTRING for path ---
    cmp dword [subpath], 0
    je .gfi_build_root

    mov edi, [sf_state.fs_pathbuf_ptr]
    mov word [edi + 0], 0
    mov word [edi + 2], 0
    lea edi, [edi + 4]
    mov byte [edi], '/'
    inc edi

    mov esi, [subpath]
    xor ecx, ecx
.gfi_copy_sub:
    lodsb
    cmp al, 0
    je .gfi_sub_done
    stosb
    inc ecx
    cmp ecx, 1000
    jb .gfi_copy_sub
.gfi_sub_done:
    mov byte [edi], 0
    inc ecx                                 ; +1 for '/'
    mov edx, [sf_state.fs_pathbuf_ptr]
    mov word [edx + 2], cx
    inc ecx                                 ; +1 for null
    mov word [edx + 0], cx
    jmp .gfi_do_lookup

.gfi_build_root:
    mov edx, [sf_state.fs_pathbuf_ptr]
    mov word [edx + 0], 2
    mov word [edx + 2], 1
    mov byte [edx + 4], '/'
    mov byte [edx + 5], 0

.gfi_do_lookup:
    ; --- Clear createparms ---
    mov edi, [sf_state.fs_cparms_ptr]
    xor eax, eax
    mov ecx, 128/4
    rep stosd

    ; SHFL_CF_LOOKUP = 0x00000001
    mov ecx, [sf_state.fs_cparms_ptr]
    mov dword [ecx + 12], 0x00000001

    ; --- Build HGCM CREATE packet (3 params, 2 PLIs) ---
    mov edi, [sf_state.fs_packet_ptr]
    xor eax, eax
    mov ecx, 512/4
    rep stosd

    mov edi, [sf_state.fs_packet_ptr]
    mov dword [edi + 0], 112
    mov dword [edi + 4], 0x00010001
    mov dword [edi + 8], 62
    mov dword [edi + 12], 0xFFFFFFFF
    mov dword [edi + 16], 0
    mov dword [edi + 20], 0x00000081
    mov dword [edi + 24], 0
    mov dword [edi + 28], 0
    mov eax, [sf_state.client_id]
    mov dword [edi + 32], eax
    mov dword [edi + 36], SHFL_FN_CREATE
    mov dword [edi + 40], 3

    ; parm[0]: root (32bit)
    mov dword [edi + 44], 1
    mov eax, [root]
    mov dword [edi + 48], eax
    mov dword [edi + 52], 0

    ; parm[1]: path (PageList)
    mov dword [edi + 56], 10
    mov edx, [sf_state.fs_pathbuf_ptr]
    movzx eax, word [edx + 0]
    add eax, 4
    mov dword [edi + 60], eax
    mov dword [edi + 64], 80

    ; parm[2]: createparms (PageList)
    mov dword [edi + 68], 10
    mov dword [edi + 72], 108
    mov dword [edi + 76], 96

    ; PLI for path @ +80
    push edi
    mov eax, [sf_state.fs_pathbuf_ptr]
    and eax, PAGE_BASE_MASK
    invoke GetPhysAddr
    mov ebx, eax
    pop edi
    mov dword [edi + 80], 3
    mov eax, [sf_state.fs_pathbuf_ptr]
    and eax, PAGE_OFFSET_MASK
    mov word [edi + 84], ax
    mov word [edi + 86], 1
    mov dword [edi + 88], ebx
    mov dword [edi + 92], 0

    ; PLI for cparms @ +96
    push edi
    mov eax, [sf_state.fs_cparms_ptr]
    and eax, PAGE_BASE_MASK
    invoke GetPhysAddr
    mov ebx, eax
    pop edi
    mov dword [edi + 96], 3
    mov eax, [sf_state.fs_cparms_ptr]
    and eax, PAGE_OFFSET_MASK
    mov word [edi + 100], ax
    mov word [edi + 102], 1
    mov dword [edi + 104], ebx
    mov dword [edi + 108], 0

    stdcall hgcm_send_request, edi

    mov eax, dword [edi +28]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] GetFileInfo: LOOKUP result=%d\n", eax
    test eax, eax
    jnz .gfi_lookup_failed

    ; Check create result (SHFL_FILE_EXISTS = 3)
    mov ecx, [sf_state.fs_cparms_ptr]
    mov eax, dword [ecx + 8]
    cmp eax, 3
    jne .gfi_not_found

    ; --- Fill 40-byte BDFE ---
    mov edi, [buffer]

    ; Attributes (from SHFLFSOBJINFO.fMode at cparms+16+48)
    mov eax, dword [ecx + 16 + SHFLOBJINFO_OFS_FMODE]
    test eax, S_IFDIR
    jnz .gfi_is_dir
    mov dword [edi + BDFE_OFS_ATTR], FA_ARCHIVED
    jmp .gfi_attr_done
.gfi_is_dir:
    mov dword [edi + BDFE_OFS_ATTR], FA_FOLDER
.gfi_attr_done:

    ; Encoding = 0 (CP866)
    mov dword [edi + BDFE_OFS_ENCODING], 0

    ; Timestamps: BirthTime -> ctime, ModificationTime -> mtime, AccessTime -> atime
    ; SHFLFSOBJINFO is at cparms + 16
    mov ecx, [sf_state.fs_cparms_ptr]
    lea eax, [ecx + 16 + SHFLOBJINFO_OFS_BTIME_LO]
    lea ecx, [edi + BDFE_OFS_CTIME]
    lea edx, [edi + BDFE_OFS_CDATE]
    stdcall vboxsf_ns_to_bdfe, eax, ecx, edx

    mov ecx, [sf_state.fs_cparms_ptr]
    lea eax, [ecx + 16 + SHFLOBJINFO_OFS_ATIME_LO]
    lea ecx, [edi + BDFE_OFS_ATIME]
    lea edx, [edi + BDFE_OFS_ADATE]
    stdcall vboxsf_ns_to_bdfe, eax, ecx, edx

    mov ecx, [sf_state.fs_cparms_ptr]
    lea eax, [ecx + 16 + SHFLOBJINFO_OFS_MTIME_LO]
    lea ecx, [edi + BDFE_OFS_MTIME]
    lea edx, [edi + BDFE_OFS_MDATE]
    stdcall vboxsf_ns_to_bdfe, eax, ecx, edx

    ; File size (from SHFLFSOBJINFO at cparms+16)
    mov ecx, [sf_state.fs_cparms_ptr]
    mov eax, dword [ecx + 16 + SHFLOBJINFO_OFS_SIZE_LO]
    mov [edi + BDFE_OFS_SIZE_LO], eax
    mov eax, dword [ecx + 16 + SHFLOBJINFO_OFS_SIZE_HI]
    mov [edi + BDFE_OFS_SIZE_HI], eax

    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] GetFileInfo: OK attr=0x%x size=%d\n", \
        [edi + BDFE_OFS_ATTR], [edi + BDFE_OFS_SIZE_LO]

    call vboxsf_unlock_fs
    xor eax, eax
    xor ebx, ebx
    ret

.gfi_not_found:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] GetFileInfo: not found (create_result=%d)\n", eax
    call vboxsf_unlock_fs
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx
    ret

.gfi_lookup_failed:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] GetFileInfo: LOOKUP failed (%d)\n", eax
    call vboxsf_unlock_fs
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx
    ret
endp

; vboxsf_do_read - read file via SHFL_FN_CREATE + SHFL_FN_READ + CLOSE
proc vboxsf_do_read stdcall uses ecx edx esi edi, \
        root:dword, subpath:dword, offset_lo:dword, offset_hi:dword, \
        req_size:dword, user_buffer:dword
locals
    file_handle_lo  dd ?
    file_handle_hi  dd ?
    total_read      dd ?
    cur_offset_lo   dd ?
    cur_offset_hi   dd ?
    cur_buffer      dd ?
    remaining       dd ?
    chunk_size      dd ?
    num_pages       dd ?
endl

    call vboxsf_lock_fs

    mov dword [total_read], 0
    mov eax, [offset_lo]
    mov [cur_offset_lo], eax
    mov eax, [offset_hi]
    mov [cur_offset_hi], eax
    mov eax, [user_buffer]
    mov [cur_buffer], eax
    mov eax, [req_size]
    mov [remaining], eax

    ; --- Build SHFLSTRING for path ---
    mov edi, [sf_state.fs_pathbuf_ptr]
    mov word [edi + 0], 0
    mov word [edi + 2], 0
    lea edi, [edi + 4]
    mov byte [edi], '/'
    inc edi

    mov esi, [subpath]
    xor ecx, ecx
.rd_copy_sub:
    lodsb
    cmp al, 0
    je .rd_sub_done
    stosb
    inc ecx
    cmp ecx, 1000
    jb .rd_copy_sub
.rd_sub_done:
    mov byte [edi], 0
    inc ecx
    mov edx, [sf_state.fs_pathbuf_ptr]
    mov word [edx + 2], cx
    inc ecx
    mov word [edx + 0], cx

    ; --- SHFL_FN_CREATE - open file for reading ---
    mov edi, [sf_state.fs_cparms_ptr]
    xor eax, eax
    mov ecx, 128/4
    rep stosd

    ; SHFL_CF_ACT_OPEN_IF_EXISTS | SHFL_CF_ACT_FAIL_IF_NEW | SHFL_CF_ACCESS_READ
    mov ecx, [sf_state.fs_cparms_ptr]
    mov dword [ecx + 12], 0x00001100

    mov edi, [sf_state.fs_packet_ptr]
    xor eax, eax
    mov ecx, 512/4
    rep stosd

    mov edi, [sf_state.fs_packet_ptr]
    mov dword [edi + 0], 112
    mov dword [edi + 4], 0x00010001
    mov dword [edi + 8], 62
    mov dword [edi + 12], 0xFFFFFFFF
    mov dword [edi + 16], 0
    mov dword [edi + 20], 0x00000081
    mov dword [edi + 24], 0
    mov dword [edi + 28], 0
    mov eax, [sf_state.client_id]
    mov dword [edi + 32], eax
    mov dword [edi + 36], SHFL_FN_CREATE
    mov dword [edi + 40], 3

    mov dword [edi + 44], 1
    mov eax, [root]
    mov dword [edi + 48], eax
    mov dword [edi + 52], 0

    mov dword [edi + 56], 10
    mov edx, [sf_state.fs_pathbuf_ptr]
    movzx eax, word [edx + 0]
    add eax, 4
    mov dword [edi + 60], eax
    mov dword [edi + 64], 80

    mov dword [edi + 68], 10
    mov dword [edi + 72], 108
    mov dword [edi + 76], 96

    push edi
    mov eax, [sf_state.fs_pathbuf_ptr]
    and eax, PAGE_BASE_MASK
    invoke GetPhysAddr
    mov ebx, eax
    pop edi
    mov dword [edi + 80], 3
    mov eax, [sf_state.fs_pathbuf_ptr]
    and eax, PAGE_OFFSET_MASK
    mov word [edi + 84], ax
    mov word [edi + 86], 1
    mov dword [edi + 88], ebx
    mov dword [edi + 92], 0

    push edi
    mov eax, [sf_state.fs_cparms_ptr]
    and eax, PAGE_BASE_MASK
    invoke GetPhysAddr
    mov ebx, eax
    pop edi
    mov dword [edi + 96], 3
    mov eax, [sf_state.fs_cparms_ptr]
    and eax, PAGE_OFFSET_MASK
    mov word [edi + 100], ax
    mov word [edi + 102], 1
    mov dword [edi + 104], ebx
    mov dword [edi + 108], 0

    stdcall hgcm_send_request, edi

    mov eax, dword [edi +28]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Read: CREATE result=%d\n", eax
    test eax, eax
    jnz .rd_open_failed

    mov ecx, [sf_state.fs_cparms_ptr]
    mov eax, dword [ecx + 0]
    mov [file_handle_lo], eax
    mov eax, dword [ecx + 4]
    mov [file_handle_hi], eax

    ; Check create result (SHFL_FILE_EXISTS = 3)
    mov eax, dword [ecx + 8]
    cmp eax, 3
    jne .rd_open_not_found

    ; --- Read loop: 64KB chunks via bounce buffer (vboxsf_fs_iobuf) ---
.rd_read_loop:
    cmp dword [remaining], 0
    je .rd_read_done

    ; chunk = min(65536, remaining)
    mov ecx, [remaining]
    cmp ecx, 65536
    jbe @f
    mov ecx, 65536
@@:
    mov [chunk_size], ecx

    ; num_pages = ceil(chunk_size / 4096) - iobuf is page-aligned, so no offset
    mov eax, ecx
    add eax, 0xFFF
    shr eax, 12
    mov [num_pages], eax

    ; Clear packet area
    mov edi, [sf_state.fs_packet_ptr]
    xor eax, eax
    push ecx
    mov ecx, 512/4
    rep stosd
    pop ecx

    ; Build SHFL_FN_READ packet (5 params, multi-page PLI on iobuf)
    mov edi, [sf_state.fs_packet_ptr]
    ; packet_size = 112 + num_pages * 8
    mov eax, [num_pages]
    shl eax, 3
    add eax, 112
    mov dword [edi + 0], eax                ; packet size (dynamic)
    mov dword [edi + 4], 0x00010001
    mov dword [edi + 8], 62
    mov dword [edi + 12], 0xFFFFFFFF
    mov dword [edi + 16], 0
    mov dword [edi + 20], 0x00000081
    mov dword [edi + 24], 0
    mov dword [edi + 28], 0
    mov eax, [sf_state.client_id]
    mov dword [edi + 32], eax
    mov dword [edi + 36], SHFL_FN_READ
    mov dword [edi + 40], 5

    ; parm[0]: root (32bit)
    mov dword [edi + 44], 1
    mov eax, [root]
    mov dword [edi + 48], eax
    mov dword [edi + 52], 0

    ; parm[1]: handle (64bit)
    mov dword [edi + 56], 2
    mov eax, [file_handle_lo]
    mov dword [edi + 60], eax
    mov eax, [file_handle_hi]
    mov dword [edi + 64], eax

    ; parm[2]: offset (64bit)
    mov dword [edi + 68], 2
    mov eax, [cur_offset_lo]
    mov dword [edi + 72], eax
    mov eax, [cur_offset_hi]
    mov dword [edi + 76], eax

    ; parm[3]: cb (32bit) = chunk size
    mov dword [edi + 80], 1
    mov eax, [chunk_size]
    mov dword [edi + 84], eax
    mov dword [edi + 88], 0

    ; parm[4]: buffer (PageList OUT, into iobuf)
    mov dword [edi + 92], 10
    mov eax, [chunk_size]
    mov dword [edi + 96], eax
    mov dword [edi + 100], 104              ; offset to PLI within packet

    ; PLI header @ +104: iobuf is page-aligned -> offFirstPage = 0
    mov dword [edi + 104], 2                ; flags = OUT (host writes to guest)
    mov word  [edi + 108], 0                ; offFirstPage = 0
    mov eax, [num_pages]
    mov word  [edi + 110], ax               ; cPages

    ; Build PLI page entries from vboxsf_fs_iobuf (kernel memory, always committed)
    mov ecx, [num_pages]
    mov esi, [sf_state.fs_iobuf_ptr]
    lea ebx, [edi + 112]

.rd_build_pli:
    push ebx ecx esi
    mov eax, esi
    invoke GetPhysAddr
    pop esi ecx ebx

    mov [ebx], eax                          ; phys_addr (kernel - always valid)
    mov dword [ebx + 4], 0                  ; pad (upper 32 bits)
    add ebx, 8
    add esi, 0x1000
    dec ecx
    jnz .rd_build_pli

    ; Send HGCM request
    stdcall hgcm_send_request, edi

    ; Check transport error (timeout, bad pointer, etc.)
    test eax, eax
    jnz .rd_transport_error

    ; Check service result
    mov eax, dword [edi +28]
    test eax, eax
    jnz .rd_read_error

    ; Actual bytes read (parm[3].value updated by host)
    mov ecx, dword [edi +84]
    test ecx, ecx
    jz .rd_read_done

    ; Copy iobuf -> user_buffer (ecx = bytes_read)
    push ecx
    mov esi, [sf_state.fs_iobuf_ptr]
    mov edi, [cur_buffer]
    push ecx
    shr ecx, 2
    rep movsd                               ; copy dwords
    pop ecx
    and ecx, 3
    rep movsb                               ; copy remaining bytes
    pop ecx

    ; Update counters
    add [total_read], ecx
    add [cur_buffer], ecx
    add [cur_offset_lo], ecx
    adc dword [cur_offset_hi], 0
    sub [remaining], ecx

    ; Short read = EOF, don't do another round-trip
    cmp ecx, [chunk_size]
    jb .rd_read_done

    jmp .rd_read_loop

.rd_read_done:
    ; Close file
    stdcall vboxsf_close_handle, [root], [file_handle_lo], [file_handle_hi]

    call vboxsf_unlock_fs

    mov ebx, [total_read]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Read: done, %d bytes read\n", ebx

    ; Return ERROR_END_OF_FILE if we read less than requested
    mov ecx, [req_size]
    cmp ebx, ecx
    jae .rd_return_ok
    ; Partial or zero read
    mov eax, ERROR_END_OF_FILE
    ret
.rd_return_ok:
    xor eax, eax
    ret

.rd_open_failed:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Read: CREATE failed (%d)\n", eax
    call vboxsf_unlock_fs
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx
    ret

.rd_open_not_found:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Read: file not found (create_result=%d)\n", eax
    stdcall vboxsf_close_handle, [root], [file_handle_lo], [file_handle_hi]
    call vboxsf_unlock_fs
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx
    ret

.rd_transport_error:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Read: HGCM transport error (eax=0x%x rc=0x%x)\n", eax, [edi +12]
    stdcall vboxsf_close_handle, [root], [file_handle_lo], [file_handle_hi]
    call vboxsf_unlock_fs
    mov eax, ERROR_DEVICE
    mov ebx, [total_read]
    ret

.rd_read_error:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Read: SHFL_READ failed (result=%d rc=0x%x)\n", eax, [edi +12]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Read: offset=%d:%d chunk=%d remaining=%d\n", \
        [cur_offset_hi], [cur_offset_lo], [chunk_size], [remaining]
    stdcall vboxsf_close_handle, [root], [file_handle_lo], [file_handle_hi]
    call vboxsf_unlock_fs
    mov eax, ERROR_DEVICE
    mov ebx, [total_read]
    ret
endp

; vboxsf_do_write_common - write to file via SHFL_FN_CREATE + SHFL_FN_WRITE
proc vboxsf_do_write_common stdcall uses ecx edx esi edi, \
        root:dword, subpath:dword, create_flags:dword, \
        offset_lo:dword, offset_hi:dword, req_size:dword, user_buffer:dword
locals
    file_handle_lo  dd ?
    file_handle_hi  dd ?
    total_written   dd ?
    cur_offset_lo   dd ?
    cur_offset_hi   dd ?
    cur_buffer      dd ?
    remaining       dd ?
    chunk_size      dd ?
    num_pages       dd ?
endl

    call vboxsf_lock_fs

    mov dword [total_written], 0
    mov eax, [offset_lo]
    mov [cur_offset_lo], eax
    mov eax, [offset_hi]
    mov [cur_offset_hi], eax
    mov eax, [user_buffer]
    mov [cur_buffer], eax
    mov eax, [req_size]
    mov [remaining], eax

    ; --- Build SHFLSTRING for path ---
    mov edi, [sf_state.fs_pathbuf_ptr]
    mov word [edi + 0], 0
    mov word [edi + 2], 0
    lea edi, [edi + 4]
    mov byte [edi], '/'
    inc edi

    mov esi, [subpath]
    xor ecx, ecx
.wr_copy_sub:
    lodsb
    cmp al, 0
    je .wr_sub_done
    stosb
    inc ecx
    cmp ecx, 1000
    jb .wr_copy_sub
.wr_sub_done:
    mov byte [edi], 0
    inc ecx                                 ; +1 for '/'
    mov edx, [sf_state.fs_pathbuf_ptr]
    mov word [edx + 2], cx                  ; u16Length
    inc ecx                                 ; +1 for null
    mov word [edx + 0], cx                  ; u16Size

    ; --- SHFL_FN_CREATE - open/create file ---
    mov edi, [sf_state.fs_cparms_ptr]
    xor eax, eax
    mov ecx, 128/4
    rep stosd

    mov eax, [create_flags]
    mov ecx, [sf_state.fs_cparms_ptr]
    mov dword [ecx + 12], eax

    ; Build HGCM CREATE packet
    mov edi, [sf_state.fs_packet_ptr]
    xor eax, eax
    mov ecx, 512/4
    rep stosd

    mov edi, [sf_state.fs_packet_ptr]
    mov dword [edi + 0], 112
    mov dword [edi + 4], 0x00010001
    mov dword [edi + 8], 62
    mov dword [edi + 12], 0xFFFFFFFF
    mov dword [edi + 16], 0
    mov dword [edi + 20], 0x00000081
    mov dword [edi + 24], 0
    mov dword [edi + 28], 0
    mov eax, [sf_state.client_id]
    mov dword [edi + 32], eax
    mov dword [edi + 36], SHFL_FN_CREATE
    mov dword [edi + 40], 3

    ; parm[0]: root (32bit)
    mov dword [edi + 44], 1
    mov eax, [root]
    mov dword [edi + 48], eax
    mov dword [edi + 52], 0

    ; parm[1]: path (PageList)
    mov dword [edi + 56], 10
    mov edx, [sf_state.fs_pathbuf_ptr]
    movzx eax, word [edx + 0]
    add eax, 4
    mov dword [edi + 60], eax
    mov dword [edi + 64], 80

    ; parm[2]: createparms (PageList)
    mov dword [edi + 68], 10
    mov dword [edi + 72], 108
    mov dword [edi + 76], 96

    ; PLI for path @ +80
    push edi
    mov eax, [sf_state.fs_pathbuf_ptr]
    and eax, PAGE_BASE_MASK
    invoke GetPhysAddr
    mov ebx, eax
    pop edi
    mov dword [edi + 80], 3
    mov eax, [sf_state.fs_pathbuf_ptr]
    and eax, PAGE_OFFSET_MASK
    mov word [edi + 84], ax
    mov word [edi + 86], 1
    mov dword [edi + 88], ebx
    mov dword [edi + 92], 0

    ; PLI for cparms @ +96
    push edi
    mov eax, [sf_state.fs_cparms_ptr]
    and eax, PAGE_BASE_MASK
    invoke GetPhysAddr
    mov ebx, eax
    pop edi
    mov dword [edi + 96], 3
    mov eax, [sf_state.fs_cparms_ptr]
    and eax, PAGE_OFFSET_MASK
    mov word [edi + 100], ax
    mov word [edi + 102], 1
    mov dword [edi + 104], ebx
    mov dword [edi + 108], 0

    stdcall hgcm_send_request, edi

    mov eax, dword [edi +28]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Write: CREATE result=%d\n", eax
    test eax, eax
    jnz .wr_open_failed

    mov ecx, [sf_state.fs_cparms_ptr]
    mov eax, dword [ecx + 0]
    mov [file_handle_lo], eax
    mov eax, dword [ecx + 4]
    mov [file_handle_hi], eax

    ; Check CREATE result
    mov eax, dword [ecx + 8]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Write: handle=%d:%d create_result=%d\n", \
        [file_handle_hi], [file_handle_lo], eax
    cmp eax, SHFL_FILE_EXISTS
    je .wr_file_ok
    cmp eax, SHFL_FILE_CREATED
    je .wr_file_ok
    cmp eax, SHFL_FILE_REPLACED
    je .wr_file_ok
    jmp .wr_open_not_found

.wr_file_ok:
    ; If nothing to write - just close (creating empty file)
    cmp dword [remaining], 0
    je .wr_write_done

    ; --- Write loop: 64KB via bounce buffer (vboxsf_fs_iobuf) ---
.wr_write_loop:
    cmp dword [remaining], 0
    je .wr_write_done

    ; chunk = min(65536, remaining)
    mov ecx, [remaining]
    cmp ecx, 65536
    jbe @f
    mov ecx, 65536
@@:
    mov [chunk_size], ecx

    ; Copy user_buffer -> iobuf (ecx = chunk_size)
    push ecx
    mov esi, [cur_buffer]
    mov edi, [sf_state.fs_iobuf_ptr]
    push ecx
    shr ecx, 2
    rep movsd                               ; copy dwords
    pop ecx
    and ecx, 3
    rep movsb                               ; copy remaining bytes
    pop ecx

    ; num_pages = ceil(chunk_size / 4096) - iobuf is page-aligned
    mov eax, ecx
    add eax, 0xFFF
    shr eax, 12
    mov [num_pages], eax

    ; Clear packet
    mov edi, [sf_state.fs_packet_ptr]
    xor eax, eax
    push ecx
    mov ecx, 512/4
    rep stosd
    pop ecx

    ; Build SHFL_FN_WRITE packet (5 parameters, multi-page PLI for iobuf)
    mov edi, [sf_state.fs_packet_ptr]
    ; packet_size = 112 + num_pages * 8
    mov eax, [num_pages]
    shl eax, 3
    add eax, 112
    mov dword [edi + 0], eax                ; packet size (dynamic)
    mov dword [edi + 4], 0x00010001
    mov dword [edi + 8], 62
    mov dword [edi + 12], 0xFFFFFFFF
    mov dword [edi + 16], 0
    mov dword [edi + 20], 0x00000081
    mov dword [edi + 24], 0
    mov dword [edi + 28], 0
    mov eax, [sf_state.client_id]
    mov dword [edi + 32], eax
    mov dword [edi + 36], SHFL_FN_WRITE
    mov dword [edi + 40], 5

    ; parm[0]: root (32bit)
    mov dword [edi + 44], 1
    mov eax, [root]
    mov dword [edi + 48], eax
    mov dword [edi + 52], 0

    ; parm[1]: handle (64bit)
    mov dword [edi + 56], 2
    mov eax, [file_handle_lo]
    mov dword [edi + 60], eax
    mov eax, [file_handle_hi]
    mov dword [edi + 64], eax

    ; parm[2]: offset (64bit)
    mov dword [edi + 68], 2
    mov eax, [cur_offset_lo]
    mov dword [edi + 72], eax
    mov eax, [cur_offset_hi]
    mov dword [edi + 76], eax

    ; parm[3]: cb (32bit) = chunk size
    mov dword [edi + 80], 1
    mov eax, [chunk_size]
    mov dword [edi + 84], eax
    mov dword [edi + 88], 0

    ; parm[4]: buffer (PageList IN, from iobuf)
    mov dword [edi + 92], 10
    mov eax, [chunk_size]
    mov dword [edi + 96], eax
    mov dword [edi + 100], 104              ; offset to PLI in packet

    ; PLI header @ +104: iobuf page-aligned -> offFirstPage = 0
    mov dword [edi + 104], 1                ; flags = IN (host reads from guest)
    mov word  [edi + 108], 0                ; offFirstPage = 0
    mov eax, [num_pages]
    mov word  [edi + 110], ax               ; cPages

    ; Build PLI entries from vboxsf_fs_iobuf (kernel memory, always committed)
    mov ecx, [num_pages]
    mov esi, [sf_state.fs_iobuf_ptr]
    lea ebx, [edi + 112]

.wr_build_pli:
    push ebx ecx esi
    mov eax, esi
    invoke GetPhysAddr
    pop esi ecx ebx

    mov [ebx], eax                          ; phys_addr (kernel - always valid)
    mov dword [ebx + 4], 0                  ; pad (upper 32 bits)
    add ebx, 8
    add esi, 0x1000
    dec ecx
    jnz .wr_build_pli

    ; Send HGCM request
    stdcall hgcm_send_request, edi

    ; Check transport error
    test eax, eax
    jnz .wr_transport_error

    ; Check service result
    mov eax, dword [edi +28]
    test eax, eax
    jnz .wr_write_error

    ; Actually written bytes (parm[3] updated by host)
    mov ecx, dword [edi +84]
    test ecx, ecx
    jz .wr_write_done

    ; Update counters
    add [total_written], ecx
    add [cur_buffer], ecx
    add [cur_offset_lo], ecx
    adc dword [cur_offset_hi], 0
    sub [remaining], ecx

    ; Short write -> stop
    cmp ecx, [chunk_size]
    jb .wr_write_done

    jmp .wr_write_loop

.wr_write_done:
    ; Close file
    stdcall vboxsf_close_handle, [root], [file_handle_lo], [file_handle_hi]

    call vboxsf_unlock_fs

    mov ebx, [total_written]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Write: done, %d bytes written\n", ebx
    xor eax, eax
    ret

.wr_open_failed:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Write: CREATE failed (%d)\n", eax
    call vboxsf_unlock_fs
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx
    ret

.wr_open_not_found:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Write: file not found/not created (create_result=%d)\n", eax
    stdcall vboxsf_close_handle, [root], [file_handle_lo], [file_handle_hi]
    call vboxsf_unlock_fs
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx
    ret

.wr_transport_error:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Write: HGCM transport error (eax=0x%x rc=0x%x)\n", eax, [edi +12]
    stdcall vboxsf_close_handle, [root], [file_handle_lo], [file_handle_hi]
    call vboxsf_unlock_fs
    mov eax, ERROR_DEVICE
    mov ebx, [total_written]
    ret

.wr_write_error:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Write: SHFL_WRITE failed (result=%d rc=0x%x)\n", eax, [edi +12]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Write: offset=%d:%d chunk=%d remaining=%d\n", \
        [cur_offset_hi], [cur_offset_lo], [chunk_size], [remaining]
    stdcall vboxsf_close_handle, [root], [file_handle_lo], [file_handle_hi]
    call vboxsf_unlock_fs
    mov eax, ERROR_DEVICE
    mov ebx, [total_written]
    ret
endp

; vboxsf_do_createfolder - create folder via SHFL_FN_CREATE + SHFL_CF_DIRECTORY
proc vboxsf_do_createfolder stdcall uses ecx edx esi edi, \
        root:dword, subpath:dword

    call vboxsf_lock_fs

    ; --- Build SHFLSTRING for path ---
    mov edi, [sf_state.fs_pathbuf_ptr]
    mov word [edi + 0], 0
    mov word [edi + 2], 0
    lea edi, [edi + 4]
    mov byte [edi], '/'
    inc edi

    mov esi, [subpath]
    xor ecx, ecx
.mf_copy_sub:
    lodsb
    cmp al, 0
    je .mf_sub_done
    stosb
    inc ecx
    cmp ecx, 1000
    jb .mf_copy_sub
.mf_sub_done:
    mov byte [edi], 0
    inc ecx                                 ; +1 for '/'
    mov edx, [sf_state.fs_pathbuf_ptr]
    mov word [edx + 2], cx                  ; u16Length
    inc ecx                                 ; +1 for null
    mov word [edx + 0], cx                  ; u16Size

    ; --- SHFL_FN_CREATE with DIRECTORY ---
    mov edi, [sf_state.fs_cparms_ptr]
    xor eax, eax
    mov ecx, 128/4
    rep stosd

    ; SHFL_CF_DIRECTORY | SHFL_CF_ACCESS_READ (open if exists, create if new)
    mov ecx, [sf_state.fs_cparms_ptr]
    mov dword [ecx + 12], SHFL_CF_DIRECTORY or SHFL_CF_ACCESS_READ

    ; Build HGCM CREATE packet
    mov edi, [sf_state.fs_packet_ptr]
    xor eax, eax
    mov ecx, 512/4
    rep stosd

    mov edi, [sf_state.fs_packet_ptr]
    mov dword [edi + 0], 112
    mov dword [edi + 4], 0x00010001
    mov dword [edi + 8], 62
    mov dword [edi + 12], 0xFFFFFFFF
    mov dword [edi + 16], 0
    mov dword [edi + 20], 0x00000081
    mov dword [edi + 24], 0
    mov dword [edi + 28], 0
    mov eax, [sf_state.client_id]
    mov dword [edi + 32], eax
    mov dword [edi + 36], SHFL_FN_CREATE
    mov dword [edi + 40], 3

    ; parm[0]: root (32bit)
    mov dword [edi + 44], 1
    mov eax, [root]
    mov dword [edi + 48], eax
    mov dword [edi + 52], 0

    ; parm[1]: path (PageList)
    mov dword [edi + 56], 10
    mov edx, [sf_state.fs_pathbuf_ptr]
    movzx eax, word [edx + 0]
    add eax, 4
    mov dword [edi + 60], eax
    mov dword [edi + 64], 80

    ; parm[2]: createparms (PageList)
    mov dword [edi + 68], 10
    mov dword [edi + 72], 108
    mov dword [edi + 76], 96

    ; PLI for path @ +80
    push edi
    mov eax, [sf_state.fs_pathbuf_ptr]
    and eax, PAGE_BASE_MASK
    invoke GetPhysAddr
    mov ebx, eax
    pop edi
    mov dword [edi + 80], 3
    mov eax, [sf_state.fs_pathbuf_ptr]
    and eax, PAGE_OFFSET_MASK
    mov word [edi + 84], ax
    mov word [edi + 86], 1
    mov dword [edi + 88], ebx
    mov dword [edi + 92], 0

    ; PLI for cparms @ +96
    push edi
    mov eax, [sf_state.fs_cparms_ptr]
    and eax, PAGE_BASE_MASK
    invoke GetPhysAddr
    mov ebx, eax
    pop edi
    mov dword [edi + 96], 3
    mov eax, [sf_state.fs_cparms_ptr]
    and eax, PAGE_OFFSET_MASK
    mov word [edi + 100], ax
    mov word [edi + 102], 1
    mov dword [edi + 104], ebx
    mov dword [edi + 108], 0

    stdcall hgcm_send_request, edi

    mov eax, dword [edi +28]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] CreateFolder: CREATE result=%d\n", eax
    test eax, eax
    jnz .mf_failed

    ; Check result
    mov ecx, [sf_state.fs_cparms_ptr]
    mov eax, dword [ecx + 8]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] CreateFolder: create_result=%d\n", eax
    cmp eax, SHFL_FILE_CREATED
    je .mf_ok
    cmp eax, SHFL_FILE_EXISTS
    je .mf_ok
    jmp .mf_failed_result

.mf_ok:
    ; Close handle (folder created/opened)
    mov ecx, [sf_state.fs_cparms_ptr]
    mov eax, dword [ecx + 0]
    mov ebx, dword [ecx + 4]
    stdcall vboxsf_close_handle, [root], eax, ebx

    call vboxsf_unlock_fs
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] CreateFolder: OK\n"
    xor eax, eax
    xor ebx, ebx
    ret

.mf_failed:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] CreateFolder: CREATE failed (%d)\n", eax
    call vboxsf_unlock_fs
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx
    ret

.mf_failed_result:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] CreateFolder: unexpected result (%d)\n", eax
    call vboxsf_unlock_fs
    mov eax, ERROR_ACCESS_DENIED
    xor ebx, ebx
    ret
endp

; vboxsf_do_delete - delete file/directory via SHFL_FN_REMOVE
proc vboxsf_do_delete stdcall uses ecx edx esi edi, \
        root:dword, subpath:dword

    call vboxsf_lock_fs

    ; --- Build SHFLSTRING for path ---
    mov edi, [sf_state.fs_pathbuf_ptr]
    mov word [edi + 0], 0
    mov word [edi + 2], 0
    lea edi, [edi + 4]
    mov byte [edi], '/'
    inc edi

    mov esi, [subpath]
    xor ecx, ecx
.del_copy_sub:
    lodsb
    cmp al, 0
    je .del_sub_done
    stosb
    inc ecx
    cmp ecx, 1000
    jb .del_copy_sub
.del_sub_done:
    mov byte [edi], 0
    inc ecx                                 ; +1 for '/'
    mov edx, [sf_state.fs_pathbuf_ptr]
    mov word [edx + 2], cx                  ; u16Length
    inc ecx                                 ; +1 for null
    mov word [edx + 0], cx                  ; u16Size

    ; --- Build SHFL_FN_REMOVE packet (3 parameters, 1 PLI) ---
    mov edi, [sf_state.fs_packet_ptr]
    xor eax, eax
    mov ecx, 256/4
    rep stosd

    mov edi, [sf_state.fs_packet_ptr]
    mov dword [edi + 0], 96                 ; 44 + 3*12 + 16 PLI
    mov dword [edi + 4], 0x00010001
    mov dword [edi + 8], 62
    mov dword [edi + 12], 0xFFFFFFFF
    mov dword [edi + 16], 0
    mov dword [edi + 20], 0x00000081
    mov dword [edi + 24], 0
    mov dword [edi + 28], 0
    mov eax, [sf_state.client_id]
    mov dword [edi + 32], eax
    mov dword [edi + 36], SHFL_FN_REMOVE
    mov dword [edi + 40], 3

    ; parm[0]: root (32bit)
    mov dword [edi + 44], 1
    mov eax, [root]
    mov dword [edi + 48], eax
    mov dword [edi + 52], 0

    ; parm[1]: path (PageList)
    mov dword [edi + 56], 10
    mov edx, [sf_state.fs_pathbuf_ptr]
    movzx eax, word [edx + 0]
    add eax, 4
    mov dword [edi + 60], eax
    mov dword [edi + 64], 80                ; offset to PLI

    ; parm[2]: flags (32bit) = SHFL_REMOVE_FILE
    mov dword [edi + 68], 1
    mov dword [edi + 72], SHFL_REMOVE_FILE
    mov dword [edi + 76], 0

    ; PLI for path @ +80
    push edi
    mov eax, [sf_state.fs_pathbuf_ptr]
    and eax, PAGE_BASE_MASK
    invoke GetPhysAddr
    mov ebx, eax
    pop edi
    mov dword [edi + 80], 1                 ; flags = IN (path to host)
    mov eax, [sf_state.fs_pathbuf_ptr]
    and eax, PAGE_OFFSET_MASK
    mov word [edi + 84], ax
    mov word [edi + 86], 1
    mov dword [edi + 88], ebx
    mov dword [edi + 92], 0

    ; Attempt 1: delete as file
    stdcall hgcm_send_request, edi

    mov eax, dword [edi +28]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Delete: REMOVE_FILE result=%d\n", eax
    test eax, eax
    jz .del_ok

    ; Attempt 2: delete as directory
    mov edi, [sf_state.fs_packet_ptr]
    mov dword [edi + 12], 0xFFFFFFFF
    mov dword [edi + 24], 0
    mov dword [edi + 28], 0
    mov dword [edi + 72], SHFL_REMOVE_DIR

    stdcall hgcm_send_request, edi

    mov eax, dword [edi +28]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Delete: REMOVE_DIR result=%d\n", eax
    test eax, eax
    jnz .del_failed

.del_ok:
    call vboxsf_unlock_fs
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Delete: OK\n"
    xor eax, eax
    xor ebx, ebx
    ret

.del_failed:
    call vboxsf_unlock_fs
    mov eax, ERROR_ACCESS_DENIED
    xor ebx, ebx
    ret
endp

; vboxsf_do_rename - rename via SHFL_FN_RENAME
proc vboxsf_do_rename stdcall uses ecx edx esi edi, \
        root:dword, src_subpath:dword, dst_subpath:dword

    call vboxsf_lock_fs

    ; --- Build SHFLSTRING for src in pathbuf ---
    mov edi, [sf_state.fs_pathbuf_ptr]
    mov word [edi + 0], 0
    mov word [edi + 2], 0
    lea edi, [edi + 4]
    mov byte [edi], '/'
    inc edi

    mov esi, [src_subpath]
    xor ecx, ecx
.rn_copy_src:
    lodsb
    cmp al, 0
    je .rn_src_done
    stosb
    inc ecx
    cmp ecx, 1000
    jb .rn_copy_src
.rn_src_done:
    mov byte [edi], 0
    inc ecx
    mov edx, [sf_state.fs_pathbuf_ptr]
    mov word [edx + 2], cx
    inc ecx
    mov word [edx + 0], cx

    ; --- Build SHFLSTRING for dst in pathbuf2 ---
    mov edi, [sf_state.fs_pathbuf2_ptr]
    mov word [edi + 0], 0
    mov word [edi + 2], 0
    lea edi, [edi + 4]
    mov byte [edi], '/'
    inc edi

    mov esi, [dst_subpath]
    xor ecx, ecx
.rn_copy_dst:
    lodsb
    cmp al, 0
    je .rn_dst_done
    stosb
    inc ecx
    cmp ecx, 1000
    jb .rn_copy_dst
.rn_dst_done:
    mov byte [edi], 0
    inc ecx
    mov edx, [sf_state.fs_pathbuf2_ptr]
    mov word [edx + 2], cx
    inc ecx
    mov word [edx + 0], cx

    ; --- Build SHFL_FN_RENAME packet (4 parameters, 2 PLI) ---
    mov edi, [sf_state.fs_packet_ptr]
    xor eax, eax
    mov ecx, 512/4
    rep stosd

    mov edi, [sf_state.fs_packet_ptr]
    mov dword [edi + 0], 124                ; 44 + 4*12 + 2*16
    mov dword [edi + 4], 0x00010001
    mov dword [edi + 8], 62
    mov dword [edi + 12], 0xFFFFFFFF
    mov dword [edi + 16], 0
    mov dword [edi + 20], 0x00000081
    mov dword [edi + 24], 0
    mov dword [edi + 28], 0
    mov eax, [sf_state.client_id]
    mov dword [edi + 32], eax
    mov dword [edi + 36], SHFL_FN_RENAME
    mov dword [edi + 40], 4

    ; parm[0]: root (32bit)
    mov dword [edi + 44], 1
    mov eax, [root]
    mov dword [edi + 48], eax
    mov dword [edi + 52], 0

    ; parm[1]: src path (PageList)
    mov dword [edi + 56], 10
    mov edx, [sf_state.fs_pathbuf_ptr]
    movzx eax, word [edx + 0]
    add eax, 4
    mov dword [edi + 60], eax
    mov dword [edi + 64], 92                ; offset to PLI_src

    ; parm[2]: dst path (PageList)
    mov dword [edi + 68], 10
    mov edx, [sf_state.fs_pathbuf2_ptr]
    movzx eax, word [edx + 0]
    add eax, 4
    mov dword [edi + 72], eax
    mov dword [edi + 76], 108               ; offset to PLI_dst

    ; parm[3]: flags (32bit)
    mov dword [edi + 80], 1
    mov dword [edi + 84], SHFL_RENAME_FILE or SHFL_RENAME_REPLACE_IF_EXISTS
    mov dword [edi + 88], 0

    ; PLI for src path @ +92
    push edi
    mov eax, [sf_state.fs_pathbuf_ptr]
    and eax, PAGE_BASE_MASK
    invoke GetPhysAddr
    mov ebx, eax
    pop edi
    mov dword [edi + 92], 1                 ; flags = IN
    mov eax, [sf_state.fs_pathbuf_ptr]
    and eax, PAGE_OFFSET_MASK
    mov word [edi + 96], ax
    mov word [edi + 98], 1
    mov dword [edi + 100], ebx
    mov dword [edi + 104], 0

    ; PLI for dst path @ +108
    push edi
    mov eax, [sf_state.fs_pathbuf2_ptr]
    and eax, PAGE_BASE_MASK
    invoke GetPhysAddr
    mov ebx, eax
    pop edi
    mov dword [edi + 108], 1                ; flags = IN
    mov eax, [sf_state.fs_pathbuf2_ptr]
    and eax, PAGE_OFFSET_MASK
    mov word [edi + 112], ax
    mov word [edi + 114], 1
    mov dword [edi + 116], ebx
    mov dword [edi + 120], 0

    ; Attempt 1: rename as file
    stdcall hgcm_send_request, edi

    mov eax, dword [edi +28]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Rename: result=%d (as file)\n", eax
    test eax, eax
    jz .rn_ok

    ; Attempt 2: rename as directory
    mov edi, [sf_state.fs_packet_ptr]
    mov dword [edi + 12], 0xFFFFFFFF
    mov dword [edi + 24], 0
    mov dword [edi + 28], 0
    mov dword [edi + 84], SHFL_RENAME_DIR or SHFL_RENAME_REPLACE_IF_EXISTS

    stdcall hgcm_send_request, edi

    mov eax, dword [edi +28]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Rename: result=%d (as dir)\n", eax
    test eax, eax
    jnz .rn_failed

.rn_ok:
    call vboxsf_unlock_fs
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] Rename: OK\n"
    xor eax, eax
    xor ebx, ebx
    ret

.rn_failed:
    call vboxsf_unlock_fs
    mov eax, ERROR_ACCESS_DENIED
    xor ebx, ebx
    ret
endp

; vboxsf_do_setfileend - set file size via SHFL_FN_SET_FILE_SIZE
proc vboxsf_do_setfileend stdcall uses ecx edx esi edi, \
        root:dword, subpath:dword, size_lo:dword, size_hi:dword
locals
    file_handle_lo  dd ?
    file_handle_hi  dd ?
endl

    call vboxsf_lock_fs

    ; --- Build SHFLSTRING for path ---
    mov edi, [sf_state.fs_pathbuf_ptr]
    mov word [edi + 0], 0
    mov word [edi + 2], 0
    lea edi, [edi + 4]
    mov byte [edi], '/'
    inc edi

    mov esi, [subpath]
    xor ecx, ecx
.sfe_copy_sub:
    lodsb
    cmp al, 0
    je .sfe_sub_done
    stosb
    inc ecx
    cmp ecx, 1000
    jb .sfe_copy_sub
.sfe_sub_done:
    mov byte [edi], 0
    inc ecx
    mov edx, [sf_state.fs_pathbuf_ptr]
    mov word [edx + 2], cx
    inc ecx
    mov word [edx + 0], cx

    ; --- SHFL_FN_CREATE - open file for writing ---
    mov edi, [sf_state.fs_cparms_ptr]
    xor eax, eax
    mov ecx, 128/4
    rep stosd

    ; SHFL_CF_ACT_FAIL_IF_NEW | SHFL_CF_ACCESS_READWRITE
    mov ecx, [sf_state.fs_cparms_ptr]
    mov dword [ecx + 12], 0x00003100

    mov edi, [sf_state.fs_packet_ptr]
    xor eax, eax
    mov ecx, 512/4
    rep stosd

    mov edi, [sf_state.fs_packet_ptr]
    mov dword [edi + 0], 112
    mov dword [edi + 4], 0x00010001
    mov dword [edi + 8], 62
    mov dword [edi + 12], 0xFFFFFFFF
    mov dword [edi + 16], 0
    mov dword [edi + 20], 0x00000081
    mov dword [edi + 24], 0
    mov dword [edi + 28], 0
    mov eax, [sf_state.client_id]
    mov dword [edi + 32], eax
    mov dword [edi + 36], SHFL_FN_CREATE
    mov dword [edi + 40], 3

    mov dword [edi + 44], 1
    mov eax, [root]
    mov dword [edi + 48], eax
    mov dword [edi + 52], 0

    mov dword [edi + 56], 10
    mov edx, [sf_state.fs_pathbuf_ptr]
    movzx eax, word [edx + 0]
    add eax, 4
    mov dword [edi + 60], eax
    mov dword [edi + 64], 80

    mov dword [edi + 68], 10
    mov dword [edi + 72], 108
    mov dword [edi + 76], 96

    push edi
    mov eax, [sf_state.fs_pathbuf_ptr]
    and eax, PAGE_BASE_MASK
    invoke GetPhysAddr
    mov ebx, eax
    pop edi
    mov dword [edi + 80], 3
    mov eax, [sf_state.fs_pathbuf_ptr]
    and eax, PAGE_OFFSET_MASK
    mov word [edi + 84], ax
    mov word [edi + 86], 1
    mov dword [edi + 88], ebx
    mov dword [edi + 92], 0

    push edi
    mov eax, [sf_state.fs_cparms_ptr]
    and eax, PAGE_BASE_MASK
    invoke GetPhysAddr
    mov ebx, eax
    pop edi
    mov dword [edi + 96], 3
    mov eax, [sf_state.fs_cparms_ptr]
    and eax, PAGE_OFFSET_MASK
    mov word [edi + 100], ax
    mov word [edi + 102], 1
    mov dword [edi + 104], ebx
    mov dword [edi + 108], 0

    stdcall hgcm_send_request, edi

    mov eax, dword [edi +28]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] SetFileEnd: CREATE result=%d\n", eax
    test eax, eax
    jnz .sfe_open_failed

    mov ecx, [sf_state.fs_cparms_ptr]
    mov eax, dword [ecx + 0]
    mov [file_handle_lo], eax
    mov eax, dword [ecx + 4]
    mov [file_handle_hi], eax

    mov eax, dword [ecx + 8]
    cmp eax, SHFL_FILE_EXISTS
    jne .sfe_not_found

    ; --- SHFL_FN_SET_FILE_SIZE (3 parameters, no PLI) ---
    mov edi, [sf_state.fs_packet_ptr]
    xor eax, eax
    mov ecx, 256/4
    rep stosd

    mov edi, [sf_state.fs_packet_ptr]
    mov dword [edi + 0], 80                 ; 44 + 3*12
    mov dword [edi + 4], 0x00010001
    mov dword [edi + 8], 62
    mov dword [edi + 12], 0xFFFFFFFF
    mov dword [edi + 16], 0
    mov dword [edi + 20], 0x00000081
    mov dword [edi + 24], 0
    mov dword [edi + 28], 0
    mov eax, [sf_state.client_id]
    mov dword [edi + 32], eax
    mov dword [edi + 36], SHFL_FN_SET_FILE_SIZE
    mov dword [edi + 40], 3

    ; parm[0]: root (32bit)
    mov dword [edi + 44], 1
    mov eax, [root]
    mov dword [edi + 48], eax
    mov dword [edi + 52], 0

    ; parm[1]: handle (64bit)
    mov dword [edi + 56], 2
    mov eax, [file_handle_lo]
    mov dword [edi + 60], eax
    mov eax, [file_handle_hi]
    mov dword [edi + 64], eax

    ; parm[2]: newSize (64bit)
    mov dword [edi + 68], 2
    mov eax, [size_lo]
    mov dword [edi + 72], eax
    mov eax, [size_hi]
    mov dword [edi + 76], eax

    stdcall hgcm_send_request, edi

    mov eax, dword [edi +28]
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] SetFileEnd: SET_FILE_SIZE result=%d\n", eax
    push eax                                ; save result

    ; Close file
    stdcall vboxsf_close_handle, [root], [file_handle_lo], [file_handle_hi]

    call vboxsf_unlock_fs

    ; If SET_FILE_SIZE returned error - report it
    pop eax
    test eax, eax
    jnz .sfe_resize_failed

    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] SetFileEnd: OK size=%d:%d\n", [size_hi], [size_lo]
    xor eax, eax
    xor ebx, ebx
    ret

.sfe_resize_failed:
    mov eax, ERROR_DEVICE
    xor ebx, ebx
    ret

.sfe_open_failed:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] SetFileEnd: CREATE failed (%d)\n", eax
    call vboxsf_unlock_fs
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx
    ret

.sfe_not_found:
    DEBUGF __DEBUG_SF__, "[VBoxGuest] [SF] SetFileEnd: file not found (result=%d)\n", eax
    stdcall vboxsf_close_handle, [root], [file_handle_lo], [file_handle_hi]
    call vboxsf_unlock_fs
    mov eax, ERROR_FILE_NOT_FOUND
    xor ebx, ebx
    ret
endp

; --- HELPER FUNCTIONS ---

; vboxsf_find_folder_by_name - find SF_FOLDER by name (CP866/ASCII)
proc vboxsf_find_folder_by_name stdcall uses ebx ecx edx esi edi, \
        name_ptr:dword, name_len:dword
    mov ecx, [vboxsf_data.count]
    test ecx, ecx
    jz .not_found

    xor ebx, ebx

.scan:
    mov eax, [vboxsf_data.folders + ebx*4]
    test eax, eax
    jz .next

    ; Compare name
    lea edi, [eax + SF_FOLDER.name]
    mov esi, [name_ptr]
    mov edx, [name_len]
    push ecx eax

.cmp_loop:
    test edx, edx
    jz .cmp_end_check
    mov cl, [esi]
    cmp cl, [edi]
    jne .cmp_fail
    inc esi
    inc edi
    dec edx
    jmp .cmp_loop

.cmp_end_check:
    ; Check that string in SF_FOLDER also ended
    cmp byte [edi], 0
    jne .cmp_fail
    pop eax ecx
    ret                                     ; eax = SF_FOLDER*

.cmp_fail:
    pop eax ecx

.next:
    inc ebx
    dec ecx
    jnz .scan

.not_found:
    xor eax, eax
    ret
endp

; vboxsf_close_handle - close SHFL handle
proc vboxsf_close_handle stdcall uses ebx ecx edx esi edi, \
        root:dword, handle_lo:dword, handle_hi:dword

    mov edi, [sf_state.fs_packet_ptr]
    xor eax, eax
    mov ecx, 256/4
    rep stosd

    mov edi, [sf_state.fs_packet_ptr]
    mov dword [edi + 0], 68
    mov dword [edi + 4], 0x00010001
    mov dword [edi + 8], 62
    mov dword [edi + 12], 0xFFFFFFFF
    mov dword [edi + 16], 0
    mov dword [edi + 20], 0x00000081
    mov dword [edi + 24], 0
    mov dword [edi + 28], 0
    mov eax, [sf_state.client_id]
    mov dword [edi + 32], eax
    mov dword [edi + 36], SHFL_FN_CLOSE
    mov dword [edi + 40], 2

    ; parm[0]: root
    mov dword [edi + 44], 1
    mov eax, [root]
    mov dword [edi + 48], eax
    mov dword [edi + 52], 0

    ; parm[1]: handle (64bit)
    mov dword [edi + 56], 2
    mov eax, [handle_lo]
    mov dword [edi + 60], eax
    mov eax, [handle_hi]
    mov dword [edi + 64], eax

    stdcall hgcm_send_request, edi

    xor eax, eax
    ret
endp

; vboxsf_is_leap_year - leap year check
vboxsf_is_leap_year:
    push ecx edx
    mov ecx, eax                    ; ecx = year

    ; year % 4
    test ecx, 3
    jnz .nly_365

    ; year % 100
    mov eax, ecx
    xor edx, edx
    push ecx
    mov ecx, 100
    div ecx
    pop ecx
    test edx, edx
    jnz .nly_366                    ; %4==0 && %100!=0 -> leap

    ; year % 400
    mov eax, ecx
    xor edx, edx
    push ecx
    mov ecx, 400
    div ecx
    pop ecx
    test edx, edx
    jnz .nly_365                    ; %100==0 && %400!=0 -> not leap

.nly_366:
    mov eax, 366
    pop edx ecx
    ret
.nly_365:
    mov eax, 365
    pop edx ecx
    ret

; vboxsf_ns_to_bdfe - convert VBox nanoseconds to KolibriOS BDFE time+date
proc vboxsf_ns_to_bdfe stdcall uses ebx ecx edx esi edi, \
        src:dword, dst_time:dword, dst_date:dword
locals
    days        dd ?
    year        dd ?
endl

    ; Read 64-bit nanoseconds
    mov esi, [src]
    mov eax, [esi]                  ; ns_lo
    mov edx, [esi + 4]             ; ns_hi

    ; Check for zero or negative
    test edx, edx
    js .ns_zero
    mov ecx, eax
    or ecx, edx
    jz .ns_zero

    ; Divide ns / 10^9 = unix_seconds
    mov ecx, 1000000000
    div ecx
    ; eax = unix_seconds

    ; Divide by 86400: days and remainder (seconds in day)
    xor edx, edx
    mov ecx, 86400
    div ecx
    mov [days], eax                 ; total days since epoch
    ; edx = seconds within day

    ; Extract hours, minutes, seconds from edx
    mov eax, edx
    xor edx, edx
    mov ecx, 3600
    div ecx
    mov edi, eax                    ; edi = hours
    mov eax, edx
    xor edx, edx
    mov ecx, 60
    div ecx
    ; eax = minutes, edx = seconds

    ; Build time: sec | (min << 8) | (hr << 16)
    mov ecx, eax                    ; ecx = minutes
    shl ecx, 8
    or edx, ecx                     ; edx = sec | (min << 8)
    mov ecx, edi                    ; ecx = hours
    shl ecx, 16
    or edx, ecx                     ; edx = sec | (min << 8) | (hr << 16)
    mov ecx, [dst_time]
    mov [ecx], edx

    ; --- Convert days -> year/month/day ---
    mov dword [year], 1970

.ns_year_loop:
    mov eax, [year]
    call vboxsf_is_leap_year        ; eax = 365 or 366
    cmp [days], eax
    jb .ns_year_done
    sub [days], eax
    inc dword [year]
    jmp .ns_year_loop

.ns_year_done:
    ; days = day of year (0-based)
    mov ebx, 1                      ; ebx = month (1-based)

.ns_month_loop:
    ; Days in current month
    movzx ecx, byte [vboxsf_month_days + ebx - 1]

    ; February in leap year
    cmp ebx, 2
    jne @f
    mov eax, [year]
    call vboxsf_is_leap_year
    cmp eax, 366
    jne @f
    inc ecx                         ; 29 days
@@:
    cmp [days], ecx
    jb .ns_month_done
    sub [days], ecx
    inc ebx
    cmp ebx, 13
    jb .ns_month_loop

.ns_month_done:
    ; day = days + 1 (1-based)
    mov eax, [days]
    inc eax                         ; eax = day

    ; Build date: day | (month << 8) | (year << 16)
    mov ecx, ebx
    shl ecx, 8
    or eax, ecx
    mov ecx, [year]
    shl ecx, 16
    or eax, ecx
    mov ecx, [dst_date]
    mov [ecx], eax

    ret

.ns_zero:
    mov ecx, [dst_time]
    mov dword [ecx], 0
    mov ecx, [dst_date]
    mov dword [ecx], 0
    ret
endp

; get_page_list - Get physical page list for buffer
proc get_page_list stdcall uses ebx ecx edx esi edi, vaddr:dword, size:dword, pages:dword
    mov esi, [vaddr]
    mov edi, [pages]
    xor ebx, ebx                    ; page counter

    ; Calculate first page
    mov edx, esi
    and edx, PAGE_BASE_MASK              ; first page start (virt addr)
    mov ecx, [size]

.next_page:
    ; Get page physical address
    push ecx
    mov eax, edx                     ; eax = page virtual address
    invoke GetPhysAddr
    pop ecx
    test eax, eax
    jz .error

    ; Save physical address (RTGCPHYS64)
    stosd                            ; lower 32 bits
    xor eax, eax
    stosd                            ; upper 32 bits = 0
    inc ebx

    ; Move to next page
    add edx, 0x1000
    sub ecx, 0x1000
    ja .next_page

    mov eax, ebx
    ret

.error:
    xor eax, eax
    ret
endp