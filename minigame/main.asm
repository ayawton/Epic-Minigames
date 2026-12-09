.MODEL SMALL
.STACK 100h

.DATA
    ; Hub menu strings and shared high-score variables

.CODE
MAIN PROC
    MOV AX, @DATA
    MOV DS, AX
    CALL GW_START

EXIT_PROG:
    MOV AH, 4Ch
    INT 21h
MAIN ENDP

; Pull in shared helpers and game modules
INCLUDE utils.asm
INCLUDE snake.inc
INCLUDE ttt.inc
INCLUDE spshoot.inc

END MAIN
