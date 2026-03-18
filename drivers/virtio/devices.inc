;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;;                                                              ;;
;; Copyright (C) KolibriOS team 2004-2015. All rights reserved. ;;
;; Distributed under terms of the GNU General Public License    ;;
;;                                                              ;;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

VirtVendorID1   = 0x1af4
VirtVendorID2   = 0x1b36

; Device description strings
align 4
idDevNetwork        = 0x1000
idDevBlock          = 0x1001
idDevBalloon        = 0x1002
idDevConsole        = 0x1003

idDevNVME           = 0x0010

align 4

msgDevNetwork       db "Network",0
msgDevBlock         db "Block",0
msgDevBallon        db "Balloon",0
msgDevConsole       db "Console",0

msgDevNVME          db "NVME",0
