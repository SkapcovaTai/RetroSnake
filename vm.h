#include <stdint.h>
#include "program.h"

static uint16_t v[64], cells[600], stack[64];
static unsigned pc, sp;
static uint32_t seed;

// Run one coroutine slice. Invalid instructions and addresses stop the VM.
static int run(unsigned key) {
    for (unsigned budget=5000000; budget; --budget) {
        if (pc>=sizeof code) return 0;
        unsigned op=code[pc++], a=0, b=0;
        if (op<=OP_JZ) {
            if (pc+2>sizeof code) return 0;
            a=code[pc]+256u*code[pc+1]; pc+=2;
            if ((op==OP_GET || op==OP_SET) && a>=64) return 0;
        }
        if (op==OP_WAIT) return 1;
        if (op==OP_JUMP) { pc=a; continue; }
        if (op!=OP_PUSH && op!=OP_GET && op!=OP_INPUT) {
            if (!sp) return 0;
            b=stack[--sp];
        }
        if ((op>=OP_ADD && op<=OP_OR) || op==OP_WRITE) {
            if (!sp) return 0;
            a=stack[--sp];
        }
        switch(op) {
        case OP_PUSH: break;
        case OP_INPUT: a=key; break;
        case OP_GET: a=v[a]; break;
        case OP_SET: v[a]=b; continue;
        case OP_JZ: if (!b) pc=a; continue;
        case OP_ADD: a+=b; break;
        case OP_SUB: a-=b; break;
        case OP_MOD: if (!b) return 0; a%=b; break;
        case OP_EQ: a=a==b; break;
        case OP_LT: a=a<b; break;
        case OP_AND: a&=b; break;
        case OP_OR: a|=b; break;
        case OP_READ: if (b>=600) return 0; a=cells[b]; break;
        case OP_WRITE: if (a>=600) return 0; cells[a]=b; continue;
        case OP_RAND:
            if (!b) return 0;
            seed=1664525u*seed+1013904223u;
            a=(seed>>8)%b; break;
        default: return 0;
        }
        if (sp>=64) return 0;
        stack[sp++]=(uint16_t)a;
    }
    return 0;
}
