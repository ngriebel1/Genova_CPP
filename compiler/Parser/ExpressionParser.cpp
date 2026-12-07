#include <variant>
#include <memory>
#include <utility>
#include <string>

#include "Parser.h"
#include "TokenStream.h"
#include "..\Scanner\Token.h"
#include "ParserException.h"
#include "Expr.h"

// Primary entry point (used by the statement parser)
ExprPtr Parser::parseExpression()
{
	return assignment();
}

ExprPtr Parser::assignment()
{
	// Get our LHS expression
	Token expressionStart = stream.peek();
	ExprPtr lhs = logicalOr();
	Token expressionEnd = stream.peek();

	// Verify that we have an assignment operator
	if (stream.match( Token::TokenType::EQUAL, Token::TokenType::PLUS_EQUAL,
					  Token::TokenType::MINUS_EQUAL, Token::TokenType::STAR_EQUAL,
					  Token::TokenType::SLASH_EQUAL, Token::TokenType::PERCENT_EQUAL,
					  Token::TokenType::AMPERSAND_EQUAL, Token::TokenType::BAR_EQUAL,
					  Token::TokenType::CARET_EQUAL, Token::TokenType::LESS_LESS_EQUAL,
					  Token::TokenType::GREATER_GREATER_EQUAL))
	{
		// Get our assignment operator
		Token assignOp = stream.previous();
		
		const bool isVariable = std::holds_alternative<VariableExpr>(lhs->node);
		const UnaryExpr* unary = std::get_if<UnaryExpr>(&lhs->node);
		const bool isDereference = unary != nullptr
			&& unary->fixity == UnaryFixity::PREFIX
			&& unary->unaryOp.getType() == Token::TokenType::STAR;

		if (isVariable || isDereference)
		{
			// Add the assignment onto the tree
			return std::make_unique<Expr>(
				Expr {
					.node = AssignmentExpr{
						.target = std::move( lhs ),
						.assignOp = assignOp,
						.expression = assignment()
					}
				}
			);
		}

		throw ParserException(
			"Invalid identifier found at",
			getSource(),
			expressionStart,
			expressionEnd
		);
	}

	return lhs;
}

ExprPtr Parser::logicalOr()
{
	auto lhs = logicalAnd();

	while (stream.match(Token::TokenType::OR))
	{
		lhs = std::make_unique<Expr>(
			Expr {
				.node = LogicalExpr {
					.lhs = std::move( lhs ),
					.logicalOp = stream.previous(),
					.rhs = logicalAnd()
				}
			}
		);
	}

	return lhs;
}

ExprPtr Parser::logicalAnd()
{
	auto lhs = bitwiseOr();

	while (stream.match(Token::TokenType::AND))
	{
		lhs = std::make_unique<Expr>(
			Expr {
				.node = LogicalExpr {
					.lhs = std::move( lhs ),
					.logicalOp = stream.previous(),
					.rhs = bitwiseOr()
				}
			}
		);
	}

	return lhs;
}

ExprPtr Parser::bitwiseOr()
{
	auto lhs = bitwiseXor();

	while (stream.match(Token::TokenType::BAR))
	{
		lhs = std::make_unique<Expr>(
			Expr {
				.node = BitwiseExpr {
					.lhs = std::move( lhs ),
					.bitwiseOp = stream.previous(),
					.rhs = bitwiseXor()
				}
			}
		);
	}

	return lhs;
}

ExprPtr Parser::bitwiseXor()
{
	auto lhs = bitwiseAnd();

	while (stream.match(Token::TokenType::CARET))
	{
		lhs = std::make_unique<Expr>(
			Expr {
				.node = BitwiseExpr {
					.lhs = std::move(lhs),
					.bitwiseOp = stream.previous(),
					.rhs = bitwiseAnd()
				}
			}
		);
	}

	return lhs;
}

ExprPtr Parser::bitwiseAnd()
{
	auto lhs = equality();

	while (stream.match(Token::TokenType::AMPERSAND))
	{
		lhs = std::make_unique<Expr>(
			Expr {
				.node = BitwiseExpr {
					.lhs = std::move( lhs ),
					.bitwiseOp = stream.previous(),
					.rhs = equality()
				}
			}
		);
	}

	return lhs;
}

ExprPtr Parser::equality()
{
	auto lhs = relational();

	if (stream.match(Token::TokenType::EQUAL_EQUAL, Token::TokenType::NOT_EQUAL))
	{
		// We're gonna want a copy of this token due to
		// the expression trees outliving the lifetime of 
		// the tokenList contained here
		const Token equalityOp = stream.previous();

		ExprPtr rhs = relational();

		// Make sure there isn't an attempt at chaining
		// equality expressions (not valid)
		if (stream.check(Token::TokenType::EQUAL_EQUAL)
			|| stream.check(Token::TokenType::NOT_EQUAL))
		{
			throw ParserException(
				"Unexpected operator '" + std::string( stream.peek().getLexeme() ) + "' at",
				getSource(),
				stream.peek()
			);
		}

		// Add the equality node to the tree
		return std::make_unique<Expr>(
			Expr {
					.node = EqualityExpr{
						.lhs = std::move( lhs ),
						.equalityOp = equalityOp,
						.expression = std::move(rhs)
					}
			    }
		);
	}

	return lhs;
}

ExprPtr Parser::relational()
{
	auto lhs = bitShift();

	if (stream.match(Token::TokenType::LESS, Token::TokenType::LESS_EQUAL,
		Token::TokenType::GREATER, Token::TokenType::GREATER_EQUAL))
	{
		const Token comparisonOp = stream.previous();

		auto rhs = bitShift();

		// Make sure there isn't an attempt at chaining
		// relational expressions (not valid)
		if (stream.check(Token::TokenType::LESS)
			|| stream.check(Token::TokenType::LESS_EQUAL)
			|| stream.check(Token::TokenType::GREATER)
			|| stream.check(Token::TokenType::GREATER_EQUAL))
		{
			throw ParserException(
				"Unexpected operator '" + std::string( stream.peek().getLexeme() ) + "' at",
				getSource(),
				stream.peek()
			);
		}

		// Add the comparison node to the tree
		lhs = std::make_unique<Expr>(
			Expr { 
				.node = ComparisonExpr {
					.lhs = std::move( lhs ),
					.comparisonOp = comparisonOp,
					.expression = std::move( rhs )
				}
			}
		);
	}

	return lhs;
}

ExprPtr Parser::bitShift()
{
	auto lhs = addition();

	while (stream.match(Token::TokenType::LESS_LESS, Token::TokenType::GREATER_GREATER))
	{
		lhs = std::make_unique<Expr>(
			Expr {
				.node = BitwiseExpr {
					.lhs = std::move( lhs ),
					.bitwiseOp = stream.previous(),
					.rhs = addition()
				}
			}
		);
	}

	return lhs;
}

ExprPtr Parser::addition()
{
	// Addition / Subtraction
	auto lhs = factor();

	while (stream.match(
		Token::TokenType::PLUS,
		Token::TokenType::MINUS))
	{

		lhs = std::make_unique<Expr>(
			Expr {
				.node = BinaryExpr{
					.left = std::move( lhs ),
					.op = stream.previous(),
					.right = factor()
				}
			}
		);
	}

	return lhs;
}

ExprPtr Parser::factor()
{
	auto lhs = unary();

	// Make sure we're the correct operator
	while (stream.match(
		Token::TokenType::STAR,
		Token::TokenType::SLASH,
		Token::TokenType::PERCENT))
	{
		// Get our operator
		const Token op = stream.previous();

		auto rhs = unary();

		// Set our LHS as the unique pointer
		lhs = std::make_unique<Expr>(
			Expr { 
				.node = BinaryExpr{
					.left = std::move( lhs ), 
					.op = op, 
					.right = std::move( rhs )
				} 
			}
		);
	}

	return lhs;
}

ExprPtr Parser::unary()
{
	// Prefix?
	if (stream.match(Token::TokenType::PLUS, Token::TokenType::MINUS, 
		Token::TokenType::STAR, Token::TokenType::AMPERSAND,
		Token::TokenType::PLUS_PLUS, Token::TokenType::MINUS_MINUS,
		Token::TokenType::NOT))
	{
		return std::make_unique<Expr>(
			Expr {
				.node = UnaryExpr {
					.unaryOp = stream.previous(),
					.operand = unary(),
					.fixity = UnaryFixity::PREFIX
				}
			}
		);
	}

	// Postfix?
	auto operand = term();
	if (stream.match(Token::TokenType::PLUS_PLUS, Token::TokenType::MINUS_MINUS))
	{
		return std::make_unique<Expr>(
			Expr {
				.node = UnaryExpr {
					.unaryOp = stream.previous(),
					.operand = std::move( operand ),
					.fixity = UnaryFixity::POSTFIX
				}
			}
		);
	}
	
	// Neither
	return operand;
}

ExprPtr Parser::term()
{
	// VARIABLE
	if (stream.match(Token::TokenType::IDENTIFIER))
	{
		const Token& name = stream.previous();

		// Add our variable name to the tree
		return std::make_unique<Expr>(
			Expr {
				.node = VariableExpr{
					.name = name
				}
			}
		);
	}

	// LITERAL
	if (
		stream.match(
			Token::TokenType::INTEGER_LITERAL, 
			Token::TokenType::FLOAT_LITERAL,
			Token::TokenType::CHAR_LITERAL,
			Token::TokenType::STRING_LITERAL,
			Token::TokenType::TRUE,
			Token::TokenType::FALSE
	)) {
		// Get the token that contains the literal
		const Token& token = stream.previous();

		if (token.getType() == Token::TokenType::TRUE
			|| token.getType() == Token::TokenType::FALSE)
		{
			// Add a binary literal to the tree
			return std::make_unique<Expr>(
				Expr { 
					.node = LiteralExpr{
						.value = token.getType() == Token::TokenType::TRUE
					} 
				}
			);
		}

		// Add our literal to the tree
		return std::make_unique<Expr>(
			Expr {
				.node = LiteralExpr{
					.value = token.getLiteral()
				}
			}
		);
	}

	// GROUPING
	if (stream.match(Token::TokenType::LEFT_PAREN))
	{
		// Get our starting token for exception diagnostics
		const Token& openParen = stream.previous();

		// Get inner expressions
		ExprPtr expression = assignment();

		// Throw on no terminating parenthesis
		if (!stream.match(Token::TokenType::RIGHT_PAREN))
		{
			throw ParserException(
					"Unterminated expression grouping starting at",
					getSource(),
					openParen,
					stream.peek()
			);
		}

		// Add our grouping to the tree
		return std::make_unique<Expr>(
			Expr {
				.node = GroupingExpr{
					.grouping = std::move(expression)
				}
			}
		);
	}

	// Unexpected token, throw
	throw ParserException(
		"Expected Variable, Literal or '(', but got '"
		  + std::string( stream.peek().getLexeme() )
		  + "'",
		getSource(),
		stream.peek()
	);
}
