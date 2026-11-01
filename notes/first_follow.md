# MiniC: nullable, FIRST in FOLLOW

Gramatika: `notes/grammar.txt` (transformirana; LL(1), razen `expr`, ki je LL(2)).

Oznake: `ε` = prazen niz, `$` = konec datoteke (EOF_TOK).

Okrajšave, ki se ponavljajo:
```
F_E    = FIRST(expr)    = { "-", "!", "(", IDENT, INT_LIT, FLOAT_LIT, BOOL_LIT }
F_S    = FIRST(stmt)    = F_E ∪ { ";", "{", if, while, return }
F_STMT = FOLLOW(stmt)   = F_S ∪ { "}" }
T      = tipi           = { int, float, bool }
```

## 0. Povzetek

| Neterminal | Nullable | FIRST | FOLLOW |
|---|---|---|---|
| program | ne | {extern, void} ∪ T | {$} |
| extern_list | ne | {extern} | {void} ∪ T |
| extern_list' | da | {extern, ε} | {void} ∪ T |
| extern | ne | {extern} | {extern, void} ∪ T |
| decl_list | ne | {void} ∪ T | {$} |
| decl_list' | da | {void, ε} ∪ T | {$} |
| decl | ne | {void} ∪ T | {void, $} ∪ T |
| decl' | ne | {";", "("} | {void, $} ∪ T |
| type_spec | ne | {void} ∪ T | {IDENT} |
| var_type | ne | T | {IDENT} |
| params | da | {void, ε} ∪ T | {")"} |
| param_list | ne | T | {")"} |
| param_list' | da | {",", ε} | {")"} |
| param | ne | T | {",", ")"} |
| block | ne | {"{"} | F_STMT ∪ {else, void, $} ∪ T |
| local_decls | da | T ∪ {ε} | F_STMT |
| local_decl | ne | T | F_STMT ∪ T |
| stmt_list | da | F_S ∪ {ε} | {"}"} |
| stmt | ne | F_S | F_STMT |
| expr_stmt | ne | F_E ∪ {";"} | F_STMT |
| while_stmt | ne | {while} | F_STMT |
| if_stmt | ne | {if} | F_STMT |
| else_stmt | da | {else, ε} | F_STMT |
| return_stmt | ne | {return} | F_STMT |
| return_stmt' | ne | F_E ∪ {";"} | F_STMT |
| expr | ne | F_E | {";", ")", ","} |
| rval | ne | F_E | {";", ")", ","} |
| rval' | da | {"\|\|", ε} | {";", ")", ","} |
| and_expr | ne | F_E | {"\|\|", ";", ")", ","} |
| and_expr' | da | {"&&", ε} | {"\|\|", ";", ")", ","} |
| eq_expr | ne | F_E | {"&&", "\|\|", ";", ")", ","} |
| eq_expr' | da | {"==", "!=", ε} | {"&&", "\|\|", ";", ")", ","} |
| rel_expr | ne | F_E | {"==", "!=", "&&", "\|\|", ";", ")", ","} |
| rel_expr' | da | {"<=", "<", ">=", ">", ε} | {"==", "!=", "&&", "\|\|", ";", ")", ","} |
| add_expr | ne | F_E | {"<=", "<", ">=", ">"} ∪ FOLLOW(rel_expr) |
| add_expr' | da | {"+", "-", ε} | = FOLLOW(add_expr) |
| mul_expr | ne | F_E | {"+", "-"} ∪ FOLLOW(add_expr) |
| mul_expr' | da | {"*", "/", "%", ε} | = FOLLOW(mul_expr) |
| unary | ne | F_E | {"*", "/", "%"} ∪ FOLLOW(mul_expr) |
| primary | ne | {"(", IDENT, INT_LIT, FLOAT_LIT, BOOL_LIT} | = FOLLOW(unary) |
| ident_tail | da | {"(", ε} | = FOLLOW(unary) |
| args | da | F_E ∪ {ε} | {")"} |
| arg_list | ne | F_E | {")"} |
| arg_list' | da | {",", ε} | {")"} |

Razpisano:
```
FOLLOW(add_expr) = { "<=", "<", ">=", ">", "==", "!=", "&&", "||", ";", ")", "," }
FOLLOW(mul_expr) = { "+", "-", "<=", "<", ">=", ">", "==", "!=", "&&", "||", ";", ")", "," }
FOLLOW(unary)    = { "*", "/", "%", "+", "-", "<=", "<", ">=", ">",
                     "==", "!=", "&&", "||", ";", ")", "," }
```

## 1. Nullable

Neterminal je nullable, če ima ε-produkcijo ali produkcijo, v kateri so vsi
simboli nullable neterminali.

Neposredno (imajo ε-alternativo):
`extern_list'`, `decl_list'`, `params`, `param_list'`, `local_decls`,
`stmt_list`, `else_stmt`, `rval'`, `and_expr'`, `eq_expr'`, `rel_expr'`,
`add_expr'`, `mul_expr'`, `ident_tail`, `args`, `arg_list'`.

Posredno: nobenega. Vsaka ostala produkcija vsebuje vsaj en terminal ali
ne-nullable neterminal (npr. `rval ::= and_expr rval'`: `and_expr` ni nullable,
ker `unary` ni nullable).

## 2. FIRST

Pravilo: za `A ::= X1 X2 ... Xn` dodaj FIRST(X1) \ {ε}; če je X1 nullable, dodaj
še FIRST(X2) \ {ε} itd.; če so vsi nullable, dodaj ε.

### 2.1 Tipi
```
FIRST(var_type)  = { int, float, bool } = T
FIRST(type_spec) = { void } ∪ FIRST(var_type) = { void } ∪ T
```

### 2.2 Izrazi (od najvišje prioritete navzdol)
```
FIRST(primary)  = { "(", IDENT, INT_LIT, FLOAT_LIT, BOOL_LIT }
FIRST(unary)    = { "-", "!" } ∪ FIRST(primary) = F_E
FIRST(mul_expr) = FIRST(unary)      -- mul_expr ::= unary mul_expr', unary ni nullable
FIRST(add_expr) = FIRST(mul_expr)   -- enako za vse ravni
FIRST(rel_expr) = FIRST(add_expr)
FIRST(eq_expr)  = FIRST(rel_expr)
FIRST(and_expr) = FIRST(eq_expr)
FIRST(rval)     = FIRST(and_expr)   = F_E
FIRST(expr)     = { IDENT } ∪ FIRST(rval) = F_E
```

Prime produkcije (vsaka se začne s terminalom ali je ε):
```
FIRST(rval')      = { "||", ε }
FIRST(and_expr')  = { "&&", ε }
FIRST(eq_expr')   = { "==", "!=", ε }
FIRST(rel_expr')  = { "<=", "<", ">=", ">", ε }
FIRST(add_expr')  = { "+", "-", ε }
FIRST(mul_expr')  = { "*", "/", "%", ε }
FIRST(ident_tail) = { "(", ε }
FIRST(arg_list)   = FIRST(expr) = F_E
FIRST(arg_list')  = { ",", ε }
FIRST(args)       = FIRST(arg_list) ∪ { ε } = F_E ∪ { ε }
```

### 2.3 Stavki
```
FIRST(expr_stmt)    = FIRST(expr) ∪ { ";" } = F_E ∪ { ";" }
FIRST(return_stmt') = { ";" } ∪ FIRST(expr) = F_E ∪ { ";" }
FIRST(return_stmt)  = { return }
FIRST(while_stmt)   = { while }
FIRST(if_stmt)      = { if }
FIRST(else_stmt)    = { else, ε }
FIRST(block)        = { "{" }
FIRST(stmt)         = FIRST(expr_stmt) ∪ FIRST(block) ∪ FIRST(if_stmt)
                      ∪ FIRST(while_stmt) ∪ FIRST(return_stmt)
                    = F_E ∪ { ";", "{", if, while, return } = F_S
FIRST(stmt_list)    = FIRST(stmt) ∪ { ε } = F_S ∪ { ε }
```

### 2.4 Deklaracije
```
FIRST(local_decl)   = FIRST(var_type) = T
FIRST(local_decls)  = FIRST(local_decl) ∪ { ε } = T ∪ { ε }
FIRST(param)        = FIRST(var_type) = T
FIRST(param_list)   = FIRST(param) = T
FIRST(param_list')  = { ",", ε }
FIRST(params)       = FIRST(param_list) ∪ { void } ∪ { ε } = T ∪ { void, ε }
FIRST(decl')        = { ";", "(" }
FIRST(decl)         = FIRST(var_type) ∪ { void } = T ∪ { void }
FIRST(decl_list)    = FIRST(decl) = T ∪ { void }
FIRST(decl_list')   = FIRST(decl) ∪ { ε } = T ∪ { void, ε }
FIRST(extern)       = { extern }
FIRST(extern_list)  = FIRST(extern) = { extern }
FIRST(extern_list') = { extern, ε }
FIRST(program)      = FIRST(extern_list) ∪ FIRST(decl_list) = T ∪ { extern, void }
```

## 3. FOLLOW

Pravila:
1. `$ ∈ FOLLOW(program)`.
2. Za `A ::= α B β`: FIRST(β) \ {ε} ⊆ FOLLOW(B).
3. Za `A ::= α B` ali `A ::= α B β`, kjer je β nullable: FOLLOW(A) ⊆ FOLLOW(B).

Če se B na desni pojavi samo na koncu produkcij za A, velja FOLLOW(B) = FOLLOW(A).

### 3.1 Zgornji nivo
```
FOLLOW(program)      = { $ }
FOLLOW(extern_list)  = FIRST(decl_list)                         -- program ::= extern_list decl_list
                     = T ∪ { void }
FOLLOW(extern_list') = FOLLOW(extern_list) = T ∪ { void }       -- na koncu extern_list
FOLLOW(extern)       = FIRST(extern_list') \ {ε}                -- extern_list ::= extern extern_list'
                       ∪ FOLLOW(extern_list) ∪ FOLLOW(extern_list')   -- extern_list' nullable
                     = T ∪ { extern, void }
FOLLOW(decl_list)    = FOLLOW(program) = { $ }
FOLLOW(decl_list')   = FOLLOW(decl_list) = { $ }
FOLLOW(decl)         = FIRST(decl_list') \ {ε} ∪ FOLLOW(decl_list')
                     = T ∪ { void, $ }
FOLLOW(decl')        = FOLLOW(decl) = T ∪ { void, $ }           -- na koncu decl
FOLLOW(type_spec)    = { IDENT }                                -- extern ::= "extern" type_spec IDENT ...
FOLLOW(var_type)     = { IDENT } ∪ FOLLOW(type_spec) = { IDENT }  -- decl, param, local_decl; type_spec ::= var_type
```

### 3.2 Parametri
```
FOLLOW(params)      = { ")" }                                   -- vedno "(" params ")"
FOLLOW(param_list)  = FOLLOW(params) = { ")" }
FOLLOW(param_list') = FOLLOW(param_list) = { ")" }
FOLLOW(param)       = FIRST(param_list') \ {ε} ∪ FOLLOW(param_list) ∪ FOLLOW(param_list')
                    = { ",", ")" }
```

### 3.3 Bloki in stavki
```
FOLLOW(stmt_list)    = { "}" }                                  -- "{" local_decls stmt_list "}"
FOLLOW(stmt)         = FIRST(stmt_list) \ {ε}                   -- stmt_list ::= stmt stmt_list
                       ∪ FOLLOW(stmt_list)                      -- stmt_list nullable
                       ∪ FOLLOW(while_stmt)                     -- while_stmt ::= ... stmt (= FOLLOW(stmt))
                     = F_S ∪ { "}" } = F_STMT
FOLLOW(expr_stmt)    = FOLLOW(stmt) = F_STMT
FOLLOW(while_stmt)   = FOLLOW(stmt) = F_STMT
FOLLOW(if_stmt)      = FOLLOW(stmt) = F_STMT
FOLLOW(return_stmt)  = FOLLOW(stmt) = F_STMT
FOLLOW(return_stmt') = FOLLOW(return_stmt) = F_STMT
FOLLOW(else_stmt)    = FOLLOW(if_stmt) = F_STMT
FOLLOW(local_decls)  = FIRST(stmt_list) \ {ε} ∪ { "}" }         -- stmt_list nullable
                     = F_STMT
FOLLOW(local_decl)   = FIRST(local_decls) \ {ε} ∪ FOLLOW(local_decls)
                     = T ∪ F_STMT
FOLLOW(block)        = FOLLOW(decl)                             -- decl ::= "void" ... block
                       ∪ FOLLOW(decl')                          -- decl' ::= "(" params ")" block
                       ∪ FOLLOW(stmt)                           -- stmt ::= block
                       ∪ { else } ∪ FOLLOW(if_stmt)             -- if_stmt ::= ... block else_stmt
                       ∪ FOLLOW(else_stmt)                      -- else_stmt ::= "else" block
                     = F_STMT ∪ T ∪ { else, void, $ }
```

Opomba: `else ∉ FOLLOW(stmt)` in `"+" ∉ FOLLOW(stmt)`. Starter koda ima oba
v FIRST/FOLLOW preverjanjih, kar je napačno (MiniC nima unarnega plusa).

### 3.4 Izrazi
Vse pojavitve `expr` na desni strani:
```
expr_stmt    ::= expr ";"                       → ";"
while_stmt   ::= "while" "(" expr ")" stmt      → ")"
if_stmt      ::= "if" "(" expr ")" ...          → ")"
return_stmt' ::= expr ";"                       → ";"
expr         ::= IDENT "=" expr                 → FOLLOW(expr), nič novega
primary      ::= "(" expr ")"                   → ")"
arg_list     ::= expr arg_list'                 → { "," } ∪ FOLLOW(arg_list)
arg_list'    ::= "," expr arg_list'             → { "," } ∪ FOLLOW(arg_list')
```
```
FOLLOW(args)      = { ")" }                                     -- IDENT "(" args ")"
FOLLOW(arg_list)  = FOLLOW(args) = { ")" }
FOLLOW(arg_list') = FOLLOW(arg_list) = { ")" }
FOLLOW(expr)      = { ";", ")", "," }
FOLLOW(rval)      = FOLLOW(expr) = { ";", ")", "," }            -- expr ::= rval
FOLLOW(rval')     = FOLLOW(rval) = { ";", ")", "," }
```

Vsaka binarna raven `L ::= L_next L'`, `L' ::= op L_next L' | ε`:
FOLLOW(L_next) = FIRST(L') \ {ε} ∪ FOLLOW(L) (ker je L' nullable),
FOLLOW(L') = FOLLOW(L).
```
FOLLOW(and_expr)  = { "||" } ∪ FOLLOW(rval)
                  = { "||", ";", ")", "," }
FOLLOW(and_expr') = FOLLOW(and_expr)

FOLLOW(eq_expr)   = { "&&" } ∪ FOLLOW(and_expr)
                  = { "&&", "||", ";", ")", "," }
FOLLOW(eq_expr')  = FOLLOW(eq_expr)

FOLLOW(rel_expr)  = { "==", "!=" } ∪ FOLLOW(eq_expr)
                  = { "==", "!=", "&&", "||", ";", ")", "," }
FOLLOW(rel_expr') = FOLLOW(rel_expr)

FOLLOW(add_expr)  = { "<=", "<", ">=", ">" } ∪ FOLLOW(rel_expr)
                  = { "<=", "<", ">=", ">", "==", "!=", "&&", "||", ";", ")", "," }
FOLLOW(add_expr') = FOLLOW(add_expr)

FOLLOW(mul_expr)  = { "+", "-" } ∪ FOLLOW(add_expr)
                  = { "+", "-", "<=", "<", ">=", ">", "==", "!=", "&&", "||", ";", ")", "," }
FOLLOW(mul_expr') = FOLLOW(mul_expr)

FOLLOW(unary)     = { "*", "/", "%" } ∪ FOLLOW(mul_expr)        -- mul_expr ::= unary mul_expr'
                                                                -- (mul_expr' ::= op unary mul_expr' da isto)
                    ∪ FOLLOW(unary)                             -- unary ::= "-" unary, nič novega
                  = { "*", "/", "%", "+", "-", "<=", "<", ">=", ">",
                      "==", "!=", "&&", "||", ";", ")", "," }
FOLLOW(primary)    = FOLLOW(unary)                              -- unary ::= primary
FOLLOW(ident_tail) = FOLLOW(primary)                            -- primary ::= IDENT ident_tail
```

## 4. Preverjanje LL(1) pogojev

### 4.1 Alternative imajo disjunktne FIRST množice
| Neterminal | FIRST alternativ | Disjunktno |
|---|---|---|
| program | {extern} / T ∪ {void} | da |
| decl | T / {void} | da |
| decl' | {";"} / {"("} | da |
| type_spec | {void} / T | da |
| params | T / {void} / ε | da |
| stmt | F_E ∪ {";"} / {"{"} / {if} / {while} / {return} | da |
| expr_stmt, return_stmt' | F_E / {";"} | da |
| unary | {"-"} / {"!"} / FIRST(primary) | da |
| primary | {"("} / {IDENT} / {INT_LIT} / {FLOAT_LIT} / {BOOL_LIT} | da |
| **expr** | {IDENT} / F_E | **ne, IDENT v obeh** → glej 4.3 |

### 4.2 Nullable neterminali: FIRST(A) \ {ε} ∩ FOLLOW(A) = ∅
| A | FIRST(A) \ {ε} | FOLLOW(A) | Presek |
|---|---|---|---|
| extern_list' | {extern} | T ∪ {void} | ∅ |
| decl_list' | T ∪ {void} | {$} | ∅ |
| params | T ∪ {void} | {")"} | ∅ |
| param_list' | {","} | {")"} | ∅ |
| local_decls | T | F_STMT | ∅ |
| stmt_list | F_S | {"}"} | ∅ |
| else_stmt | {else} | F_STMT | ∅ |
| rval' | {"\|\|"} | {";", ")", ","} | ∅ |
| and_expr' | {"&&"} | {"\|\|", ";", ")", ","} | ∅ |
| eq_expr' | {"==", "!="} | FOLLOW(eq_expr) | ∅ |
| rel_expr' | {"<=", "<", ">=", ">"} | FOLLOW(rel_expr) | ∅ |
| add_expr' | {"+", "-"} | FOLLOW(add_expr) | ∅ |
| mul_expr' | {"*", "/", "%"} | FOLLOW(mul_expr) | ∅ |
| ident_tail | {"("} | FOLLOW(primary) | ∅ |
| args | F_E | {")"} | ∅ |
| arg_list' | {","} | {")"} | ∅ |

Opomba k `local_decls`: presek je prazen, ker se noben stavek ne začne s tipom.
Zato morajo biti v MiniC vse lokalne deklaracije pred stavki.

### 4.3 `expr` je LL(2)
Obe alternativi se lahko začneta z IDENT. Odločimo se po drugem tokenu:
- `IDENT "="` → `expr ::= IDENT "=" expr`
- `IDENT x`, kjer je `x ∈ { "(" } ∪ FOLLOW(primary)` → `expr ::= rval`
- prvi token ≠ IDENT → `expr ::= rval`

To je deterministično, ker `"=" ∉ FOLLOW(primary)`, zato za IDENT znotraj
`rval` nikoli ne more slediti `"="`. Posledica: `a + b = c;` je sintaktična
napaka, kar je skladno z gramatiko (leva stran prirejanja je lahko samo IDENT
na začetku izraza).

V parserju: pogledamo 1 token naprej s pomočjo `tok_buffer` (`peekToken()`).
