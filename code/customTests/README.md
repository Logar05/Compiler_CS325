# customTests

Lastni mini testi, ločeni od uradnih v `tests/`.

## expr/

Testi za celoten parser izrazov (`expr` do `primary`), skupaj 92.

- `<ime>.expr` – en sam izraz (ne cel MiniC program)
- `<ime>.expected` – pričakovan izpis:
  - drevo v obliki s polnimi oklepaji: binarni `(L op R)`, unarni `(op X)`,
    klic `f(a, b)`, spremenljivka/literal kot leksem; oklepaji iz vhoda se
    ne izpišejo posebej (`(a)` → `a`)
  - prirejanje kot `(x = rhs)`
  - ali `EXIT 2: <zadnja vrstica stderr>` za sintaktične napake
  - ali drevo + `LEFTOVER token '='` za `notlhs_*`: izraz se pravilno konča
    pred `=` (npr. `a + b = c`), napako javi šele klicatelj
    (`ParseExperStmt`: "expected ';'")

Trenutno se poganjajo z začasnim harnessom (kopija `mccomp.cpp`, ki kliče
samo `ParseExper` na vhodu in ima dodan `to_string()` za vozlišča izrazov),
ker `main()` še ne kliče parserja in AST še nima izpisa. Ko bo izpis AST v
`mccomp.cpp`, naj se ti testi prestavijo na pravi compiler.
