; Optional Sound Blaster 8-bit DMA voice for the startup intro.
; HENRY.RAW: unsigned mono PCM, 11025 Hz, 40662 bytes.
; Tries ports 220h/240h, DMA 1. Reports startup failures on the intro.
.DATA
HGA_FILE DB 'HENRY.RAW',0
HGA_PATH DB 128 DUP (0)
HGA_HANDLE DW 0FFFFh
HGA_ALLOC DW 0
HGA_BUFFER DW 0
HGA_BASE DW 220h
HGA_ACTIVE DB 0
HGA_PIC DB 0
HGA_STATUS DB 1
HGA_MSG_OK DB 'VOICE: playback started (Sound Blaster).',0
HGA_MSG_CARD DB 'VOICE: no Sound Blaster detected at 220h or 240h.',0
HGA_MSG_FILE DB 'VOICE: keep HENRY.RAW beside MAIN.EXE or in the working folder.',0
HGA_MSG_MEM DB 'VOICE: not enough DOS memory for the audio buffer.',0
HGA_MSG_READ DB 'VOICE: HENRY.RAW is incomplete or could not be read.',0
HGA_MSG_DSP DB 'VOICE: Sound Blaster did not accept playback commands.',0
HGA_MSGS DW OFFSET HGA_MSG_OK, OFFSET HGA_MSG_CARD, OFFSET HGA_MSG_FILE
         DW OFFSET HGA_MSG_MEM, OFFSET HGA_MSG_READ, OFFSET HGA_MSG_DSP

.CODE
; Report the precise startup stage instead of silently skipping the voice.
HGA_DRAW_STATUS PROC
    PUSH AX
    PUSH BX
    PUSH DX
    PUSH SI
    XOR BX, BX
    MOV BL, HGA_STATUS
    SHL BX, 1
    MOV SI, HGA_MSGS[BX]
    MOV BL, 0Eh
    CMP HGA_STATUS, 0
    JNE HGA_DRAW_STATUS_TEXT
    MOV BL, 0Ah
HGA_DRAW_STATUS_TEXT:
    MOV DH, 21
    MOV DL, 6
    CALL HUB_TEXT
    POP SI
    POP DX
    POP BX
    POP AX
    RET
HGA_DRAW_STATUS ENDP

HGA_START PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH DX
    PUSH ES
    CALL HGA_OPEN
    JNC HGA_START_DONE
    CALL HGA_STOP
HGA_START_DONE:
    POP ES
    POP DX
    POP CX
    POP BX
    POP AX
    RET
HGA_START ENDP

HGA_OPEN PROC
    MOV HGA_STATUS, 1
    MOV HGA_BASE, 220h
    CALL HGA_RESET
    JNC HGA_FOUND
    MOV HGA_BASE, 240h
    CALL HGA_RESET
    JNC HGA_FOUND
    RET
HGA_FOUND:
    MOV HGA_STATUS, 2
    CALL HGA_AUDIO_PATH            ; Prefer HENRY.RAW beside the running EXE
    MOV AX, 3D00h
    INT 21h
    JNC HGA_FILE_OPEN
    MOV DX, OFFSET HGA_FILE         ; Fallback for runners with no EXE path
    MOV AX, 3D00h
    INT 21h
    JNC HGA_FILE_OPEN
    RET
HGA_FILE_OPEN:
    MOV HGA_STATUS, 3
    MOV HGA_HANDLE, AX
    CALL HGA_SHRINK                 ; DOS EXEs may initially own all free RAM
    MOV BX, 2000h                  ; 128 KiB allows a 64 KiB aligned buffer
    MOV AH, 48h
    INT 21h
    JNC HGA_ALLOCATED
    RET
HGA_ALLOCATED:
    MOV HGA_STATUS, 4
    MOV HGA_ALLOC, AX
    ADD AX, 0FFFh
    AND AX, 0F000h
    MOV HGA_BUFFER, AX
    MOV BX, HGA_HANDLE
    PUSH DS
    MOV DS, AX
    XOR DX, DX
    MOV CX, 40662
    MOV AH, 3Fh
    INT 21h
    POP DS
    JNC HGA_READ_OK
    RET
HGA_READ_OK:
    CMP AX, 40662
    JE HGA_LOADED
    STC
    RET
HGA_LOADED:
    MOV HGA_STATUS, 5
    MOV BX, HGA_HANDLE
    MOV AH, 3Eh
    INT 21h
    MOV HGA_HANDLE, 0FFFFh
    MOV AL, 0D1h                   ; Speaker on
    CALL HGA_WRITE
    JNC HGA_SET_RATE
    RET
HGA_SET_RATE:
    MOV AL, 40h
    CALL HGA_WRITE
    JNC HGA_RATE_VALUE
    RET
HGA_RATE_VALUE:
    MOV AL, 165                    ; ~10989 Hz, close to 11025 Hz source
    CALL HGA_WRITE
    JNC HGA_SETUP_DMA
    RET
HGA_SETUP_DMA:
    IN AL, 21h
    MOV HGA_PIC, AL
    OR AL, 0A0h                    ; Mask SB IRQ5/7; no interrupt handler needed
    OUT 21h, AL
    MOV HGA_ACTIVE, 1
    MOV AL, 5                      ; Mask DMA channel 1
    OUT 0Ah, AL
    XOR AL, AL
    OUT 0Ch, AL                    ; Reset address/count flip-flop
    OUT 02h, AL                    ; 64 KiB aligned physical address: low 16 = 0
    OUT 02h, AL
    MOV AX, HGA_BUFFER
    MOV AL, AH
    MOV CL, 4
    SHR AL, CL
    OUT 83h, AL                    ; DMA page = segment >> 12
    MOV AX, 40661                  ; Transfer length minus one
    OUT 03h, AL
    MOV AL, AH
    OUT 03h, AL
    MOV AL, 49h                    ; Single-cycle, memory-to-device, channel 1
    OUT 0Bh, AL
    MOV AL, 1
    OUT 0Ah, AL                    ; Unmask channel 1
    MOV AL, 14h                    ; DSP single-cycle 8-bit DMA playback
    CALL HGA_WRITE
    JNC HGA_LENGTH_LOW
    RET
HGA_LENGTH_LOW:
    MOV AL, 0D5h                   ; 40661 = 9ED5h
    CALL HGA_WRITE
    JNC HGA_LENGTH_HIGH
    RET
HGA_LENGTH_HIGH:
    MOV AL, 09Eh
    CALL HGA_WRITE
    JC HGA_PLAY_FAILED
    MOV HGA_STATUS, 0
HGA_PLAY_FAILED:
    RET
HGA_OPEN ENDP

; DOS 3+ stores the executable's full path after the PSP environment strings.
; Return DS:DX pointing to its directory + HENRY.RAW; use relative name if absent.
; No username, drive letter, or installation directory is embedded in the game.
HGA_AUDIO_PATH PROC
    PUSH AX
    PUSH BX
    PUSH CX
    PUSH SI
    PUSH DI
    PUSH ES
    MOV DX, OFFSET HGA_FILE
    MOV AH, 62h
    INT 21h
    MOV ES, BX
    MOV AX, ES:[2Ch]
    OR AX, AX
    JNZ HGA_PATH_HAVE_ENV
    JMP HGA_PATH_DONE
HGA_PATH_HAVE_ENV:
    MOV ES, AX
    XOR SI, SI
    MOV CX, 7FFFh
HGA_PATH_ENV:
    CMP WORD PTR ES:[SI], 0
    JE HGA_PATH_ENV_END
    INC SI
    LOOP HGA_PATH_ENV
    JMP HGA_PATH_DONE
HGA_PATH_ENV_END:
    ADD SI, 2
    CMP WORD PTR ES:[SI], 1
    JNE HGA_PATH_DONE
    ADD SI, 2
    MOV DI, OFFSET HGA_PATH
    XOR BX, BX                     ; Last directory separator in output
    MOV CX, 117                    ; Leave room for HENRY.RAW and its terminator
HGA_PATH_COPY:
    MOV AL, ES:[SI]
    INC SI
    OR AL, AL
    JZ HGA_PATH_APPEND
    MOV [DI], AL
    INC DI
    CMP AL, 5Ch                    ; DOS directory separator
    JNE HGA_PATH_COPY_NEXT
    MOV BX, DI
HGA_PATH_COPY_NEXT:
    LOOP HGA_PATH_COPY
    JMP HGA_PATH_DONE              ; Too long; use the working-folder fallback
HGA_PATH_APPEND:
    OR BX, BX
    JZ HGA_PATH_DONE
    MOV DI, BX
    MOV SI, OFFSET HGA_FILE
HGA_PATH_NAME:
    MOV AL, [SI]
    INC SI
    MOV [DI], AL
    INC DI
    OR AL, AL
    JNZ HGA_PATH_NAME
    MOV DX, OFFSET HGA_PATH
HGA_PATH_DONE:
    POP ES
    POP DI
    POP SI
    POP CX
    POP BX
    POP AX
    RET
HGA_AUDIO_PATH ENDP

; Retain every code/data/stack paragraph before returning unused EXE memory.
HGA_SHRINK PROC
    PUSH ES
    MOV AX, DS
    MOV BX, OFFSET HGA_DATA_END
    ADD BX, 15
    MOV CL, 4
    SHR BX, CL
    ADD AX, BX
    MOV DX, AX
    MOV AX, CS
    MOV BX, OFFSET HGA_CODE_END
    ADD BX, 15
    SHR BX, CL
    ADD AX, BX
    CMP AX, DX
    JBE HGA_SHRINK_STACK
    MOV DX, AX
HGA_SHRINK_STACK:
    MOV AX, SS
    ADD AX, 10h                    ; main.asm declares .STACK 100h
    CMP AX, DX
    JBE HGA_SHRINK_PSP
    MOV DX, AX
HGA_SHRINK_PSP:
    MOV AH, 62h
    INT 21h
    MOV ES, BX
    SUB DX, BX
    MOV BX, DX
    MOV AH, 4Ah
    INT 21h
    POP ES
    RET
HGA_SHRINK ENDP

; All polls are bounded, so absent or incompatible hardware cannot hang startup.
HGA_RESET PROC
    MOV DX, HGA_BASE
    ADD DX, 6
    MOV AL, 1
    OUT DX, AL
    MOV CX, 1
    CALL UTL_DELAY
    XOR AL, AL
    OUT DX, AL
    MOV CX, 0FFFFh
HGA_RESET_POLL:
    MOV DX, HGA_BASE
    ADD DX, 0Eh
    IN AL, DX
    TEST AL, 80h
    JZ HGA_RESET_NEXT
    SUB DX, 4
    IN AL, DX
    CMP AL, 0AAh
    JE HGA_RESET_OK
HGA_RESET_NEXT:
    LOOP HGA_RESET_POLL
    STC
    RET
HGA_RESET_OK:
    CLC
    RET
HGA_RESET ENDP

; AL=command/data. Returns CF on timeout. Preserves AX/CX/DX.
HGA_WRITE PROC
    PUSH AX
    PUSH CX
    PUSH DX
    MOV AH, AL
    MOV DX, HGA_BASE
    ADD DX, 0Ch
    MOV CX, 0FFFFh
HGA_WRITE_POLL:
    IN AL, DX
    TEST AL, 80h
    JZ HGA_WRITE_READY
    LOOP HGA_WRITE_POLL
    STC
    JMP HGA_WRITE_DONE
HGA_WRITE_READY:
    MOV AL, AH
    OUT DX, AL
    CLC
HGA_WRITE_DONE:
    POP DX
    POP CX
    POP AX
    RET
HGA_WRITE ENDP

; Stop on skip/completion and release DOS memory; restore the previous PIC mask.
HGA_STOP PROC
    PUSH AX
    PUSH BX
    PUSH DX
    PUSH ES
    CMP HGA_ACTIVE, 0
    JE HGA_FREE
    MOV AL, 0D0h
    CALL HGA_WRITE
    MOV AL, 0D3h
    CALL HGA_WRITE
    MOV AL, 5
    OUT 0Ah, AL
    MOV DX, HGA_BASE
    ADD DX, 0Eh
    IN AL, DX                     ; Acknowledge any pending SB 8-bit interrupt
    MOV AL, HGA_PIC
    OUT 21h, AL
    MOV HGA_ACTIVE, 0
HGA_FREE:
    CMP HGA_HANDLE, 0FFFFh
    JE HGA_FREE_MEMORY
    MOV BX, HGA_HANDLE
    MOV AH, 3Eh
    INT 21h
    MOV HGA_HANDLE, 0FFFFh
HGA_FREE_MEMORY:
    MOV AX, HGA_ALLOC
    OR AX, AX
    JZ HGA_STOP_DONE
    MOV ES, AX
    MOV AH, 49h
    INT 21h
    MOV HGA_ALLOC, 0
HGA_STOP_DONE:
    POP ES
    POP DX
    POP BX
    POP AX
    RET
HGA_STOP ENDP