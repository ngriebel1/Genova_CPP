#ifndef STMT_H_
#define STMT_H_

#include <memory>
#include <variant>
#include <vector>

#include "Expr.h"

struct Stmt;

using StmtPtr = std::unique_ptr<Stmt>;

struct IfStmt
{
	ExprPtr condition;
	StmtPtr thenBody;
	StmtPtr elseBody;
};

struct WhileStmt
{
	ExprPtr condition;
	StmtPtr loopBody;
};

struct ReturnStmt
{
	// Return expression
	ExprPtr expression;
};

struct BlockStmt
{
	std::vector<StmtPtr> stmtList;
};

struct AssignmentStmt
{
	AssignmentExpr assignment;
};

struct VariableDeclarationStmt
{
	// Todo: Implement Variable Declaration Statement
};

struct FunctionDeclarationStmt
{
	// Todo: Implement function declaration statement
};

// Variant used to determine initializer type of for statement
// (No initializer, Expression initializer, or Statement initializer)
using ForInitializer = std::variant<
	std::monostate,			// for (; ...)
	ExprPtr,				// for (x = 3; ...)
	VariableDeclarationStmt	// for (int x = 3; ...)
>;

struct ForStmt
{
	// Condition
	ForInitializer initializer;
	ExprPtr condition;
	ExprPtr action;

	// Body
	StmtPtr loopBody;
};

struct Stmt
{
	std::variant<
		IfStmt,
		WhileStmt,
		ForStmt,
		ReturnStmt,
		BlockStmt,
		AssignmentStmt,
		VariableDeclarationStmt,
		FunctionDeclarationStmt
	> node;
};


#endif
