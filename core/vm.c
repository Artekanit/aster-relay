#include "vm.h"

static int32_t signed_word(uint32_t word)
{
    if (word > INT32_MAX) {
        return INT32_MIN + (int32_t)(word & INT32_MAX);
    }
    return (int32_t)word;
}

static uint32_t read_word(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] | (uint32_t)bytes[1] << 8 |
           (uint32_t)bytes[2] << 16 | (uint32_t)bytes[3] << 24;
}

void vm_reset(Vm *vm)
{
    for (unsigned i = 0; i < VM_REGISTERS; ++i) {
        vm->reg[i] = 0;
    }
    for (unsigned i = 0; i < VM_CELLS; ++i) {
        vm->cells[i] = 0;
    }
}

bool vm_run(Vm *vm, const VmProgram *program, uint32_t entry)
{
    uint32_t pc = entry;
    for (unsigned step = 0; step < 4096; ++step) {
        if (pc >= program->instruction_count) {
            return false;
        }
        const uint8_t *instruction = program->code + pc * VM_INSTRUCTION_BYTES;
        unsigned a = instruction[1], b = instruction[2];
        uint32_t word = read_word(instruction + 4);
        int32_t value = signed_word(word);
        uint32_t target = b | (uint32_t)instruction[3] << 8;
        ++pc;

        if (a >= VM_REGISTERS) {
            return false;
        }
        switch (instruction[0]) {
        case VM_HALT:
            return true;
        case VM_SET:
            vm->reg[a] = value;
            break;
        case VM_MOV:
        case VM_ADD:
            if (b >= VM_REGISTERS) {
                return false;
            }
            if (instruction[0] == VM_MOV) {
                vm->reg[a] = vm->reg[b];
            } else {
                vm->reg[a] = signed_word((uint32_t)vm->reg[a] + (uint32_t)vm->reg[b]);
            }
            break;
        case VM_ADDI:
            vm->reg[a] = signed_word((uint32_t)vm->reg[a] + word);
            break;
        case VM_MULI:
            vm->reg[a] = signed_word((uint32_t)vm->reg[a] * word);
            break;
        case VM_GET:
        case VM_PUT:
            if (word >= VM_CELLS) {
                return false;
            }
            if (instruction[0] == VM_GET) {
                vm->reg[a] = vm->cells[word];
            } else {
                vm->cells[word] = vm->reg[a];
            }
            break;
        case VM_LOAD:
        case VM_STORE:
        case VM_READ: {
            if (b >= VM_REGISTERS) {
                return false;
            }
            uint32_t address = (uint32_t)vm->reg[b];
            if (instruction[0] == VM_READ) {
                if (address >= program->rom_count) {
                    return false;
                }
                vm->reg[a] = program->rom[address];
                break;
            }
            if (address >= VM_CELLS) {
                return false;
            }
            if (instruction[0] == VM_LOAD) {
                vm->reg[a] = vm->cells[address];
            } else {
                vm->cells[address] = vm->reg[a];
            }
            break;
        }
        case VM_JEQ:
            if (vm->reg[a] == value) {
                pc = target;
            }
            break;
        case VM_JLT:
            if (vm->reg[a] < value) {
                pc = target;
            }
            break;
        case VM_JMP:
            pc = word;
            break;
        default:
            return false;
        }
    }
    return false;
}
