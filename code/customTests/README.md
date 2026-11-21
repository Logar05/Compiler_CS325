# customTests

Lastni testi, ločeni od uradnih v `tests/`. Vse poženeš (iz kateregakoli
direktorija) z:

```bash
./customTests/run_tests.sh              # vse skupine
./customTests/run_tests.sh stmts ast    # samo izbrane
```

Skripta poganja `./mccomp` v začasnem direktoriju, zato `output.ll` ne
nastane v repozitoriju. Na koncu izpiše `ALL CUSTOM TESTS PASSED` ali število
neuspešnih testov (exit 1).

| skupina | kaj preverja | kako |
|---|---|---|
| `expr/` | parser izrazov: prioriteta, asociativnost, unarni, klici, prirejanje, napake | harness (glej spodaj) |
| `programs/` | `extern`, parametri funkcij | pravi `mccomp`: vrstice `Function Prototype`/`Parameter` iz AST + exit code |
| `stmts/` | stavki, bloki, lokalne deklaracije, napake na najvišji ravni | pravi `mccomp`: exit code in lokacija napake |
| `ast/` | celoten izpis AST | pravi `mccomp`: primerjava z golden datoteko |
| `arrays/` | polja (Part 3): izvajanje in napake | pravi `mccomp` + `clang++` z driverjem |

## expr/

- `<ime>.expr` – en sam izraz (ne cel MiniC program)
- `<ime>.expected` – drevo s polnimi oklepaji: binarni `(L op R)`, unarni
  `(op X)`, klic `f(a, b)`, prirejanje `(x = rhs)`; ali
  `EXIT 2: <zadnja vrstica stderr>`; ali drevo + `LEFTOVER token '='` za
  `notlhs_*` (izraz se pravilno konča pred `=`, napako javi klicatelj)

Izrazi niso celi programi in vsebujejo nedeklarirane spremenljivke, zato jih
ne poganjamo skozi pravi compiler (v Part 2 bi padli na semantičnih
preverjanjih). `tools/make_expr_harness.py` naredi kopijo `mccomp.cpp`, ki
kliče samo `ParseExper()` in izpiše drevo v eni vrstici.

## programs/

- `<ime>.c` – program; `<ime>.expected` – vrstice `Function Prototype: ...` /
  `Parameter: ...` iz izpisa AST (brez zamikov), nato `EXIT n` in pri napaki
  zadnja vrstica z `Error`

## stmts/

- `<ime>.c` – program; `<ime>.expected` – `EXIT 0` ali
  `EXIT 2 @vrstica:stolpec` (preveri se samo lokacija, ne besedilo napake)

## ast/

- `<ime>.src` – pot do vhodnega programa (relativno na `ast/`); uradni testi
  se ne kopirajo, ampak se nanje sklicuje
- `<ime>.expected` – stdout do vrstice `FINAL IR (begin)`
- `coverage.c` – program, ki vsebuje vse vrste vozlišč AST

Golden datoteke so bile ustvarjene iz izpisa compilerja in nato ročno
preverjene proti izvorni kodi (addition, unary, palindrome, coverage). Ko se
format izpisa AST namerno spremeni, jih ponovno ustvari in **preglej diff**.

## arrays/

- `run_<ime>.c` + `run_<ime>.cpp` (driver) + `run_<ime>.expected` (stdout
  izvajanja): program se prevede z `mccomp`, poveže z driverjem in požene
- `err_<ime>.c` + `err_<ime>.expected` – `EXIT 2 @vrstica:stolpec` (prva
  napaka; preveri se lokacija, besedilo sporočila pa ročno)
