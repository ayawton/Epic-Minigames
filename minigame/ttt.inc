.DATA
    ; 1. Module-specific variables (always prefixed)
    TTT_BOARD   DB '1','2','3','4','5','6','7','8','9'
    TTT_TURN    DB 'X'
    TTT_TITLE   DB 'TIC-TAC-TOE (Press ESC for Menu)$'
    TTT_MOVES   DB 0
    TTT_CURRENT_TURN     DB 'CURRENT TURN: $'
    TTT_WIN_MSG     DB 'Player '
    TTT_WIN_CHAR    DB 'X'
                    DB ' Wins! [Any key: Replay | ESC: Menu]$'
    TTT_DRAW_MESSAGE     DB 'DRAW!$'
    TTT_WIN_LIST       DB 0,1,2, 3,4,5, 6,7,8, 0,3,6, 1,4,7, 2,5,8, 0,4,8, 2,4,6

.CODE
; 2. Main entry point called by main.asm
TTT_START PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI
    PUSH DI

    TTT_NEW_GAME:
        CALL TTT_RESET          ; Reset board, turn, and score

    TTT_LOOP:
        CALL TTT_DRAW           ; Render grid and HUD
        CALL TTT_INPUT          ; Read and validate key press
        CMP AL, 1Bh             ; ESC key pressed?
        JE TTT_EXIT
        
        ; Update state and check win/loss conditions
        XOR AH, AH
        MOV SI, AX
        MOV BL, TTT_TURN
        MOV TTT_BOARD[SI], BL
        INC TTT_MOVES

        CALL TTT_CHECK_WIN
        CMP AL, 0
        JNE TTT_HANDLE_WIN

        CMP TTT_MOVES, 9
        JE TTT_HANDLE_DRAW

        CMP TTT_TURN, 'X'
        JE TTT_SET_O
        MOV TTT_TURN, 'X'
        JMP TTT_LOOP

        TTT_SET_O:
            MOV TTT_TURN, 'O'
            JMP TTT_LOOP

        TTT_HANDLE_WIN:
            MOV TTT_WIN_CHAR, AL        ; Write winning char ('X' or 'O') into message
            CALL TTT_DRAW               ; Redraw board with winning move
            MOV DH, 16
            MOV DL, 20
            CALL UTL_SET_CURSOR
            LEA DX, TTT_WIN_MSG
            MOV AH, 09h
            INT 21h
            JMP TTT_END_PROMPT

        TTT_HANDLE_DRAW:
            CALL TTT_DRAW               ; Redraw full board
            MOV DH, 16
            MOV DL, 20
            CALL UTL_SET_CURSOR
            LEA DX, TTT_DRAW_MESSAGE
            MOV AH, 09h
            INT 21h

        TTT_END_PROMPT:
            MOV AH, 00h
            INT 16h                     ; Wait for any key
            CMP AL, 1Bh                 ; ESC pressed?
            JE TTT_EXIT
            JMP TTT_NEW_GAME            ; Any other key -> replay

        
    TTT_EXIT:
        MOV AX, 0003h               ; Clear screen before returning to HUB_MENU
        INT 10h

        POP DI
        POP SI
        POP DX
        POP CX
        POP BX
        POP AX
        RET                     ; Return cleanly to HUB_MENU
TTT_START ENDP

; 3. Private helper procedures
TTT_RESET PROC
    ; Restore initial values
    PUSH AX
    PUSH CX 
    PUSH SI

    MOV AX, 0003H
    INT 10H

    XOR SI, SI
    MOV AL, '1'
    MOV CX, 9

    TTT_RESET_LOOP:
        MOV TTT_BOARD[SI], AL
        INC AL
        INC SI
        LOOP TTT_RESET_LOOP
    MOV TTT_TURN, 'X'
    MOV TTT_MOVES, 0

    POP SI
    POP CX
    POP AX    
    RET
TTT_RESET ENDP

TTT_DRAW PROC
    ; Render playfield using UTL_SET_CURSOR
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    MOV DH, 2
    MOV DL, 24
    CALL UTL_SET_CURSOR
    LEA DX, TTT_TITLE
    MOV AH, 09H
    INT 21H

    MOV DH, 4
    MOV DL, 32
    CALL UTL_SET_CURSOR
    LEA DX, TTT_CURRENT_TURN
    MOV AH, 09H
    INT 21H

    MOV AL, TTT_TURN
    MOV BL, 0CH
    CMP AL, 'X'
    JE TTT_PRINT_HUD_TURN
    MOV BL, 0BH

    TTT_PRINT_HUD_TURN:
        MOV AH, 09H
        MOV BH, 00H
        MOV CX, 1
        INT 10H

    LEA SI, TTT_BOARD
    MOV DH, 8
    MOV CX, 3

    TTT_DRAW_ROW:
        PUSH CX
        MOV DL, 35
        CALL UTL_SET_CURSOR
        MOV CX, 3

    TTT_DRAW_COL:
        MOV AL, [SI]
        MOV BL, 07H

        CMP AL, 'X'
        JNE TTT_CHECK_O_COLOR
        MOV BL, 0Ch             ; Light Red for 'X'
        JMP TTT_PRINT_CELL

        TTT_CHECK_O_COLOR:
            CMP AL, 'O'
            JNE TTT_PRINT_CELL
            MOV BL, 0Bh         ; Light Cyan for 'O'

        TTT_PRINT_CELL:
            PUSH CX
            MOV AH, 09h             ; BIOS write char with color attribute
            MOV BH, 00h
            MOV CX, 1
            INT 10h
            POP CX

            MOV DL, AL              ; Advance cursor 1 column forward
            MOV AH, 02h
            INT 21h

        CMP CX, 1
        JE TTT_SKIP_SEP
        MOV DL, ' '
        INT 21h
        MOV DL, '|'
        INT 21h
        MOV DL, ' '
        INT 21h

    TTT_SKIP_SEP:
        INC SI
        LOOP TTT_DRAW_COL

        POP CX
        ADD DH, 2
        LOOP TTT_DRAW_ROW

    POP SI
    POP DX
    POP CX
    POP BX
    POP AX 
    RET
TTT_DRAW ENDP

TTT_INPUT PROC
    ; Handle keyboard input (INT 16h)
    PUSH BX
    PUSH SI

    TTT_INPUT_WAIT:
        MOV AH, 00H
        INT 16H
        CMP AL, 1BH
        JE TTT_INPUT_DONE

        CMP AL, '1'
        JB TTT_INPUT_WAIT
        CMP AL, '9'
        JA TTT_INPUT_WAIT

        SUB AL, '1'
        XOR AH, AH
        MOV SI, AX

        MOV BL, TTT_BOARD[SI]
        CMP BL, 'X'
        JE TTT_INPUT_WAIT
        CMP BL, 'O'
        JE TTT_INPUT_WAIT

    TTT_INPUT_DONE:
        POP SI
        POP BX
        RET
TTT_INPUT ENDP

TTT_CHECK_WIN PROC
    ; Handles win position checking
    PUSH BX
    PUSH CX
    PUSH SI
    
    LEA SI, TTT_WIN_LIST
    MOV CX, 8
    XOR BH, BH

    TTT_WIN_LOOP:
        MOV BL, [SI]
        MOV AL, TTT_BOARD[BX]
        
        MOV BL, [SI+1]
        CMP AL, TTT_BOARD[BX]
        JNE TTT_NEXT_LINE

        MOV BL, [SI+2]
        CMP AL, TTT_BOARD[BX]
        JE TTT_WIN_FOUND
    
    TTT_NEXT_LINE:
        ADD SI, 3
        LOOP TTT_WIN_LOOP
        MOV AL, 0

    TTT_WIN_FOUND:
        POP SI
        POP CX
        POP BX
        RET

TTT_CHECK_WIN ENDP
