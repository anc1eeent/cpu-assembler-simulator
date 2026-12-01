// Behavioural simulator for the modified SK computer (variant 20).
//
// Usage: simulate <program.mc>
//
// Loads machine code (one decimal number per line) into memory starting at
// address 0 and executes it from PC = 0 until halt. The state of the machine
// is printed before every instruction and once more after halt, in the
// format of printState() from the coursework guidelines, extended with the
// flag register.
// Exit code: 0 after halt, 1 on any error.

#include <cctype>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "../common/isa.h"

using isa::Opcode;

// Any error while loading or running a program
struct SimError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// Canonical form of a 56-bit word: the value sign-extended to 64 bits.
// Every register and memory cell holds a value in this form.
int64_t toWord(int64_t value) {
    return isa::signExtend(value, isa::WORD_BITS);
}

// The same 56 bits read as an unsigned number (for div, jmae, shl, bt, rcr)
uint64_t toUnsigned(int64_t word) {
    return static_cast<uint64_t>(word) & static_cast<uint64_t>(isa::WORD_MASK);
}

struct Machine {
    int64_t pc = 0;
    int64_t reg[isa::NUM_REGS] = {};
    int cf = 0, sf = 0, zf = 0;  // flag register

    // The full memory has 2^25 cells, but only the used part is stored:
    // the vector grows on writes and cells beyond its end read as 0.
    std::vector<int64_t> mem;
    // Number of cells shown by printState: the program size, extended
    // when a store goes past the end of the program
    int64_t numMemory = 0;

    static void checkAddress(int64_t addr) {
        if (addr < 0 || addr >= isa::MEMORY_SIZE) {
            throw SimError("memory address out of range: " + std::to_string(addr));
        }
    }

    int64_t read(int64_t addr) const {
        checkAddress(addr);
        return addr < static_cast<int64_t>(mem.size()) ? mem[static_cast<size_t>(addr)] : 0;
    }

    void write(int64_t addr, int64_t value) {
        checkAddress(addr);
        if (addr >= static_cast<int64_t>(mem.size())) {
            mem.resize(static_cast<size_t>(addr) + 1, 0);
        }
        mem[static_cast<size_t>(addr)] = toWord(value);
        if (addr >= numMemory) numMemory = addr + 1;
    }
};

// Prints the whole state of the machine (format of printState() from the guidelines)
void printState(const Machine& m, std::ostream& out) {
    out << "\n@@@\nstate:\n";
    out << "\tpc " << m.pc << "\n";
    out << "\tmemory:\n";
    for (int64_t i = 0; i < m.numMemory; ++i) {
        out << "\t\tmem[ " << i << " ] " << m.read(i) << "\n";
    }
    out << "\tregisters:\n";
    for (int i = 0; i < isa::NUM_REGS; ++i) {
        out << "\t\treg[ " << i << " ] " << m.reg[i] << "\n";
    }
    out << "\tflags:\n";
    out << "\t\tCF " << m.cf << "\n";
    out << "\t\tSF " << m.sf << "\n";
    out << "\t\tZF " << m.zf << "\n";
    out << "end state\n";
}

// Parses one line of a .mc file: a decimal number that fits in 56 bits
// (signed, or unsigned for instruction words)
int64_t parseWord(const std::string& text) {
    size_t used = 0;
    long long value = 0;
    try {
        value = std::stoll(text, &used);
    } catch (const std::exception&) {
        throw SimError("not a number: '" + text + "'");
    }
    while (used < text.size() && std::isspace(static_cast<unsigned char>(text[used]))) ++used;
    if (used != text.size()) {
        throw SimError("not a number: '" + text + "'");
    }
    if (value < isa::WORD_MIN || value > isa::WORD_MASK) {
        throw SimError("value does not fit in 56 bits: " + text);
    }
    return toWord(value);
}

// Reads the machine code file into memory starting at address 0
void loadProgram(const char* path, Machine& m, std::ostream& out) {
    std::ifstream in(path);
    if (!in) {
        throw SimError(std::string("cannot open ") + path);
    }
    std::string text;
    int lineNumber = 0;
    while (std::getline(in, text)) {
        ++lineNumber;
        if (!text.empty() && text.back() == '\r') text.pop_back();  // Windows line endings
        if (text.find_first_not_of(" \t") == std::string::npos) continue;  // blank line
        if (m.numMemory >= isa::MEMORY_SIZE) {
            throw SimError("program does not fit in memory");
        }
        int64_t word;
        try {
            word = parseWord(text);
        } catch (const SimError& e) {
            throw SimError("line " + std::to_string(lineNumber) + ": " + e.what());
        }
        out << "memory[" << m.numMemory << "]=" << word << "\n";
        m.write(m.numMemory, word);
    }
    if (m.numMemory == 0) {
        throw SimError("program is empty");
    }
}

// Fields of one instruction word
struct Instruction {
    int mode;        // M bit: 1 = register indirect addressing
    int opcode;
    int regA, regB;
    int destReg;     // R-type, bits 6-0
    int64_t offset;  // I-type, bits 24-0, sign-extended
};

Instruction decode(int64_t word) {
    // Bits 55-45 are always 0, so a valid instruction is a non-negative
    // number below 2^45
    if (word < 0 || (word >> (isa::MODE_SHIFT + 1)) != 0) {
        throw SimError("invalid instruction word " + std::to_string(word));
    }
    Instruction in;
    in.mode = static_cast<int>((word >> isa::MODE_SHIFT) & 1);
    in.opcode = static_cast<int>((word >> isa::OPCODE_SHIFT) & isa::OPCODE_MASK);
    in.regA = static_cast<int>((word >> isa::REG_A_SHIFT) & isa::REG_MASK);
    in.regB = static_cast<int>((word >> isa::REG_B_SHIFT) & isa::REG_MASK);
    in.destReg = static_cast<int>(word & isa::REG_MASK);
    in.offset = isa::signExtend(word & isa::OFFSET_MASK, isa::OFFSET_BITS);

    if (in.opcode > isa::RCR) {
        throw SimError("unknown opcode " + std::to_string(in.opcode));
    }
    if (in.mode == 1 && !isa::supportsIndirect(static_cast<Opcode>(in.opcode))) {
        throw SimError("indirect addressing is only supported by lw, sw and jalr");
    }
    return in;
}

// Executes one instruction. Returns false if it was halt.
bool step(Machine& m) {
    Instruction in = decode(m.read(m.pc));

    int64_t a = m.reg[in.regA];
    int64_t b = m.reg[in.regB];
    int64_t* dest = &m.reg[in.destReg];
    int64_t nextPc = m.pc + 1;

    switch (static_cast<Opcode>(in.opcode)) {
    // ------------------------------------------------ base instruction set
    case isa::ADD:
        *dest = toWord(a + b);
        break;
    case isa::NAND:
        *dest = toWord(~(a & b));
        break;
    case isa::LW:  // regB = Mem[regA + offset]; M = 1: regB = Mem[Mem[regA]]
        m.reg[in.regB] = in.mode ? m.read(m.read(a)) : m.read(a + in.offset);
        break;
    case isa::SW:  // Mem[regA + offset] = regB; M = 1: Mem[Mem[regA]] = regB
        m.write(in.mode ? m.read(a) : a + in.offset, b);
        break;
    case isa::BEQ:
        if (a == b) nextPc = m.pc + 1 + in.offset;
        break;
    case isa::JALR:  // regB = PC + 1, then PC = regA; M = 1: PC = Mem[regA]
        m.reg[in.regB] = m.pc + 1;
        a = m.reg[in.regA];  // re-read: regA and regB may be the same register
        nextPc = in.mode ? m.read(a) : a;
        break;
    case isa::HALT:
        m.pc = nextPc;
        return false;
    case isa::NOOP:
        break;

    // ------------------------------------------------ arithmetic
    case isa::DIV:  // unsigned
        if (toUnsigned(b) == 0) {
            throw SimError("division by zero");
        }
        *dest = toWord(static_cast<int64_t>(toUnsigned(a) / toUnsigned(b)));
        break;
    case isa::IMUL:  // signed, low 56 bits of the product
        // The low bits of a product do not depend on whether the operands
        // are signed, so unsigned 64-bit multiplication gives the right
        // result without overflow
        *dest = toWord(static_cast<int64_t>(static_cast<uint64_t>(a) * static_cast<uint64_t>(b)));
        break;
    case isa::SUB:
        *dest = toWord(a - b);
        break;

    // ------------------------------------------------ logic
    case isa::XOR:
        *dest = toWord(a ^ b);
        break;
    case isa::SHL: {  // logical shift left; a shift by 56 or more gives 0
        uint64_t count = toUnsigned(b);
        *dest = count >= static_cast<uint64_t>(isa::WORD_BITS) ? 0 : toWord(static_cast<int64_t>(toUnsigned(a) << count));
        break;
    }
    case isa::CMPNE:
        *dest = (a != b) ? 1 : 0;
        break;

    // ------------------------------------------------ conditional jumps
    case isa::JMAE:  // jump if regA >= regB, unsigned
        if (toUnsigned(a) >= toUnsigned(b)) nextPc = m.pc + 1 + in.offset;
        break;
    case isa::JMNLE:  // jump if regA > regB, signed
        if (a > b) nextPc = m.pc + 1 + in.offset;
        break;

    // ------------------------------------------------ carry flag
    case isa::BT:  // CF = bit number (regB mod 56) of regA
        m.cf = static_cast<int>((toUnsigned(a) >> (toUnsigned(b) % isa::WORD_BITS)) & 1);
        break;
    case isa::CMP:  // signed comparison: less -> CF=1 SF=1, equal -> ZF=1
        m.cf = (a < b) ? 1 : 0;
        m.sf = (a < b) ? 1 : 0;
        m.zf = (a == b) ? 1 : 0;
        break;
    case isa::RCR: {  // rotate right through carry: 57 bits = CF + 56 bits of regA
        constexpr int BITS = isa::WORD_BITS + 1;
        uint64_t value = (static_cast<uint64_t>(m.cf) << isa::WORD_BITS) | toUnsigned(a);
        uint64_t count = toUnsigned(b) % BITS;
        if (count != 0) {
            uint64_t mask57 = (uint64_t{1} << BITS) - 1;
            value = ((value >> count) | (value << (BITS - count))) & mask57;
        }
        *dest = toWord(static_cast<int64_t>(value));
        m.cf = static_cast<int>(value >> isa::WORD_BITS);
        break;
    }
    }

    m.pc = nextPc;
    return true;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "usage: " << argv[0] << " <program.mc>\n";
        return 1;
    }
    std::ios::sync_with_stdio(false);  // the output is large, avoid slow flushing

    Machine m;
    int64_t executed = 0;
    try {
        loadProgram(argv[1], m, std::cout);
        for (;;) {
            printState(m, std::cout);
            int64_t pc = m.pc;
            if (pc < 0 || pc >= isa::MEMORY_SIZE) {
                throw SimError("pc out of range: " + std::to_string(pc));
            }
            bool running;
            try {
                running = step(m);
            } catch (const SimError& e) {
                throw SimError("address " + std::to_string(pc) + ": " + e.what());
            }
            ++executed;
            if (!running) break;
        }
    } catch (const SimError& e) {
        std::cout.flush();
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }

    std::cout << "machine halted\n";
    std::cout << "total of " << executed << " instructions executed\n";
    std::cout << "final state of machine:\n";
    printState(m, std::cout);
    return 0;
}
