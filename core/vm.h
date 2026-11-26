#ifndef ASTER_VM_H
#define ASTER_VM_H

#include <stdbool.h>
#include <stdint.h>

enum { VM_REGISTERS = 8, VM_CELLS = 128, VM_INSTRUCTION_BYTES = 8 };

typedef enum {
    VM_HALT,
    VM_SET,
    VM_MOV,
    VM_ADD,
    VM_ADDI,
    VM_MULI,
    VM_GET,
    VM_PUT,
    VM_LOAD,
    VM_STORE,
    VM_READ,
    VM_JEQ,
    VM_JLT,
    VM_JMP
} VmOpcode;

typedef struct {
    const uint8_t *code;
    uint32_t instruction_count;
    const int32_t *rom;
    uint32_t rom_count;
} VmProgram;

typedef struct {
    int32_t reg[VM_REGISTERS];
    int32_t cells[VM_CELLS];
} Vm;

void vm_reset(Vm *vm);
bool vm_run(Vm *vm, const VmProgram *program, uint32_t entry);

#endif
