macro defLabel name, color, [text]
{
    common
        local ..str
        ..str db text, 0
        name#.len = $ - ..str - 1
        name LABEL color, name#.len, ..str
}
macro defNumber name, color, size
{
    common
        name#.len = size
        name LABEL color, name#.len, 0
}
; -----------------------------
; Рисует текст по yPosition и центрируя текст по ширине экрана
; с учетом длины текста и указанного смещения в символах
; input: pText - указатель на структуру
;        yPosition - позиция Y
;        countOffset - кол-во символов для смещения
; -----------------------------
proc draw.Navigation pText, yPosition, countOffset
    mov     eax, [pText]
    mov     eax, [eax + LABEL.size]
    sub     eax, [countOffset]
    stdcall draw.GetNavigationX, eax
    stdcall draw.Label, [pText], eax, [yPosition], 0
    ret
endp
; -----------------------------
; Рисует число по yPosition и центрируя число по ширине экрана
; с учетом длины числа и указанного смещения в символах
; input: pNumber - указатель на структуру
;        yPosition - позиция Y
;        countOffset - кол-во символов для смещения
; -----------------------------
proc draw.NavigationNumber pNumber, yPosition, countOffset
    mov     eax, [pNumber]
    mov     eax, [eax + LABEL.size]
    sub     eax, [countOffset]
    stdcall draw.GetNavigationX, eax
    stdcall draw.Number, [pNumber], eax, [yPosition], 0
    ret
endp
; -----------------------------
; Возвращает координату X для размещения текста по центру экрана
; с учетом указанного смещения в символах
; input: countOffset - кол-во символов для смещения
; output: eax - координата X
; -----------------------------
proc draw.GetNavigationX countOffset
    mov     eax, [countOffset]
    neg     eax
    mul     [configFont.width]
    add     eax, [window_width]
    sub     eax, 10
    shr     eax, 1
    ret
endp
; -----------------------------
; Формирует в одном регистре координаты в нужном формате добавляя
; ширину смещения символов по X если указано кол-во
; input: xPosition - позиция по X
;        yPosition - позиция по Y
;        countOffset - кол-во символов для смещения
; output: eax - координата в формате X*65536+Y
; -----------------------------
proc draw._prepareCoord xPosition, yPosition, countOffset
    mov     eax, [countOffset]
    mul     [configFont.width]
    add     eax, [xPosition]
    shl     eax, 16
    add     eax, [yPosition]
    ret
endp
; -----------------------------
; Рисует текст по указанной позиции X и Y
; и смещает на ширину символов по X если указано
; input: pText - указатель на структуру
;        xPosition - позиция X
;        yPosition - позиция Y
;        countOffset - кол-во символов для смещения
; -----------------------------
proc draw.Label pText, xPosition, yPosition, countOffset
    stdcall draw._prepareCoord, [xPosition], [yPosition], [countOffset]
    mov     ebx, eax
    mov     eax, [pText]
    mov     ecx, [configFont.mask]
    or      ecx, [eax + LABEL.color]
    mov     edx, [eax + LABEL.value]
    mcall   4
    ret
endp
; -----------------------------
; Рисует число по указанной позиции X и Y
; и смещает на ширину символов по X если указано
; input: pNumber - указатель на структуру
;        xPosition - позиция X
;        yPosition - позиция Y
;        countOffset - кол-во символов для смещения
; -----------------------------
proc draw.Number pNumber, xPosition, yPosition, countOffset
    stdcall draw._prepareCoord, [xPosition], [yPosition], [countOffset]
    mov     edx, eax
    mov     eax, [pNumber]
    mov     ebx, [eax + LABEL.size]
    shl     ebx, 16
    mov     ecx, [eax + LABEL.value]
    mov     esi, [configFont.maskNumber]
    or      esi, [eax + LABEL.color]
    mcall   47, , , , ,[background_color]
    ret
endp
; -----------------------------
; Установить настройки шрифта в зависимости от размера ячейки
; устанавливает высоту, ширину символа и маску для рисования текста и числа
; input: squareSideLength - размер ячейки
; -----------------------------
proc draw.setConfigFont squareSideLength
    cmp [squareSideLength], MIN_SQUARE_SIDE_LENGTH_FONT
    jg @f
    cmp [configFont.flag], FONT_SMALL
    je .return
    mov [configFont.flag], FONT_SMALL
    jmp .set
  @@:
    cmp [configFont.flag], FONT_LARGE
    je .return
    mov [configFont.flag], FONT_LARGE
  .set:
    mov     eax, [configFont.flag]
    lea     ebx, [eax + 8]
    shl     ebx, 28
    mov     [configFont.mask], ebx
    lea     ebx, [eax*2 + 6]
    mov     [configFont.width], ebx
    lea     ebx, [8 + eax*4]
    mov     [configFont.height], ebx
    lea     ebx, [eax + 4]
    shl     ebx, 28
    mov     [configFont.maskNumber], ebx
  .return:
    ret
endp