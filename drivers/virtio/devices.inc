;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                              ;;
;; Copyright (C) KolibriOS team 2004-2015. All rights reserved. ;;
;; Distributed under terms of the GNU General Public License    ;;
;;                                                              ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

VirtVendorID1   equ 0x1af4
VirtVendorID2   equ 0x1b36

; Device description strings
align 4

devNetwork      db "Network",0
devBlock        db "Block",0
devBallon       db "Balloon",0
devConsole      db "Console",0

devNVME         db "NVME",0
