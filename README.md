# cpu-assembler-simulator

Two-pass assembler and instruction-level simulator for a custom 56-bit CPU
(computer architecture coursework, Lviv Polytechnic, variant 20).

## Architecture (variant 20)

| Parameter | Value |
|---|---|
| Word | 56 bits, two's complement |
| Memory | 2^25 words |
| Registers | 128 (`reg0` is always 0 by convention) |
| Flags | CF, SF, ZF |
| Instructions | `add nand lw sw beq jalr halt noop` + `div imul sub xor shl cmpne jmae jmnle bt cmp rcr` |
| Extra addressing mode | register indirect (`lw @1 2`, `sw @1 2`, `jalr @1 2`) |

Instruction layout:

```
bits:  55-45   44   43-39   38-32  31-25  24-0
       0       M    opcode  regA   regB   offset (I) / destReg in 6-0 (R)
```

The full encoding is defined in [`src/common/isa.h`](src/common/isa.h).

## Layout

```
src/common/      instruction set shared by the assembler and the simulator
src/assembler/   two-pass assembler
src/simulator/   behavioural simulator
programs/        multiplication program written in the assembly language of the CPU
tests/assembler/ valid programs (.as + expected .mc) and broken programs (.as + expected .err)
tests/simulator/ expected final states of the valid programs (.final)
                 and broken machine code (.mc + expected .err)
tests/examples/  example program from the coursework guidelines
tests/run_*.cmake scripts that run a single test case
```

## Build and run

```powershell
cmake -S . -B build
cmake --build build
.\build\Debug\assemble.exe tests\examples\count5.as build\count5.mc
.\build\Debug\simulate.exe build\count5.mc > build\count5.txt
```

See [DEMO.md](DEMO.md) for a step-by-step demonstration.

On Linux or macOS the executables are `./build/assemble` and `./build/simulate`.

## Simulator

`simulate <program.mc>` loads the machine code into memory from address 0 and runs it
from `pc = 0` until `halt`. Before every instruction, and once more after `halt`, it prints
the state of the machine: `pc`, the memory cells of the program, all 128 registers and
the flags `CF`, `SF`, `ZF`. Values are printed as signed 56-bit numbers.

The simulator stops with exit code 1 and a message on stderr on division by zero,
an unknown opcode, an invalid instruction word, indirect addressing in an instruction
that does not support it, a memory address or `pc` outside `0 .. 2^25 - 1`,
or a line of the input file that is not a 56-bit number.

## Multiplication program

`programs/multiply.as` multiplies two 15-bit positive numbers stored in the cells
`mcand` and `mplier` and leaves the product in `reg1`. It uses the shift-and-add algorithm
and only the instructions of the base instruction set (`lw`, `add`, `nand`, `beq`, `halt`):

- the current bit of the multiplier is tested with `mplier & mask`, computed as two `nand`s;
- if the bit is 1, the multiplicand is added to the product;
- the multiplicand and the mask are shifted left by one bit with `add x x x`;
- the loop runs 15 times, once for every bit of the multiplier.

```powershell
.\build\Debug\assemble.exe programs\multiply.as build\multiply.mc
.\build\Debug\simulate.exe build\multiply.mc > build\multiply.txt
Select-String "machine halted" build\multiply.txt -Context 0,1
Select-String "reg\[ 1 \]" build\multiply.txt | Select-Object -Last 1
```

With the operands written in the program (32766 and 10383) it executes 133 instructions
and finishes with `reg[ 1 ] 340209378`.

## Tests

```powershell
ctest --test-dir build -C Debug
```

Assembler: every valid program must assemble into exactly the expected machine code.
Every broken program must make the assembler exit with code 1, print the expected
error message and create no output file.

Simulator: the machine code of every valid program must execute at least 200 instructions,
print the state before each of them and finish in exactly the expected final state.
Every broken program must make the simulator exit with code 1 and print the expected error.

Multiplication: `programs/multiply.as` is assembled and run with several pairs of operands
(zero, one, the largest 15-bit numbers, alternating bit patterns), and `reg1` must hold
their product.

The expected files were produced by a separate reference implementation, not by the
programs under test.
