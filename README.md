# Clang-mutate

This is a simple clang build tool meant to analyze the AST of a given C++ or C file and produce a mutation to a random expression found within it. These mutations are as simple as replacing `+` with `-`. This tool, however, will not produce a full executable, instead it will produce object files which you'll then have to link or compile with `clang`.

# Required Things To Have Installed

You'll need:
- `clang`
- `git`
- `llvm-config`
- `make`

# Building 

To build this project, run the following commands

```bash
git clone https://github.com/mp768/Clang-Mutate
cd Clang-Mutate
make
```

After that, you should find yourself with a binary named `clang-mutate`, which has the following argument list:

```bash
clang-mutate <file1> <file2 ... filen> -- <any clang compiler flags>
```

All arguments before `--` are to be files you wish to mutate, while anything after will be arguments passed to the internal tool clang uses for building source code (i.e. you can pass along arguments like `-I./include` or `-O1`). 

When running the program, you'll find the terminal to be flooded with content indicating where and what has been changed during the compilation, it will look something like this:

```
Mutated expression (</home/clang/Clang-Mutate/main.cpp:6:13, col:17>):
`2 + 3` => `2 % 3`
Mutated expression (</home/clang/Clang-Mutate/main.cpp:7:13, col:17>):
`a - 54` => `a + 54`
Mutated expression (</home/clang/Clang-Mutate/main.cpp:8:13, col:17>):
`a * b` => `a - b`
Mutated expression (</home/clang/Clang-Mutate/main.cpp:9:13, col:24>):
`c / (a + 30)` => `c * (a + 30)`
Mutated expression (</home/clang/Clang-Mutate/main.cpp:9:18, col:22>):
`a + 30` => `a / 30`
```

When the tool is done, you'll find yourself with object files (`.o`), which you can then run `clang` or `clang++` on to produce the finished binary.

# Example

Run the following commands to get an idea of how to make use of this tool.

```bash
cd test
../clang-mutate main.cpp add.cpp -- -I./include
clang main.o add.o
./a.out 
```

Additionally, run the following commands to see what the output looks like without the mutations
```bash
clang++ main.cpp add.cpp
./a.out
```

P.S. some of these mutations may cause exceptions due to the lines they may change.
