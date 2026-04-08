; =============================================================================
; Module      : Memory Mapped I/O Operations
; Purpose     : VMMDev MMIO region operations
; =============================================================================
proc mmio_map_vmmdev
    ; Map physical memory into virtual address space
    invoke MapIoMem, [vbox_device.mmio_phys], VMMDEV_MEMORY_SIZE, PG_NOCACHE + PG_SW
    test eax, eax
    jz .map_failed

    ; Save virtual address
    mov [vbox_device.mmio_virt], eax
    DEBUGF 2, "[VBoxGuest] [MMIO] Mapped to virtual address: 0x%x\n", eax

    ; Check VMMDev version
    call mmio_check_version
    test eax, eax
    jnz .version_check_failed

    DEBUGF 2, "[VBoxGuest] [MMIO] Mapping completed successfully\n"

    xor eax, eax
    ret

.map_failed:
    DEBUGF 2, "[VBoxGuest] [MMIO] ERROR: MapIoMem failed\n"
    mov eax, VERR_NO_MEMORY
    ret

.version_check_failed:
    DEBUGF 2, "[VBoxGuest] [MMIO] ERROR: VMMDev version check failed\n"
    ret
endp


; mmio_check_version - Check VMMDev structure version in MMIO
proc mmio_check_version
	mov edi, [vbox_device.mmio_virt]

    ; Debug output of VMMDev structure
    DEBUGF 2, "[VBoxGuest] [MMIO] VMMDev structure at 0x%x:\n", edi
    DEBUGF 2, "[VBoxGuest] [MMIO]   size:    0x%x\n", [edi + VMMDEV_MEMORY.size]
    DEBUGF 2, "[VBoxGuest] [MMIO]   version: 0x%x\n", [edi + VMMDEV_MEMORY.version]

    ; Check minimum structure size
    mov eax, [edi + VMMDEV_MEMORY.size]
    cmp eax, sizeof.VMMDEV_MEMORY
    jb .invalid_size

    ; Check VMMDev version
    mov eax, [edi + VMMDEV_MEMORY.version]
    DEBUGF 2, "[VBoxGuest] [MMIO] Detected VMMDev version: 0x%x (required: 0x%x)\n", \
        eax, VMMDEV_MEMORY_VERSION

    ; Check version compatibility (must be >= required)
    cmp eax, VMMDEV_MEMORY_VERSION
    jae .version_ok

    ; Outdated version - print warning but continue
    DEBUGF 2, "[VBoxGuest] [MMIO] WARNING: Old VMMDev version: 0x%x (expected >= 0x%x)\n", \
        eax, VMMDEV_MEMORY_VERSION
    DEBUGF 2, "[VBoxGuest] [MMIO] Some features may be unavailable\n"

.version_ok:
    DEBUGF 2, "[VBoxGuest] [MMIO] VMMDev version check passed\n"
    xor eax, eax
    ret

.invalid_size:
    DEBUGF 2, "[VBoxGuest] [MMIO] ERROR: Invalid VMMDev structure size: %d (expected >= %d)\n", \
        eax, sizeof.VMMDEV_MEMORY
	mov eax, -1
    ret
endp
