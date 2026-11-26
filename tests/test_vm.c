#include "check.h"
#include "vm.h"

#define WORD(byte, shift) ((uint8_t)((uint32_t)(byte) >> (shift)))
#define OP(op, a, b, c, word) \
    VM_##op, a, b, c, WORD(word, 0), WORD(word, 8), WORD(word, 16), WORD(word, 24)
#define PROGRAM(bytes) {bytes, sizeof(bytes) / VM_INSTRUCTION_BYTES, NULL, 0}

static void arithmetic_and_storage(void)
{
    const uint8_t code[] = {
        OP(SET, 0, 0, 0, INT32_MAX),
        OP(ADDI, 0, 0, 0, 1),
        OP(JLT, 0, 5, 0, 0),
        OP(SET, 0, 0, 0, 99),
        OP(HALT, 0, 0, 0, 0),
        OP(PUT, 0, 0, 0, 6),
        OP(SET, 1, 0, 0, 6),
        OP(LOAD, 2, 1, 0, 0),
        OP(MULI, 2, 0, 0, -1),
        OP(MOV, 3, 2, 0, 0),
        OP(ADDI, 3, 0, 0, -1),
        OP(ADD, 2, 3, 0, 0),
        OP(STORE, 2, 1, 0, 0),
        OP(HALT, 0, 0, 0, 0),
    };
    const VmProgram program = PROGRAM(code);
    Vm vm;
    vm_reset(&vm);
    CHECK(vm_run(&vm, &program, 0));
    CHECK(vm.reg[0] == INT32_MIN);
    CHECK(vm.reg[2] == -1);
    CHECK(vm.cells[6] == -1);
    CHECK(vm.cells[0] == 0);
}

static void rejects_invalid_programs(void)
{
    const uint8_t loop[] = {OP(JMP, 0, 0, 0, 0)};
    const uint8_t bad_jump[] = {OP(JMP, 0, 0, 0, 42)};
    const uint8_t bad_reg[] = {OP(SET, VM_REGISTERS, 0, 0, 9)};
    const uint8_t bad_get[] = {OP(GET, 0, 0, 0, VM_CELLS)};
    const uint8_t bad_ram[] = {
        OP(SET, 1, 0, 0, -1), OP(STORE, 0, 1, 0, 0)
    };
    const uint8_t bad_rom[] = {OP(READ, 0, 0, 0, 0)};
    const uint8_t unknown[] = {255, 0, 0, 0, 0, 0, 0, 0};
    const VmProgram programs[] = {
        PROGRAM(loop), PROGRAM(bad_jump), PROGRAM(bad_reg), PROGRAM(bad_get),
        PROGRAM(bad_ram), PROGRAM(bad_rom), PROGRAM(unknown),
    };
    for (unsigned i = 0; i < sizeof programs / sizeof programs[0]; ++i) {
        Vm vm;
        vm_reset(&vm);
        CHECK(!vm_run(&vm, &programs[i], 0));
    }
}

int main(void)
{
    arithmetic_and_storage();
    rejects_invalid_programs();
    return 0;
}
