; NOKIA 3310 SNAKE - included by main.asm (80x25 text mode, retro green LCD).
; Call SNK_START to play; returns cleanly in 80x25 text mode when Esc is pressed.
.DATA
SNK_GRID_W    EQU 28               ; 28x16 cells (2 chars/cell = square pixels)
SNK_GRID_H    EQU 16
SNK_BUF_MASK  EQU 01FFh            ; 512-entry circular buffer mask
SNK_ATTR_BAR  EQU 1Fh              ; White text on Nokia 3310 navy bezel
SNK_ATTR_LCD  EQU 20h              ; Black ink on Nokia monochrome green LCD
SNK_ATTR_INV  EQU 02h              ; Inverted green on solid black

SNK_STR_TITLE DB '=== NOKIA 3310 - SNAKE ===', 0
SNK_STR_NAVI  DB '[ C ]          ===  NAVI  ===          [ ', 11h, ' ', 1Eh, ' ', 1Fh, ' ', 10h, ' ]', 0
SNK_STR_SCORE DB 'SCORE: ', 0
SNK_STR_HI    DB 'HI: ', 0
SNK_STR_HELP  DB 'Arrows/WASD: Move    R: Restart    Esc: Quit', 0
SNK_STR_OVER  DB ' GAME OVER - R: Restart  Esc: Quit ', 0
SNK_STR_WIN   DB '  YOU WIN! - R: Restart  Esc: Quit ', 0
SNK_KEYS_SC   DB 48h, 4Dh, 50h, 4Bh ; Up, Right, Down, Left scan codes
SNK_KEYS_CH   DB 'w', 'd', 's', 'a'
SNK_DX        DB 0, 1, 0, 0FFh     ; Direction deltas (Up, Right, Down, Left)
SNK_DY        DB 0FFh, 0, 1, 0
SNK_HEAD_EYES DW 2727h, 3A20h, 2E2Eh, 203Ah ; Directional eyes on black head

SNK_BUF_X     DB 512 DUP(0)
SNK_BUF_Y     DB 512 DUP(0)
SNK_HEAD      DW 0
SNK_TAIL      DW 0
SNK_LEN       DW 4
SNK_SCORE     DW 0
SNK_HIGH      DW 0
SNK_TICK      DW 0
SNK_DIR       DB 1                 ; 0=Up, 1=Right, 2=Down, 3=Left
SNK_NEXT_DIR  DB 1
SNK_FOOD_X    DB 0
SNK_FOOD_Y    DB 0
SNK_GROW      DB 0
SNK_CLOCK     DB 0
SNK_DELAY     DB 3                 ; 3 BIOS ticks (~165 ms) per step
SNK_GAME_OVER DB 0
SNK_SKIP_TAIL DB 0

.CODE
SNK_START PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI
    PUSH DI
    PUSH ES
    MOV AX, 0003h                  ; 80x25 16-color text mode
    INT 10h
    MOV AX, 0B800h
    MOV ES, AX
    MOV AH, 01h                    ; Hide hardware cursor
    MOV CH, 20h
    MOV CL, 00h
    INT 10h
    CALL SNK_RESET
SNK_MAIN_LOOP:
    CALL SNK_INPUT
    CMP AL, 1Bh
    JE  SNK_QUIT
    MOV AH, 00h
    INT 1Ah
    CMP DX, SNK_TICK
    JE  SNK_MAIN_LOOP
    MOV SNK_TICK, DX
    CMP SNK_GAME_OVER, 0
    JNE SNK_MAIN_LOOP
    INC SNK_CLOCK
    MOV AL, SNK_CLOCK
    CMP AL, SNK_DELAY
    JB  SNK_MAIN_LOOP
    MOV SNK_CLOCK, 0
    CALL SNK_UPDATE
    JMP SNK_MAIN_LOOP
SNK_QUIT:
    MOV AX, 0003h                  ; Restore clean 80x25 screen & cursor
    INT 10h
    POP ES
    POP DI
    POP SI
    POP DX
    POP CX
    POP BX
    POP AX
    RET
SNK_START ENDP

SNK_RESET PROC
    MOV SNK_SCORE, 0
    MOV SNK_LEN, 4
    MOV SNK_HEAD, 3
    MOV SNK_TAIL, 0
    MOV SNK_DIR, 1
    MOV SNK_NEXT_DIR, 1
    MOV SNK_GROW, 0
    MOV SNK_CLOCK, 0
    MOV SNK_DELAY, 3
    MOV SNK_GAME_OVER, 0
    CALL SNK_DRAW_FRAME
    XOR SI, SI                     ; Place & draw 4-segment snake at (11..14, 8)
    MOV DH, 8
    MOV DL, 11
    MOV BL, SNK_ATTR_LCD
SNK_RST_SEG:
    MOV SNK_BUF_X[SI], DL
    MOV SNK_BUF_Y[SI], DH
    MOV AX, 0B2B2h                 ; Scaled Nokia body
    CMP SI, 0
    JNE SNK_RST_DRAW
    MOV AX, 0B1B1h                 ; Tail tip
SNK_RST_DRAW:
    CALL SNK_TILE
    INC DL
    INC SI
    CMP SI, 4
    JB  SNK_RST_SEG
    DEC DL
    CALL SNK_DRAW_HEAD
    CALL SNK_SPAWN_FOOD
    CALL SNK_DRAW_HUD
    MOV AH, 00h
    INT 1Ah
    MOV SNK_TICK, DX
    RET
SNK_RESET ENDP

SNK_INPUT PROC
    MOV AH, 01h
    INT 16h
    JNZ SNK_IN_READ
    XOR AL, AL
    RET
SNK_IN_READ:
    MOV AH, 00h
    INT 16h
    CMP AL, 1Bh
    JE  SNK_IN_DONE
    OR  AL, 20h
    CMP AL, 'r'
    JE  SNK_KEY_RESET
    CMP SNK_GAME_OVER, 0
    JNE SNK_IN_IGNORE
    XOR BX, BX                     ; Match arrow scan code (AH) or WASD (AL)
SNK_KEY_LOOP:
    CMP AH, SNK_KEYS_SC[BX]
    JE  SNK_TRY_TURN
    CMP AL, SNK_KEYS_CH[BX]
    JE  SNK_TRY_TURN
    INC BX
    CMP BX, 4
    JB  SNK_KEY_LOOP
    JMP SNK_IN_IGNORE
SNK_KEY_RESET:
    CALL SNK_RESET
    JMP SNK_IN_IGNORE
SNK_TRY_TURN:
    MOV AL, BL                     ; Block 180-degree reversal (XOR == 2)
    XOR AL, SNK_DIR
    CMP AL, 2
    JE  SNK_IN_IGNORE
    MOV SNK_NEXT_DIR, BL
SNK_IN_IGNORE:
    XOR AL, AL
SNK_IN_DONE:
    RET
SNK_INPUT ENDP

SNK_UPDATE PROC
    XOR BH, BH
    MOV BL, SNK_NEXT_DIR
    MOV SNK_DIR, BL
    MOV SI, SNK_HEAD
    MOV DL, SNK_BUF_X[SI]
    MOV DH, SNK_BUF_Y[SI]
    ADD DL, SNK_DX[BX]             ; Unsigned check catches <0 (FFh) & >=max
    ADD DH, SNK_DY[BX]
    CMP DL, SNK_GRID_W
    JAE SNK_FAIL
    CMP DH, SNK_GRID_H
    JAE SNK_FAIL
    XOR CL, CL                     ; CL = 1 if eating apple this step
    CMP DL, SNK_FOOD_X
    JNE SNK_CHK_SELF
    CMP DH, SNK_FOOD_Y
    JNE SNK_CHK_SELF
    MOV CL, 1
    INC SNK_GROW
SNK_CHK_SELF:
    MOV SNK_SKIP_TAIL, 0           ; Legal to chase vacating tail when not growing
    CMP SNK_GROW, 0
    JNE SNK_TEST_SELF
    MOV SNK_SKIP_TAIL, 1
SNK_TEST_SELF:
    CALL SNK_ON_SNAKE
    CMP AL, 0
    JE  SNK_STEP_OK
SNK_FAIL:
    MOV SI, OFFSET SNK_STR_OVER
SNK_SHOW_END:
    MOV SNK_GAME_OVER, 1
    MOV DH, 11
    MOV DL, 22
    MOV BL, SNK_ATTR_INV
    CALL SNK_TEXT
    RET
SNK_STEP_OK:
    PUSH DX
    MOV BL, SNK_ATTR_LCD
    CMP SNK_GROW, 0
    JE  SNK_MOVE_TAIL
    DEC SNK_GROW
    INC SNK_LEN
    JMP SNK_MOVE_HEAD
SNK_MOVE_TAIL:
    MOV SI, SNK_TAIL
    MOV DL, SNK_BUF_X[SI]
    MOV DH, SNK_BUF_Y[SI]
    MOV AX, 2020h                  ; Erase vacated tail
    CALL SNK_TILE
    INC SI
    AND SI, SNK_BUF_MASK
    MOV SNK_TAIL, SI
    MOV DL, SNK_BUF_X[SI]
    MOV DH, SNK_BUF_Y[SI]
    MOV AX, 0B1B1h                 ; Draw new tail tip
    CALL SNK_TILE
SNK_MOVE_HEAD:
    MOV SI, SNK_HEAD
    MOV DL, SNK_BUF_X[SI]
    MOV DH, SNK_BUF_Y[SI]
    MOV AX, 0B2B2h                 ; Old head becomes scaled body
    CALL SNK_TILE
    POP DX
    INC SI
    AND SI, SNK_BUF_MASK
    MOV SNK_HEAD, SI
    MOV SNK_BUF_X[SI], DL
    MOV SNK_BUF_Y[SI], DH
    CALL SNK_DRAW_HEAD
    CMP CL, 0
    JE  SNK_UPD_DONE
    ADD SNK_SCORE, 10
    MOV AX, SNK_SCORE
    CMP AX, SNK_HIGH
    JBE SNK_CHK_SPD
    MOV SNK_HIGH, AX
SNK_CHK_SPD:
    CMP SNK_SCORE, 100             ; Retro speed bump at 100 points
    JB  SNK_CHK_WIN
    MOV SNK_DELAY, 2
SNK_CHK_WIN:
    CALL SNK_DRAW_HUD
    CMP SNK_LEN, 448
    JB  SNK_NEXT_FOOD
    MOV SI, OFFSET SNK_STR_WIN
    JMP SNK_SHOW_END
SNK_NEXT_FOOD:
    CALL SNK_SPAWN_FOOD
SNK_UPD_DONE:
    RET
SNK_UPDATE ENDP

SNK_ON_SNAKE PROC
    PUSH CX
    PUSH SI
    MOV SI, SNK_TAIL
    MOV CX, SNK_LEN
    CMP SNK_SKIP_TAIL, 0
    JE  SNK_OS_LOOP
    INC SI
    AND SI, SNK_BUF_MASK
    DEC CX
    JZ  SNK_OS_FREE
SNK_OS_LOOP:
    CMP DL, SNK_BUF_X[SI]
    JNE SNK_OS_NEXT
    CMP DH, SNK_BUF_Y[SI]
    JE  SNK_OS_HIT
SNK_OS_NEXT:
    INC SI
    AND SI, SNK_BUF_MASK
    LOOP SNK_OS_LOOP
SNK_OS_FREE:
    XOR AL, AL
    JMP SNK_OS_DONE
SNK_OS_HIT:
    MOV AL, 1
SNK_OS_DONE:
    POP SI
    POP CX
    RET
SNK_ON_SNAKE ENDP

SNK_SPAWN_FOOD PROC
    MOV SNK_SKIP_TAIL, 0
    MOV CX, 64
SNK_SF_RAND:
    MOV BL, SNK_GRID_W
    CALL UTL_RANDOM
    MOV DL, AL
    MOV BL, SNK_GRID_H
    CALL UTL_RANDOM
    MOV DH, AL
    CALL SNK_ON_SNAKE
    CMP AL, 0
    JE  SNK_SF_PLACE
    LOOP SNK_SF_RAND
    XOR DX, DX                     ; Linear fallback when board is nearly full
SNK_SF_SCAN:
    CALL SNK_ON_SNAKE
    CMP AL, 0
    JE  SNK_SF_PLACE
    INC DL
    CMP DL, SNK_GRID_W
    JB  SNK_SF_SCAN
    XOR DL, DL
    INC DH
    CMP DH, SNK_GRID_H
    JB  SNK_SF_SCAN
SNK_SF_PLACE:
    MOV SNK_FOOD_X, DL
    MOV SNK_FOOD_Y, DH
    MOV AX, 1011h                  ; Centered diamond apple (AL=11h, AH=10h)
    MOV BL, SNK_ATTR_LCD
    CALL SNK_TILE
    RET
SNK_SPAWN_FOOD ENDP

SNK_DRAW_FRAME PROC
    CLD
    XOR DI, DI                     ; Top navy bezel, green LCD, bottom bezel
    MOV AX, 1F20h
    MOV CX, 80
    REP STOSW
    MOV AX, 2020h
    MOV CX, 1840
    REP STOSW
    MOV AX, 1F20h
    MOV CX, 80
    REP STOSW
    MOV BL, SNK_ATTR_LCD           ; Double-line arena border (rows 3..20)
    MOV DL, 12
    MOV AL, 0CDh
SNK_FRM_H:
    MOV DH, 3
    CALL SNK_CELL
    MOV DH, 20
    CALL SNK_CELL
    INC DL
    CMP DL, 68
    JB  SNK_FRM_H
    MOV DH, 4
    MOV AL, 0BAh
SNK_FRM_V:
    MOV DL, 11
    CALL SNK_CELL
    MOV DL, 68
    CALL SNK_CELL
    INC DH
    CMP DH, 20
    JB  SNK_FRM_V
    MOV DH, 3                      ; Arena corners
    MOV DL, 11
    MOV AL, 0C9h
    CALL SNK_CELL
    MOV DL, 68
    MOV AL, 0BBh
    CALL SNK_CELL
    MOV DH, 20
    MOV DL, 11
    MOV AL, 0C8h
    CALL SNK_CELL
    MOV DL, 68
    MOV AL, 0BCh
    CALL SNK_CELL
    MOV DH, 0                      ; Nokia title, Navi bar, and controls hint
    MOV DL, 27
    MOV BL, SNK_ATTR_BAR
    MOV SI, OFFSET SNK_STR_TITLE
    CALL SNK_TEXT
    MOV DH, 24
    MOV DL, 15
    MOV SI, OFFSET SNK_STR_NAVI
    CALL SNK_TEXT
    MOV DH, 22
    MOV DL, 18
    MOV BL, SNK_ATTR_LCD
    MOV SI, OFFSET SNK_STR_HELP
    CALL SNK_TEXT
    RET
SNK_DRAW_FRAME ENDP

SNK_DRAW_HUD PROC
    MOV DH, 2
    MOV BL, SNK_ATTR_LCD
    MOV DL, 12
    MOV SI, OFFSET SNK_STR_SCORE
    CALL SNK_TEXT
    MOV AX, SNK_SCORE
    CALL SNK_NUM
    MOV DL, 60
    MOV SI, OFFSET SNK_STR_HI
    CALL SNK_TEXT
    MOV AX, SNK_HIGH
    CALL SNK_NUM
    RET
SNK_DRAW_HUD ENDP

SNK_DRAW_HEAD PROC
    PUSH AX
    PUSH BX
    XOR BH, BH
    MOV BL, SNK_DIR
    SHL BX, 1
    MOV AX, SNK_HEAD_EYES[BX]
    MOV BL, SNK_ATTR_INV
    CALL SNK_TILE
    POP BX
    POP AX
    RET
SNK_DRAW_HEAD ENDP

; Draw 2x1 square tile at grid (DL=x, DH=y): AL=left char, AH=right char, BL=attr
SNK_TILE PROC
    PUSH AX
    PUSH DX
    ADD DH, 4
    SHL DL, 1
    ADD DL, 12
    CALL SNK_CELL
    INC DL
    MOV AL, AH
    CALL SNK_CELL
    POP DX
    POP AX
    RET
SNK_TILE ENDP

; Direct 0B800h cell write: AL=char, BL=attr, DH=row, DL=col (preserves all regs)
SNK_CELL PROC
    PUSH AX
    PUSH BX
    PUSH DI
    MOV BH, BL
    MOV BL, AL
    MOV AL, DH
    MOV AH, 160
    MUL AH
    MOV DI, AX
    XOR AX, AX
    MOV AL, DL
    SHL AX, 1
    ADD DI, AX
    MOV ES:[DI], BX
    POP DI
    POP BX
    POP AX
    RET
SNK_CELL ENDP

; Null-terminated DS:SI string at DH:DL, advancing DL
SNK_TEXT PROC
    CLD
SNK_TXT_LOOP:
    LODSB
    CMP AL, 0
    JE  SNK_TXT_DONE
    CALL SNK_CELL
    INC DL
    JMP SNK_TXT_LOOP
SNK_TXT_DONE:
    RET
SNK_TEXT ENDP

; Print unsigned AX as 4-digit zero-padded Nokia score at DH:DL, attr BL
SNK_NUM PROC
    PUSH BX
    PUSH CX
    MOV BX, 10
    MOV CX, 4
SNK_NM_DIV:
    PUSH DX
    XOR DX, DX
    DIV BX
    MOV DI, DX
    POP DX
    PUSH DI
    LOOP SNK_NM_DIV
    MOV CX, 4
SNK_NM_PUT:
    POP AX
    ADD AL, '0'
    CALL SNK_CELL
    INC DL
    LOOP SNK_NM_PUT
    POP CX
    POP BX
    RET
SNK_NUM ENDP
