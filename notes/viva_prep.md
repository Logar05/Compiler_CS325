# Priprava na zagovor (viva)

Navodila: "You must be able to explain, justify, and, where appropriate,
reproduce the design and implementation choices in your compiler."

Za vsako točko: znaš razložiti brez zapiskov? Odkljukaj, ko si prepričan.

## 1. Gramatika in transformacije

- [ ] Zakaj je izvirna `rval` dvoumna. Primer z dvema drevesoma za `a + b * c` in `a - b - c`.
- [ ] Zakaj recursive descent ne more obravnavati leve rekurzije (neskončna rekurzija brez porabe tokena).
- [ ] Vzorec odprave leve rekurzije: `A ::= A α | β` → `A ::= β A'`, `A' ::= α A' | ε`. Uporabi ga na `param_list` ali `arg_list` na tabli.
- [ ] Zakaj `local_decls` in `stmt_list` nimata `'` neterminala (β = ε, `A ::= A'` je samo preimenovanje).
- [ ] Zakaj najprej odpraviš dvoumnost in šele nato levo rekurzijo.
- [ ] Ravni prioritete (8) od `||` do `primary` in zakaj so v tem vrstnem redu (komentar v gramatiki, C).
- [ ] Zakaj vzorec `L_i ::= L_i op L_{i+1} | L_{i+1}` določa prioriteto in levo asociativnost.
- [ ] Zakaj je unarni operator `"-" unary` in ne `"-" rval` (`-a + b`).
- [ ] Zakaj `primary ::= "(" expr ")"` in ne `"(" rval ")"`.
- [ ] Prime oblika "izgleda" desno asociativna: kako v parserju ohraniš levo asociativnost (zanka).
- [ ] Left factoring `decl`: razpis `type_spec`, skupna predpona `var_type IDENT`, `decl'`. Zakaj sta `var_decl`/`fun_decl` odstranjena. Zakaj je `void x;` zdaj sintaktična napaka.
- [ ] Left factoring `return_stmt` in `IDENT ident_tail`.
- [ ] Zakaj `program` ne potrebuje factoringa.
- [ ] Zakaj transformacije ne spremenijo jezika (samo izbiro drevesa).

## 2. FIRST in FOLLOW

- [ ] Definicija in pravila za nullable, FIRST, FOLLOW (vsa 3 pravila za FOLLOW).
- [ ] Zakaj FOLLOW(B) = FOLLOW(A), če se B pojavi samo na koncu produkcije za A (najmanjša rešitev). Protiprimer: `block`.
- [ ] Izpelji FOLLOW(stmt) na tabli (13 tokenov).
- [ ] Izpelji FOLLOW(else_stmt) = FOLLOW(stmt).
- [ ] Zakaj `-` je v FOLLOW(else_stmt), `+` in `else` pa ne. MiniC nima unarnega plusa.
- [ ] FOLLOW(extern) vsebuje tipe: zakaj.
- [ ] FOLLOW(block) vsebuje `else`, `$`, tipe: zakaj.
- [ ] FOLLOW(unary): kako se nabere po ravneh.
- [ ] LL(1) pogoji: disjunktni FIRST alternativ; FIRST ∩ FOLLOW = ∅ za nullable.
- [ ] Zakaj morajo biti lokalne deklaracije pred stavki (FIRST(local_decls) ∩ FOLLOW(local_decls) = ∅ samo zato, ker se stavek ne začne s tipom).
- [ ] Zakaj je `expr` LL(2) in zakaj je odločitev deterministična ("=" ∉ FOLLOW(primary)). Zakaj je `a + b = c;` napaka.

## 3. Starter koda in popravki

- [ ] Vsaka najdena napaka v starter parserju: kaj je narobe, kateri vhod jo sproži, kako si popravil (glej `ai_log.md` vnos 1).

## 4. Parser (dopolni, ko bo napisan)

- [ ] Kako deluje `peekToken()` / `tok_buffer`: `CurTok` = trenutni token, `tok_buffer.front()` = naslednji; peek ga ne porabi, zato ga naslednji `getNextToken()` vrne.
- [ ] Zakaj je `peekToken()` potreben samo v `expr` (edino mesto, kjer LL(1) ne zadošča).
- [ ] Zakaj `Op` hrani `TOKEN` in ne `char` (večznakovni operatorji imajo negativne vrednosti v enumu; lokacija za napake).
- [ ] Zakaj `AssignExprAST` podpira `a = b = c` in zakaj je to desno asociativno (`expr ::= IDENT "=" expr`, RHS je spet `expr`).
- [ ] Zakaj član z imenom `IDENT` znotraj razreda zasenči enum konstanto (C++ pravila iskanja imen: najprej obseg razreda).
- [ ] Kako parser za izraze z zanko gradi levo drevo.
- [ ] Kaj je `primary` (atom izraza) in zakaj `"(" expr ")"` začne od vrha → oklepaji povozijo prioriteto; brez posebnega AST vozlišča.
- [ ] Zakaj obstaja `ident_tail` (left factoring `IDENT` | `IDENT "(" args ")"`); odločitev po `(` po porabi `IDENT`.
- [ ] Zakaj pri `ident_tail → ε` tokena ne porabiš in ne javiš napake (pripada FOLLOW(primary), napako javi klicatelj).
- [ ] `args`: prazen seznam, ker FOLLOW(args) = { `)` }; argumenti so poln `expr`.
- [ ] Zakaj se pri binarnem nivoju v zanki staro drevo premakne na **levo** (`lhs = Expr(lhs, op, rhs)`); kaj bi se zgodilo z zamenjanima operandoma (`a / b / c` → `(c / (b / a))`), in zakaj tega pri `*` ne bi opazil.
- [ ] Zakaj je `ParseUnary` rekurziven, binarni nivoji pa zanka.
- [ ] Zakaj `unique_ptr` zahteva `std::move` (izbrisan kopirni konstruktor) in zakaj `return std::move(local)` škodi (NRVO).
- [ ] `ParseExper`: zakaj odločitev pade samo na peeku in `IDENT` se ne porabi, če ne sledi `=`; zakaj je RHS `ParseExper` (desna asociativnost).
- [ ] Zakaj `a + b = c`, `f(x) = 3`, `(a) = b` niso prirejanja in kje se javi napaka (izraz se konča pred `=`, klicatelj pričakuje `;`).
- [ ] Zakaj je `a + + b` napaka (`+` ∉ FIRST(unary)), `a - -b` pa ne.
- [ ] Kako sem testiral parser izrazov (`customTests/expr`, izpis s polnimi oklepaji, testi prioritete, asociativnosti in napak).
- [ ] Zakaj pomožne funkcije `isFirstExpr`/`isFirstStmt`/`isFollowStmt`/`isVarType` (ena definicija vsake množice; F_S kliče F_E, F_STMT kliče F_S) in kje se katera uporabi (FIRST za izbiro produkcije, FOLLOW za ε).
- [ ] Katere napake je imel starter parser (`PLUS`/`ELSE` v FIRST/FOLLOW, `COMMA` in manjkajoč `}` v FOLLOW(local_decls), neprazen `stmt_list`, `ParseParam` brez `ParamAST`, `extern f()` zavrnjen, `getIdentifierStr()` pred preverjanjem) in kateri vhod jih sproži.
- [ ] Razlika med napako "token odveč v množici" (napaka javljena kasneje) in "token manjka" (veljaven program zavrnjen).
- [ ] Zakaj `ParseStmtList` lahko kar vrne `ParseStmtListPrime()` (ista produkcija po odpravi leve rekurzije).
- [ ] Zakaj `EmptyStmtAST` namesto `nullptr` (`nullptr` = napaka; `while (c) ;` je izginil).
- [ ] Operator vejica v C++ (`a, b` vrne `b`) – napaka v `isVarType`.
- [ ] Zakaj debug izpisi na `stderr`, ne `stdout`.
- [ ] Kako parser javi napako in s katero izhodno kodo konča.

## 5. AST in izpis

- [ ] Zakaj `to_string(int depth)` namesto `to_string() const` iz navodil (zamik kot parameter; navodila pravijo "one way"); kako `operator<<` kliče `to_string(0)`.
- [ ] Pre-order obhod: vozlišče izpiše sebe, nato otroke na `depth + 1`.
- [ ] Kaj je `ProgramAST` in zakaj koren (en klic za cel AST; kasneje izhodišče za codegen).
- [ ] Zakaj `nullptr` preverjanja pri `Return` in `If` (Else), drugje pa ne (parser ob napaki konča z `exit(2)`).
- [ ] Zakaj se je `to_string` v `DeclAST` nikoli ni klical (vsi podrazredi ga prepišejo) in zakaj je `EmptyStmtAST` dedoval prazen niz.
- [ ] Zakaj AST na stdout, debug/napake na stderr.
- [ ] Zakaj je prazna datoteka sintaktična napaka (`decl_list` ni nullable).
- [ ] Kako sem testiral izpis (golden datoteke, ročno preverjene proti izvoru).

## 6. Codegen, tipi, doseg (dopolni)

## 7. Polja / Part 3 (dopolni)
