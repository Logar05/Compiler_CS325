# [AI-generated: Claude] Builds a test-only copy of mccomp.cpp whose main()
# parses a single expression (ParseExper) and prints it fully parenthesised,
# e.g. "a + b * c" -> "(a + (b * c))". Used by customTests/expr only.
# Usage: python3 make_expr_harness.py mccomp.cpp out.cpp
import sys
src = open(sys.argv[1]).read()

# flat() printer: virtual in ASTnode, declared in each expression node
base = "class ASTnode {\n\npublic:\n"
assert base in src, "ASTnode layout changed"
src = src.replace(base, base + "  virtual std::string flat() const { return \"<?>\"; }\n", 1)
for c in ["IntASTnode", "BoolASTnode", "FloatASTnode", "VariableASTnode",
          "ExprAST", "UnaryExprAST", "ArgsAST", "AssignmentExprAST",
          "AccessArrElementAST"]:
    pat = f"class {c} : public ASTnode {{\n"
    assert pat in src, c
    src = src.replace(pat, pat + "public: std::string flat() const override;\nprivate:\n", 1)

src = src.replace("int main(int argc, char **argv) {", "int orig_main(int argc, char **argv) {")
src += r'''
std::string IntASTnode::flat() const { return Tok.lexeme; }
std::string BoolASTnode::flat() const { return Tok.lexeme; }
std::string FloatASTnode::flat() const { return Tok.lexeme; }
std::string VariableASTnode::flat() const { return Name; }
std::string ExprAST::flat() const {
  return "(" + Node1->flat() + " " + Op.lexeme + " " + Node2->flat() + ")";
}
std::string UnaryExprAST::flat() const {
  return "(" + Op.lexeme + " " + Operated->flat() + ")";
}
std::string AssignmentExprAST::flat() const {
  return "(" + target->flat() + " = " + right->flat() + ")";
}
std::string AccessArrElementAST::flat() const {
  std::string s = Name;
  for (auto &i : Indicies) s += "[" + i->flat() + "]";
  return s;
}
std::string ArgsAST::flat() const {
  std::string s = Callee + "(";
  for (size_t i = 0; i < ArgsList.size(); i++)
    s += (i ? ", " : "") + ArgsList[i]->flat();
  return s + ")";
}
int main(int argc, char **argv) {
  pFile = fopen(argv[1], "r");
  if (!pFile) { perror("open"); return 1; }
  lineNo = 1; columnNo = 1;
  getNextToken();
  auto e = ParseExper();
  if (!e) { printf("NULLPTR\n"); return 3; }
  printf("%s\n", e->flat().c_str());
  if (CurTok.type != EOF_TOK) { printf("LEFTOVER token '%s'\n", CurTok.lexeme.c_str()); return 4; }
  return 0;
}
'''
open(sys.argv[2], "w").write(src)
