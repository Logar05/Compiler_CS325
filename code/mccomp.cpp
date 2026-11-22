// CS325 Coursework 2026-27, University ID: 5839901
// [AI-assisted: Claude] Error reporting cleanup: the wording and format of the
// syntax/semantic error messages (LogError, LogErrorV and their call sites) were
// tidied up with Claude Code, adding the found token to syntax errors, error kinds
// (type, scope, undeclared name, arity, array dimension, invalid array use), lexical
// errors for invalid characters and more context (names, types, argument numbers).
//The checks themselves are my own, all changes were reviewed and tested by me.
#include "llvm/ADT/APFloat.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/DerivedTypes.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/LegacyPassManager.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/Type.h"
#include "llvm/IR/Verifier.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/TargetSelect.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/Target/TargetMachine.h"
#include "llvm/Target/TargetOptions.h"
#include "llvm/TargetParser/Host.h"
#include <algorithm>
#include <cassert>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <map>
#include <memory>
#include <queue>
#include <string.h>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

using namespace llvm;
using namespace llvm::sys;

FILE *pFile;

//===----------------------------------------------------------------------===//
// Lexer
//===----------------------------------------------------------------------===//

// The lexer returns one of these for known things.
enum TOKEN_TYPE {

  IDENT = -1,        // [a-zA-Z_][a-zA-Z_0-9]*
  ASSIGN = int('='), // '='

  // delimiters
  LBRA = int('{'),  // left brace
  RBRA = int('}'),  // right brace
  LPAR = int('('),  // left parenthesis
  LBOX = int('['),  // left bracket
  RBOX = int(']'),  // right bracket
  RPAR = int(')'),  // right parenthesis
  SC = int(';'),    // semicolon
  COMMA = int(','), // comma

  // types
  INT_TOK = -2,   // "int"
  VOID_TOK = -3,  // "void"
  FLOAT_TOK = -4, // "float"
  BOOL_TOK = -5,  // "bool"

  // keywords
  EXTERN = -6,  // "extern"
  IF = -7,      // "if"
  ELSE = -8,    // "else"
  WHILE = -9,   // "while"
  RETURN = -10, // "return"
  // TRUE   = -12,     // "true"
  // FALSE   = -13,     // "false"

  // literals
  INT_LIT = -14,   // [0-9]+
  FLOAT_LIT = -15, // [0-9]+.[0-9]+
  BOOL_LIT = -16,  // "true" or "false" key words

  // logical operators
  AND = -17, // "&&"
  OR = -18,  // "||"

  // operators
  PLUS = int('+'),    // addition or unary plus
  MINUS = int('-'),   // substraction or unary negative
  ASTERIX = int('*'), // multiplication
  DIV = int('/'),     // division
  MOD = int('%'),     // modular
  NOT = int('!'),     // unary negation

  // comparison operators
  EQ = -19,      // equal
  NE = -20,      // not equal
  LE = -21,      // less than or equal to
  LT = int('<'), // less than
  GE = -23,      // greater than or equal to
  GT = int('>'), // greater than

  // special tokens
  EOF_TOK = 0, // signal end of file

  // invalid
  INVALID = -100 // signal invalid token
};

// TOKEN class is used to keep track of information about a token
class TOKEN {
public:
  TOKEN() = default;
  int type = -100;
  std::string lexeme;
  int lineNo;
  int columnNo;
  const std::string getIdentifierStr() const;
  const int getIntVal() const;
  const float getFloatVal() const;
  const bool getBoolVal() const;
};

static std::string globalLexeme;
static int lineNo, columnNo;

const std::string TOKEN::getIdentifierStr() const {
  if (type != IDENT) {
    fprintf(stderr, "%d:%d Error: %s\n", lineNo, columnNo,
            "getIdentifierStr called on non-IDENT token");
    exit(2);
  }
  return lexeme;
}

const int TOKEN::getIntVal() const {
  if (type != INT_LIT) {
    fprintf(stderr, "%d:%d Error: %s\n", lineNo, columnNo,
            "getIntVal called on non-INT_LIT token"); 
    exit(2);
  }
  return strtod(lexeme.c_str(), nullptr);
}

const float TOKEN::getFloatVal() const {
  if (type != FLOAT_LIT) {
    fprintf(stderr, "%d:%d Error: %s\n", lineNo, columnNo,
            "getFloatVal called on non-FLOAT_LIT token");
    exit(2);
  }
  return strtof(lexeme.c_str(), nullptr);
}

const bool TOKEN::getBoolVal() const {
  if (type != BOOL_LIT) {
    fprintf(stderr, "%d:%d Error: %s\n", lineNo, columnNo,
            "getBoolVal called on non-BOOL_LIT token");
    exit(2);
  }
  return (lexeme == "true");
}

static TOKEN returnTok(std::string lexVal, int tok_type) {
  TOKEN return_tok;
  return_tok.lexeme = lexVal;
  return_tok.type = tok_type;
  return_tok.lineNo = lineNo;
  return_tok.columnNo = columnNo - lexVal.length() - 1;
  return return_tok;
}

//lexical error for a character that is not part of MiniC, same line:column format as the other errors
static void LexicalError(const TOKEN &tok) {
  fprintf(stderr, "%d:%d Lexical error: invalid character '%s'\n", tok.lineNo, tok.columnNo, tok.lexeme.c_str());
  exit(2);
}



// Read file line by line -- or look for \n and if found add 1 to line number
// and reset column number to 0
/// gettok - Return the next token from standard input.
static TOKEN gettok() {

  static int LastChar = ' ';
  static int NextChar = ' ';

  // Skip any whitespace.
  while (isspace(LastChar)) {
    if (LastChar == '\n' || LastChar == '\r') {
      lineNo++;
      columnNo = 1;
    }
    LastChar = getc(pFile);
    columnNo++;
  }

  if (isalpha(LastChar) ||
      (LastChar == '_')) { // identifier: [a-zA-Z_][a-zA-Z_0-9]*
    globalLexeme = LastChar;
    columnNo++;

    while (isalnum((LastChar = getc(pFile))) || (LastChar == '_')) {
      globalLexeme += LastChar;
      columnNo++;
    }

    if (globalLexeme == "int")
      return returnTok("int", INT_TOK);
    if (globalLexeme == "bool")
      return returnTok("bool", BOOL_TOK);
    if (globalLexeme == "float")
      return returnTok("float", FLOAT_TOK);
    if (globalLexeme == "void")
      return returnTok("void", VOID_TOK);
    if (globalLexeme == "bool")
      return returnTok("bool", BOOL_TOK);
    if (globalLexeme == "extern")
      return returnTok("extern", EXTERN);
    if (globalLexeme == "if")
      return returnTok("if", IF);
    if (globalLexeme == "else")
      return returnTok("else", ELSE);
    if (globalLexeme == "while")
      return returnTok("while", WHILE);
    if (globalLexeme == "return")
      return returnTok("return", RETURN);
    if (globalLexeme == "true") {
      //   BoolVal = true;
      return returnTok("true", BOOL_LIT);
    }
    if (globalLexeme == "false") {
      //   BoolVal = false;
      return returnTok("false", BOOL_LIT);
    }
    return returnTok(globalLexeme.c_str(), IDENT);
  }

  if (LastChar == '=') {
    NextChar = getc(pFile);
    if (NextChar == '=') { // EQ: ==
      LastChar = getc(pFile);
      columnNo += 2;
      return returnTok("==", EQ);
    } else {
      LastChar = NextChar;
      columnNo++;
      return returnTok("=", ASSIGN);
    }
  }

  if (LastChar == '{') {
    LastChar = getc(pFile);
    columnNo++;
    return returnTok("{", LBRA);
  }
  if (LastChar == '}') {
    LastChar = getc(pFile);
    columnNo++;
    return returnTok("}", RBRA);
  }
  if (LastChar == '(') {
    LastChar = getc(pFile);
    columnNo++;
    return returnTok("(", LPAR);
  }
  if (LastChar == ')') {
    LastChar = getc(pFile);
    columnNo++;
    return returnTok(")", RPAR);
  }
  if (LastChar == ';') {
    LastChar = getc(pFile);
    columnNo++;
    return returnTok(";", SC);
  }
  if (LastChar == ',') {
    LastChar = getc(pFile);
    columnNo++;
    return returnTok(",", COMMA);
  }

  if (isdigit(LastChar) || LastChar == '.') { // Number: [0-9]+.
    std::string NumStr;

    if (LastChar == '.') { // Floatingpoint Number: .[0-9]+
      do {
        NumStr += LastChar;
        LastChar = getc(pFile);
        columnNo++;
      } while (isdigit(LastChar));

      //   FloatVal = strtof(NumStr.c_str(), nullptr);
      return returnTok(NumStr, FLOAT_LIT);
    } else {
      do { // Start of Number: [0-9]+
        NumStr += LastChar;
        LastChar = getc(pFile);
        columnNo++;
      } while (isdigit(LastChar));

      if (LastChar == '.') { // Floatingpoint Number: [0-9]+.[0-9]+)
        do {
          NumStr += LastChar;
          LastChar = getc(pFile);
          columnNo++;
        } while (isdigit(LastChar));

        // FloatVal = strtof(NumStr.c_str(), nullptr);
        return returnTok(NumStr, FLOAT_LIT);
      } else { // Integer : [0-9]+
        // IntVal = strtod(NumStr.c_str(), nullptr);
        return returnTok(NumStr, INT_LIT);
      }
    }
  }

  if (LastChar == '&') {
    NextChar = getc(pFile);
    if (NextChar == '&') { // AND: &&
      LastChar = getc(pFile);
      columnNo += 2;
      return returnTok("&&", AND);
    } else {
      LastChar = NextChar;
      columnNo++;
      LexicalError(returnTok("&", int('&'))); //single '&' is not a MiniC token
    }
  }

  if (LastChar == '|') {
    NextChar = getc(pFile);
    if (NextChar == '|') { // OR: ||
      LastChar = getc(pFile);
      columnNo += 2;
      return returnTok("||", OR);
    } else {
      LastChar = NextChar;
      columnNo++;
      LexicalError(returnTok("|", int('|'))); //single '|' is not a MiniC token
    }
  }

  if (LastChar == '!') {
    NextChar = getc(pFile);
    if (NextChar == '=') { // NE: !=
      LastChar = getc(pFile);
      columnNo += 2;
      return returnTok("!=", NE);
    } else {
      LastChar = NextChar;
      columnNo++;
      return returnTok("!", NOT);
      ;
    }
  }

  if (LastChar == '<') {
    NextChar = getc(pFile);
    if (NextChar == '=') { // LE: <=
      LastChar = getc(pFile);
      columnNo += 2;
      return returnTok("<=", LE);
    } else {
      LastChar = NextChar;
      columnNo++;
      return returnTok("<", LT);
    }
  }

  if (LastChar == '>') {
    NextChar = getc(pFile);
    if (NextChar == '=') { // GE: >=
      LastChar = getc(pFile);
      columnNo += 2;
      return returnTok(">=", GE);
    } else {
      LastChar = NextChar;
      columnNo++;
      return returnTok(">", GT);
    }
  }

  if (LastChar == '/') { // could be division or could be the start of a comment
    LastChar = getc(pFile);
    columnNo++;
    if (LastChar == '/') { // definitely a comment
      do {
        LastChar = getc(pFile);
        columnNo++;
      } while (LastChar != EOF && LastChar != '\n' && LastChar != '\r');

      if (LastChar != EOF)
        return gettok();
    } else
      return returnTok("/", DIV);
  }

  // Check for end of file.  Don't eat the EOF.
  if (LastChar == EOF) {
    columnNo++;
    return returnTok("0", EOF_TOK);
  }

  // Otherwise, just return the character as its ascii value.
  int ThisChar = LastChar;
  std::string s(1, ThisChar);
  LastChar = getc(pFile);
  columnNo++;
  //remaining valid single character tokens reach this point ('+', '-', '*', '%', '[', ']'), anything else is invalid
  if(std::string("{}()[];,+-*/%<>!=").find(char(ThisChar)) == std::string::npos) LexicalError(returnTok(s, int(ThisChar)));
  return returnTok(s, int(ThisChar));
}

//===----------------------------------------------------------------------===//
// Parser
//===----------------------------------------------------------------------===//

/// CurTok/getNextToken - Provide a simple token buffer.  CurTok is the current
/// token the parser is looking at.  getNextToken reads another token from the
/// lexer and updates CurTok with its results.
static TOKEN CurTok;
static std::deque<TOKEN> tok_buffer;

static TOKEN getNextToken() {

  if (tok_buffer.size() == 0)
    tok_buffer.push_back(gettok());

  TOKEN temp = tok_buffer.front();
  tok_buffer.pop_front();

  return CurTok = temp;
}

static void putBackToken(TOKEN tok) { tok_buffer.push_front(tok); }

//Helper function for AST printout, used for indenting for cleaner output
static std::string indentString(int depth) { 
  return std::string(depth * 2, ' '); 
}

/// ASTnode - Base class for all AST nodes.
class ASTnode {

public:
  virtual bool isValueLeft() const { return false; }
  //return the address for load operations, differentiates between primitive data types and arrays using GEP
  virtual Value *codegenAddress(llvm::Type *&ElTy)  { return nullptr; }
  virtual ~ASTnode() {}
  //address of an array as a function argument, is nullptr for anything other than array name, only overloaded in VariableASTnode
  virtual Value *arrayAsFunctionArgumentCodegen(llvm::Type *&ElTy, std::vector<int> &Dims) { return nullptr; }
  virtual Value *codegen() { return nullptr; };
  virtual std::string to_string(int depth) const { return ""; };
};

/// IntASTnode - Class for integer literals like 1, 2, 10,
class IntASTnode : public ASTnode {
  int Val;
  TOKEN Tok;
  std::string Name;

public:
  virtual Value *codegen() override;
  IntASTnode(TOKEN tok, int val) : Val(val), Tok(tok) {}
  const std::string &getType() const { return Tok.lexeme; }
  std::string to_string(int depth) const override {
    return indentString(depth) + "IntLiteral: " + std::to_string(Val) + "\n";
  }
};

/// BoolASTnode - Class for boolean literals true and false,
class BoolASTnode : public ASTnode {
  bool Bool;
  TOKEN Tok;

public:
  BoolASTnode(TOKEN tok, bool B) : Bool(B), Tok(tok) {}
  virtual Value *codegen() override;
  const std::string &getType() const { return Tok.lexeme; }
  std::string to_string(int depth) const override {
    std::string out = "false";
    if(Bool) out = "true";
    return indentString(depth) + "BoolLiteral: " + out + "\n";
  }
};

/// FloatASTnode - Node class for floating point literals like "1.0".
class FloatASTnode : public ASTnode {
  double Val;
  TOKEN Tok;

public:
  FloatASTnode(TOKEN tok, double Val) : Val(Val), Tok(tok) {}
  virtual Value *codegen() override;
  const std::string &getType() const { return Tok.lexeme; }
  std::string to_string(int depth) const override {
    return indentString(depth) + "FloatLiteral: " + std::to_string(Val) + "\n";
  }
};

/// VariableASTnode - Class for referencing a variable (i.e. identifier), like
/// "a".
enum IDENT_TYPE { IDENTIFIER = 0 };
class VariableASTnode : public ASTnode {
protected:
  TOKEN Tok;
  std::string Name;
  IDENT_TYPE VarType;

public:
  VariableASTnode(TOKEN tok, const std::string &Name)
      : Tok(tok), Name(Name), VarType(IDENT_TYPE::IDENTIFIER) {}
  virtual Value *codegen() override;
  const TOKEN &getToken() const { return Tok; }
  Value *codegenAddress(llvm::Type *&ElTy) override;
  bool isValueLeft() const override { return true; }
  Value *arrayAsFunctionArgumentCodegen(llvm::Type *&ElTy, std::vector<int> &Dims) override;
  const std::string &getName() const { return Name; }
  const std::string &getType() const { return Tok.lexeme; }
  const IDENT_TYPE getVarType() const { return VarType; }
  std::string to_string(int depth) const override {
    return indentString(depth) + "Variable: " + Name + "\n"; 
  }
};

/// ParamAST - Class for a parameter declaration
class ParamAST {
  TOKEN Tok;
  std::string Name;
  std::string Type;
  std::vector<int> ArrayDimensions;

public:
  ParamAST(TOKEN tok, const std::string &name, const std::string &type, std::vector<int> dimensions = {})
      : Tok(tok), Name(name), Type(type), ArrayDimensions(std::move(dimensions)) {}
  const std::string &getName() const { return Name; }
  const std::string &getType() const { return Type; }
  const TOKEN &getToken() const { return Tok; }
  const std::vector<int> &getDimensions() { return ArrayDimensions; }
  std::string to_string(int depth) const {
    std::string dimensionsString;
    for(int i = 0; i < ArrayDimensions.size(); i++) {
      dimensionsString = dimensionsString + "[" + std::to_string(ArrayDimensions[i]) + "]";
    }
    return indentString(depth) + "Parameter: " + Type + " " + Name + dimensionsString + "\n";
  }
};

class EmptyStmtAST : public ASTnode {
  public:
  EmptyStmtAST() {}
  virtual Value *codegen() override;
  std::string to_string(int depth) const override {
    return indentString(depth) + "Empty Statement\n";
  }
};

/// DeclAST - Base class for declarations, variables and functions
class DeclAST : public ASTnode {
public:
  virtual ~DeclAST() {}
};

/// VarDeclAST - Class for a variable declaration
class VarDeclAST : public DeclAST {
  std::unique_ptr<VariableASTnode> Var;
  std::string Type;
  //for scalar values empty, {x, y, z} for array[x][y][z], defaults to empty initialization
  std::vector<int> ArrayDimensions;
public:
  VarDeclAST(std::unique_ptr<VariableASTnode> var, const std::string &type, std::vector<int> dimensions = {})
      : Var(std::move(var)), Type(type), ArrayDimensions(std::move(dimensions)) {}
  const std::string &getType() const { return Type; }
  const std::vector<int> &getDimensions() const { return ArrayDimensions; }
  virtual Value *codegen() override;
  const std::string &getName() const { return Var->getName(); }
  std::string to_string(int depth) const override {
    std::string dimensionsString;
    for(int i = 0; i < ArrayDimensions.size(); i++) {
      dimensionsString = dimensionsString + "[" + std::to_string(ArrayDimensions[i]) + "]";
    }
    //yes I asked claude code to clean up AST print out because I want to go to sleep
    // [AI-assisted: Claude] output tidy-up: space before dimensions only for arrays (no trailing space for scalars)
    if(!dimensionsString.empty()) dimensionsString = " " + dimensionsString;
    return indentString(depth) + "Variable Declaration: " + Type + " " + Var->getName() + dimensionsString + "\n";
  }
};

/// GlobVarDeclAST - Class for a Global variable declaration
class GlobVarDeclAST : public DeclAST {
  std::unique_ptr<VariableASTnode> Var;
  std::string Type;
  std::vector<int> ArrayDimensions;
public:
  GlobVarDeclAST(std::unique_ptr<VariableASTnode> var, const std::string &type, std::vector<int> dims = {})
      : Var(std::move(var)), Type(type), ArrayDimensions(std::move(dims)) {}
  const std::string &getType() const { return Type; }
  virtual Value *codegen() override;
  const std::string &getName() const { return Var->getName(); }
  std::string to_string(int depth) const override {
    // [AI-assisted: Claude] output tidy-up: print dimensions for global arrays, same format as VarDeclAST
    std::string dimensionsString;
    for(int i = 0; i < ArrayDimensions.size(); i++) {
      dimensionsString = dimensionsString + "[" + std::to_string(ArrayDimensions[i]) + "]";
    }
    if(!dimensionsString.empty()) dimensionsString = " " + dimensionsString;
    return indentString(depth) + "Global Variable Declaration: " + Type + " " + Var->getName() + dimensionsString + "\n";
  }
};

static void isValidArray(TOKEN tok, const std::string &name, llvm::Type *ElTy, const std::vector<int> &Dimensions);

/// FunctionPrototypeAST - Class for a function declaration's signature
class FunctionPrototypeAST {
  TOKEN Tok;
  std::string Name;
  std::string Type;
  std::vector<std::unique_ptr<ParamAST>> Params; // vector of parameters

public:
  FunctionPrototypeAST(TOKEN tok, const std::string &name, const std::string &type,
                       std::vector<std::unique_ptr<ParamAST>> params)
      : Tok(tok), Name(name), Type(type), Params(std::move(params)) {}

  const std::string &getName() const { return Name; }
  Function *codegen();
  const std::string &getType() const { return Type; }
  int getSize() const { return Params.size(); }
  std::vector<std::unique_ptr<ParamAST>> &getParams() { return Params; }

  const TOKEN &getToken() const { return Tok; } 

  std::string to_string(int depth) const {
    std::string niz = indentString(depth) + "Function Prototype: " + Type + " " + Name + "\n";
    for (auto &ptr : Params) {
      niz = niz + ptr->to_string(depth + 1); // indent every parameter by one for readability 
    }
    return niz;
  }
};

class ExprAST : public ASTnode {
  std::unique_ptr<ASTnode> Node1;
  TOKEN Op;
  std::unique_ptr<ASTnode> Node2;

public:
  ExprAST(std::unique_ptr<ASTnode> node1, TOKEN op,
          std::unique_ptr<ASTnode> node2)
      : Node1(std::move(node1)), Op(op), Node2(std::move(node2)) {}
  const std::string &getType();
  virtual Value *codegen() override;
  //to_string in for expressions is in order of OPERATOR, LEFT, RIGHT (prefix notation)
  std::string to_string(int depth) const override {
    return indentString(depth) + "Bin Operator: " + Op.lexeme + "\n" + Node1->to_string(depth + 1) + Node2->to_string(depth + 1);
  }
};

class UnaryExprAST : public ASTnode {
  TOKEN Op;
  std::unique_ptr<ASTnode> Operated;
  public :
  virtual Value *codegen() override;
  UnaryExprAST(TOKEN op, std::unique_ptr<ASTnode> operated) : Op(op), Operated(std::move(operated)) {}
  std::string to_string(int depth) const override {
    return indentString(depth) + "Un Operator: " + Op.lexeme + "\n" + Operated->to_string(depth + 1);

  }
};

//helper class for assigning operations, also supports a = b = c ...
class AssignmentExprAST : public ASTnode {
  TOKEN ID;
  std::unique_ptr<ASTnode> target;
  std::unique_ptr<ASTnode> right;
  public:
  virtual Value *codegen() override;
  AssignmentExprAST(TOKEN ident, std::unique_ptr<ASTnode> target, std::unique_ptr<ASTnode> desna) : ID(ident), target(std::move(target)), right(std::move(desna)) {}  
  std::string to_string(int depth) const override {
    // [AI-assisted: Claude] output tidy-up: removed empty ": " label and the extra blank line after the target
    return indentString(depth) + "Assignment\n" + target->to_string(depth + 1) + right->to_string(depth + 1);
  }
};

/// BlockAST - Class for a block with declarations followed by statements
class BlockAST : public ASTnode {
  std::vector<std::unique_ptr<VarDeclAST>> LocalDecls; // vector of local decls
  std::vector<std::unique_ptr<ASTnode>> Stmts;         // vector of statements

public:
  BlockAST(std::vector<std::unique_ptr<VarDeclAST>> localDecls,
           std::vector<std::unique_ptr<ASTnode>> stmts)
      : LocalDecls(std::move(localDecls)), Stmts(std::move(stmts)) {}
  virtual Value *codegen() override;
  std::string to_string(int depth) const override {
    std::string niz = indentString(depth) + "Block\n";
    for(auto &ptr1 : LocalDecls) {
      niz = niz + ptr1->to_string(depth + 1);
    }
    for(auto &ptr2 : Stmts) {
      niz = niz + ptr2->to_string(depth + 1);
    }
    return niz;
  }
};

/// FunctionDeclAST - This class represents a function definition itself.
class FunctionDeclAST : public DeclAST {
  std::unique_ptr<FunctionPrototypeAST> Proto;
  std::unique_ptr<ASTnode> Block;

public:
  FunctionDeclAST(std::unique_ptr<FunctionPrototypeAST> Proto,
                  std::unique_ptr<ASTnode> Block)
      : Proto(std::move(Proto)), Block(std::move(Block)) {}
  
  std::string to_string(int depth) const override {
    return indentString(depth) + "Function Declaration\n" + Proto->to_string(depth + 1) + Block->to_string(depth + 1);
  }
  virtual Value *codegen() override;
};

/// IfExprAST - Expression class for if/then/else.
class IfExprAST : public ASTnode {
  TOKEN Tok;
  std::unique_ptr<ASTnode> Cond, Then, Else;

public:
  IfExprAST(TOKEN tok, std::unique_ptr<ASTnode> Cond, std::unique_ptr<ASTnode> Then,
            std::unique_ptr<ASTnode> Else)
      : Tok(tok), Cond(std::move(Cond)), Then(std::move(Then)), Else(std::move(Else)) {}
  std::string to_string(int depth) const override {
    std::string niz = indentString(depth) + "If\n" + Cond->to_string(depth + 1) + Then->to_string(depth + 1);
    if(Else != nullptr) {
      niz = niz + indentString(depth + 1) + "Else\n"; 
      niz = niz + Else->to_string(depth + 2);
    }
    return niz;
  }
  virtual Value *codegen() override;
};

/// WhileExprAST - Expression class for while.
class WhileExprAST : public ASTnode {
  TOKEN Tok;
  std::unique_ptr<ASTnode> Cond, Body;

public:
  WhileExprAST(TOKEN tok, std::unique_ptr<ASTnode> cond, std::unique_ptr<ASTnode> body)
      : Tok(tok), Cond(std::move(cond)), Body(std::move(body)) {}
  std::string to_string(int depth) const override {
    std::string niz = indentString(depth) + "While\n" + Cond->to_string(depth + 1) + Body->to_string(depth + 1);
    return niz;
  }
  virtual Value *codegen() override;
};

/// ReturnAST - Class for a return value
class ReturnAST : public ASTnode {
  TOKEN Tok;
  std::unique_ptr<ASTnode> Val;

public:
  ReturnAST(TOKEN tok, std::unique_ptr<ASTnode> value) : Tok(tok), Val(std::move(value)) {}
  std::string to_string(int depth) const override {
    std::string niz = indentString(depth) + "Return\n";
    if(Val != nullptr) { //Value can be nullptr, for example return ;
      niz = niz + Val->to_string(depth + 1);
    }
    return niz;
  }
  virtual Value *codegen() override;
};

/// ArgsAST - Class for a function argumetn in a function call
class ArgsAST : public ASTnode {
  TOKEN Tok;
  std::string Callee;
  std::vector<std::unique_ptr<ASTnode>> ArgsList;

public:
  ArgsAST(TOKEN tok, const std::string &Callee, std::vector<std::unique_ptr<ASTnode>> list)
      : Tok(tok), Callee(Callee), ArgsList(std::move(list)) {}
  std::string to_string(int depth) const override {
    std::string niz = indentString(depth) + "Function Call: " + Callee + "\n";
    for(auto &ptr : ArgsList) {
      niz = niz + ptr->to_string(depth + 1);
    } 
    return niz;
  }
  virtual Value *codegen() override;
};

// [AI-generated: Claude] ProgramAST - root of the AST, holds all extern
// declarations followed by all top-level variable/function declarations
// (program ::= extern_list decl_list | decl_list)
class ProgramAST : public ASTnode {
  std::vector<std::unique_ptr<FunctionPrototypeAST>> Externs;
  std::vector<std::unique_ptr<ASTnode>> Decls;

public:
  ProgramAST(std::vector<std::unique_ptr<FunctionPrototypeAST>> externs,
             std::vector<std::unique_ptr<ASTnode>> decls)
      : Externs(std::move(externs)), Decls(std::move(decls)) {}
  std::vector<std::unique_ptr<FunctionPrototypeAST>> &getExterns() { return Externs; }
  std::vector<std::unique_ptr<ASTnode>> &getDecls() { return Decls; }

  std::string to_string(int depth) const override {
    std::string niz = indentString(depth) + "Program\n";
    for (auto &ptr : Externs) {
      niz = niz + ptr->to_string(depth + 1);
    }
    for (auto &ptr : Decls) {
      niz = niz + ptr->to_string(depth + 1);
    }
    return niz;
  }
  virtual Value *codegen() override;
};

class AccessArrElementAST : public ASTnode {
  TOKEN Tok;
  std::string Name;
  std::vector<std::unique_ptr<ASTnode>> Indicies; //subtrees for each array index, as they can be expressions
  
public:
  AccessArrElementAST(TOKEN tok, const std::string &name, std::vector<std::unique_ptr<ASTnode>> indices) : Tok(tok), Name(name), Indicies(std::move(indices)) {}
  Value *codegen() override;
  Value *codegenAddress(llvm::Type *&ElTy) override;
  bool isValueLeft() const override { return true; }
  std::string to_string(int depth) const override {
    std::string arrayAccessString = indentString(depth) + "Access of array element: " + Name + "\n";
    for(auto &index : Indicies) {
      arrayAccessString = arrayAccessString + index->to_string(depth + 1);
    }
    return arrayAccessString;
  };
  TOKEN getToken() const { return Tok; }
  const std::string &getName() const { return Name; }
};

// [AI-generated: Claude] operator<< from spec 1.3, adapted to to_string(depth)
llvm::raw_ostream &operator<<(llvm::raw_ostream &os, const ASTnode &ast) {
  os << ast.to_string(0);
  return os;
}

/// LogError* - These are little helper function for error handling.
//token that caused the error, so the message also says what was actually found
static std::string foundToken(const TOKEN &tok) {
  if(tok.type == EOF_TOK) return "end of file";
  return "'" + tok.lexeme + "'";
}

//syntax errors: line:column Syntax error: message (found 'token')
//showFound = false when the token itself is not the problem (e.g. '=' after an invalid left side)
std::unique_ptr<ASTnode> LogError(TOKEN tok, const std::string &Str, bool showFound = true) {
  if(showFound) fprintf(stderr, "%d:%d Syntax error: %s (found %s)\n", tok.lineNo, tok.columnNo, Str.c_str(), foundToken(tok).c_str());
  else fprintf(stderr, "%d:%d Syntax error: %s\n", tok.lineNo, tok.columnNo, Str.c_str());
  exit(2);
  return nullptr;
}

std::unique_ptr<FunctionPrototypeAST> LogErrorP(TOKEN tok, const std::string &Str) {
  LogError(tok, Str);
  exit(2);
  return nullptr;
}

std::unique_ptr<ASTnode> LogError(const char *Str) {
  fprintf(stderr, "Error: %s\n", Str);
  exit(2);
  return nullptr;
}

//LogError that returns Value *, for semantic errors
//kinds used: type, scope, undeclared name, arity, array dimension, invalid array use
Value *LogErrorV(TOKEN tok, const char *Str, std::string desc) {
  fprintf(stderr, "%d:%d Semantic error (%s): %s\n", tok.lineNo, tok.columnNo, Str, desc.c_str());
  exit(2);
  return nullptr;
}



// top-level AST, filled by the parser, used by the AST printer and codegen
static std::vector<std::unique_ptr<FunctionPrototypeAST>> ExternDecls;
static std::vector<std::unique_ptr<ASTnode>> TopLevelDecls;

//===----------------------------------------------------------------------===//
// Recursive Descent - Function call for each production
//===----------------------------------------------------------------------===//

static std::unique_ptr<ASTnode> ParseDecl();
static std::unique_ptr<ASTnode> ParseStmt();
static std::unique_ptr<ASTnode> ParseBlock();
static std::unique_ptr<ASTnode> ParseExper();
static std::unique_ptr<ParamAST> ParseParam();
static std::unique_ptr<VarDeclAST> ParseLocalDecl();
static std::vector<std::unique_ptr<ASTnode>> ParseStmtListPrime();
//added the lowest level, parsePrimary for atoms such as variables, function calls, literals ...
static std::unique_ptr<ASTnode> ParsePrimary(); 
static std::unique_ptr<ASTnode> ParseIdentTail(TOKEN id); 
static std::vector<std::unique_ptr<ASTnode>> ParseArgs();
static std::unique_ptr<ASTnode> ParseIntNumberExpr();
static std::unique_ptr<ASTnode> ParseFloatNumberExpr();
static std::unique_ptr<ASTnode> ParseBoolExpr();
static std::vector<std::unique_ptr<ASTnode>> ParseArgList();
static std::unique_ptr<ASTnode> ParseUnary();
static std::unique_ptr<ASTnode> ParseMulExpr();
static std::unique_ptr<ASTnode> ParseAddExpr(); 
static std::unique_ptr<ASTnode> ParseRelExpr();
static std::unique_ptr<ASTnode> ParseEqualityExpr();
static std::unique_ptr<ASTnode> ParseANDExpr();
static std::unique_ptr<ASTnode> ParseRvalExpr();
static bool ParseDim(std::vector<int> &dimensions);


//

//function prototypes for first, follow sets and vartypes
static bool isVarType(int t);
static bool isFirstExpr(int t);
static bool isFirstStmt(int t);
static bool isFollowStmt(int t);

static bool ParseDim(std::vector<int> &dimensions) {
  while(CurTok.type == LBOX) {
    getNextToken(); //eat [
    if(CurTok.type != INT_LIT) {
      LogError(CurTok, "expected an integer literal as array dimension");
      return false;
    }
    dimensions.push_back(CurTok.getIntVal());
    getNextToken(); //eat dimension
    if(CurTok.type != RBOX) {
      LogError(CurTok, "expected ']' after array dimension");
      return false;
    }
    getNextToken(); //eat ]
  }
  return true;
}

//helper functions for often needed set belonging checks
static bool isVarType(int t) {
  if(t == INT_TOK || t == FLOAT_TOK || t == BOOL_TOK) return true;
  return false;
}

static bool isFirstExpr(int t) {
  if(t == MINUS || t == NOT || t == LPAR || t == IDENT || t == INT_LIT || t == FLOAT_LIT || t == BOOL_LIT) return true;
  return false;
}

//FIRST(STMT) = FIRST(EXPR) + {; { if while return}
static bool isFirstStmt(int t) {
  if(isFirstExpr(t) || t == SC || t == LBRA || t == IF || t == WHILE || t == RETURN) return true;
  return false;
}

//FOLLOW(STMT) = FIRST(STMT) + { } }
static bool isFollowStmt(int t) {
  if(isFirstStmt(t) || t == RBRA) return true;
  return false;
}

static std::unique_ptr<ASTnode> ParsePrimary() {
  if(CurTok.type == LPAR) {
    getNextToken();
    auto exprParsed = ParseExper();
    if(exprParsed == nullptr) {
      return nullptr; 
    }
    if(CurTok.type != RPAR) {
      return LogError(CurTok, "expected ')' after expression");
    }
    getNextToken();
    return exprParsed;
  }
  else if(CurTok.type == IDENT) {
    TOKEN identifierTokenSaved = CurTok;
    getNextToken();
    auto ident_tailParsed = ParseIdentTail(identifierTokenSaved);
    if(ident_tailParsed == nullptr) return nullptr;
    return ident_tailParsed;
  }
  if(CurTok.type == INT_LIT) {
    auto integerLiteralParsed = ParseIntNumberExpr();
    if(integerLiteralParsed == nullptr) return nullptr;
    return integerLiteralParsed;
  }
  if(CurTok.type == FLOAT_LIT) {
    auto floatLiteralParsed = ParseFloatNumberExpr();
    if(floatLiteralParsed == nullptr) return nullptr;
    return floatLiteralParsed;
  }
  if(CurTok.type == BOOL_LIT) {
    auto boolLiteralParsed = ParseBoolExpr();
    if(boolLiteralParsed == nullptr) return nullptr;
    return boolLiteralParsed;
  }
  else {
    return LogError(CurTok, "expected expression, literal or identifier");
  }
}

//seperate helper function for parsing after identifier

/*  ident_tail ::= "(" args ")"
              |  epsilon
  args ::= arg_list
        |  epsilon
  arg_list ::= expr arg_list'
  arg_list' ::= "," expr arg_list'
             |  epsilon
*/
static std::unique_ptr<ASTnode> ParseIdentTail(TOKEN identifierToken) {
  if(CurTok.type == LPAR) {
    getNextToken();
    auto argsParsed = ParseArgs();
    if(CurTok.type != RPAR) return LogError(CurTok, "expected ',' or ')' in arguments of function call to " + identifierToken.lexeme);
    getNextToken();
    return std::make_unique<ArgsAST>(identifierToken, identifierToken.getIdentifierStr(), std::move(argsParsed));
  }
  //recursion down back to another parsePrimary -> identtail -> arrayAccess production allows nested array accesses, such as x[y[z[i]]]
  else if(CurTok.type == LBOX) {
    std::vector<std::unique_ptr<ASTnode>> Indxs;
    while(CurTok.type == LBOX) {
      getNextToken();
      auto index = ParseExper();
      if(!index) return nullptr;
      if(CurTok.type != RBOX) return LogError(CurTok, "expected ']' after index of array " + identifierToken.lexeme);
      getNextToken();
      Indxs.push_back(std::move(index));
    }
    return std::make_unique<AccessArrElementAST>(identifierToken, identifierToken.getIdentifierStr(), std::move(Indxs));
  }
  return std::make_unique<VariableASTnode>(identifierToken, identifierToken.getIdentifierStr());
}

static std::vector<std::unique_ptr<ASTnode>> ParseArgs() {
  if(CurTok.type == RPAR) {
    std::vector<std::unique_ptr<ASTnode>> vector;
    return vector;
  }
  auto argumentListParsed = ParseArgList();
  return argumentListParsed;
}
/*
  arg_list ::= expr arg_list'
  arg_list' ::= "," expr arg_list'
             |  epsilon
*/
static std::vector<std::unique_ptr<ASTnode>> ParseArgList() {
  std::vector<std::unique_ptr<ASTnode>> vector;
  auto experParsed = ParseExper();
  if(experParsed != nullptr) vector.push_back(std::move(experParsed));
  while(CurTok.type == COMMA) {
    getNextToken();
    experParsed = ParseExper();
    if(experParsed != nullptr) vector.push_back(std::move(experParsed));
  }

  return vector;
}

//unary ::= "-" unary | "!" unary | primary

static std::unique_ptr<ASTnode> ParseUnary() {
  if(CurTok.type == MINUS || CurTok.type == NOT) {
    TOKEN op = CurTok;
    getNextToken();
    auto unaryParsed = ParseUnary();
    if(unaryParsed == nullptr) return nullptr;
    return std::make_unique<UnaryExprAST>(op, std::move(unaryParsed));
  }
  else {
    return ParsePrimary();
  }
}

/*
mul_expr  ::= unary mul_expr'
mul_expr' ::= "*" unary mul_expr' | "/" unary mul_expr' | "%" unary mul_expr' | ε

*/
static std::unique_ptr<ASTnode> ParseMulExpr() {
  auto unaryExprParsed = ParseUnary();
  if(unaryExprParsed == nullptr) return nullptr;
  
  while(CurTok.type == ASTERIX || CurTok.type == DIV || CurTok.type == MOD) {
    TOKEN op = CurTok;
    getNextToken();
    auto unaryTemp = ParseUnary();
    if(unaryTemp == nullptr) return nullptr;
    unaryExprParsed = std::make_unique<ExprAST>(std::move(unaryExprParsed), op, std::move(unaryTemp));
  }
  
  return unaryExprParsed;
}

/*
  add_expr ::= mul_expr add_expr'
  add_expr' ::= "+" mul_expr add_expr'
             |  "-" mul_expr add_expr'
             |  epsilon
*/
static std::unique_ptr<ASTnode> ParseAddExpr() {
  auto addExprParsed = ParseMulExpr();

  if(addExprParsed == nullptr) return nullptr;

  while(CurTok.type == PLUS || CurTok.type == MINUS) {
    TOKEN op = CurTok;
    getNextToken();
    auto mulExpr2 = ParseMulExpr();
    if(mulExpr2 == nullptr) return nullptr;
    addExprParsed = std::make_unique<ExprAST>(std::move(addExprParsed), op, std::move(mulExpr2));
  }

  return addExprParsed;
}


/*
rel_expr  ::= add_expr rel_expr'
rel_expr' ::= "<=" add_expr rel_expr'
           |  "<"  add_expr rel_expr'
           |  ">=" add_expr rel_expr'
           |  ">"  add_expr rel_expr'
           |  ε
*/
static std::unique_ptr<ASTnode> ParseRelExpr() {
  auto parsedRelExpr = ParseAddExpr();
  if(parsedRelExpr == nullptr) return nullptr;
  
  while(CurTok.type == LE || CurTok.type == LT || CurTok.type == GE || CurTok.type == GT) {
    TOKEN op = CurTok;
    getNextToken();
    auto relExpr2 = ParseAddExpr();
    if(relExpr2 == nullptr) return nullptr;
    parsedRelExpr = std::make_unique<ExprAST>(std::move(parsedRelExpr), op, std::move(relExpr2));
  }

  return parsedRelExpr;
}


/*
eq_expr  ::= rel_expr eq_expr'
eq_expr' ::= "==" rel_expr eq_expr'
          |  "!=" rel_expr eq_expr'
          |  ε
*/
static std::unique_ptr<ASTnode> ParseEqualityExpr() {
  auto equalityExpr = ParseRelExpr();
  if(equalityExpr == nullptr) return nullptr;

  while(CurTok.type == EQ || CurTok.type == NE) {
    TOKEN op = CurTok;
    getNextToken();
    auto eqExpr2 = ParseRelExpr();
    if(eqExpr2 == nullptr) return nullptr;
    equalityExpr = std::make_unique<ExprAST>(std::move(equalityExpr), op, std::move(eqExpr2));
  }
  return equalityExpr;
}

/*
  and_expr ::= eq_expr and_expr'
  and_expr' ::= "&&" eq_expr and_expr'
             |  epsilon
*/
static std::unique_ptr<ASTnode> ParseANDExpr() {
  auto andExpr = ParseEqualityExpr();
  if(andExpr == nullptr) return nullptr;
  while(CurTok.type == AND) {
    TOKEN op = CurTok;
    getNextToken();
    auto rightSide = ParseEqualityExpr();
    andExpr = std::make_unique<ExprAST>(std::move(andExpr), op, std::move(rightSide));
  }
  return andExpr;
}

/*
rval      ::= and_expr rval'
rval'     ::= "||" and_expr rval' | ε
*/
static std::unique_ptr<ASTnode> ParseRvalExpr() {
  auto rvalExpr = ParseANDExpr();
  if(rvalExpr == nullptr) return nullptr;
  
  while(CurTok.type == OR) {
    TOKEN op = CurTok;
    getNextToken();
    auto right = ParseANDExpr();
    rvalExpr = std::make_unique<ExprAST>(std::move(rvalExpr), op, std::move(right));
  }
  return rvalExpr;
}




// element ::= FLOAT_LIT
static std::unique_ptr<ASTnode> ParseFloatNumberExpr() {
  auto Result = std::make_unique<FloatASTnode>(CurTok, CurTok.getFloatVal());
  getNextToken(); // consume the number
  return std::move(Result);
}

// element ::= INT_LIT
static std::unique_ptr<ASTnode> ParseIntNumberExpr() {
  auto Result = std::make_unique<IntASTnode>(CurTok, CurTok.getIntVal());
  getNextToken(); // consume the number
  return std::move(Result);
}

// element ::= BOOL_LIT
static std::unique_ptr<ASTnode> ParseBoolExpr() {
  auto Result = std::make_unique<BoolASTnode>(CurTok, CurTok.getBoolVal());
  getNextToken(); // consume the number
  return std::move(Result);
}

// param_list_prime ::= "," param param_list_prime
//                   |  ε
static std::vector<std::unique_ptr<ParamAST>> ParseParamListPrime() {
  std::vector<std::unique_ptr<ParamAST>> param_list;

  if (CurTok.type == COMMA) { // more parameters in list
    getNextToken();           // eat ","

    auto param = ParseParam();
    if (param) {
      //printf("found param in param_list_prime: %s\n", param->getName().c_str());
      param_list.push_back(std::move(param));
      auto param_list_prime = ParseParamListPrime();
      for (unsigned i = 0; i < param_list_prime.size(); i++) {
        param_list.push_back(std::move(param_list_prime.at(i)));
      }
    }
  } else if (CurTok.type == RPAR) { // FOLLOW(param_list_prime)
    // expand by param_list_prime ::= ε
    // do nothing
  } else {
    LogError(CurTok, "expected ',' or ')' in parameter list");
  }

  return param_list;
}

// param ::= var_type IDENT
static std::unique_ptr<ParamAST> ParseParam() {

  if(CurTok.type != INT_TOK && CurTok.type != FLOAT_TOK && CurTok.type != BOOL_TOK) {
    LogError(CurTok, "expected 'int', 'float' or 'bool' as parameter type");
    return nullptr;
  }
  std::string Type = CurTok.lexeme;
  getNextToken();
  if(CurTok.type != IDENT) {
    LogError(CurTok, "expected parameter name after type '" + Type + "'");
    return nullptr;
  }
  std::string Name = CurTok.getIdentifierStr();
  TOKEN paramToken = CurTok;
  getNextToken();
  std::vector<int> dimensions;
  if(!ParseDim(dimensions)) return nullptr;
  auto P = std::make_unique<ParamAST>(paramToken, Name, Type, std::move(dimensions));

  return P;
}

// param_list ::= param param_list_prime
static std::vector<std::unique_ptr<ParamAST>> ParseParamList() {
  std::vector<std::unique_ptr<ParamAST>> param_list;

  auto param = ParseParam();
  if (param) {
    param_list.push_back(std::move(param));
    auto param_list_prime = ParseParamListPrime();
    for (unsigned i = 0; i < param_list_prime.size(); i++) {
      param_list.push_back(std::move(param_list_prime.at(i)));
    }
  }

  return param_list;
}

// params ::= param_list
//         |  ε
static std::vector<std::unique_ptr<ParamAST>> ParseParams() {
  std::vector<std::unique_ptr<ParamAST>> param_list;

  std::string Type;
  std::string Name = "";

  if (CurTok.type == INT_TOK || CurTok.type == FLOAT_TOK ||
      CurTok.type == BOOL_TOK) { // FIRST(param_list)

    auto list = ParseParamList();
    for (unsigned i = 0; i < list.size(); i++) {
      param_list.push_back(std::move(list.at(i)));
    }

  } else if (CurTok.type == VOID_TOK) { // FIRST("void")
    // void
    // check that the next token is a )
    getNextToken(); // eat 'void'
    if (CurTok.type != RPAR) {
      LogError(CurTok, "expected ')' after 'void', a void parameter list cannot have other parameters");
    }
  } else if (CurTok.type == RPAR) { // FOLLOW(params)
    // expand by params ::= ε
    // do nothing
  } else {
    LogError(CurTok, "expected parameter type 'int', 'float', 'bool', 'void' or ')' in parameter list");
  }

  return param_list;
}

// expr ::= rval expr'
// expr' ::= "=" expr | epsilon
static std::unique_ptr<ASTnode> ParseExper() {
  auto L = ParseRvalExpr();
  if(!L) return nullptr;
  if(CurTok.type != ASSIGN) return L;
  if(!L->isValueLeft()) {
    return LogError(CurTok, "left side of assignment must be a variable or an array element", false);
  }
  TOKEN asnmTok = CurTok;
  getNextToken();

  auto R = ParseExper(); //recursion gurantees right associativity for a = b = c -> a = (b = c)
  if(!R) return nullptr;
  
  return std::make_unique<AssignmentExprAST>(asnmTok, std::move(L), std::move(R));
}

// expr_stmt ::= expr ";"
//            |  ";"
static std::unique_ptr<ASTnode> ParseExperStmt() {

  if (CurTok.type == SC) { // empty statement
    getNextToken();        // eat ;
    return std::make_unique<EmptyStmtAST>();
  } else {
    auto expr = ParseExper();
    if (expr) {
      if (CurTok.type == SC) {
        getNextToken(); // eat ;
        return expr;
      } else {
        LogError(CurTok, "expected ';' to end expression statement");
      }
    } else
      return nullptr;
  }
  return nullptr;
}

// else_stmt  ::= "else" block
//             |  ε
static std::unique_ptr<ASTnode> ParseElseStmt() {

  if (CurTok.type == ELSE) { // FIRST(else_stmt)
    // expand by else_stmt  ::= "else" block
    getNextToken(); // eat "else"

    if (!(CurTok.type == LBRA)) {
      return LogError(CurTok, "expected '{' to start else block of if statement");
    }
    auto Else = ParseBlock();
    if (!Else)
      return nullptr;
    return Else;
  } else if (isFollowStmt(CurTok.type)) { // FOLLOW(else_stmt)
    // expand by else_stmt  ::= ε
    // return an empty statement
    return nullptr;
  } else if (isVarType(CurTok.type)) {
    LogError(CurTok, "local variable declarations must come before all statements in a block");
  } else
    LogError(CurTok, "expected 'else', a statement or '}' after if block");

  return nullptr;
}

// if_stmt ::= "if" "(" expr ")" block else_stmt
static std::unique_ptr<ASTnode> ParseIfStmt() {
  TOKEN ifToken = CurTok;
  getNextToken(); // eat the if.
  if (CurTok.type == LPAR) {
    getNextToken(); // eat (
    // condition.
    auto Cond = ParseExper();
    if (!Cond)
      return nullptr;
    if (CurTok.type != RPAR)
      return LogError(CurTok, "expected ')' after if condition");
    getNextToken(); // eat )

    if (!(CurTok.type == LBRA)) {
      return LogError(CurTok, "expected '{' to start then block of if statement");
    }

    auto Then = ParseBlock();
    if (!Then)
      return nullptr;
    auto Else = ParseElseStmt();

    return std::make_unique<IfExprAST>(ifToken, std::move(Cond), std::move(Then),
                                       std::move(Else));

  } else
    return LogError(CurTok, "expected '(' after 'if'");

  return nullptr;
}

// return_stmt ::= "return" ";"
//             |  "return" expr ";"
static std::unique_ptr<ASTnode> ParseReturnStmt() {
  TOKEN ReturnToken = CurTok;
  getNextToken(); // eat the return
  if (CurTok.type == SC) {
    getNextToken(); // eat the ;
    // return a null value
    return std::make_unique<ReturnAST>(ReturnToken, std::move(nullptr));
  } else if (isFirstExpr(CurTok.type)) { // FIRST(expr)
    auto val = ParseExper();
    if (!val)
      return nullptr;

    if (CurTok.type == SC) {
      getNextToken(); // eat the ;
      return std::make_unique<ReturnAST>(ReturnToken, std::move(val));
    } else
      return LogError(CurTok, "expected ';' after return value");
  } else
    return LogError(CurTok, "expected expression or ';' after 'return'");

  return nullptr;
}

// while_stmt ::= "while" "(" expr ")" stmt
static std::unique_ptr<ASTnode> ParseWhileStmt() {
  TOKEN whileTok = CurTok;
  getNextToken(); // eat the while.
  if (CurTok.type == LPAR) {
    getNextToken(); // eat (
    // condition.
    auto Cond = ParseExper();
    if (!Cond)
      return nullptr;
    if (CurTok.type != RPAR)
      return LogError(CurTok, "expected ')' after while condition");
    getNextToken(); // eat )

    auto Body = ParseStmt();
    if (!Body)
      return nullptr;

    return std::make_unique<WhileExprAST>(whileTok, std::move(Cond), std::move(Body));
  } else
    return LogError(CurTok, "expected '(' after 'while'");
}

// stmt ::= expr_stmt
//      |  block
//      |  if_stmt
//      |  while_stmt
//      |  return_stmt
static std::unique_ptr<ASTnode> ParseStmt() {

  if (isFirstExpr(CurTok.type) || CurTok.type == SC) { // FIRST(expr_stmt)
    // expand by stmt ::= expr_stmt
    auto expr_stmt = ParseExperStmt();
    // fprintf(stderr, "Parsed an expression statement\n");
    return expr_stmt;
  } else if (CurTok.type == LBRA) { // FIRST(block)
    auto block_stmt = ParseBlock();
    if (block_stmt) {
      // fprintf(stderr, "Parsed a block\n");
      return block_stmt;
    }
  } else if (CurTok.type == IF) { // FIRST(if_stmt)
    auto if_stmt = ParseIfStmt();
    if (if_stmt) {
      // fprintf(stderr, "Parsed an if statment\n");
      return if_stmt;
    }
  } else if (CurTok.type == WHILE) { // FIRST(while_stmt)
    auto while_stmt = ParseWhileStmt();
    if (while_stmt) {
      // fprintf(stderr, "Parsed a while statment\n");
      return while_stmt;
    }
  } else if (CurTok.type == RETURN) { // FIRST(return_stmt)
    auto return_stmt = ParseReturnStmt();
    if (return_stmt) {
      // fprintf(stderr, "Parsed a return statment\n");
      return return_stmt;
    }
  }
  // else if(CurTok.type == RBRA) { // FOLLOW(stmt_list_prime)
  //  expand by stmt_list_prime ::= ε
  //  do nothing
  //}
  else { // syntax error
    return LogError(CurTok, "expected statement");
  }
  return nullptr;
}

// stmt_list ::= stmt stmt_list_prime
static std::vector<std::unique_ptr<ASTnode>> ParseStmtList() {
  return ParseStmtListPrime();
}

// stmt_list_prime ::= stmt stmt_list_prime
//                  |  ε
static std::vector<std::unique_ptr<ASTnode>> ParseStmtListPrime() {
  std::vector<std::unique_ptr<ASTnode>> stmt_list; // vector of statements
  if (isFirstStmt(CurTok.type)) { // FIRST(stmt)
    // expand by stmt_list ::= stmt stmt_list_prime
    auto stmt = ParseStmt();
    if (stmt) {
      stmt_list.push_back(std::move(stmt));
    }
    auto stmt_prime = ParseStmtListPrime();
    for (unsigned i = 0; i < stmt_prime.size(); i++) {
      stmt_list.push_back(std::move(stmt_prime.at(i)));
    }

  } else if (CurTok.type == RBRA) { // FOLLOW(stmt_list_prime)
    // expand by stmt_list_prime ::= ε
    // do nothing
  }
  else if (isVarType(CurTok.type)) LogError(CurTok, "local variable declarations must come before all statements in a block");
  else LogError(CurTok, "expected statement or '}'");
  return stmt_list; // note stmt_list can be empty as we can have empty blocks,
                    // etc.
}

// local_decls_prime ::= local_decl local_decls_prime
//                    |  ε
static std::vector<std::unique_ptr<VarDeclAST>> ParseLocalDeclsPrime() {
  std::vector<std::unique_ptr<VarDeclAST>>
      local_decls_prime; // vector of local decls

  if (isVarType(CurTok.type)) { // FIRST(local_decl)
    auto local_decl = ParseLocalDecl();
    if (local_decl) {
      local_decls_prime.push_back(std::move(local_decl));
    }
    auto prime = ParseLocalDeclsPrime();
    for (unsigned i = 0; i < prime.size(); i++) {
      local_decls_prime.push_back(std::move(prime.at(i)));
    }
  } else if (isFollowStmt(CurTok.type)) { // FOLLOW(local_decls_prime)
    // expand by local_decls_prime ::=  ε
    // do nothing;
  } else {
    if (CurTok.type == VOID_TOK) LogError(CurTok, "local variables cannot be of type 'void'", false);
    LogError(CurTok, "expected local variable declaration, statement or '}'");
  }

  return local_decls_prime;
}

// local_decl ::= var_type IDENT ";"
// var_type ::= "int"
//           |  "float"
//           |  "bool"
static std::unique_ptr<VarDeclAST> ParseLocalDecl() {
  TOKEN PrevTok;
  std::string Type;
  std::string Name = "";
  std::unique_ptr<VarDeclAST> local_decl;

  if (isVarType(CurTok.type)) { // FIRST(var_type)
    PrevTok = CurTok;
    getNextToken(); // eat 'int' or 'float or 'bool'
    if (CurTok.type == IDENT) {
      Type = PrevTok.lexeme;
      Name = CurTok.getIdentifierStr(); // save the identifier name
      auto ident = std::make_unique<VariableASTnode>(CurTok, Name);
      

      getNextToken(); // eat 'IDENT'
      
      std::vector<int> dimensionsArray;
      if(!ParseDim(dimensionsArray)) return nullptr; //if primitive type variable or syntactically correct declaration, it returns true


      if (CurTok.type != SC) {
        LogError(CurTok, "expected ';' to end local variable declaration");
        return nullptr;
      }
      getNextToken(); // eat ';'
      local_decl = std::make_unique<VarDeclAST>(std::move(ident), Type, std::move(dimensionsArray));
      // fprintf(stderr, "Parsed a local variable declaration\n");
    } else {
      LogError(CurTok, "expected variable name after type '" + PrevTok.lexeme + "' in local variable declaration");
      return nullptr;
    }
  }
  return local_decl;
}

// local_decls ::= local_decl local_decls_prime
static std::vector<std::unique_ptr<VarDeclAST>> ParseLocalDecls() {
  std::vector<std::unique_ptr<VarDeclAST>> local_decls; // vector of local decls

  if (isVarType(CurTok.type)) { // FIRST(local_decl)

    auto local_decl = ParseLocalDecl();
    if (local_decl) {
      local_decls.push_back(std::move(local_decl));
    }
    auto local_decls_prime = ParseLocalDeclsPrime();
    for (unsigned i = 0; i < local_decls_prime.size(); i++) {
      local_decls.push_back(std::move(local_decls_prime.at(i)));
    }

  } else if (isFollowStmt(CurTok.type)) { // FOLLOW(local_decls)
                                     // do nothing
  } else {
    if (CurTok.type == VOID_TOK) LogError(CurTok, "local variables cannot be of type 'void'", false);
    LogError(CurTok, "expected local variable declaration, statement or '}'");
  }

  return local_decls;
}

// parse block
// block ::= "{" local_decls stmt_list "}"
static std::unique_ptr<ASTnode> ParseBlock() {
  std::vector<std::unique_ptr<VarDeclAST>> local_decls; // vector of local decls
  std::vector<std::unique_ptr<ASTnode>> stmt_list;      // vector of statements

  getNextToken(); // eat '{'

  local_decls = ParseLocalDecls();
  // fprintf(stderr, "Parsed a set of local variable declaration\n");
  stmt_list = ParseStmtList();
  // fprintf(stderr, "Parsed a list of statements\n");
  if (CurTok.type == RBRA)
    getNextToken(); // eat '}'
  else {            // syntax error
    LogError(CurTok, "expected '}' to close block");
    return nullptr;
  }

  return std::make_unique<BlockAST>(std::move(local_decls),
                                    std::move(stmt_list));
}

// decl ::= var_decl
//       |  fun_decl
static std::unique_ptr<ASTnode> ParseDecl() {
  std::string IdName;
  std::vector<std::unique_ptr<ParamAST>> param_list;

  TOKEN PrevTok = CurTok; // to keep track of the type token

  if (CurTok.type == VOID_TOK || CurTok.type == INT_TOK ||
      CurTok.type == FLOAT_TOK || CurTok.type == BOOL_TOK) {
    getNextToken(); // eat the VOID_TOK, INT_TOK, BOOL_TOK or FLOAT_TOK


    if (CurTok.type == IDENT) {
      TOKEN idTok = CurTok;
      IdName = CurTok.getIdentifierStr();
      auto ident = std::make_unique<VariableASTnode>(CurTok, IdName);
      getNextToken(); // eat the IDENT
      if (CurTok.type ==
          SC || CurTok.type == LBOX) {         // found ';' then this is a global variable declaration.
        
          std::vector<int> dimensionsArray;
          if(!ParseDim(dimensionsArray)) {
            return nullptr;
          }
          if(CurTok.type != SC) {
            LogError(CurTok, "expected ';' to end global variable declaration");
            return nullptr;
          }

          getNextToken(); // eat ;
        // fprintf(stderr, "Parsed a variable declaration\n");

        if (PrevTok.type != VOID_TOK)
          return std::make_unique<GlobVarDeclAST>(std::move(ident),
                                                  PrevTok.lexeme, std::move(dimensionsArray));
        else
          return LogError(PrevTok, "variable " + IdName + " cannot be of type 'void'", false);
      } else if (CurTok.type ==
                 LPAR) { // found '(' then this is a function declaration.
        getNextToken();  // eat (

        auto P =
            ParseParams(); // parse the parameters, returns a vector of params
        // if (P.size() == 0) return nullptr;
        // fprintf(stderr, "Parsed parameter list for function\n");

        if (CurTok.type != RPAR) // syntax error
          return LogError(CurTok, "expected ')' after parameter list of function " + IdName);

        getNextToken();          // eat )
        if (CurTok.type == SC) // syntax error
          return LogError(CurTok, "expected '{' to start body of function " + IdName + ", declarations without a body are only allowed with 'extern'");
        if (CurTok.type != LBRA) // syntax error
          return LogError(CurTok, "expected '{' to start body of function " + IdName);

        auto B = ParseBlock(); // parse the function body
        if (!B)
          return nullptr;
        // else
          // fprintf(stderr, "Parsed block of statements in function\n");

        // now create a Function prototype
        // create a Function body
        // put these to together
        // and return a std::unique_ptr<FunctionDeclAST>
        // fprintf(stderr, "Parsed a function declaration\n");

        auto Proto = std::make_unique<FunctionPrototypeAST>(idTok,
            IdName, PrevTok.lexeme, std::move(P));
        return std::make_unique<FunctionDeclAST>(std::move(Proto),
                                                 std::move(B));
      } else
        return LogError(CurTok, "expected ';', '[' or '(' after " + IdName + " in declaration");
    } else
      return LogError(CurTok, "expected variable or function name after type '" + PrevTok.lexeme + "'");

  } else
    LogError(CurTok,
             "expected 'void', 'int', 'float' or 'bool' to start a declaration"); // syntax error

  return nullptr;
}

// decl_list_prime ::= decl decl_list_prime
//                  |  ε
static void ParseDeclListPrime() {
  if (CurTok.type == VOID_TOK || CurTok.type == INT_TOK ||
      CurTok.type == FLOAT_TOK || CurTok.type == BOOL_TOK) { // FIRST(decl)

    if (auto decl = ParseDecl()) {
      TopLevelDecls.push_back(std::move(decl));
      // fprintf(stderr, "Parsed a top-level variable or function declaration\n");
    }
    ParseDeclListPrime();
  } else if (CurTok.type == EOF_TOK) { // FOLLOW(decl_list_prime)
    // expand by decl_list_prime ::= ε
    // do nothing
  } else if (CurTok.type == EXTERN) { // syntax error
    LogError(CurTok, "extern declarations must come before all other declarations");
  } else { // syntax error
    LogError(CurTok, "expected function or global variable declaration starting with 'void', 'int', 'float' or 'bool'");
  }
}

// decl_list ::= decl decl_list_prime
static void ParseDeclList() {
  auto decl = ParseDecl();
  if (decl) {
    TopLevelDecls.push_back(std::move(decl));
    // fprintf(stderr, "Parsed a top-level variable or function declaration\n");
    ParseDeclListPrime();
  }
}

// extern ::= "extern" type_spec IDENT "(" params ")" ";"
static std::unique_ptr<FunctionPrototypeAST> ParseExtern() {
  std::string IdName;
  TOKEN PrevTok;

  if (CurTok.type == EXTERN) {
    getNextToken(); // eat the EXTERN

    if (CurTok.type == VOID_TOK || CurTok.type == INT_TOK ||
        CurTok.type == FLOAT_TOK || CurTok.type == BOOL_TOK) {

      PrevTok = CurTok; // to keep track of the type token
      getNextToken();   // eat the VOID_TOK, INT_TOK, BOOL_TOK or FLOAT_TOK

      if (CurTok.type == IDENT) {
        TOKEN identToken = CurTok;
        IdName = CurTok.getIdentifierStr(); // save the identifier name
        auto ident = std::make_unique<VariableASTnode>(CurTok, IdName);
        getNextToken(); // eat the IDENT

        if (CurTok.type ==
            LPAR) {       // found '(' - this is an extern function declaration.
          getNextToken(); // eat (

          auto P =
              ParseParams(); // parse the parameters, returns a vector of params
          //removed empty check, because extern declarations without parameters, such as f() are also valid


          if (CurTok.type != RPAR) // syntax error
            return LogErrorP(CurTok, "expected ')' after parameter list of extern function " + IdName);

          getNextToken(); // eat )

          if (CurTok.type == SC) {
            getNextToken(); // eat ";"
            auto Proto = std::make_unique<FunctionPrototypeAST>(identToken,
                IdName, PrevTok.lexeme, std::move(P));
            return Proto;
          } else
            return LogErrorP(CurTok, "expected ';' to end extern declaration of " + IdName);
        } else
          return LogErrorP(CurTok, "expected '(' after extern function name " + IdName);
      } else LogError(CurTok, "expected function name after type '" + PrevTok.lexeme + "' in extern declaration");

    } else
      LogErrorP(CurTok, "expected return type 'void', 'int', 'float' or 'bool' after 'extern'"); // syntax error
  }

  return nullptr;
}

// extern_list_prime ::= extern extern_list_prime
//                   |  ε
static void ParseExternListPrime() {

  if (CurTok.type == EXTERN) { // FIRST(extern)
    if (auto Extern = ParseExtern()) {
      ExternDecls.push_back(std::move(Extern));
      // fprintf(stderr,
              // "Parsed a top-level external function declaration -- 2\n");
    }
    ParseExternListPrime();
  } else if (CurTok.type == VOID_TOK || CurTok.type == INT_TOK ||
             CurTok.type == FLOAT_TOK ||
             CurTok.type == BOOL_TOK) { // FOLLOW(extern_list_prime)
    // expand by decl_list_prime ::= ε
    // do nothing
  } else { // syntax error
    LogError(CurTok, "expected 'extern' or a declaration starting with 'void', 'int', 'float' or 'bool'");
  }
}

// extern_list ::= extern extern_list_prime
static void ParseExternList() {
  auto Extern = ParseExtern();
  if (Extern) {
    ExternDecls.push_back(std::move(Extern));
    // fprintf(stderr, "Parsed a top-level external function declaration -- 1\n");
    // fprintf(stderr, "Current token: %s \n", CurTok.lexeme.c_str());
    if (CurTok.type == EXTERN)
      ParseExternListPrime();
  }
}

// program ::= extern_list decl_list
static void parser() {
  if (CurTok.type == EOF_TOK)
    LogError(CurTok, "program is empty, expected at least one function or global variable declaration"); //According to the grammar, an empty file cannot be accepted
  ParseExternList();
  if (CurTok.type == EOF_TOK)
    LogError(CurTok, "expected at least one function or global variable declaration after the extern declarations");
  ParseDeclList();
  if (CurTok.type == EOF_TOK)
    return;
}

//===----------------------------------------------------------------------===//
// Code Generation
//===----------------------------------------------------------------------===//

static LLVMContext TheContext;
static IRBuilder<> Builder(TheContext);
static std::unique_ptr<Module> TheModule;



//Type fetching
//=================================================================
//Strings for each type for cleaner readability
static const std::string stringOfTypeInteger = "int";
static const std::string stringOfTypeFloat = "float";
static const std::string stringOfTypeBool = "bool";
static const std::string stringOfTypeVoid = "void";

//helper function for type getting
static Type *getLLVMType(std::string stringOfType) {
  if(stringOfType.compare(stringOfTypeInteger) == 0) return Type::getInt32Ty(TheContext);

  if(stringOfType.compare(stringOfTypeFloat) == 0) return Type::getFloatTy(TheContext);

  if(stringOfType.compare(stringOfTypeBool) == 0) return Type::getInt1Ty(TheContext);

  if(stringOfType.compare(stringOfTypeVoid) == 0) return Type::getVoidTy(TheContext);

  return nullptr;

}
//===============================================================


//Symbol table code
//===============================================================
//symbol table struct
struct SymbolInfo {
  Value *Storage; //address for symbol (AllocaInst* or GlobalVariable*) //Type of an ELEMENT, even if the variable is array
  Type *Ty; //LLVM type of symbol, because in LLVM, a pointer ptr is typeless, hence the Builder doesnt know what is actually stored in memory
  std::vector<int> Dimensions = {}; //Dimensions vector is empty in case of a scalar variable, so previous implementation still works 
  bool arrayParameterFlag = false;
  bool isArr() { if(Dimensions.empty()) return false; return true; };
};

struct ParameterInfo {
  llvm::Type *ElTy;
  std::vector<int> Dimensions;
};
static std::map<std::string, std::vector<ParameterInfo>> funcParameters;

static bool matchingParameters(const ParameterInfo &first, const ParameterInfo &second) {
  if(first.ElTy == second.ElTy && first.Dimensions == second.Dimensions) return true;
  return false;
}

static std::string getTypeName(Type *T);

//array type as written in MiniC, for error messages, e.g. int[10][10]
static std::string arrayTypeString(const ParameterInfo &info) {
  std::string result = getTypeName(info.ElTy);
  for(int i = 0; i < info.Dimensions.size(); i++) result += "[" + std::to_string(info.Dimensions[i]) + "]";
  return result;
}

//Symbol table stack, using a vector to implement layered scopes structure
//Scopes.back() is current scope, Scopes[0] are global variables
static std::vector<std::map<std::string, SymbolInfo>> Scopes;

static void enterScope() {
  Scopes.push_back({});
}

static void exitScope() {
  Scopes.pop_back();
}

//declaring a variable; success -> true, failure -> false
static bool declare(std::string name, SymbolInfo info) {
  int exists = 0;
  exists = Scopes.back().count(name);
  if(exists > 0) return false;
  Scopes.back()[name] = info;
  return true;
}

static SymbolInfo *lookup(std::string name) {
  for(int i = Scopes.size() - 1; i >= 0; i--) {
    std::map<std::string, SymbolInfo>::iterator it;
    it = Scopes[i].find(name);
    if(it != Scopes[i].end()) return &it->second;
  }
  return nullptr;
}
//==============================================================

//create place for a variable in the entry block of a passed function, irrelevant to the current position of the main Builder
//This way, we only allocate once per variable in a function
static AllocaInst *CreateEntryBlockAlloca(Function *TF, const std::string &VariableName, Type *Ty) {
  IRBuilder<> TempBuilder(&TF->getEntryBlock(), TF->getEntryBlock().begin());
  return TempBuilder.CreateAlloca(Ty, nullptr, VariableName); //return the reserved memory address for the variable (command)
}


//typeRank - maps each type to an integer value depending on their position on the hierarchy:
//bool 0 < int 1 < float 2 , void or anything else = -1
static int typeRank(Type *T) {
  if(T->isIntegerTy(1)) return 0;
  if(T->isIntegerTy(32)) return 1;
  if(T->isFloatingPointTy()) return 2;
  return -1;
}

static std::string getTypeName(Type *T) {
  if(T->isIntegerTy(1)) return "bool";
  if(T->isIntegerTy(32)) return "int";
  if(T->isFloatingPointTy()) return "float";
  if(T->isVoidTy()) return "void";
  return "invalid type";
}

//convertTo - convert a value to the target type in cance of widening. For coercive narrowing or an invalid type logs error, hence we pass TOKEN for location
//context describes where the conversion happens, for the error message, e.g. "in assignment"
static Value *convertTo(Value *V, Type *TargetType, TOKEN tok, const std::string &context = "in expression") {
  Type *originalType = V->getType();
  if(originalType == TargetType) return V;
  if(typeRank(TargetType) < 0) return LogErrorV(tok, "type", "cannot convert " + getTypeName(originalType) + " to " + getTypeName(TargetType) + " " + context);
  if(typeRank(originalType) < 0) return LogErrorV(tok,"type", "void value used " + context);
  if(typeRank(originalType) > typeRank(TargetType)) 
    return LogErrorV(tok, "type", "narrowing conversion from " + getTypeName(originalType) + " to " + getTypeName(TargetType) + " is not allowed " + context);
  if(typeRank(originalType) == 0 && typeRank(TargetType) == 1) {
    return Builder.CreateZExt(V, TargetType, "boolToInteger");
  }
  if(typeRank(originalType) == 0 && typeRank(TargetType) == 2) {
    return Builder.CreateUIToFP(V, TargetType, "boolToFloat");
  }
  if(typeRank(originalType) == 1 && typeRank(TargetType) == 2) {
    return Builder.CreateSIToFP(V, TargetType, "integerToFloat");
  }
  return LogErrorV(tok, "type", "cannot convert " + getTypeName(originalType) + " to " + getTypeName(TargetType) + " " + context);
}

//toBool - used to convert numerical values to boolean values
static Value *toBool(Value *V, TOKEN tok) {
  if(V->getType()->isIntegerTy(1)) return V;
  if(V->getType()->isIntegerTy(32)) {
    return Builder.CreateICmpNE(V, ConstantInt::get(V->getType(), 0), "toBool"); //V != 0, integer compare not equal command
  }
  if(V->getType()->isFloatingPointTy()) {
    return Builder.CreateFCmpUNE(V, ConstantFP::get(V->getType(), 0.0), "toBool"); //V != 0.0, unordered not equal
  }
  return LogErrorV(tok, "type", "expected a bool, int or float value for '" + tok.lexeme + "', got " + getTypeName(V->getType()));
}

//isFunctionBody flag for FunctionDeclAST and BlockAST
static bool isFunctionBody = false;



//CODEGEN()

Value *IntASTnode::codegen() {
  return ConstantInt::get(TheContext, APInt(32, Val,  true)); //signed integer
}
Value *FloatASTnode::codegen() {
  return ConstantFP::get(Type::getFloatTy(TheContext), Val);
}

Value *BoolASTnode::codegen() {
  if(Bool) return ConstantInt::get(Type::getInt1Ty(TheContext), 1);
  else return ConstantInt::get(Type::getInt1Ty(TheContext), 0);
}




static void isValidArray(TOKEN tok, const std::string &name, llvm::Type *ElTy, const std::vector<int> &Dimensions);


//std::vector<std::unique_ptr<ParamAST>> Params; // vector of parameters
Function *FunctionPrototypeAST::codegen() {
  std::vector<llvm::Type*> parameterTypes; //Type * shadowed by string Type in FPAST class
  std::vector<ParameterInfo> paramInfo;
  for(int i = 0; i < Params.size(); i++) {
    llvm::Type *ElTy = getLLVMType(Params[i]->getType());
    const std::vector<int> &dimensions = Params[i]->getDimensions();
    //is an array parameter
    if(!dimensions.empty()) {
      isValidArray(Params[i]->getToken(), Params[i]->getName(), ElTy, dimensions);
      parameterTypes.push_back(Builder.getPtrTy());
    } else parameterTypes.push_back(ElTy);
    paramInfo.push_back({ElTy, dimensions});
  }

  //return type, parameters, constant number of parameters
  FunctionType *FunType = FunctionType::get(getLLVMType(Type), parameterTypes, false);
  
  //check for alreadya existing function
  Function *taken = TheModule->getFunction(Name); //getFunction searches the module for a function with this name, nullptr if none found
  if(taken) {
    if(taken->getFunctionType() != FunType) { //no polymorphism in miniC
      LogErrorV(Tok, "type", "conflicting declaration of function " + Name + ", return type or parameter types differ from the earlier declaration");
      return nullptr; //cant return LogErrorV, Function * != Value *
    }
    const std::vector<ParameterInfo> &takenParams = funcParameters[Name];
    for(int i = 0; i < takenParams.size(); i++) {
      //both vectors same lenght, as both functions are of the same FunctionType
      if(!matchingParameters(paramInfo[i], takenParams[i])) {
        LogErrorV(Params[i]->getToken(), "type", "conflicting declaration of function " + Name + ", array parameter " + Params[i]->getName() + " has a different type or dimensions than in the earlier declaration");
        return nullptr;
      }
    }
    return taken;
  }
  
  Function *Func = Function::Create(FunType, Function::ExternalLinkage, Name, TheModule.get());

  funcParameters[Name] = paramInfo; 

  int index = 0;
  //argument naming for .ll readability
  for(Argument &Arg : Func->args()) {
    Arg.setName(Params[index]->getName());
    index++;
  }

  return Func;

}

//codegen for blocks such as {decls stmts} and takes care of scopes
//DOES NOT generate basic blocks, that is done by functions and some other statements
Value *BlockAST::codegen() {
  //if the block is a part of a function, then functiondecl codegen already set isFuncBody = true
  //in that case, the block does not open a new scope, because function params and body declarations are within the same scope

  bool enterNewScope = !isFunctionBody;
  //set to false, because nested blocks will call their own codegen(), which need to open new scopes

  isFunctionBody = false;

  if(enterNewScope) enterScope();

  for(auto &Declaration : LocalDecls) {
    Declaration->codegen();
  }

  for(auto &Statement : Stmts) {
    Statement->codegen();
  }

  if(enterNewScope) exitScope();

  return nullptr;

}

//generate a command for exiting a function and checks if return type matches that of the function
/*
class ReturnAST : public ASTnode {
  TOKEN Tok;
  std::unique_ptr<ASTnode> Val;
*/
Value *ReturnAST::codegen() {
  Function *CurrentFunction = Builder.GetInsertBlock()->getParent(); //gets the current function in which the builder is
  Type *ReturnType = CurrentFunction->getReturnType();
  if(Val == nullptr) {
    if(!ReturnType->isVoidTy()) return LogErrorV(Tok, "type", "function " + CurrentFunction->getName().str() + " must return a value of type " + getTypeName(ReturnType));
    Builder.CreateRetVoid();
    //Syntactically valid after return code that mustn't be ignored
    BasicBlock *postReturnCode = BasicBlock::Create(TheContext, "postReturnCode", CurrentFunction);
    Builder.SetInsertPoint(postReturnCode);
    return nullptr;
  }
  if(ReturnType->isVoidTy()) return LogErrorV(Tok, "type", "void function " + CurrentFunction->getName().str() + " cannot return a value");
  Value *V = Val->codegen();
  if(V == nullptr) return nullptr;
  V = convertTo(V, ReturnType, Tok, "in return statement of function " + CurrentFunction->getName().str());
  Builder.CreateRet(V);
  //Syntactically valid after return code that mustn't be ignored
  BasicBlock *postReturnCode = BasicBlock::Create(TheContext, "postReturnCode", CurrentFunction);
  Builder.SetInsertPoint(postReturnCode);
  return nullptr;
}

//Creates the whole function definition; prototype, entry block, body, etc.
/*
class FunctionDeclAST : public DeclAST {
  std::unique_ptr<FunctionPrototypeAST> Proto;
  std::unique_ptr<ASTnode> Block;
*/
Value *FunctionDeclAST::codegen() {
  Function *Func = Proto->codegen();
  if(!Func) return nullptr;
  //Check if the function body has already been defined
  if(!Func->empty()) return LogErrorV(Proto->getToken(), "scope", "function " + Proto->getName() + " is already defined");
  BasicBlock *entryBlock = BasicBlock::Create(TheContext, "entry", Func);
  Builder.SetInsertPoint(entryBlock);
  enterScope();
  int index = 0;
  for (Argument &a : Func->args()) {
    const std::string &parameterName = Proto->getParams()[index]->getName();
    AllocaInst *loc = CreateEntryBlockAlloca(Func, parameterName, a.getType());
    Builder.CreateStore(&a, loc);

    const std::vector<int> &dimensions = Proto->getParams()[index]->getDimensions();
    if(!dimensions.empty()) {
      llvm::Type *ElTy = getLLVMType(Proto->getParams()[index]->getType());
      if(!declare(parameterName, {loc, ElTy, dimensions, true})) return LogErrorV(Proto->getParams()[index]->getToken(), "scope", "parameter " + parameterName + " is declared more than once in function " + Proto->getName());
    } else {
        if(!declare(parameterName, {loc, a.getType()})) {
        //parameterName from Prototype, not Argument.getName(), if the function has already been declared, it still holds old variable names
        return LogErrorV(Proto->getParams()[index]->getToken(), "scope", "parameter " + parameterName + " is declared more than once in function " + Proto->getName());
      }
    }
    
    index++;
  }
  isFunctionBody = true;
  Block->codegen();
  //now Builder is in the last block of the function. 
  //in case of void func without a return statement, or inside postreturncode block(see ReturnAST::codegen()),
  //the block may be without end, so we return the last command using getTerminator(), and if there is none
  //the compiler terminates it itself, using a return command fitting the function return type its nullValue, 0, 0.0 or false
  if(!Builder.GetInsertBlock()->hasTerminator()) { 
    Type *retType = Func->getReturnType();
    if(retType->isVoidTy()) Builder.CreateRetVoid();
    else Builder.CreateRet(Constant::getNullValue(retType));
  }
  exitScope();
  if(verifyFunction(*Func, &errs())) {
    fprintf(stderr, "Internal error: invalid IR generated for function %s\n", Proto->getName().c_str());
    exit(1);
  }
  return Func;
}

/*
(program ::= extern_list decl_list | decl_list)
class ProgramAST : public ASTnode {
  std::vector<std::unique_ptr<FunctionPrototypeAST>> Externs;
  std::vector<std::unique_ptr<ASTnode>> Decls;
*/
//"Tree root", opens the global Scope and launches the in order traversal of codegen() for all his children
Value *ProgramAST::codegen() {
  //open the global scope, Scopes[0]
  enterScope();
  //codegen for all externs, allows the module to find them via getFunction()
  for(std::unique_ptr<FunctionPrototypeAST> &e : Externs) {
    e->codegen();
  }
  //same for global variables and function definitions, both ASTs inherit from ASTnode, so the correct codegen() runs
  for(std::unique_ptr<ASTnode> &d : Decls) {
    d->codegen();
  }
  return nullptr;
}

//builds arrayType (LLVM) for passed type and dimensions, starting at the innermost dimension
static llvm::Type *arrayTypeHelper(llvm::Type *Type, const std::vector<int> &dimensions) {
  llvm::Type *finalType = Type;
  if(dimensions.size() == 0) return finalType;
  for(int i = dimensions.size() - 1; i >= 0; i--) {
    finalType = ArrayType::get(finalType, dimensions[i]);
  }
  return finalType;
}

static void isValidArray(TOKEN tok, const std::string &name, llvm::Type *ElTy, const std::vector<int> &Dimensions) {
  if(Dimensions.empty()) return;
  if(!(ElTy->isFloatTy() || ElTy->isFloatingPointTy() || ElTy->isIntegerTy(32))) LogErrorV(tok, "type", "array " + name + " is of type " + getTypeName(ElTy) + ", only int and float arrays are allowed");
  if(Dimensions.size() > 3) {
    LogErrorV(tok, "array dimension", "array " + name + " has " + std::to_string(Dimensions.size()) + " dimensions, at most 3 are allowed");
  }
  for(int i = 0; i < Dimensions.size(); i++) {
    if(Dimensions[i] <= 0) LogErrorV(tok, "array dimension", "array " + name + " has dimension of size " + std::to_string(Dimensions[i]) + ", dimensions must be positive");
  }
}


//reserve memory for a variable and inputs it into current scope
/*
class VarDeclAST : public DeclAST {
  std::unique_ptr<VariableASTnode> Var;  // ime in token spremenljivke
  std::string Type; 
*/
Value *VarDeclAST::codegen() {
  Function *CurFunc = Builder.GetInsertBlock()->getParent();
  llvm::Type *VariableType =getLLVMType(Type); //also element type for arrays
  isValidArray(Var->getToken(), getName(), VariableType, ArrayDimensions);
  llvm::Type *typeToAllocate = arrayTypeHelper(VariableType, ArrayDimensions); //remains the same for primitive, array type from helper functions for correct Allocation
  AllocaInst *memSlot = CreateEntryBlockAlloca(CurFunc, getName(), typeToAllocate);
  if(!declare(Var->getName(), {memSlot, VariableType, ArrayDimensions})) {
    return LogErrorV(Var->getToken(), "scope", "variable " + Var->getName() + " is already declared in this scope");
  }
  //initial value to avoid indeterminant values
  Builder.CreateStore(Constant::getNullValue(typeToAllocate), memSlot);
  return memSlot; 
}

//Reads the current value from the variables memory address and passes it to its parent for further operations
/*
class VariableASTnode : public ASTnode {
protected:
  TOKEN Tok;
  std::string Name;
  IDENT_TYPE VarType;

*/

Value *VariableASTnode::codegenAddress(llvm::Type *&ElTy) {
  SymbolInfo *S = lookup(Name);
  if(!S) return LogErrorV(Tok, "undeclared name", "variable " + Name + " has not been declared");
  if(S->isArr()) return LogErrorV(Tok, "invalid array use", "array " + Name + " cannot be used as a value without indices");
  ElTy = S->Ty;
  return S->Storage;
}

Value *VariableASTnode::codegen() {
  Type *ElTy = nullptr;
  Value *address = codegenAddress(ElTy);
  if(!address) return nullptr;
  return Builder.CreateLoad(ElTy, address, Name);
}


//for assignment statements such as x = y + 3;, it computes the expression on the right of the '=', converts the result to the variable type and stores it
/*
class AssignmentExprAST : public ASTnode {
  TOKEN ID;
  std::unique_ptr<ASTnode> target;
  std::unique_ptr<ASTnode> right;
*/
Value *AssignmentExprAST::codegen() {
  Type *ElTy = nullptr;
  Value *address = target->codegenAddress(ElTy);
  if(!address) return nullptr;
  Value *R = right->codegen();
  if(!R) return nullptr;
  R = convertTo(R, ElTy, ID, "in assignment");
  if(!R) return nullptr;
  Builder.CreateStore(R, address);
  return R;
}

Value *EmptyStmtAST::codegen() {
  return nullptr;
}



//helper function that takes 2 already computed operands and an operator, then constructs
//an arithmetic expression with correct type conversions
//used in ExprAST::codegen()
static Value *arithmeticCodegen(TOKEN Op, Value *LeftNode, Value *RightNode) {
  //every arithmetic expression is of type int, unless at least one float is present, in which case the expr result type is float
  llvm::Type *ResultType = Type::getInt32Ty(TheContext);
  if(LeftNode->getType()->isFloatTy() || RightNode->getType()->isFloatTy()) ResultType = Type::getFloatTy(TheContext);
  LeftNode = convertTo(LeftNode, ResultType, Op);
  RightNode = convertTo(RightNode, ResultType, Op);
  if(LeftNode == nullptr || RightNode == nullptr) return nullptr;
  bool expandToFloat = ResultType->isFloatTy();
  switch(Op.type) {
    case PLUS:
      if(expandToFloat) return Builder.CreateFAdd(LeftNode, RightNode, "addTemporaryFloat");
      return Builder.CreateAdd(LeftNode, RightNode, "addTemporaryInt");
    case MINUS:
      if(expandToFloat) return Builder.CreateFSub(LeftNode, RightNode, "subTemporaryFloat");
      return Builder.CreateSub(LeftNode, RightNode, "subTemporaryInt");
    case ASTERIX:
      if(expandToFloat) return Builder.CreateFMul(LeftNode, RightNode, "mulTemporaryFloat");
      return Builder.CreateMul(LeftNode, RightNode, "mulTemporaryInt");
    case DIV:
      if(expandToFloat) return Builder.CreateFDiv(LeftNode, RightNode, "divTemporaryFloat");
      return Builder.CreateSDiv(LeftNode, RightNode, "divTemporaryInt");
    case MOD:
      if(expandToFloat) return LogErrorV(Op, "type", "operator '%' is only allowed on int operands, got float");
      return Builder.CreateSRem(LeftNode, RightNode, "moduloTemporaryInt");
  }
  return nullptr;
}

static Value *shortCircCodegen(TOKEN Op, ASTnode *Left, ASTnode *Right) {
  Value *LeftVal = Left->codegen();
  if(!LeftVal) return nullptr;
  LeftVal = toBool(LeftVal, Op);
  Function *curFunc = Builder.GetInsertBlock()->getParent();
  AllocaInst *res = CreateEntryBlockAlloca(curFunc, "shortCircuitLeftRes", LeftVal->getType());
  Builder.CreateStore(LeftVal, res);
  BasicBlock *CaseRight = BasicBlock::Create(TheContext, "shortCircuitRight", curFunc);
  BasicBlock *CaseSkipEval = BasicBlock::Create(TheContext, "shortCircuitSkipEval", curFunc);
  if(Op.type == AND) {
    Builder.CreateCondBr(LeftVal, CaseRight, CaseSkipEval);
  } else Builder.CreateCondBr(LeftVal, CaseSkipEval, CaseRight);
  Builder.SetInsertPoint(CaseRight);
  Value *RightVal = Right->codegen();
  if(!RightVal) return nullptr;
  RightVal = toBool(RightVal, Op);
  Builder.CreateStore(RightVal, res);
  Builder.CreateBr(CaseSkipEval);
  Builder.SetInsertPoint(CaseSkipEval);
  return Builder.CreateLoad(RightVal->getType(), res, "shortCircuitResult");
}

Value *comparisonCodegen(TOKEN Op, Value *LeftVal, Value *RightVal) {
  llvm::Type *ResType = Type::getInt32Ty(TheContext);
  if(LeftVal->getType()->isFloatTy() || RightVal->getType()->isFloatTy()) {
    ResType = Type::getFloatTy(TheContext);
  }
  LeftVal = convertTo(LeftVal, ResType, Op);
  RightVal = convertTo(RightVal, ResType, Op);
  if(ResType->isFloatTy()) {
    switch(Op.type) {
      case EQ:
        return Builder.CreateFCmpUEQ(LeftVal, RightVal, "floatEqualtemp");
      case NE:
        return Builder.CreateFCmpUNE(LeftVal, RightVal, "floatNotEqualtemp");
      case GE:
        return Builder.CreateFCmpUGE(LeftVal, RightVal, "floatGreaterEqualtmp");
      case GT:
        return Builder.CreateFCmpUGT(LeftVal, RightVal, "floatGreatertemp");
      case LT:
        return Builder.CreateFCmpULT(LeftVal, RightVal, "floatLesstemp");
      case LE:
        return Builder.CreateFCmpULE(LeftVal, RightVal, "floatLessEqtemp");
    }
  } else {
    switch(Op.type) {
      case LE:
        return Builder.CreateICmpSLE(LeftVal, RightVal, "intLessEqtemp");
      case LT:
        return Builder.CreateICmpSLT(LeftVal, RightVal, "intLesstemp");
      case GT:
        return Builder.CreateICmpSGT(LeftVal, RightVal, "intGreatertemp");
      case GE:
        return Builder.CreateICmpSGE(LeftVal, RightVal, "intGreaterEQtemp");
      case NE:
        return Builder.CreateICmpNE(LeftVal, RightVal, "intNotEqualtemp");
      case EQ:
        return Builder.CreateICmpEQ(LeftVal, RightVal, "intEQtemp");
    }
  }
  return nullptr;
}

Value *ExprAST::codegen() {
  if(Op.type == AND || Op.type == OR) return shortCircCodegen(Op, Node1.get(), Node2.get());
  Value *LeftValue = Node1->codegen();
  Value *RightValue = Node2->codegen();
  if(!LeftValue || !RightValue) return nullptr;
  switch(Op.type) {
    case PLUS:
      return arithmeticCodegen(Op, LeftValue, RightValue);
    case MINUS:
      return arithmeticCodegen(Op, LeftValue, RightValue);
    case ASTERIX:
      return arithmeticCodegen(Op, LeftValue, RightValue);
    case DIV:
      return arithmeticCodegen(Op, LeftValue, RightValue);
    case MOD:
      return arithmeticCodegen(Op, LeftValue, RightValue);
  }

  Value *cmpVal = comparisonCodegen(Op, LeftValue, RightValue);
  if(!cmpVal) return nullptr;
  return cmpVal;
}

Value *UnaryExprAST::codegen() {
  Value *operandVal = Operated->codegen();
  if(!operandVal) return nullptr;
  if(Op.type == MINUS) {
    if(operandVal->getType()->isIntegerTy(1)) 
      operandVal = convertTo(operandVal, Type::getInt32Ty(TheContext), Op);
    if(operandVal->getType()->isIntegerTy(32)) return Builder.CreateNeg(operandVal, "negationTemp");
    else if(operandVal->getType()->isFloatTy()) return Builder.CreateFNeg(operandVal, "negationFloatTemp");
  }
  else if(Op.type == NOT) {
    operandVal = toBool(operandVal, Op);
    return Builder.CreateNot(operandVal, "logicalNegationTemp");
  }
  return LogErrorV(Op, "type", "operator '-' cannot be applied to a value of type " + getTypeName(operandVal->getType()));
}

/*
class IfExprAST : public ASTnode {
  TOKEN Tok;
  std::unique_ptr<ASTnode> Cond, Then, Else;
*/
Value *IfExprAST::codegen() {
  Value *conditionVal = Cond->codegen();
  if(!conditionVal) return nullptr;
  conditionVal = toBool(conditionVal, Tok);
  //if(!conditionVal) return nullptr;
  Function *curFunc = Builder.GetInsertBlock()->getParent();
  BasicBlock *CaseTrue = BasicBlock::Create(TheContext, "trueBlock", curFunc);
  BasicBlock *CaseFalse = nullptr;
  if(Else) CaseFalse = BasicBlock::Create(TheContext, "falseBlock", curFunc);
  BasicBlock *PostIfStmtBlock = BasicBlock::Create(TheContext, "postIfCode", curFunc);
  if(!Else)
    Builder.CreateCondBr(conditionVal, CaseTrue, PostIfStmtBlock);
  else Builder.CreateCondBr(conditionVal, CaseTrue, CaseFalse);
  Builder.SetInsertPoint(CaseTrue);
  Then->codegen();
  if(!Builder.GetInsertBlock()->hasTerminator()) {
    Builder.CreateBr(PostIfStmtBlock);
  }
  if(Else) {
    Builder.SetInsertPoint(CaseFalse);
    Else->codegen();
    if(!Builder.GetInsertBlock()->hasTerminator()) Builder.CreateBr(PostIfStmtBlock);
  }
  Builder.SetInsertPoint(PostIfStmtBlock);
  return nullptr;
}

/*
class WhileExprAST : public ASTnode {
  TOKEN Tok;
  std::unique_ptr<ASTnode> Cond, Body;
*/
Value *WhileExprAST::codegen() {
  Function *curFunc = Builder.GetInsertBlock()->getParent();
  BasicBlock *whileHead = BasicBlock::Create(TheContext, "whileCondBlock", curFunc);
  BasicBlock *whileBody = BasicBlock::Create(TheContext, "whileBodyBlock", curFunc);
  BasicBlock *postWhileCode = BasicBlock::Create(TheContext, "postWhileContinue", curFunc);
  Builder.CreateBr(whileHead);
  Builder.SetInsertPoint(whileHead);
  Value *conditionVal = Cond->codegen();
  if(!conditionVal) return nullptr;
  conditionVal = toBool(conditionVal, Tok);
  Builder.CreateCondBr(conditionVal, whileBody, postWhileCode);
  Builder.SetInsertPoint(whileBody);
  Body->codegen();
  if(!Builder.GetInsertBlock()->hasTerminator()) Builder.CreateBr(whileHead);
  Builder.SetInsertPoint(postWhileCode);
  return nullptr;
}



/*
class GlobVarDeclAST : public DeclAST {
  std::unique_ptr<VariableASTnode> Var;
  std::string Type;
  std::vector<int> ArrayDimensions;
*/
Value *GlobVarDeclAST::codegen() {
  llvm::Type *GlobVarType = getLLVMType(Type);
  isValidArray(Var->getToken(), Var->getName(), GlobVarType, ArrayDimensions);
  llvm::Type *typeToAllocate = arrayTypeHelper(GlobVarType, ArrayDimensions);
  GlobalVariable *GlobVar = new GlobalVariable(*TheModule, typeToAllocate, false, GlobalValue::ExternalLinkage, Constant::getNullValue(typeToAllocate), getName());

  if(!declare(getName(), {GlobVar, GlobVarType, ArrayDimensions})) {
    return LogErrorV(Var->getToken(), "scope", "global variable " + getName() + " is already defined");
  }
  //ProgramAST only has Scope[0] open, in which declare writes
  return GlobVar;
}

static Value *getBaseArrayAddress(SymbolInfo *S, const std::string &name) {
  //if the array is a parameter, the base address is stored inside the parameters allocation, so we return Load
  if(S->arrayParameterFlag) return Builder.CreateLoad(Builder.getPtrTy(), S->Storage, name + "ptr");
  return S->Storage; //else just return the memory location normally
}



Value *AddressOfElement(SymbolInfo *S, std::vector<Value *> &Indices, TOKEN tok, const std::string &name) {
  std::vector<Value *> convertedIndices;
  convertedIndices.push_back(ConstantInt::get(Type::getInt32Ty(TheContext), 0));
  for(int i = 0; i < Indices.size(); i++) {
    auto indexToAdd = convertTo(Indices[i], Type::getInt32Ty(TheContext), tok, "in index of array " + name);
    convertedIndices.push_back(indexToAdd);
  }
  llvm::Type *typeGep = arrayTypeHelper(S->Ty, S->Dimensions);
  //S->Storage == base address
  Value *ArrayBaseAddress = getBaseArrayAddress(S, name);
  return Builder.CreateGEP(typeGep, ArrayBaseAddress, convertedIndices, "pointerToElementInArray");
}

/*
class AccessArrElementAST : public ASTnode {
  TOKEN Tok;
  std::string Name;
  std::vector<std::unique_ptr<ASTnode>> Indicies;
*/

//caller needs type and address returned -> returns Value *address, and writes the type into the passed arg
Value *AccessArrElementAST::codegenAddress(llvm::Type *&ElTy) {
  SymbolInfo *S = lookup(Name);
  if(!S) return LogErrorV(Tok, "undeclared name", "variable " + Name + " has not been declared");
  if(!S->isArr()) return LogErrorV(Tok, "invalid array use", Name + " is not an array and cannot be indexed");
  if(Indicies.size() != S->Dimensions.size()) return LogErrorV(Tok, "array dimension", "array " + Name + " has " + std::to_string(S->Dimensions.size()) + " dimension(s), got " + std::to_string(Indicies.size()) + " index(es)");
  std::vector<Value *> passedIndices;
  for(int i = 0; i < Indicies.size(); i++) {
    Value *value = Indicies[i]->codegen();
    if(!value) return nullptr;
    passedIndices.push_back(value);
  }
  ElTy = S->Ty;
  Value *addressOfElement = AddressOfElement(S, passedIndices, Tok, Name);
  return addressOfElement;
}


Value *AccessArrElementAST::codegen() {
  llvm::Type *TypeOfElement = nullptr;
  Value *addressOfElement = codegenAddress(TypeOfElement);
  if(!addressOfElement) return nullptr;
  return Builder.CreateLoad(TypeOfElement, addressOfElement, Name);
}

/*
protected:
  TOKEN Tok;
  std::string Name;
  IDENT_TYPE VarType;
*/
Value *VariableASTnode::arrayAsFunctionArgumentCodegen(llvm::Type *&ElTy, std::vector<int> &Dims) {
  SymbolInfo *S = lookup(Name);
  if(!S) return LogErrorV(Tok, "undeclared name", "variable " + Name + " has not been declared");
  if(!S->isArr()) return nullptr; //ArgsAST reports the error
  ElTy = S->Ty;
  Dims = S->Dimensions;
  return getBaseArrayAddress(S, Name);
}

//generate function call and check call to declaration compatibility
/*
class ArgsAST : public ASTnode {
  TOKEN Tok;
  std::string Callee;
  std::vector<std::unique_ptr<ASTnode>> ArgsList;
*/
Value *ArgsAST::codegen() {
  std::vector<Value *> args;
  Function *CalleeFunc = TheModule->getFunction(Callee);
  if(!CalleeFunc) return LogErrorV(Tok, "undeclared name", "function " + Callee + " has not been declared");
  if(CalleeFunc->arg_size() != ArgsList.size()) return LogErrorV(Tok, "arity", "function " + Callee + " expects " 
  + std::to_string(CalleeFunc->arg_size()) + " argument(s), got " + std::to_string(ArgsList.size()));
  for(int i = 0; i < ArgsList.size(); i++) {
    llvm::Type *ParameterType = CalleeFunc->getArg(i)->getType();
    Value *argument;
    if(ParameterType->isPointerTy()) {
      llvm::Type *argumentElementType = nullptr;
      std::vector<int> argumentDimensions;

      argument = ArgsList[i]->arrayAsFunctionArgumentCodegen(argumentElementType, argumentDimensions);

      const ParameterInfo &requiredParameters = funcParameters.find(Callee)->second[i];
      if(!argument) return LogErrorV(Tok, "invalid array use", "argument " + std::to_string(i + 1) + " of function " + Callee + " must be an array of type " + arrayTypeString(requiredParameters));
      if(!matchingParameters(requiredParameters, {argumentElementType, argumentDimensions})) return LogErrorV(Tok, "type", "argument " + std::to_string(i + 1) + " of function " + Callee 
      + " must be an array of type " + arrayTypeString(requiredParameters) + ", got " + arrayTypeString({argumentElementType, argumentDimensions}));
    } else {
      argument = ArgsList[i]->codegen();
      if(!argument) return nullptr;
      argument = convertTo(argument, ParameterType, Tok, "in argument " + std::to_string(i + 1) + " of function " + Callee);
    }
    args.push_back(argument);

    /*
    Value *arg = ArgsList[i]->codegen();
    if(!arg) return nullptr;
    arg = convertTo(arg, CalleeFunc->getArg(i)->getType(), Tok);
    args.push_back(arg);
    */
  }
  return Builder.CreateCall(CalleeFunc, args);
}




//===----------------------------------------------------------------------===//
// AST Printer
//===----------------------------------------------------------------------===//

// void IntASTnode::display(int tabs) {
//   printf("%s\n",getType().c_str());
// }

//===----------------------------------------------------------------------===//
// Main driver code.
//===----------------------------------------------------------------------===//

int main(int argc, char **argv) {
  if (argc == 2) {
    pFile = fopen(argv[1], "r");
    if (pFile == NULL) {
      fprintf(stderr, "Error: could not open file %s\n", argv[1]);
      return 1;
    }
  } else {
    fprintf(stderr, "Usage: ./mccomp InputFile\n");
    return 1;
  }

  // initialize line number and column numbers to zero
  lineNo = 1;
  columnNo = 1;

  // get the first token
  getNextToken();
  /*
  while (CurTok.type != EOF_TOK) {
    fprintf(stderr, "Token: %s with type %d\n", CurTok.lexeme.c_str(),
            CurTok.type);
    getNextToken();
  }*/
  // fprintf(stderr, "Lexer Finished\n");

  // Make the module, which holds all the code.
  TheModule = std::make_unique<Module>("mini-c", TheContext);

  // Run the parser now.

  parser();

  // [AI-generated: Claude] build the AST root after a successful parse and
  // print the whole tree to stdout (spec 1.3: llvm::outs() << RootASTnode)
  auto Root = std::make_unique<ProgramAST>(std::move(ExternDecls),
                                           std::move(TopLevelDecls));
  llvm::outs() << *Root;
  //  fprintf(stderr, "Parsing Finished\n");
  Root->codegen();
  printf(
      "********************* FINAL IR (begin) ****************************\n");
  // Print out all of the generated code into a file called output.ll
  // printf("%s\n", argv[1]);
  auto Filename = "output.ll";
  std::error_code EC;
  raw_fd_ostream dest(Filename, EC, sys::fs::OF_None);

  if (EC) {
    errs() << "Error: could not open output.ll: " << EC.message() << "\n";
    return 1;
  }
  TheModule->print(errs(), nullptr); // print IR to terminal
  TheModule->print(dest, nullptr);
  printf(
      "********************* FINAL IR (end) ******************************\n");

  fclose(pFile); // close the file that contains the code that was parsed
  return 0;
}
