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
	// TODO: Implement If Statement
};

// CURRENT
struct ReturnStmt
{
	// Return expression
	ExprPtr expression;
};

// COMPLETE (Remove me when completed 100%)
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

struct Stmt
{
	std::variant<
		IfStmt,
		ReturnStmt,
		BlockStmt,
		AssignmentStmt,
		VariableDeclarationStmt,
		FunctionDeclarationStmt
	> node;
};


#endif
