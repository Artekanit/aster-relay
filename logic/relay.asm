; Bytecode rules for Aster Relay. Maps use # bulkhead, . floor, @ spawn,
; * signal, ^ short circuit and > uplink.
.const COLS 10
.const ROWS 8
.const GRID_END 80
.const LAST_SECTOR 3
.const TILE_FLOOR 0
.const TILE_WALL 1
.const TILE_SIGNAL 2
.const TILE_HAZARD 3
.const TILE_GATE 4

.const ACT_NONE 0
.const ACT_UP 1
.const ACT_LEFT 2
.const ACT_DOWN 3
.const ACT_RIGHT 4
.const ACT_ACCEPT 5
.const ACT_RESET 6

.const TITLE 0
.const PLAY 1
.const CLEARED 2
.const EMPTY 3
.const SHORT_CIRCUIT 4
.const WON 5

; The first 80 RAM cells hold the active map.
.const X 80
.const Y 81
.const LEFT 82
.const TOTAL 83
.const BATTERY 84
.const CAPACITY 85
.const SECTOR 86
.const PHASE 87
.const ACTION 88
.const CAPACITY_ONE 28
.const CAPACITY_TWO 33
.const CAPACITY_THREE 39

.map MAP_ONE
##########
#@..#...>#
#.#.#.#*.#
#*#...#..#
#...^....#
#.###.#..#
#.....*.##
##########
.end

.map MAP_TWO
##########
#..*#..*>#
#.#.#.##.#
#.#...^..#
#...#.#..#
###.#.#..#
#@..#*...#
##########
.end

.map MAP_THREE
##########
#*..#...>#
#.#.#.##.#
#.@.#*...#
###.#.##.#
#...^....#
#*#...#..#
##########
.end

.entry BOOT boot
.entry ACTION dispatch

boot:
    SET r0 1
    PUT r0 SECTOR
    SET r7 TITLE
    JMP choose_map

dispatch:
    GET r0 ACTION
    GET r1 PHASE
    JEQ r1 TITLE title_input
    JEQ r1 WON won_input
    JEQ r0 ACT_RESET retry
    JEQ r1 PLAY move
    JEQ r0 ACT_ACCEPT after_sector
    HALT

title_input:
won_input:
    JEQ r0 ACT_ACCEPT start
    HALT

start:
    SET r0 1
    PUT r0 SECTOR
    JMP retry

after_sector:
    JEQ r1 CLEARED next_sector
    JMP retry

next_sector:
    GET r0 SECTOR
    ADDI r0 1
    PUT r0 SECTOR

retry:
    SET r7 PLAY

choose_map:
    GET r0 SECTOR
    JEQ r0 1 sector_one
    JEQ r0 2 sector_two
    SET r0 MAP_THREE
    SET r1 MAP_THREE_X
    SET r2 MAP_THREE_Y
    SET r3 CAPACITY_THREE
    JMP load_map

sector_one:
    SET r0 MAP_ONE
    SET r1 MAP_ONE_X
    SET r2 MAP_ONE_Y
    SET r3 CAPACITY_ONE
    JMP load_map

sector_two:
    SET r0 MAP_TWO
    SET r1 MAP_TWO_X
    SET r2 MAP_TWO_Y
    SET r3 CAPACITY_TWO

load_map:
    PUT r1 X
    PUT r2 Y
    PUT r3 CAPACITY
    PUT r3 BATTERY
    PUT r7 PHASE
    SET r4 0
    SET r5 0

copy_cell:
    READ r6 r0
    STORE r6 r4
    JEQ r6 TILE_SIGNAL count_signal

copy_next:
    ADDI r0 1
    ADDI r4 1
    JLT r4 GRID_END copy_cell
    PUT r5 LEFT
    PUT r5 TOTAL
    HALT

count_signal:
    ADDI r5 1
    JMP copy_next

move:
    GET r1 X
    GET r2 Y
    JEQ r0 ACT_UP up
    JEQ r0 ACT_LEFT left
    JEQ r0 ACT_DOWN down
    JEQ r0 ACT_RIGHT right
    HALT

up:
    ADDI r2 -1
    JMP check_x

left:
    ADDI r1 -1
    JMP check_x

down:
    ADDI r2 1
    JMP check_x

right:
    ADDI r1 1

check_x:
    JLT r1 0 blocked
    JLT r1 COLS check_y
    HALT

check_y:
    JLT r2 0 blocked
    JLT r2 ROWS read_tile

blocked:
    HALT

read_tile:
    MOV r3 r2
    MULI r3 COLS
    ADD r3 r1
    LOAD r4 r3
    JEQ r4 TILE_WALL blocked
    JEQ r4 TILE_GATE check_gate
    JMP enter_tile

check_gate:
    GET r5 LEFT
    JEQ r5 0 enter_tile
    HALT

enter_tile:
    PUT r1 X
    PUT r2 Y
    GET r5 BATTERY
    ADDI r5 -1
    PUT r5 BATTERY
    JEQ r4 TILE_GATE exit_sector
    JEQ r4 TILE_HAZARD short_circuit
    JEQ r4 TILE_SIGNAL collect

check_charge:
    JEQ r5 0 discharge
    HALT

collect:
    SET r6 TILE_FLOOR
    STORE r6 r3
    GET r6 LEFT
    ADDI r6 -1
    PUT r6 LEFT
    JMP check_charge

discharge:
    SET r6 EMPTY
    PUT r6 PHASE
    HALT

short_circuit:
    SET r6 SHORT_CIRCUIT
    PUT r6 PHASE
    HALT

exit_sector:
    GET r6 SECTOR
    JEQ r6 LAST_SECTOR victory
    SET r6 CLEARED
    PUT r6 PHASE
    HALT

victory:
    SET r6 WON
    PUT r6 PHASE
    HALT
