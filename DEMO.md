# Demo

Step-by-step commands to show how the assembler and the simulator work.
Run them in **Developer PowerShell for Visual Studio** from the repository root.
All generated files go to `build\`, which git ignores.

## 0. Build

```powershell
cd D:\cpu-assembler-simulator
cmake -S . -B build      # only the first time
cmake --build build
```

After the build `build\Debug\` contains `assemble.exe` and `simulate.exe`.

## 1. Assembler: assembly text to machine code

```powershell
.\build\Debug\assemble.exe tests\examples\count5.as build\count5.mc
notepad tests\examples\count5.as
notepad build\count5.mc
```

Each line of `count5.as` becomes one decimal number in `count5.mc`.
For example, `lw 0 1 five` is encoded as `1099545182215`.

## 2. Simulator: running the machine code

```powershell
.\build\Debug\simulate.exe build\count5.mc > build\count5.txt
notepad build\count5.txt
```

The output contains:

- `memory[i]=...` lines: the program loaded into memory from address 0;
- `@@@ state:` blocks: the state before every instruction
  (`pc`, memory, all 128 registers and the flags `CF`, `SF`, `ZF`);
- `machine halted`, `total of 17 instructions executed` and the final state.

Show the end of the run and count the printed states:

```powershell
Select-String "machine halted" build\count5.txt -Context 0,18
(Select-String "@@@" build\count5.txt).Count
```

The second command prints `18`: one state before each of the 17 instructions
and the final state.

## 3. A larger program: bubble sort

```powershell
.\build\Debug\assemble.exe tests\assembler\valid\16_bubble_sort.as build\sort.mc
.\build\Debug\simulate.exe build\sort.mc > build\sort.txt
Select-String "total of" build\sort.txt
```

The program executes 715 instructions. In the final state the array `arr`
is sorted, `reg11` holds the minimum (-42) and `reg12` the maximum (48).

## 4. Error detection

```powershell
.\build\Debug\assemble.exe tests\assembler\errors\01_undefined_label.as build\bad.mc
echo $LASTEXITCODE
.\build\Debug\simulate.exe tests\simulator\errors\01_division_by_zero.mc > build\err.txt
echo $LASTEXITCODE
```

Expected:

- assembler: `error: address 8: undefined label 'lop'`, exit code `1`,
  and `build\bad.mc` is not created;
- simulator: `error: address 2: division by zero`, exit code `1`.

## 5. Multiplication program (part 3)

```powershell
.\build\Debug\assemble.exe programs\multiply.as build\multiply.mc
.\build\Debug\simulate.exe build\multiply.mc > build\multiply.txt
Select-String "total of" build\multiply.txt
Select-String "reg\[ 1 \]" build\multiply.txt | Select-Object -Last 1
```

The program multiplies `mcand = 32766` by `mplier = 10383` with shifts and additions.
It executes 133 instructions and finishes with `reg[ 1 ] 340209378`.

To try other numbers, change the `.fill` values of `mcand` and `mplier`
in `programs\multiply.as` (any numbers from 0 to 32767) and run the commands again.

## 6. All tests

```powershell
ctest --test-dir build -C Debug
```

Expected: `100% tests passed, 0 tests failed out of 67`.

## Suggested order

1. Show `count5.as`, then `count5.mc`, then `count5.txt`.
2. Explain the first instruction `lw 0 1 five`: how it is encoded and how
   `reg1` becomes `5` after it runs.
3. Run the multiplication program and point at `reg1` in the final state.
4. Show an error being detected.
5. Finish with the test run.
