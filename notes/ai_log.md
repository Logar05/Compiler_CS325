# Dnevnik uporabe AI (za "Declaration of AI Use")

Orodje: **Claude Code** (Anthropic, model Claude Opus 5.5), razširitev za VS Code.

Za vsak vnos: kaj je naredila AI, kateri del coursework-a je prizadet, kako sem
rezultat preveril/spremenil. Stolpec "Preverjeno" sproti posodabljaj.

Legenda vrste pomoči:
- **R** = razlaga / analiza (AI ni napisala ničesar, kar bi oddal)
- **G** = AI je generirala vsebino (besedilo, gramatiko, množice, kodo)
- **P** = pregled moje vsebine

## Vnosi

| # | Datum | Vrsta | Kaj | Prizadeti del | Preverjeno / spremenjeno |
|---|---|---|---|---|---|
| 1 | 2026-10-31 | R | Analiza starter kode (`mccomp.cpp`) in navodil; seznam napak v obstoječem parserju (`ParseParam` ne ustvari `ParamAST`, `ParseExtern` zavrne prazne parametre, FOLLOW(local_decls) vsebuje `,` namesto `;` in nima `}`, `ParseStmtList` ne dovoli praznega seznama, `ParseDecl` kliče `getIdentifierStr()` pred preverjanjem, `PLUS`/`ELSE` napačno v FIRST/FOLLOW, `main()` porabi tokene pred parserjem) | Parser (Part 1) | ☐ vsako napako preveri s testom, preden jo popraviš |
| 2 | 2026-10-31 | R | Razlaga pravil o uporabi AI iz navodil | — | ☐ preberi DCS Student Handbook (Guidance on AI Use) |
| 3 | 2026-10-31 | R | Razlaga, zakaj je `-` v FOLLOW(else_stmt), `+` in `else` pa ne; MiniC nima unarnega plusa | FIRST/FOLLOW, parser | ☐ |
| 4 | 2026-10-31 | R | Razlaga, zakaj FOLLOW(else_stmt) = FOLLOW(stmt) (enakost, ne samo ⊆) | FIRST/FOLLOW | ☐ |
| 5 | 2026-10-31 | R | Izpeljava FOLLOW(stmt) korak za korakom | FIRST/FOLLOW | ☐ izpelji sam na papir |
| 6 | 2026-10-31 | R | Vrstni red transformacij (dvoumnost → leva rekurzija → left factoring → FIRST → FOLLOW → LL(1) preverjanje) in postopek odprave dvoumnosti `rval` | Gramatika | ☐ |
| 7 | 2026-10-31 | G | Transformirana gramatika za izraze (`rval` po ravneh prioritete, prime produkcije, `ident_tail`, `arg_list'`) | Gramatika, `notes/grammar.txt` | ☐ |
| 8 | 2026-10-31 | G | Celotna transformirana gramatika v `notes/grammar.txt` (leva rekurzija 6 seznamov, left factoring `decl`/`return_stmt`/`primary`, LL(2) `expr`) + razlaga vseh sprememb | Gramatika (report: final grammar) | ☐ |
| 9 | 2026-10-31 | G | Nullable, FIRST, FOLLOW za vso transformirano gramatiko + LL(1) preverjanje, `notes/first_follow.md` | FIRST/FOLLOW (report) | ☐ ročno preveri vsaj FOLLOW(extern), FOLLOW(block), FOLLOW(local_decl), FOLLOW(unary) |
| 10 | 2026-10-31 | P | Pregled moje kode: `peekToken()`, `ExprAST` z `TOKEN Op`, `UnaryExprAST`, `AssignmentExpr`. AI je potrdila pravilnost `peekToken()`, opozorila na član `IDENT`, ki zasenči enum konstanto, in predlagala preimenovanja za skladen slog | Parser, AST | Koda je moja; ☐ popravi ime člana `IDENT` in slog |
| 11 | 2026-10-31 | R | Razlaga `primary`, `ident_tail`, `args`/`arg_list`: pomen, izvor `ident_tail` iz left factoringa, pravila odločanja iz FIRST/FOLLOW, kdo porabi `IDENT`, potreba po `CallExprAST`. Kode AI ni napisala | Parser (Part 1) | ☐ |
| 12 | 2026-10-31 | P | Pregled začetka mojega `ParsePrimary`: `LBRA` (`{`) namesto `LPAR` (`(`), literal funkcije definirane za `ParsePrimary` brez forward deklaracij, odvečna deklaracija tik pred definicijo, manjkajoč `return` v vseh vejah | Parser (Part 1) | Koda je moja; ☑ popravljeno |
| 13 | 2026-11-01 | R + P + G (testi) | **Sklop: parser izrazov.** Vse funkcije sem napisal sam (`ParsePrimary`, `ParseIdentTail`, `ParseArgs`, `ParseArgList`, `ParseUnary`, `ParseMulExpr`, `ParseAddExpr`, `ParseRelExpr`, `ParseEqualityExpr`, `ParseANDExpr`, `ParseRvalExpr`, `ParseExper`). AI je razložila vzorec (zanka za levo asociativnost, LL(2) s `peekToken()`) in pregledovala: našla manjkajoč `std::move` (2×), zamenjana operanda v `ParseMulExpr`, napačen token `LBRA`, neujemanje podpisa forward deklaracije. AI je generirala 92 testov v `code/customTests/expr/` in začasen harness (zunaj repozitorija), ki izpiše drevo | Parser (Part 1), testi | Vsi popravki moji; 92/92 testov uspe; preverjeno, da testi ujamejo napako z zamenjanima operandoma |
| 14 | 2026-11-02 | R + P + G (testi) | **Sklop: stavki in deklaracije (popravki starter parserja).** Popravke sem napisal sam: `ParseParam` (ustvari `ParamAST`, preverja tip in ime), `ParseExtern` (prazni parametri), pomožne funkcije `isVarType`/`isFirstExpr`/`isFirstStmt`/`isFollowStmt` in njihova uporaba v `ParseStmt`, `ParseReturnStmt`, `ParseStmtListPrime`, `ParseElseStmt`, `ParseLocalDecls(Prime)`; `ParseStmtList` dovoli prazen seznam; `getIdentifierStr()` za preverjanjem v `ParseDecl`; `EmptyStmtAST` za `;`; shranjevanje v `ExternDecls`/`TopLevelDecls`; `main()` kliče parser. AI je razložila, kateri pogoj ustreza kateri FIRST/FOLLOW množici, in pregledovala: našla operator vejica v `isVarType`, pomožne funkcije v napačnih pogojih (`ParseReturnStmt`, `ParseStmt`, `ParseLocalDecl`), izgubo `while (c) ;` zaradi `nullptr`. AI je generirala 26 testov v `code/customTests/stmts/` + `run_stmts.sh` in 13 v `customTests/programs/` | Parser (Part 1), testi | Vsi popravki moji; stmts 26/26, programs 13/13, expr 92/92, vseh 11 uradnih programov se sparsa |
| 15 | 2026-11-02 | P + G | **Sklop: izpis AST (konec Part 1).** `to_string(int depth)` za vsa vozlišča, `indentString`, `EmptyStmtAST`, oznaka `Else`, `Bin`/`Un Operator`, napaka za prazen program sem napisal sam. AI je pregledala izpis in našla: `to_string` za prazen stavek v napačnem razredu (`DeclAST`), neoznačen `else`, nerazločljiv unarni/binarni operator, manjkajoč presledek v parametru, sprejet prazen program. **AI je napisala kodo** (gl. tabelo spodaj): `ProgramAST`, `operator<<`, izpis korena v `main`, zakomentirani debug izpisi. AI je prestavila teste na pravi compiler: `customTests/run_tests.sh`, `tools/make_expr_harness.py`, golden datoteke `customTests/ast/` (12), +9 testov napak na najvišji ravni | AST, izpis (Part 1 Task 3), testi | Golden datoteke ročno preverjene proti izvorni kodi (addition, unary, palindrome, coverage); vse skupine testov uspejo (expr 92, programs 13, stmts 35, ast 12) |

## Koda, ki jo je napisala/predlagala AI
(Vpiši funkcijo/razred, vrstice, in kaj si spremenil. V kodi označi s komentarjem.)

| Datum | Datoteka / funkcija | Kaj | Moje spremembe |
|---|---|---|---|
| 2026-11-02 | `mccomp.cpp`: razred `ProgramAST` | koren AST (externi + deklaracije), `to_string` | ☐ preglej, razumi; označeno `[AI-generated: Claude]` |
| 2026-11-02 | `mccomp.cpp`: `operator<<(raw_ostream&, const ASTnode&)` | iz navodil 1.3, prirejen na `to_string(0)` | ☐ |
| 2026-11-02 | `mccomp.cpp`: `main()` | gradnja `Root` in `llvm::outs() << *Root` | ☐ |
| 2026-11-02 | `mccomp.cpp`: parser | zakomentirani debug `fprintf` (17×) in `else` v `ParseDecl` | ☐ |
| 2026-11-21 | `mccomp.cpp`: `to_string` v `VarDeclAST`, `GlobVarDeclAST`, `AssignmentExprAST` | samo polepšan izpis (odvečen presledek, prazna vrstica, dimenzije globalnih polj); označeno `[AI-assisted: Claude]` | ☐ |
| 2026-11-22 | `mccomp.cpp`: `LogError`/`LogErrorV` in vsa sporočila napak | čiščenje izpisa napak: format `Syntax error`/`Semantic error (vrsta)`, najden token, enotne vrste (type, scope, array, call), imena/tipi/številka argumenta v sporočilih, kontekst v `convertTo`, napaka pri odpiranju datoteke; preverjanja so moja. Označeno centralno na vrhu datoteke `[AI-assisted: Claude]` | ☐ preglej vsa sporočila |
| 2026-10-31–11-22 | `customTests/` (vse, vključno z `arrays/`) | testi, `run_tests.sh`, `tools/make_expr_harness.py` | testi niso del compilerja; omeni v poročilu kot testno orodje |

## Osnutek izjave za poročilo
(Posodobi na koncu glede na zgornje vnose.)

> I used Claude Code (Anthropic, Claude Opus 5.5) in VS Code. It was used to
> analyse the supplied starter code and identify defects in the partial parser,
> to explain grammar transformations and FIRST/FOLLOW computation, and to
> generate a draft of the transformed grammar and its FIRST/FOLLOW sets, which I
> verified by hand. ... [dopolni: koda, testi, poročilo] ... All AI-assisted
> material was reviewed, tested with `tests/tests.sh` and my own test cases, and
> modified where necessary.

Ne pozabi: izpolni tudi **AI Declaration Form** na Tabuli ob oddaji.
