; =============================================================================
; Module      : HGCM Protocol Constants
; File        : data/hgcm/constants.inc
; Purpose     : HGCM (Host Guest Communication Manager) protocol constants and parameters
; =============================================================================


; =============================================================================
; HGCM Protocol Constants
; =============================================================================
VBOX_HGCM_REQ_DONE            equ 0x00000001
VBOX_HGCM_REQ_CANCELLED       equ 0x00000002

HGCM_SERVICE_NAME_MAX         equ 128
HGCM_TIMEOUT_ITERS            equ 500000 ; Number of outer wait loop iterations
HGCM_ASYNC_DELAY_ITERS        equ 1000   ; Number of pause instructions in inner loop

HGCM_LOC_TYPE_PREDEFINED      equ 2

; =============================================================================
; HGCM Parameter Types (VMMDevHGCMParmType)
; Source: include/VBox/VMMDev.h from VirtualBox source code
; =============================================================================
VMMDEV_HGCM_PARM_TYPE_INVALID             equ 0
VMMDEV_HGCM_PARM_TYPE_32BIT               equ 1
HGCM_PARM_TYPE_32BIT equ VMMDEV_HGCM_PARM_TYPE_32BIT
VMMDEV_HGCM_PARM_TYPE_64BIT               equ 2
; VMMDEV_HGCM_PARM_TYPE_PHYSADDR            equ 3  ; deprecated
VMMDEV_HGCM_PARM_TYPE_LINADDR             equ 4  ; In and Out
HGCM_PARM_TYPE_LINADDR equ VMMDEV_HGCM_PARM_TYPE_LINADDR
VMMDEV_HGCM_PARM_TYPE_LINADDR_IN          equ 5  ; Host <- Guest
HGCM_PARM_TYPE_LINADDR_IN equ VMMDEV_HGCM_PARM_TYPE_LINADDR_IN
VMMDEV_HGCM_PARM_TYPE_LINADDR_OUT         equ 6  ; Host -> Guest
HGCM_PARM_TYPE_LINADDR_OUT equ VMMDEV_HGCM_PARM_TYPE_LINADDR_OUT
VMMDEV_HGCM_PARM_TYPE_LINADDR_LOCKED      equ 7  ; For VBoxGuest, not host
VMMDEV_HGCM_PARM_TYPE_LINADDR_LOCKED_IN   equ 8  ; For VBoxGuest, not host
VMMDEV_HGCM_PARM_TYPE_LINADDR_LOCKED_OUT  equ 9  ; For VBoxGuest, not host
VMMDEV_HGCM_PARM_TYPE_PAGELIST            equ 10
VMMDEV_HGCM_PARM_TYPE_EMBEDDED            equ 11
VMMDEV_HGCM_PARM_TYPE_CONTIGUOUS_PAGELIST equ 12
VMMDEV_HGCM_PARM_TYPE_NO_BOUNCE_PAGELIST  equ 13
VMMDEV_HGCM_PARM_TYPE_SIZE_HACK           equ 0x7fffffff

; =============================================================================
; Flags for EMBEDDED parameters (Embedded.fFlags)
; =============================================================================
VMMDEV_HGCM_EMBEDDED_FLAG_IN              equ 1   ; Data from guest to host
VMMDEV_HGCM_EMBEDDED_FLAG_OUT             equ 2   ; Data from host to guest
VMMDEV_HGCM_EMBEDDED_FLAG_BOTH            equ 3   ; (IN | OUT)

; =============================================================================
; Additional constants for checking host capabilities (Host Features)
; =============================================================================
VMMDEV_HVF_HGCM_EMBEDDED_BUFFERS          equ 0x00000002 ; Bit flag 1

; =============================================================================
; (Optional) For backward compatibility with existing code
; =============================================================================
; Short aliases for use in code:
HGCM_PARM_TYPE_64BIT         equ VMMDEV_HGCM_PARM_TYPE_64BIT
HGCM_PARM_TYPE_LINADDR_INOUT equ VMMDEV_HGCM_PARM_TYPE_LINADDR  ; = 4 (bidirectional)
HGCM_PARM_TYPE_EMBEDDED      equ VMMDEV_HGCM_PARM_TYPE_EMBEDDED
HGCM_EMBED_FLAG_IN           equ VMMDEV_HGCM_EMBEDDED_FLAG_IN
HGCM_EMBED_FLAG_OUT          equ VMMDEV_HGCM_EMBEDDED_FLAG_OUT
HGCM_EMBED_FLAG_BOTH         equ VMMDEV_HGCM_EMBEDDED_FLAG_BOTH

; Maximum data size for embedded
HGCM_MAX_EMBEDDED_DATA       equ 4096

; Maximum PageList tail (for pagelist call buffer)
HGCM_MAX_PAGELIST_TAIL       equ 8192

; =============================================================================
; PageList Constants
; =============================================================================
HGCM_PARM_TYPE_PAGELIST     equ 10

; PageList direction flags
HGCM_PL_FLAG_IN             equ 1   ; guest -> host
HGCM_PL_FLAG_OUT            equ 2   ; host -> guest
HGCM_PL_FLAG_BOTH           equ 3

; Page sizes
PAGE_SIZE                    equ 4096
PAGE_OFFSET_MASK             equ 0x0FFF
PAGE_BASE_MASK               equ 0xFFFFF000

; Offsets within HGCMPageListInfo
HGCM_PLI_FLAGS              equ 0   ; dd flags
HGCM_PLI_OFF_FIRST_PAGE     equ 4   ; dw offFirstPage
HGCM_PLI_CPAGES             equ 6   ; dw cPages
HGCM_PLI_APAGES             equ 8   ; start of dq[] aPages array

; =============================================================================
; Macro FILL_HGCM_HEADER - Fill standard HGCM packet header
; Parameters:
;   reg  - register with pointer to HGCM_HEADER structure
;   size - packet size in bytes
; =============================================================================
macro FILL_HGCM_HEADER reg, size {
    mov dword [reg + HGCM_HEADER.header.size], size
    mov dword [reg + HGCM_HEADER.header.version], VMMDEV_REQUEST_HEADER_VERSION
    mov dword [reg + HGCM_HEADER.header.request_type], VMMDEV_REQ_HGCM_CALL32
    mov dword [reg + HGCM_HEADER.header.rc], VERR_GENERAL_FAILURE
    mov dword [reg + HGCM_HEADER.header.reserved1], 0
    mov dword [reg + HGCM_HEADER.header.requestor], VMMDEV_REQUESTOR_KERNEL
}
