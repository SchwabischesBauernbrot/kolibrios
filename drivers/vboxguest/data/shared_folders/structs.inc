; =============================================================================
; Module      : SharedFolder Structures
; File        : data/shared_folder/structs.inc
; Purpose     : HGCM service "SharedFolderSVC" structures
; =============================================================================

; -----------------------------------------------------------------------------
; SharedFolder driver global state
; -----------------------------------------------------------------------------
struct SF_STATE
    connected           dd ?    ; 1 = HGCM connected to service
    client_id           dd ?    ; HGCM client ID

    ; Dynamically allocated init buffers
    packet_ptr          dd ?    ; sf_packet (KernelAlloc 4096)
    mappings_ptr        dd ?    ; sf_mappings (part of small_bufs)
    namebuf_ptr         dd ?    ; sf_namebuf
    cp866_buf_ptr       dd ?    ; sf_cp866_buf
    listbuf_ptr         dd ?    ; sf_listbuf (KernelAlloc 4096)
    createparms_ptr     dd ?    ; sf_createparms
    dir_path_ptr        dd ?    ; sf_dir_path
    small_bufs_ptr      dd ?    ; single block of small buffers (KernelAlloc 4096)

    ; Dynamically allocated FS buffers
    fs_packet_ptr       dd ?    ; vboxsf_fs_packet (KernelAlloc 4096)
    fs_listbuf_ptr      dd ?    ; vboxsf_fs_listbuf (KernelAlloc 4096)
    fs_iobuf_ptr        dd ?    ; vboxsf_fs_iobuf (KernelAlloc 65536)
    fs_cparms_ptr       dd ?    ; vboxsf_fs_cparms (KernelAlloc 4096)
    fs_pathbuf_ptr      dd ?    ; vboxsf_fs_pathbuf
    fs_pathbuf2_ptr     dd ?    ; vboxsf_fs_pathbuf2
    fs_tmpname_ptr      dd ?    ; vboxsf_fs_tmpname
    fs_small_bufs_ptr   dd ?    ; single block of small FS buffers (KernelAlloc 4096)
ends


; SHFLSTRING - length-prefixed string (UTF-8 or UTF-16)
struct SHFLSTRING
    size                dw ?        ; Buffer size in bytes
    length              dw ?        ; String length in bytes (without null terminator)
    string              rb 0        ; String start (variable size)
ends

; SHFLFSOBJINFO - file/directory information (92 bytes)
; Source: include/iprt/types.h - RTFSOBJINFO
struct SHFLFSOBJINFO
    size_low            dd ?        ; +0:  cbObject low (int64_t)
    size_high           dd ?        ; +4:  cbObject high
    allocated_low       dd ?        ; +8:  cbAllocated low (int64_t)
    allocated_high      dd ?        ; +12: cbAllocated high
    access_time_low     dd ?        ; +16: AccessTime low (RTTIMESPEC, nanoseconds)
    access_time_high    dd ?        ; +20: AccessTime high
    modification_time_low dd ?      ; +24: ModificationTime low
    modification_time_high dd ?     ; +28: ModificationTime high
    change_time_low     dd ?        ; +32: ChangeTime low
    change_time_high    dd ?        ; +36: ChangeTime high
    birth_time_low      dd ?        ; +40: BirthTime low
    birth_time_high     dd ?        ; +44: BirthTime high
    fMode               dd ?        ; +48: RTFMODE (type+permissions: 0x4000=dir, 0x8000=file)
    attr_reserved       rb 40       ; +52: remainder of RTFSOBJATTR (enmAdditional + union)
ends ; = 48 + 4 + 40 = 92 bytes

; SHFLMAPPING - mapping info (for QUERY_MAPPINGS)
struct SHFLMAPPING
    flags               dd ?        ; Flags
    root                dd ?        ; Root handle
    ; Followed by SHFLSTRING with name
ends

; -----------------------------------------------------------------------------
; Information about one shared folder (allocated via KernelAlloc)
; -----------------------------------------------------------------------------
struct SF_FOLDER
    root_handle         dd ?    ; SHFL root handle (from MAP_FOLDER)
    active              dd ?    ; 1 = folder is active and connected
    name                rb 256  ; Mapping name (UTF-8, null-terminated)
ends

; -----------------------------------------------------------------------------
; Data for virtual disk /vbox/
; -----------------------------------------------------------------------------
struct VBOXSF_DISK
    folders             rd SHFL_MAX_FOLDERS ; Pointers to SF_FOLDER
    count               dd ?                ; Folder count
    disk_handle         dd ?                ; Handle from DiskAdd
ends

; =============================================================================
; DISKMEDIAINFO structure for querymedia callback
; =============================================================================
struct DISKMEDIAINFO
    flags       dd ?        ; media flags
    sectorsize  dd ?        ; sector size
    capacity    dq ?        ; capacity in sectors (64-bit)
ends

; =============================================================================
; KolibriOS kernel internal structure offsets
; (needed for create_partition callback)
; =============================================================================
KPARTITION_OFS_DISK             = 16    ; PARTITION.Disk -> DISK*
KPARTITION_OFS_FSUSERFUNCTIONS  = 20    ; PARTITION.FSUserFunctions -> UserFuncs*
KDISK_OFS_USERDATA              = 16    ; DISK.UserData -> void*

; =============================================================================
; BDFE (Block Data File Entry) - KolibriOS directory entry format
; =============================================================================
BDFE_SIZE               = 304   ; Single BDFE entry size (CP866)
BDFE_HEADER_SIZE        = 32    ; ReadFolder response header size

; ReadFolder response header structure
struct BDFE_HEADER
    version             dd ?    ; Format version (1)
    entries_placed      dd ?    ; Number of returned entries
    total_entries       dd ?    ; Total number of entries
    reserved            rd 5    ; Reserved (20 bytes)
ends

; BDFE field offsets
BDFE_OFS_ATTR           = 0     ; dword: attributes
BDFE_OFS_ENCODING       = 4     ; byte:  encoding (0=CP866, 1=UTF-16, 2=UTF-8)
BDFE_OFS_CTIME          = 8     ; dword: creation time
BDFE_OFS_CDATE          = 12    ; dword: creation date
BDFE_OFS_ATIME          = 16    ; dword: access time
BDFE_OFS_ADATE          = 20    ; dword: access date
BDFE_OFS_MTIME          = 24    ; dword: modification time
BDFE_OFS_MDATE          = 28    ; dword: modification date
BDFE_OFS_SIZE_LO        = 32    ; dword: file size (low 32 bits)
BDFE_OFS_SIZE_HI        = 36    ; dword: file size (high 32 bits)
BDFE_OFS_NAME           = 40    ; 264 bytes: file name (null-terminated)

; File attributes
FA_READONLY             = 0x01
FA_HIDDEN               = 0x02
FA_SYSTEM               = 0x04
FA_LABEL                = 0x08
FA_FOLDER               = 0x10
FA_ARCHIVED             = 0x20

; KolibriOS error codes (syscall 70)
ERROR_SUCCESS           = 0
ERROR_DISK_FULL         = 1
ERROR_UNSUPPORTED       = 2
ERROR_UNKNOWN_FS        = 3
ERROR_FILE_NOT_FOUND    = 5
ERROR_END_OF_FILE       = 6
ERROR_MEMORY            = 7
ERROR_ACCESS_DENIED     = 10
ERROR_DEVICE            = 11

; =============================================================================
; Offsets within SHFLFSOBJINFO (92 bytes)
; Used for conversion to BDFE in ReadFolder/GetFileInfo
; =============================================================================
SHFLOBJINFO_OFS_SIZE_LO         = 0     ; int64 cbObject (low)
SHFLOBJINFO_OFS_SIZE_HI         = 4     ; int64 cbObject (high)
SHFLOBJINFO_OFS_ALLOC_LO        = 8     ; int64 cbAllocated (low)
SHFLOBJINFO_OFS_ALLOC_HI        = 12    ; int64 cbAllocated (high)
SHFLOBJINFO_OFS_BTIME_LO        = 16    ; int64 BirthTime (low, nanosec)
SHFLOBJINFO_OFS_BTIME_HI        = 20    ; int64 BirthTime (high)
SHFLOBJINFO_OFS_CTIME_LO        = 24    ; int64 ChangeTime (low)
SHFLOBJINFO_OFS_CTIME_HI        = 28    ; int64 ChangeTime (high)
SHFLOBJINFO_OFS_MTIME_LO        = 32    ; int64 ModificationTime (low)
SHFLOBJINFO_OFS_MTIME_HI        = 36    ; int64 ModificationTime (high)
SHFLOBJINFO_OFS_ATIME_LO        = 40    ; int64 AccessTime (low)
SHFLOBJINFO_OFS_ATIME_HI        = 44    ; int64 AccessTime (high)
SHFLOBJINFO_OFS_FMODE           = 48    ; uint32 Attr (RTFMODE)

; fMode bits (RTFMODE)
S_IFDIR                 = 0x4000
S_IFREG                 = 0x8000

; =============================================================================
; HGCM packets for SharedFolder operations
; =============================================================================

; -----------------------------------------------------------------------------
; SHFL_FN_QUERY_MAPPINGS - Get list of available mappings
; -----------------------------------------------------------------------------
struct SHFL_QUERY_MAPPINGS
    header              HGCM_CALL
    flags               HGCM_PARM   ; IN: flags (usually 0)
    count               HGCM_PARM   ; OUT: number of mappings
    buffer              HGCM_PARM   ; OUT: data buffer (SHFLMAPPING[])
ends

; -----------------------------------------------------------------------------
; SHFL_FN_QUERY_MAP_NAME - Get mapping name by index
; -----------------------------------------------------------------------------
struct SHFL_QUERY_MAP_NAME
    header              HGCM_CALL
    index               HGCM_PARM   ; IN: mapping index (0..count-1)
    name                HGCM_PARM   ; OUT: mapping name (SHFLSTRING)
ends

; -----------------------------------------------------------------------------
; SHFL_FN_MAP_FOLDER - Map folder
; -----------------------------------------------------------------------------
struct SHFL_MAP_FOLDER
    header      HGCM_CALL
    path        HGCM_PARM   ; IN
    root        HGCM_PARM   ; OUT
    delimiter   HGCM_PARM   ; IN
    flags       HGCM_PARM   ; IN
ends

; -----------------------------------------------------------------------------
; SHFL_FN_UNMAP_FOLDER - Unmap folder
; -----------------------------------------------------------------------------
struct SHFL_UNMAP_FOLDER
    header              HGCM_CALL
    root                HGCM_PARM   ; IN: root handle
ends

; -----------------------------------------------------------------------------
; SHFL_FN_CREATE - Open/create file
; -----------------------------------------------------------------------------
struct SHFL_CREATE
    header              HGCM_CALL
    root                HGCM_PARM   ; IN: root handle
    path                HGCM_PARM   ; IN: file path (SHFLSTRING)
    parms               HGCM_PARM   ; IN/OUT: parameters (SHFLCREATEPARMS)
ends

; File creation parameters (108 bytes)
struct SHFLCREATEPARMS
    handle_lo           dd ?        ; +0:  OUT: SHFLHANDLE low (uint64_t)
    handle_hi           dd ?        ; +4:  OUT: SHFLHANDLE high
    result              dd ?        ; +8:  OUT: SHFLCREATERESULT
    flags               dd ?        ; +12: IN:  SHFL_CF_* CreateFlags
    info                rb 92       ; +16: IN/OUT: SHFLFSOBJINFO
ends

; -----------------------------------------------------------------------------
; SHFLDIRINFO - single entry in SHFL_FN_LIST result (variable size)
; Fixed part = 126 bytes:
;   SHFLFSOBJINFO (92) + cucShortName (2) + uszShortName (28) + SHFLSTRING hdr (4)
; Followed by file name bytes (variable length).
; -----------------------------------------------------------------------------
SHFLDIRINFO_FIXED_SIZE = 126

SHFLDIRINFO_OFS_INFO           = 0     ; SHFLFSOBJINFO (92 bytes)
SHFLDIRINFO_OFS_SIZE_LO        = 0     ; cbObject low
SHFLDIRINFO_OFS_SIZE_HI        = 4     ; cbObject high
SHFLDIRINFO_OFS_FMODE          = 48    ; fMode (RTFMODE)
SHFLDIRINFO_OFS_CUC_SHORT_NAME = 92    ; cucShortName (uint16)
SHFLDIRINFO_OFS_USZ_SHORT_NAME = 94    ; uszShortName (14 x uint16 = 28 bytes)
SHFLDIRINFO_OFS_NAME_SIZE      = 122   ; SHFLSTRING.u16Size
SHFLDIRINFO_OFS_NAME_LENGTH    = 124   ; SHFLSTRING.u16Length
SHFLDIRINFO_OFS_NAME_STRING    = 126   ; SHFLSTRING.string (name data)

; -----------------------------------------------------------------------------
; SHFL_FN_CLOSE - Close file
; -----------------------------------------------------------------------------
struct SHFL_CLOSE
    header              HGCM_CALL
    root                HGCM_PARM   ; IN: root handle
    handle              HGCM_PARM   ; IN: file handle
ends

; -----------------------------------------------------------------------------
; SHFL_FN_READ - Read from file
; -----------------------------------------------------------------------------
struct SHFL_READ
    header              HGCM_CALL
    root                HGCM_PARM   ; IN: root handle
    handle              HGCM_PARM   ; IN: file handle
    offset_low          HGCM_PARM   ; IN: offset low (64-bit)
    offset_high         HGCM_PARM   ; IN: offset high (64-bit)
    size                HGCM_PARM   ; IN/OUT: size to read
    buffer              HGCM_PARM   ; OUT: data buffer
ends

; -----------------------------------------------------------------------------
; SHFL_FN_WRITE - Write to file
; -----------------------------------------------------------------------------
struct SHFL_WRITE
    header              HGCM_CALL
    root                HGCM_PARM   ; IN: root handle
    handle              HGCM_PARM   ; IN: file handle
    offset_low          HGCM_PARM   ; IN: offset low (64-bit)
    offset_high         HGCM_PARM   ; IN: offset high (64-bit)
    size                HGCM_PARM   ; IN/OUT: size to write
    buffer              HGCM_PARM   ; IN: data buffer
ends

; -----------------------------------------------------------------------------
; SHFL_FN_LIST - Get file list in directory
; -----------------------------------------------------------------------------
struct SHFL_LIST
    header              HGCM_CALL
    root                HGCM_PARM   ; parm[0] IN:     root handle (32bit)
    handle              HGCM_PARM   ; parm[1] IN:     dir handle (64bit!)
    flags               HGCM_PARM   ; parm[2] IN:     SHFL_LIST_* (32bit)
    cb                  HGCM_PARM   ; parm[3] IN/OUT: buffer size (32bit)
    path                HGCM_PARM   ; parm[4] IN:     search pattern (optional)
    buffer              HGCM_PARM   ; parm[5] OUT:    SHFLDIRINFO[]
    resume_pt           HGCM_PARM   ; parm[6] IN/OUT: resume point (32bit)
    file_count          HGCM_PARM   ; parm[7] OUT:    file count (32bit)
ends

; -----------------------------------------------------------------------------
; SHFL_FN_INFORMATION - Get file information
; -----------------------------------------------------------------------------
struct SHFL_INFORMATION
    header              HGCM_CALL
    root                HGCM_PARM   ; IN: root handle
    handle              HGCM_PARM   ; IN: file handle
    flags               HGCM_PARM   ; IN: flags
    info                HGCM_PARM   ; OUT: information (SHFLFSOBJINFO)
ends

; -----------------------------------------------------------------------------
; SHFL_FN_REMOVE - Delete file
; -----------------------------------------------------------------------------
struct SHFL_REMOVE
    header              HGCM_CALL
    root                HGCM_PARM   ; IN: root handle
    path                HGCM_PARM   ; IN: file path (SHFLSTRING)
    flags               HGCM_PARM   ; IN: flags
ends

; -----------------------------------------------------------------------------
; SHFL_FN_RENAME - Rename file
; -----------------------------------------------------------------------------
struct SHFL_RENAME
    header              HGCM_CALL
    root                HGCM_PARM   ; IN: root handle
    src                 HGCM_PARM   ; IN: source path (SHFLSTRING)
    dst                 HGCM_PARM   ; IN: new path (SHFLSTRING)
    flags               HGCM_PARM   ; IN: flags
ends

; -----------------------------------------------------------------------------
; SHFL_FN_FLUSH - Flush file buffers
; -----------------------------------------------------------------------------
struct SHFL_FLUSH
    header              HGCM_CALL
    root                HGCM_PARM   ; IN: root handle
    handle              HGCM_PARM   ; IN: file handle
ends
