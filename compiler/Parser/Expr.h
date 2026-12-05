#ifndef EXPR_H_
#define EXPR_H_

#include <cstdint>
#include <memory>
#include <variant>

#include "../Scanner/Token.h"

struct Expr;

using ExprPtr = std::unique_ptr<Expr>;

struct LiteralExpr
{
	using LiteralValue = Token::LiteralValue;
	LiteralValue value;
};

struct VariableExpr
{
	Token name;
};

struct AssignmentExpr
{
	ExprPtr target; 
	Token assignOp;
	ExprPtr expression;
};

struct LogicalExpr
{
	ExprPtr lhs;
	Token logicalOp;
	ExprPtr rhs;
};

struct EqualityExpr
{
	ExprPtr lhs;
	Token equalityOp;
	ExprPtr expression;
};

struct BitwiseExpr
{
	ExprPtr lhs;
	Token bitwiseOp;
	ExprPtr rhs;
};

struct ComparisonExpr
{
	ExprPtr lhs;
	Token comparisonOp;
	ExprPtr expression;
};

struct GroupingExpr
{
	ExprPtr grouping;
};
 
enum class UnaryFixity : std::uint8_t {
	PREFIX, POSTFIX
};

struct UnaryExpr
{
	Token unaryOp;
	ExprPtr operand;
	UnaryFixity fixity;
};

struct BinaryExpr
{
	ExprPtr left;
	Token op;
	ExprPtr right;
};

struct Expr
{
	// Valid Expr Types
	std::variant<
		AssignmentExpr,
		LogicalExpr,
		EqualityExpr,
		ComparisonExpr,
		BitwiseExpr,
		LiteralExpr,
		VariableExpr,
		GroupingExpr,
		UnaryExpr,
		BinaryExpr
	> node;
};

#endif
