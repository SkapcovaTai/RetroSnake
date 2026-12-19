// Типы фиксированной ширины сохраняют одинаковый размер данных на x86 и x64.
#include <stdint.h>
#include "program.h"

// v хранит переменные игры, cells — позиции сегментов, stack — промежуточные значения.
static uint16_t v[64], cells[600], stack[64];
// pc указывает на следующую инструкцию, sp — на свободное место над вершиной стека.
static unsigned pc, sp;
static uint32_t seed;

// Выполняем команды до WAIT. Возвращаем 1 при штатной остановке и 0 при ошибке.
static int run(unsigned key) {
    // Ограничение числа команд защищает окно от зависания при зацикливании байткода.
    for (unsigned budget=5000000; budget; --budget) {
        if (pc>=sizeof code) return 0;
        unsigned op=code[pc++], a=0, b=0;
        // У первых пяти команд за кодом идут два байта аргумента, младший первым.
        if (op<=OP_JZ) {
            if (pc+2>sizeof code) return 0;
            a=code[pc]+256u*code[pc+1]; pc+=2;
            if ((op==OP_GET || op==OP_SET) && a>=64) return 0;
        }
        // Сохраняем pc после WAIT, чтобы на следующем такте продолжить с этого места.
        if (op==OP_WAIT) return 1;
        if (op==OP_JUMP) { pc=a; continue; }
        // Сначала снимаем правый операнд b. Проверка sp предотвращает чтение из пустого стека.
        if (op!=OP_PUSH && op!=OP_GET && op!=OP_INPUT) {
            if (!sp) return 0;
            b=stack[--sp];
        }
        // Для двух операндов важен порядок. Например, 7 2 sub вычисляет 7 − 2.
        if ((op>=OP_ADD && op<=OP_OR) || op==OP_WRITE) {
            if (!sp) return 0;
            a=stack[--sp];
        }
        // break отправляет результат a в стек. continue сразу переходит к следующей команде.
        switch(op) {
        case OP_PUSH: break;
        case OP_INPUT: a=key; break;
        case OP_GET: a=v[a]; break;
        case OP_SET: v[a]=b; continue;
        // Условный переход использует адрес a только при нулевом значении b.
        case OP_JZ: if (!b) pc=a; continue;
        case OP_ADD: a+=b; break;
        case OP_SUB: a-=b; break;
        case OP_MOD: if (!b) return 0; a%=b; break;
        case OP_EQ: a=a==b; break;
        case OP_LT: a=a<b; break;
        case OP_AND: a&=b; break;
        case OP_OR: a|=b; break;
        // READ берёт индекс со стека. Для WRITE ниже значения b должен лежать индекс a.
        case OP_READ: if (b>=600) return 0; a=cells[b]; break;
        case OP_WRITE: if (a>=600) return 0; cells[a]=b; continue;
        case OP_RAND:
            if (!b) return 0;
            // Линейный конгруэнтный генератор. Остаток ограничивает результат диапазоном 0…b−1.
            seed=1664525u*seed+1013904223u;
            a=(seed>>8)%b; break;
        default: return 0;
        }
        // Перед записью проверяем место. Приведение к uint16_t оставляет младшие 16 бит.
        if (sp>=64) return 0;
        stack[sp++]=(uint16_t)a;
    }
    return 0;
}
