# CS325 MiniC Starter Code

This directory contains the starter compiler and public tests for the MiniC
coursework.

The core grammar from the coursework specification is also available in
`grammar.txt`.

Build the starter compiler with:

```bash
make
```

At release, `mccomp.cpp` contains a lexer and parser/code-generation scaffold.
The initial starter code is expected to pass the public lexer smoke test:

```bash
./tests/tests.sh -compile_only
```

The full public test script links and runs generated LLVM IR:

```bash
./tests/tests.sh
```

That full script is intended for a completed compiler implementation, so it is
not expected to pass before the parser, AST, semantic checks, and LLVM IR code
generation have been implemented.
