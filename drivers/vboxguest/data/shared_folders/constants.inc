; =============================================================================
; Module      : SharedFolder Constants
; File        : data/shared_folder/constants.inc
; Purpose     : HGCM service "SharedFolderSVC" constants
; =============================================================================

; =========================================
; Shared Folders service functions (SHFL_FN_*)
; =========================================
SHFL_FN_QUERY_MAPPINGS      equ 1   ; Query list of connected folders
SHFL_FN_QUERY_MAP_NAME      equ 2   ; Query connection name by index
SHFL_FN_CREATE              equ 3   ; Create file/directory
SHFL_FN_CLOSE               equ 4   ; Close handle
SHFL_FN_READ                equ 5   ; Read from file
SHFL_FN_WRITE               equ 6   ; Write to file
SHFL_FN_LOCK                equ 7   ; Lock file
SHFL_FN_LIST                equ 8   ; Get directory contents
SHFL_FN_INFORMATION         equ 9   ; Get/set file information
SHFL_FN_UNUSED_10           equ 10  ; (Reserved)
SHFL_FN_REMOVE              equ 11  ; Delete file/directory
SHFL_FN_MAP_FOLDER_OLD      equ 12  ; Legacy folder mapping (do not use)
SHFL_FN_UNMAP_FOLDER        equ 13  ; Unmap folder
SHFL_FN_RENAME              equ 14  ; Rename/move
SHFL_FN_FLUSH               equ 15  ; Flush file cache to disk
SHFL_FN_SET_UTF8            equ 16  ; Enable UTF-8 mode (0 parameters)
SHFL_FN_MAP_FOLDER          equ  17 ; Map folder
SHFL_FN_READLINK            equ 18  ; Read symbolic link
SHFL_FN_SYMLINK             equ 19  ; Create symbolic link
SHFL_FN_SET_SYMLINKS        equ 20  ; Allow/disallow symlinks (0 parameters)
SHFL_FN_SET_FILE_SIZE       equ 24  ; Set file size (truncate/extend)

; Flags for SHFL_FN_REMOVE
SHFL_REMOVE_FILE            equ 0x01    ; Delete file
SHFL_REMOVE_DIR             equ 0x02    ; Delete directory
SHFL_REMOVE_SYMLINK         equ 0x04    ; Delete symbolic link

; Flags for SHFL_FN_RENAME
SHFL_RENAME_FILE            equ 0x01    ; Rename file
SHFL_RENAME_DIR             equ 0x02    ; Rename directory
SHFL_RENAME_REPLACE_IF_EXISTS equ 0x04  ; Replace if exists

; Flags for LIST operation (used in SHFL_LIST_PARMS.Flags)
; ==============================================================
SHFL_LIST_NONE              equ 0x00000000 ; Basic listing
SHFL_LIST_RETURN_ONE        equ 0x00000001 ; Return only first entry
SHFL_LIST_RESTART           equ 0x00000002 ; Restart enumeration
SHFL_LIST_SIZE_RETURNED     equ 0x00000004 ; SizeReturned contains actual data size

; Limits
; ======
SHFL_MAX_MAPPINGS           equ 10  ; Maximum number of mapped folders
SHFL_MAX_NAME_LEN           equ 256 ; Max name length in characters
SHFL_MAX_PATH_LEN           equ 4096 ; Max path length in bytes (including UTF-8)

; File create/open flags - SHFL_CF_*
; ======================================================================
; SHFL_CF_* - CreateFlags for SHFL_FN_CREATE (from shflsvc.h)
; ======================================================================
SHFL_CF_NONE                    equ 0x00000000

; Bit 0: Lookup only
SHFL_CF_LOOKUP                  equ 0x00000001

; Bit 1: Open target directory
SHFL_CF_OPEN_TARGET_DIRECTORY   equ 0x00000002

; Bit 2: Object is a directory
SHFL_CF_DIRECTORY               equ 0x00000004

; Bits 4..7: Action if file EXISTS
SHFL_CF_ACT_MASK_IF_EXISTS      equ 0x000000F0
SHFL_CF_ACT_OPEN_IF_EXISTS      equ 0x00000000  ; Open existing
SHFL_CF_ACT_FAIL_IF_EXISTS      equ 0x00000010  ; Fail if exists
SHFL_CF_ACT_REPLACE_IF_EXISTS   equ 0x00000020  ; Replace (truncate)
SHFL_CF_ACT_OVERWRITE_IF_EXISTS equ 0x00000030  ; Overwrite

; Bits 8..11: Action if file is NEW
SHFL_CF_ACT_MASK_IF_NEW         equ 0x00000F00
SHFL_CF_ACT_CREATE_IF_NEW       equ 0x00000000  ; Create new file
SHFL_CF_ACT_FAIL_IF_NEW         equ 0x00000100  ; Fail if doesn't exist

; Bits 12..13: Access mode (read/write)
SHFL_CF_ACCESS_MASK_RW          equ 0x00003000
SHFL_CF_ACCESS_NONE             equ 0x00000000
SHFL_CF_ACCESS_READ             equ 0x00001000
SHFL_CF_ACCESS_WRITE            equ 0x00002000
SHFL_CF_ACCESS_READWRITE        equ 0x00003000

; Bits 14..15: Deny mode (sharing)
SHFL_CF_ACCESS_MASK_DENY        equ 0x0000C000
SHFL_CF_ACCESS_DENYNONE         equ 0x00000000
SHFL_CF_ACCESS_DENYREAD         equ 0x00004000
SHFL_CF_ACCESS_DENYWRITE        equ 0x00008000
SHFL_CF_ACCESS_DENYALL          equ 0x0000C000

; Bits 16..17: Attribute access
SHFL_CF_ACCESS_MASK_ATTR        equ 0x00030000
SHFL_CF_ACCESS_ATTR_NONE        equ 0x00000000
SHFL_CF_ACCESS_ATTR_READ        equ 0x00010000
SHFL_CF_ACCESS_ATTR_WRITE       equ 0x00020000
SHFL_CF_ACCESS_ATTR_READWRITE   equ 0x00030000

; Bit 18: Append mode
SHFL_CF_ACCESS_APPEND           equ 0x00040000

; ======================================================================
; SHFLCREATERESULT - CREATE result
; ======================================================================
SHFL_NO_RESULT                  equ 0
SHFL_PATH_NOT_FOUND             equ 1
SHFL_FILE_NOT_FOUND             equ 2
SHFL_FILE_EXISTS                equ 3
SHFL_FILE_CREATED               equ 4
SHFL_FILE_REPLACED              equ 5

