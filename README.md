# 8086 Assembly Minigame Selector

An 8086 Assembly text-mode minigame selector featuring **Snake**, **Tic-Tac-Toe**, and **Space Shooter**. Built with BIOS/DOS interrupts (`INT 10H`, `INT 16H`, `INT 21H`), it offers a color-coded hub menu, real-time and turn-based gameplay, collision detection, live HUDs, and clean state resets between matches.

---

## Project Structure

This project uses the `INCLUDE` directive so each teammate can develop their game in a separate file without merge conflicts. Keep all files in the **same directory**.

```text
minigame-selector/
├── main.asm        # Entry point, Game Selector Hub menu, and INCLUDE directives
├── utils.inc       # Shared screen, cursor, delay, and random-number helpers
├── snake.inc       # Snake game variables and logic
├── ttt.inc         # Tic-Tac-Toe variables and logic
└── shooter.inc     # Space Shooter variables and logic
```

* **`.asm` (`main.asm`)**: The only file you assemble and run.
* **`.inc` (`*.inc`)**: Supporting modules pulled into `main.asm` at build time. Do not assemble these directly.

---

## Team Coding Rules

Because `INCLUDE` merges all `.inc` files into `main.asm` before assembling, every teammate **must** follow these rules to prevent build errors and bugs:

1. **Prefix Every Label, Variable, and Procedure**
   Global label collisions will cause duplicate symbol errors. Prefix all identifiers by module:
   * **Hub (`main.asm`):** `HUB_`
   * **Utilities (`utils.inc`):** `UTL_`
   * **Snake (`snake.inc`):** `SNK_`
   * **Tic-Tac-Toe (`ttt.inc`):** `TTT_`
   * **Space Shooter (`shooter.inc`):** `SHT_`

2. **Keep Boilerplate Strictly in `main.asm`**
   Never put `.MODEL SMALL`, `.STACK 100h`, `MOV DS, AX`, or `END MAIN` inside any `.inc` file.

3. **Return to the Hub with `RET` (Never `4Ch`)**
   Only `main.asm` is allowed to terminate the program (`MOV AH, 4Ch` / `INT 21h`). Every game module must return to the Game Selector Hub using `RET` when the player exits or finishes a match.

4. **Always Reset State on Game Start**
   Every game's entry procedure must call a `RESET` routine first (clearing scores, resetting positions, or refilling the Tic-Tac-Toe board) so replays always start clean.

5. **Preserve Registers in Shared Helpers**
   Any procedure in `utils.inc` must `PUSH` all registers it modifies at the start and `POP` them before `RET` (except registers intentionally used for return values).

---

## Shared Utilities (`utils.inc`)

All three games run in **80x25 text mode** and share these core procedures so nobody has to rewrite low-level BIOS calls:

| Procedure | Inputs | Output / Behavior |
| :--- | :--- | :--- |
| `UTL_CLEAR_SCREEN` | None | Clears the 80x25 screen (`INT 10h`, `AH=06h`) and resets colors. |
| `UTL_SET_CURSOR` | `DH` = Row (0–24), `DL` = Col (0–79) | Moves the cursor to `(DH, DL)` (`INT 10h`, `AH=02h`). |
| `UTL_DELAY` | `CX` = Delay count | Pauses execution briefly to control real-time game speed. |
| `UTL_RANDOM` | `BL` = Max value (exclusive) | Returns a pseudo-random number `0` to `BL-1` in `AL` using system clock ticks (`INT 1Ah`). |
| `UTL_PRINT_NUM` | `AX` = Unsigned integer | Prints a multi-digit number at the current cursor position. |

---

## Module Blueprint

Every game file (`snake.inc`, `ttt.inc`, `shooter.inc`) should follow this standard layout:

```asm
.DATA
    ; 1. Module-specific variables (always prefixed)
    TTT_BOARD   DB '1','2','3','4','5','6','7','8','9'
    TTT_TURN    DB 'X'
    TTT_TITLE   DB 'TIC-TAC-TOE (Press ESC for Menu)$'

.CODE
; 2. Main entry point called by main.asm
TTT_START PROC
    CALL TTT_RESET          ; Reset board, turn, and score

TTT_LOOP:
    CALL TTT_DRAW           ; Render grid and HUD
    CALL TTT_INPUT          ; Read and validate key press
    CMP AL, 1Bh             ; ESC key pressed?
    JE TTT_EXIT

    ; Update state and check win/loss conditions
    JMP TTT_LOOP

TTT_EXIT:
    RET                     ; Return cleanly to HUB_MENU
TTT_START ENDP

; 3. Private helper procedures
TTT_RESET PROC
    ; Restore initial values
    RET
TTT_RESET ENDP

TTT_DRAW PROC
    ; Render playfield using UTL_SET_CURSOR
    RET
TTT_DRAW ENDP

TTT_INPUT PROC
    ; Handle keyboard input (INT 16h)
    RET
TTT_INPUT ENDP
```

> **Note for `emu8086` (`ORG 100h` / `.COM`) Users:** If your team uses single-segment `.COM` mode instead of `.MODEL SMALL`, omit `.DATA` and `.CODE` directives and place each `.inc` file's variables **at the bottom of the file after the final `RET`** so the CPU never executes data bytes as instructions.

---

## Key Interrupts Reference

* **Video / Cursor / Colors:** `INT 10h` (`AH=06h` clear/scroll, `AH=02h` set cursor, `AH=09h` write colored char)
* **Keyboard (Blocking — Menus & Tic-Tac-Toe):** `INT 16h`, `AH=00h` (waits for key; ASCII in `AL`, scan code in `AH`)
* **Keyboard (Non-Blocking — Snake & Space Shooter):** `INT 16h`, `AH=01h` (checks if a key is ready without pausing the game loop)
* **DOS Output:** `INT 21h`, `AH=09h` (print `$`-terminated string at `DS:DX`)
* **System Clock (Random Seed / Timing):** `INT 1Ah`, `AH=00h` (returns tick count in `CX:DX`)

---

## How to Build & Run

### Option A: TASM / MASM (via DOSBox)
1. Mount your project folder in DOSBox:
   ```bash
   mount c /path/to/minigame-selector
   c:
   ```
2. Assemble and link `main.asm` (it automatically pulls in all `.inc` files):
   ```bash
   tasm main.asm
   tlink main.obj
   main.exe
   ```
   *(For MASM, use `masm main.asm;` and `link main.obj;`)*

### Option B: emu8086
1. Open `main.asm` in emu8086.
2. Ensure all `.inc` files are in the same folder as `main.asm`.
3. Click **Emulate** and then **Run**.

---

## Team Git Workflow

1. **Assign one file per member** (`snake.inc`, `ttt.inc`, `shooter.inc`) to avoid merge conflicts.
2. **Build `main.asm` and `utils.inc` first** so everyone has the same shared procedures and menu hooks before coding their games.
3. **Test against `main.asm` before pushing**—always verify that launching your game, playing a full round, pressing `ESC`, and replaying works cleanly.