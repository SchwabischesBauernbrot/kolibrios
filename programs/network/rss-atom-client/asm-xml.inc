;*****************************************************************************
;*                                                                           *
;* asm-xml.inc, created from asm-xml.h                                       *
;*                                                                           *
;* asm-xml.h Copyright (C) 2007-08 Marc Kerbiquet                            *
;*                                                                           *
;*****************************************************************************

;-----------------------------------------------------------------------------
; Error Codes
;-----------------------------------------------------------------------------
RC_OK                          =  0 ; everything is ok
RC_MEMORY                      =  1 ; out of memory

RC_EMPTY_NAME                  = 10 ; name empty or not defined
RC_ATTR_DEFINED                = 11 ; attribute already defined
RC_ELEM_DEFINED                = 12 ; element already defined
RC_SCHEMA_EMPTY                = 13 ; schema does not contains a document
RC_DOCUMENT_DEFINED            = 14 ; schema contains more than one document
RC_UNDEFINED_CLASS             = 15 ; can't find collection in reference
RC_UNDEFINED_GROUP             = 16 ; can't find a group in include
RC_INVALID_ID                  = 17 ; id is not a valid number
RC_INVALID_IGNORE              = 18 ; ignore is not 'yes' or 'no'

RC_INVALID_ENTITY_REFERENCE    = 20 ; must be amp, quot, lt, gt, or apos
RC_UNEXPECTED_END              = 21 ; found last char too early
RC_INVALID_CHAR                = 22 ; wrong char
RC_OVERFLOW                    = 23 ; number to big in char reference
RC_NO_START_TAG                = 24 ; xml does not start with a tag
RC_TAG_MISMATCH                = 25 ; invalid close tag
RC_INVALID_TAG                 = 26 ; invalid root element
RC_INVALID_ATTRIBUTE           = 27 ; unknown attribute
RC_INVALID_PI                  = 28 ; invalid processing instruction (<?xml)
RC_INVALID_DOCTYPE             = 29 ; duplicate doctype or after main element
RC_VERSION_EXPECTED            = 30 ; version is missing in xml declaration

;-----------------------------------------------------------------------------
; Structures
;-----------------------------------------------------------------------------

struct AXElementClass
  offset            dd      ?     ; (int)              Offset of the element in attribute list
  name              dd      ?     ; (char*)            Name of the element (not zero terminated)
  nameLimit         dd      ?     ; (char*)            End of the name of the element
  size              dd      ?     ; (unsigned int)     size in bytes of an element of this class
  id                dd      ?     ; (unsigned int)     container, text or mixed
  type              dd      ?     ; (unsigned int)     container, text or mixed
  propertyCount     dd      ?     ; (unsigned int)     number of attributes and text elements
  childCount        dd      ?     ; (unsigned int)     number of child classes
  attributes        dd      ?     ; (int*)             (internal) attribute map
  elements          dd      ?     ; (int*)             (internal) element map
  children          dd      ?     ; (AXElementClass*)  The list of child classes.
                                  ; The order is the one defined in the class
                                  ; definition file.
  reserved          dd      ?     ; (int)
  reserved2         dd      ?     ; (void*)
ends

struct AXClassContext
  base              dd      ?     ; (void*)
  limit             dd      ?     ; (void*)
  chunks            dd      ?     ; (void*)
  chunkSize         dd      ?     ; (int)
  errorCode         dd      ?     ; (int)
  line              dd      ?     ; (int)
  column            dd      ?     ; (int)
  classes           dd      ?     ; (AXElementClass**) all global classes
  rootClass         dd      ?     ; (AXElementClass*)  the root class
  rootElement       dd      ?     ; (AXElement*)
ends

struct AXAttribute
  begin             dd      ?     ; (const char*)      the value (not zero terminated)
                                  ; This slot can also contain an element if
                                  ; a <element> has been defined in schema;
                                  ; use ax_getElement() to retrieve it.
  limit             dd      ?     ; (const char*)      the end of the value
ends

struct AXElement
  id                dd      ?     ; (int)              the class of the element
  nextSibling       dd      ?     ; (AXElement*)       the next sibling element
  firstChild        dd      ?     ; (AXElement*)       the first child element
  lastChild         dd      ?     ; (AXElement*)       the last child element
  reserved          AXAttribute ? ; (AXAttribute)      do not use
  attributes        AXAttribute ? ; (AXAttribute[])    the array of attributes
ends

struct AXParseContext
  base              dd      ?     ; (void*)
  limit             dd      ?     ; (void*)
  chunks            dd      ?     ; (void*)
  chunkSize         dd      ?     ; (int)
  errorCode         dd      ?     ; (int)
  source            dd      ?     ; (const char*)
  current           dd      ?     ; (const char*)
  line              dd      ?     ; (int)
  column            dd      ?     ; (int)
  root              dd      ?     ; (AXElement*)
  version           AXAttribute ? ; (AXAttribute)
  encoding          AXAttribute ? ; (AXAttribute)
  strict            dd      ?     ; (int)
  reserved1         dd      ?     ; (int)
  reserved2         AXElement ?   ; (AXElement)
ends
