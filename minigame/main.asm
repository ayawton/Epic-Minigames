.MODEL SMALL
.STACK 100h

.DATA
    ; --- Retro Arcade Cabinet Layout & Color Constants ---
    HUB_ATTR_FRAME  EQU 0Bh         ; Bright Cyan cabinet bezel
    HUB_ATTR_SUB    EQU 0Fh         ; Bright White marquee subtitle
    HUB_ATTR_DIM    EQU 07h         ; Light Gray inactive menu item
    HUB_ATTR_SEL    EQU 1Eh         ; Bright Yellow on Navy active selection bar
    HUB_ATTR_BOX    EQU 03h         ; Cyan cartridge preview box border
    HUB_ATTR_INFO   EQU 0Ah         ; Retro Phosphor Green preview text
    HUB_ATTR_KEY    EQU 0Eh         ; Yellow control hints

    ; --- 5-row Neon Marquee Logo ('#' -> solid block, ' ' -> blank) ---
    HUB_LOGO_R0     DB ' ###   ####    ####   ###   ####   #####', 0
    HUB_LOGO_R1     DB '#   #  #   #  #      #   #  #   #  #    ', 0
    HUB_LOGO_R2     DB '#####  ####   #      #####  #   #  #### ', 0
    HUB_LOGO_R3     DB '#   #  #  #   #      #   #  #   #  #    ', 0
    HUB_LOGO_R4     DB '#   #  #   #   ####  #   #  ####   #####', 0
    HUB_LOGO_ROWS   DW OFFSET HUB_LOGO_R0, OFFSET HUB_LOGO_R1, OFFSET HUB_LOGO_R2
                    DW OFFSET HUB_LOGO_R3, OFFSET HUB_LOGO_R4
    HUB_LOGO_COLS   DB 0Eh, 0Eh, 0Ch, 0Ch, 0Dh ; Yellow -> Red -> Magenta gradient

    ; --- Cabinet Marquee & Footer Strings ---
    HUB_STR_SUB     DB '* * *  8086 RETRO MINIGAME CABINET  * * *', 0
    HUB_STR_SELECT  DB 'SELECT CARTRIDGE:', 0
    HUB_STR_FREE    DB '[ FREE PLAY ]', 0
    HUB_STR_BOX_TOP DB 0DAh, 0C4h, ' CARTRIDGE INFO ', 0
    HUB_STR_COIN    DB '>>>  INSERT COIN / PRESS ENTER TO PLAY  <<<', 0
    HUB_STR_KEYS    DB '[UP/DN or W/S] Select   [ENTER/1-4] Launch   [ESC] Quit', 0
    HUB_STR_1UP     DB '1UP: READY', 0
    HUB_STR_CREDITS DB 'CREDITS: 01', 0

    ; --- Selectable Menu Items (4 fixed-width 63-char rows, cols 9..71) ---
    HUB_OPT_0       DB '  [1] SNAKE II        - Nokia 3310 Monochrome LCD Classic      ', 0
    HUB_OPT_1       DB '  [2] TIC-TAC-TOE     - 2-Player X vs O Strategy Duel          ', 0
    HUB_OPT_2       DB '  [3] SPACEWAR        - Galaga-Style Formation Shooter          ', 0
    HUB_OPT_3       DB '  [4] EXIT TO DOS     - Power Off Arcade Cabinet               ', 0
    HUB_OPTS        DW OFFSET HUB_OPT_0, OFFSET HUB_OPT_1
                    DW OFFSET HUB_OPT_2, OFFSET HUB_OPT_3

    ; --- Cartridge Preview Descriptions & Controls (per selected item) ---
    HUB_DESC_0      DB 'Nokia 3310 classic! Eat apples, grow longer, avoid walls/self.', 0
    HUB_DESC_1      DB 'Classic 3x3 grid duel! Take turns placing X and O to win.     ', 0
    HUB_DESC_2      DB 'Blast formations, dodge diving aliens and enemy fire!       ', 0
    HUB_DESC_3      DB 'Shut down the 8086 Arcade Cabinet and return cleanly to DOS.  ', 0
    HUB_DESCS       DW OFFSET HUB_DESC_0, OFFSET HUB_DESC_1
                    DW OFFSET HUB_DESC_2, OFFSET HUB_DESC_3

    HUB_CTRL_0      DB 'Controls: Arrows/WASD = Move | R = Restart | ESC = Back       ', 0
    HUB_CTRL_1      DB 'Controls: Keys 1-9 = Place Mark | ESC = Back to Arcade Menu   ', 0
    HUB_CTRL_2      DB 'Controls: Arrows/A-D = Move | Space = Fire | R = Retry | ESC  ', 0
    HUB_CTRL_3      DB 'Action  : Press ENTER, SPACE, 4, or ESC to exit to DOS.       ', 0
    HUB_CTRLS       DW OFFSET HUB_CTRL_0, OFFSET HUB_CTRL_1
                    DW OFFSET HUB_CTRL_2, OFFSET HUB_CTRL_3

    HUB_INTRO_ROW0 DB '#   # ##### #   # ####  #   #        ####  ###  #   # #####  ####', 0
    HUB_INTRO_ROW1 DB '#   # #     ##  # #   #  # #        #     #   # ## ## #     #    ', 0
    HUB_INTRO_ROW2 DB '##### ####  # # # ####    #         # ### ##### # # # ####   ### ', 0
    HUB_INTRO_ROW3 DB '#   # #     #  ## #  #    #         #   # #   # #   # #         #', 0
    HUB_INTRO_ROW4 DB '#   # ##### #   # #   #   #          #### #   # #   # ##### #### ', 0
    HUB_INTRO_ROWS DW OFFSET HUB_INTRO_ROW0, OFFSET HUB_INTRO_ROW1, OFFSET HUB_INTRO_ROW2
                   DW OFFSET HUB_INTRO_ROW3, OFFSET HUB_INTRO_ROW4
    HUB_INTRO_TITLE DB 'Presents', 0
    HUB_INTRO_TAG DB 'SMALL GAMES. BIG FUN.', 0
    HUB_INTRO_COLORS DB 0Bh, 0Bh, 0Fh, 0Eh, 0Dh
    HUB_INTRO_LOAD DB 'POWERING UP THE ARCADE...', 0
    HUB_INTRO_SKIP DB '[ PRESS ANY KEY TO SKIP ]', 0

    ; --- Marquee Animation Palette & Runtime State ---
    HUB_PULSE_PAL   DB 0Eh, 0Eh, 0Fh, 0Bh      ; Yellow -> White -> Cyan pulse
    HUB_SEL         DB 0                       ; Selected item (0..3)
    HUB_TICK        DW 0                       ; Last BIOS 18.2 Hz tick
    HUB_ANIM_CLK    DB 0                       ; Attract-mode animation phase

.CODE
MAIN PROC
    MOV AX, @DATA
    MOV DS, AX

    CALL HUB_INTRO                 ; Play only once at startup

HUB_MENU_START:
    CALL HUB_INIT_SCREEN
    CALL HUB_DRAW_MENU

HUB_MENU_LOOP:
    CALL HUB_INPUT
    CMP AL, 1                       ; 1 = Launch selected cartridge
    JE  HUB_DISPATCH
    CMP AL, 2                       ; 2 = Exit to DOS
    JE  EXIT_PROG

    ; Non-blocking BIOS tick poll for attract-mode marquee pulse
    MOV AH, 00h
    INT 1Ah
    CMP DX, HUB_TICK
    JE  HUB_MENU_LOOP
    MOV HUB_TICK, DX

    INC HUB_ANIM_CLK
    TEST HUB_ANIM_CLK, 03h          ; Pulse every ~220 ms
    JNZ HUB_MENU_LOOP
    CALL HUB_DRAW_ATTRACT
    JMP HUB_MENU_LOOP

HUB_DISPATCH:
    MOV AL, HUB_SEL
    CMP AL, 0
    JE  HUB_PLAY_SNAKE
    CMP AL, 1
    JE  HUB_PLAY_TTT
    CMP AL, 2
    JE  HUB_PLAY_SPACEWAR
    JMP EXIT_PROG                   ; Selection 3 = Exit to DOS

HUB_PLAY_SNAKE:
    CALL SNK_START
    JMP HUB_MENU_START              ; Return cleanly to Arcade Menu on Esc

HUB_PLAY_TTT:
    CALL TTT_START
    JMP HUB_MENU_START

HUB_PLAY_SPACEWAR:
    CALL GW_START
    JMP HUB_MENU_START

EXIT_PROG:
    MOV AX, 0003h                   ; Restore clean 80x25 text mode & cursor
    INT 10h
    MOV AH, 4Ch
    INT 21h
MAIN ENDP

; ============================================================================
; HUB_INIT_SCREEN - Sets 80x25 text mode, hides cursor, flushes stale keys
; ============================================================================
HUB_INIT_SCREEN PROC
    MOV AX, 0003h
    INT 10h
    MOV AX, 0B800h
    MOV ES, AX

    MOV AH, 01h                     ; Hide hardware blinking cursor
    MOV CH, 20h
    MOV CL, 00h
    INT 10h

HUB_FLUSH_LOOP:
    MOV AH, 01h
    INT 16h
    JZ  HUB_INIT_SYNC
    MOV AH, 00h
    INT 16h
    JMP HUB_FLUSH_LOOP

HUB_INIT_SYNC:
    MOV AH, 00h
    INT 1Ah
    MOV HUB_TICK, DX
    RET
HUB_INIT_SCREEN ENDP

; ============================================================================
; Startup title reveal and loading bar (~5 seconds total). Any key skips.
HUB_INTRO PROC
    CALL HUB_INIT_SCREEN
    CALL HGA_START                 ; Voice plays alongside the animation
    CALL HGA_DRAW_STATUS           ; Explain missing file/hardware on screen
    MOV DH, 19
    MOV DL, 27
    MOV BL, HUB_ATTR_DIM
    MOV SI, OFFSET HUB_INTRO_SKIP
    CALL HUB_TEXT

    XOR BP, BP
HUB_INTRO_BIG_ROW:
    MOV BX, BP
    SHL BX, 1
    MOV SI, HUB_INTRO_ROWS[BX]
    MOV DX, BP
    MOV DH, DL
    ADD DH, 6
    MOV DL, 7                      ; 65-column title centered in 80 columns
    MOV BX, BP
    MOV BL, HUB_INTRO_COLORS[BX]
HUB_INTRO_BIG_CHAR:
    LODSB
    OR AL, AL
    JZ HUB_INTRO_BIG_NEXT
    CMP AL, '#'
    JNE HUB_INTRO_BIG_PUT
    MOV AL, 0DBh
HUB_INTRO_BIG_PUT:
    CALL HUB_CELL
    INC DL
    JMP HUB_INTRO_BIG_CHAR
HUB_INTRO_BIG_NEXT:
    MOV CX, 4
    CALL UTL_DELAY
    MOV AH, 01h
    INT 16h
    JZ HUB_INTRO_BIG_CONTINUE
    JMP HUB_INTRO_DONE
HUB_INTRO_BIG_CONTINUE:
    INC BP
    CMP BP, 5
    JB HUB_INTRO_BIG_ROW
    MOV DH, 12
    MOV DL, 36
    MOV BL, HUB_ATTR_SUB
    MOV SI, OFFSET HUB_INTRO_TITLE
    CALL HUB_TEXT
    MOV DH, 3
    MOV DL, 30
    MOV BL, HUB_ATTR_INFO
    MOV SI, OFFSET HUB_INTRO_TAG
    CALL HUB_TEXT
    MOV DH, 14
    MOV DL, 27
    MOV BL, HUB_ATTR_INFO
    MOV SI, OFFSET HUB_INTRO_LOAD
    CALL HUB_TEXT
    MOV DH, 16
    MOV DL, 23
    MOV BL, HUB_ATTR_BOX
    MOV AL, '['
    CALL HUB_CELL
    MOV DL, 56
    MOV AL, ']'
    CALL HUB_CELL
    MOV DL, 24
    MOV AL, 0B0h
    MOV CX, 32
    CALL HUB_HLINE

    XOR BP, BP
HUB_INTRO_FILL:
    CALL HUB_INTRO_SPARKLE
    MOV DX, BP
    ADD DL, 24
    MOV DH, 16
    MOV BL, HUB_ATTR_FRAME
    MOV AL, 0DBh
    CALL HUB_CELL
    MOV CX, 2                     ; 64 ticks + 20 reveal + 6 pause = ~5 sec
    CALL UTL_DELAY
    MOV AH, 01h
    INT 16h
    JNZ HUB_INTRO_DONE
    INC BP
    CMP BP, 32
    JB HUB_INTRO_FILL
    MOV CX, 6
    CALL UTL_DELAY
HUB_INTRO_DONE:
    CALL HGA_STOP                  ; Also stops audio immediately when skipped
    ; Menu initialization clears the screen and consumes the skip key.
    RET
HUB_INTRO ENDP

; Alternate diamond/star lights and pulse the producer credit while loading.
; Preserve the loading counter BP and the caller's drawing registers.
HUB_INTRO_SPARKLE PROC
    PUSH AX
    PUSH BX
    PUSH DX
    PUSH SI
    MOV BX, BP
    AND BX, 3
    MOV BL, HUB_PULSE_PAL[BX]
    MOV AL, 04h                    ; CP437 diamond
    TEST BP, 2
    JZ HUB_INTRO_SPARK_DRAW
    MOV AL, '*'
HUB_INTRO_SPARK_DRAW:
    MOV DH, 5
    MOV DL, 5
    CALL HUB_CELL
    MOV DH, 11
    MOV DL, 74
    CALL HUB_CELL
    XOR AL, 2Eh                    ; Swap diamond (04h) and star (2Ah)
    MOV DH, 11
    MOV DL, 5
    CALL HUB_CELL
    MOV DH, 5
    MOV DL, 74
    CALL HUB_CELL
    MOV DH, 12
    MOV DL, 36
    MOV SI, OFFSET HUB_INTRO_TITLE
    CALL HUB_TEXT
    POP SI
    POP DX
    POP BX
    POP AX
    RET
HUB_INTRO_SPARKLE ENDP

; HUB_INPUT - Reads arrow/WASD/number/Enter keys
; Returns: AL = 0 (stay), 1 (launch HUB_SEL), 2 (exit to DOS)
; ============================================================================
HUB_INPUT PROC
    MOV AH, 01h
    INT 16h
    JNZ HUB_IN_READ
    XOR AL, AL
    RET

HUB_IN_READ:
    MOV AH, 00h
    INT 16h

    CMP AL, 1Bh                     ; ESC -> Exit to DOS
    JNE HUB_IN_CHK_CR
    MOV AL, 2
    RET
HUB_IN_CHK_CR:
    CMP AL, 0Dh                     ; ENTER -> Launch selected
    JE  HUB_IN_LAUNCH
    CMP AL, ' '                     ; SPACE -> Launch selected
    JE  HUB_IN_LAUNCH

    CMP AH, 48h                     ; Up arrow
    JE  HUB_IN_UP
    CMP AH, 50h                     ; Down arrow
    JE  HUB_IN_DOWN

    CMP AL, '1'                     ; Direct launch keys '1'..'4'
    JB  HUB_IN_ALPHA
    CMP AL, '4'
    JA  HUB_IN_ALPHA
    SUB AL, '1'
    MOV HUB_SEL, AL
    CALL HUB_DRAW_LIST
    CALL HUB_DRAW_INFO
HUB_IN_LAUNCH:
    MOV AL, 1
    RET

HUB_IN_ALPHA:
    OR  AL, 20h
    CMP AL, 'w'
    JE  HUB_IN_UP
    CMP AL, 's'
    JE  HUB_IN_DOWN
    CMP AL, 'q'
    JNE HUB_IN_NONE
    MOV AL, 2
    RET
HUB_IN_NONE:
    XOR AL, AL
    RET

HUB_IN_UP:
    CMP HUB_SEL, 0
    JNE HUB_IN_DEC
    MOV HUB_SEL, 3
    JMP HUB_IN_MOVED
HUB_IN_DEC:
    DEC HUB_SEL
    JMP HUB_IN_MOVED

HUB_IN_DOWN:
    CMP HUB_SEL, 3
    JB  HUB_IN_INC
    MOV HUB_SEL, 0
    JMP HUB_IN_MOVED
HUB_IN_INC:
    INC HUB_SEL

HUB_IN_MOVED:
    CALL HUB_DRAW_LIST
    CALL HUB_DRAW_INFO
    XOR AL, AL
    RET
HUB_INPUT ENDP

; ============================================================================
; HUB_DRAW_MENU - Renders static arcade cabinet bezel, marquee, list & info
; ============================================================================
HUB_DRAW_MENU PROC
    CLD
    XOR DI, DI
    MOV AX, 0720h                   ; Clear 80x25 screen
    MOV CX, 2000
    REP STOSW

    ; Cabinet top/bottom frame & mid dividers (cols 4..75)
    MOV DH, 0
    MOV AL, 0C9h
    MOV AH, 0BBh
    CALL HUB_DRAW_DIVIDER

    MOV DH, 7
    MOV AL, 0CCh
    MOV AH, 0B9h
    CALL HUB_DRAW_DIVIDER

    MOV DH, 21
    CALL HUB_DRAW_DIVIDER

    MOV DH, 24
    MOV AL, 0C8h
    MOV AH, 0BCh
    CALL HUB_DRAW_DIVIDER

    ; Cabinet vertical side rails (rows 1..23, skipping divider rows 7 & 21)
    MOV DH, 1
    MOV BL, HUB_ATTR_FRAME
HUB_SIDE_LOOP:
    CMP DH, 7
    JE  HUB_SIDE_NEXT
    CMP DH, 21
    JE  HUB_SIDE_NEXT
    MOV AL, 0BAh
    MOV DL, 4
    CALL HUB_CELL
    MOV DL, 75
    CALL HUB_CELL
HUB_SIDE_NEXT:
    INC DH
    CMP DH, 24
    JB  HUB_SIDE_LOOP

    ; 5-row neon gradient ARCADE logo (rows 1..5, starting at col 20)
    XOR SI, SI
HUB_LOGO_LOOP:
    MOV BX, SI
    MOV AL, HUB_LOGO_COLS[BX]
    SHL BX, 1
    MOV DI, HUB_LOGO_ROWS[BX]
    MOV BX, SI
    MOV DH, BL
    ADD DH, 1
    PUSH SI
    MOV SI, DI
    MOV BL, AL
    CALL HUB_DRAW_LOGO_LINE
    POP SI
    INC SI
    CMP SI, 5
    JB  HUB_LOGO_LOOP

    ; Marquee subtitle & header row
    MOV DH, 6
    MOV DL, 19
    MOV BL, HUB_ATTR_SUB
    MOV SI, OFFSET HUB_STR_SUB
    CALL HUB_TEXT

    MOV DH, 8
    MOV DL, 8
    MOV BL, 0Eh
    MOV SI, OFFSET HUB_STR_SELECT
    CALL HUB_TEXT
    MOV DL, 58
    MOV BL, 0Ah
    MOV SI, OFFSET HUB_STR_FREE
    CALL HUB_TEXT

    ; Cartridge info inner box (rows 15..18, cols 7..72)
    MOV BL, HUB_ATTR_BOX
    MOV DH, 15
    MOV DL, 7
    MOV SI, OFFSET HUB_STR_BOX_TOP
    CALL HUB_TEXT
    MOV DL, 25
    MOV AL, 0C4h
    MOV CX, 47
    CALL HUB_HLINE
    MOV DL, 72
    MOV AL, 0BFh
    CALL HUB_CELL

    MOV DH, 16
    MOV AL, 0B3h
    MOV DL, 7
    CALL HUB_CELL
    MOV DL, 72
    CALL HUB_CELL
    MOV DH, 17
    MOV DL, 7
    CALL HUB_CELL
    MOV DL, 72
    CALL HUB_CELL

    MOV DH, 18
    MOV DL, 7
    MOV AL, 0C0h
    CALL HUB_CELL
    INC DL
    MOV AL, 0C4h
    MOV CX, 64
    CALL HUB_HLINE
    MOV DL, 72
    MOV AL, 0D9h
    CALL HUB_CELL

    ; Bottom control bar & arcade 1UP/Credits footer
    MOV DH, 22
    MOV DL, 12
    MOV BL, HUB_ATTR_KEY
    MOV SI, OFFSET HUB_STR_KEYS
    CALL HUB_TEXT

    MOV DH, 23
    MOV DL, 8
    MOV BL, 0Ah
    MOV SI, OFFSET HUB_STR_1UP
    CALL HUB_TEXT
    MOV DL, 60
    MOV BL, 0Eh
    MOV SI, OFFSET HUB_STR_CREDITS
    CALL HUB_TEXT

    CALL HUB_DRAW_LIST
    CALL HUB_DRAW_INFO
    CALL HUB_DRAW_ATTRACT
    RET
HUB_DRAW_MENU ENDP

; Draws one horizontal cabinet bar at row DH (AL=left corner, AH=right corner)
HUB_DRAW_DIVIDER PROC
    PUSH AX
    MOV BL, HUB_ATTR_FRAME
    MOV DL, 4
    CALL HUB_CELL
    INC DL
    PUSH AX
    MOV AL, 0CDh
    MOV CX, 70
    CALL HUB_HLINE
    POP AX
    MOV AL, AH
    MOV DL, 75
    CALL HUB_CELL
    POP AX
    RET
HUB_DRAW_DIVIDER ENDP

; Renders one row of the pixel-art ARCADE logo ('#' -> block 0DBh)
HUB_DRAW_LOGO_LINE PROC
    CLD
    MOV DL, 20
HUB_DL_CHAR:
    LODSB
    CMP AL, 0
    JE  HUB_DL_DONE
    CMP AL, '#'
    JNE HUB_DL_PUT
    MOV AL, 0DBh
HUB_DL_PUT:
    CALL HUB_CELL
    INC DL
    JMP HUB_DL_CHAR
HUB_DL_DONE:
    RET
HUB_DRAW_LOGO_LINE ENDP

; ============================================================================
; HUB_DRAW_LIST - Renders the 4 selectable cartridge rows (rows 10..13)
; ============================================================================
HUB_DRAW_LIST PROC
    XOR BX, BX
HUB_LST_LOOP:
    MOV DH, BL
    ADD DH, 10
    MOV DL, 8
    MOV AH, HUB_ATTR_DIM
    MOV AL, ' '
    CMP BL, HUB_SEL
    JNE HUB_LST_PUT
    MOV AH, HUB_ATTR_SEL
    MOV AL, 10h                     ; '>' pointer glyph for selected row
HUB_LST_PUT:
    PUSH BX
    SHL BX, 1
    MOV SI, HUB_OPTS[BX]
    MOV BL, AH
    CALL HUB_CELL
    INC DL
    CALL HUB_TEXT
    POP BX
    INC BX
    CMP BX, 4
    JB  HUB_LST_LOOP
    RET
HUB_DRAW_LIST ENDP

; ============================================================================
; HUB_DRAW_INFO - Updates cartridge preview description & controls (rows 16..17)
; ============================================================================
HUB_DRAW_INFO PROC
    XOR BH, BH
    MOV BL, HUB_SEL
    SHL BX, 1
    MOV SI, HUB_DESCS[BX]
    MOV DI, HUB_CTRLS[BX]
    MOV DH, 16
    MOV DL, 9
    MOV BL, HUB_ATTR_INFO
    CALL HUB_TEXT
    MOV DH, 17
    MOV DL, 9
    MOV BL, 0Fh
    MOV SI, DI
    CALL HUB_TEXT
    RET
HUB_DRAW_INFO ENDP

; ============================================================================
; HUB_DRAW_ATTRACT - Pulses the INSERT COIN banner & marquee corner lamps
; ============================================================================
HUB_DRAW_ATTRACT PROC
    XOR BH, BH
    MOV BL, HUB_ANIM_CLK
    SHR BL, 1
    SHR BL, 1
    AND BL, 03h
    MOV BL, HUB_PULSE_PAL[BX]
    MOV DH, 20
    MOV DL, 18
    MOV SI, OFFSET HUB_STR_COIN
    CALL HUB_TEXT

    ; Toggle alternating corner marquee lamps (* / space) on rows 1 & 5
    MOV AL, 0Fh
    TEST HUB_ANIM_CLK, 04h
    JZ  HUB_LAMP_DRAW
    MOV AL, ' '
HUB_LAMP_DRAW:
    MOV BL, 0Eh
    MOV DH, 1
    MOV DL, 8
    CALL HUB_CELL
    MOV DL, 71
    CALL HUB_CELL
    MOV DH, 5
    MOV DL, 8
    CALL HUB_CELL
    MOV DL, 71
    CALL HUB_CELL
    RET
HUB_DRAW_ATTRACT ENDP

; ============================================================================
; Low-level 0B800h Text Video Primitives (HUB_CELL, HUB_HLINE, HUB_TEXT)
; ============================================================================
HUB_CELL PROC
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
HUB_CELL ENDP

HUB_HLINE PROC
    PUSH CX
    PUSH DX
HUB_HL_LOOP:
    CALL HUB_CELL
    INC DL
    LOOP HUB_HL_LOOP
    POP DX
    POP CX
    RET
HUB_HLINE ENDP

HUB_TEXT PROC
    CLD
HUB_TXT_LOOP:
    LODSB
    CMP AL, 0
    JE  HUB_TXT_DONE
    CALL HUB_CELL
    INC DL
    JMP HUB_TXT_LOOP
HUB_TXT_DONE:
    RET
HUB_TEXT ENDP

; Pull in shared helpers and game modules
INCLUDE utils.asm
INCLUDE intaud.inc
INCLUDE snake.inc
INCLUDE ttt.inc
INCLUDE spshoot.inc

; End markers used to retain all EXE segments when allocating audio memory.
.DATA
HGA_DATA_END LABEL BYTE
.CODE
HGA_CODE_END LABEL BYTE
END MAIN
