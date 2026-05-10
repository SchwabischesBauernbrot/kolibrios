;[c]asm-xml.asm - Asm XML Parser
;[c]
;[c]Compile this file with fasm.
;[c]
format MS COFF

public EXPORTS
EXPORTS:
	dd	szLib_init, lib_init
	dd	szInitializeParser, _initializeParser
	dd	szReleaseParser, _releaseParser
	dd	szParse, _parse
	dd	szInitializeClassParser, _initializeClassParser
	dd	szReleaseClassParser, _releaseClassParser
	dd	szClassFromElement, _classFromElement
	dd	szClassFromString, _classFromString
	dd	0
szLib_init		db	'lib_init',0
szInitializeParser	db	'ax_initializeParser',0
szReleaseParser		db	'ax_releaseParser',0
szParse			db	'ax_parse',0
szInitializeClassParser	db	'ax_initializeClassParser',0
szReleaseClassParser	db	'ax_releaseClassParser',0
szClassFromElement	db	'ax_classFromElement',0
szClassFromString	db	'ax_classFromString',0

lib_init:
	mov	[mallocFunction], eax
	mov	[freeFunction], ebx
	xor	eax, eax
	ret

include "asm-xml.asm"
