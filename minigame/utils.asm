; ============================================================================
; utils.inc - Shared 80x25 Text-Mode Utility Procedures (8086 Assembly)
; ============================================================================

.DATA
    UTL_RAND_SEED   DW 0        ; Persistent PRNG state mixed with BIOS ticks

.CODE

; ----------------------------------------------------------------------------
; UTL_CLEAR_SCREEN
; Clears the 80x25 screen (INT 10h, AH=06h), resets attributes to default
; light gray on black (07h), and moves the cursor to (0, 0).
; Inputs:  None
; Outputs: None (all registers preserved)
; ----------------------------------------------------------------------------
UTL_CLEAR_SCREEN PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH BP

    MOV AX, 0600h               ; AH=06h (scroll up), AL=00h (clear full window)
    MOV BH, 07h                 ; Default attribute: light gray on black
    MOV CX, 0000h               ; Upper-left: row 0, col 0
    MOV DX, 184Fh               ; Lower-right: row 24 (18h), col 79 (4Fh)
    INT 10h

    ; Move cursor back to top-left (0, 0)
    MOV AH, 02h                 ; BIOS set cursor position
    MOV BH, 00h                 ; Video page 0
    MOV DX, 0000h               ; DH=0 (row), DL=0 (col)
    INT 10h

    POP BP
    POP DX
    POP CX
    POP BX
    POP AX
    RET
UTL_CLEAR_SCREEN ENDP

; ----------------------------------------------------------------------------
; UTL_SET_CURSOR
; Moves the cursor to (DH, DL) on video page 0 (INT 10h, AH=02h).
; Inputs:  DH = Row (0-24), DL = Col (0-79)
; Outputs: None (all registers preserved)
; ----------------------------------------------------------------------------
UTL_SET_CURSOR PROC
    PUSH AX
    PUSH BX
    PUSH DX

    MOV AH, 02h                 ; BIOS set cursor position
    MOV BH, 00h                 ; Video page 0
    INT 10h                     ; Uses DH = row, DL = col

    POP DX
    POP BX
    POP AX
    RET
UTL_SET_CURSOR ENDP

; ----------------------------------------------------------------------------
; UTL_DELAY
; Pauses execution for CX BIOS clock ticks (~55 ms per tick, 18.2 ticks/sec)
; via INT 1Ah, AH=00h so timing stays consistent across DOSBox and emu8086.
; Examples: CX=1 (~55 ms), CX=2 (~110 ms), CX=3 (~165 ms), CX=18 (~1 sec).
; Inputs:  CX = Delay count in BIOS clock ticks (0 returns immediately)
; Outputs: None (all registers preserved)
; ----------------------------------------------------------------------------
UTL_DELAY PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH SI

    CMP CX, 0                   ; 0 ticks -> return immediately
    JE  UTL_DELAY_DONE

    MOV SI, CX                  ; SI = remaining ticks to wait

    MOV AH, 00h
    INT 1Ah                     ; Read initial BIOS tick count into CX:DX
    MOV BX, DX                  ; BX = last observed tick count

UTL_DELAY_WAIT:
    MOV AH, 00h
    INT 1Ah                     ; Poll current tick count into CX:DX
    CMP DX, BX                  ; Has the tick counter changed?
    JE  UTL_DELAY_WAIT          ; Not yet -> keep waiting

    MOV BX, DX                  ; Update last observed tick
    DEC SI                      ; One tick elapsed
    JNZ UTL_DELAY_WAIT          ; Keep waiting until CX ticks pass

UTL_DELAY_DONE:
    POP SI
    POP DX
    POP CX
    POP BX
    POP AX
    RET
UTL_DELAY ENDP

; ----------------------------------------------------------------------------
; UTL_RANDOM
; Returns a pseudo-random integer in [0, BL-1] using BIOS clock ticks
; (INT 1Ah, AH=00h) mixed into a 16-bit LCG so back-to-back calls within the
; same ~55 ms tick still produce different numbers.
; Inputs:  BL = Max value (exclusive, 1-255; returns 0 safely if BL = 0)
; Outputs: AL = Random number 0 to BL-1 (all other registers, incl. AH,
;               are preserved)
; ----------------------------------------------------------------------------
UTL_RANDOM PROC
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH AX                     ; Preserve caller's AH

    CMP BL, 0                   ; Guard against divide-by-zero
    JE  UTL_RAND_ZERO

    MOV AH, 00h
    INT 1Ah                     ; CX:DX = BIOS clock ticks since midnight

    XOR DX, CX                  ; Mix upper and lower tick words
    SHL DX, 1                   ; Keep tick offset even (full 65536 LCG period)
    MOV AX, UTL_RAND_SEED
    ADD AX, DX                  ; Mix clock ticks into persistent seed

    MOV DX, 25173               ; LCG multiplier (a mod 4 = 1)
    MUL DX                      ; DX:AX = AX * 25173
    ADD AX, 13849               ; LCG increment (odd)
    MOV UTL_RAND_SEED, AX       ; Save updated seed

    XCHG AL, AH                 ; Move better-mixed high byte into low bits
    XOR DX, DX                  ; Clear DX for 16-bit unsigned division
    XOR BH, BH                  ; BX = 00BLh (1..255)
    DIV BX                      ; AX = quotient, DX = remainder (0..BL-1)
    JMP UTL_RAND_DONE

UTL_RAND_ZERO:
    XOR DL, DL                  ; Safe fallback if BL = 0

UTL_RAND_DONE:
    POP AX                      ; Restore caller's AH
    MOV AL, DL                  ; Return random value in AL
    POP DX
    POP CX
    POP BX
    RET
UTL_RANDOM ENDP

; ----------------------------------------------------------------------------
; UTL_PRINT_NUM
; Prints an unsigned 16-bit integer (0-65535) in decimal at the current cursor
; position using DOS character output (INT 21h, AH=02h).
; Inputs:  AX = Unsigned integer (0-65535)
; Outputs: None (all registers preserved)
; ----------------------------------------------------------------------------
UTL_PRINT_NUM PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX

    MOV BX, 10                  ; Base-10 divisor
    XOR CX, CX                  ; Digit count = 0

UTL_PNUM_DIV:
    XOR DX, DX                  ; Clear high word for 32/16-bit unsigned divide
    DIV BX                      ; AX = quotient, DX = remainder (0..9)
    PUSH DX                     ; Save digit (least significant first)
    INC CX                      ; Increment digit count
    TEST AX, AX                 ; Quotient == 0?
    JNZ UTL_PNUM_DIV

UTL_PNUM_PRINT:
    POP DX                      ; Pop digits (most significant first)
    ADD DL, '0'                 ; Convert 0..9 -> '0'..'9'
    MOV AH, 02h                 ; DOS print character in DL
    INT 21h
    LOOP UTL_PNUM_PRINT

    POP DX
    POP CX
    POP BX
    POP AX
    RET
UTL_PRINT_NUM ENDP