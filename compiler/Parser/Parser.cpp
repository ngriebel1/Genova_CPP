#include <vector>
#include <variant>
#include <memory>
#include <utility>
#include <string>
#include <iostream>

#include "..\Scanner\Token.h"
#include "ParserException.h"
#include "Parser.h"
#include "Expr.h"
#include "Stmt.h"
#include "../Semantics/Scope.h"

// Some colors for use in the exception handler
// Note: (ANSI - Portable)
constexpr const char* red = "\033[38;2;220;90;90m";
constexpr const char* reset = "\033[0m";

std::vector<StmtPtr> Parser::parse()
{
	// The statement list
	std::vector<StmtPtr> statementList {};

	while (!stream.isAtEnd())
	{
		try
		{
			// Get all statements in the source string)
			statementList.push_back( parseStatement() );
		}
		catch (const ParserException &e)
		{
			std::cerr << red <<  "[Error]";
			std::cout << reset << ": ";
			std::cerr << e.what() << "\n";
			setExceptionOccurred();

			// Recover the parser so it continues 
			// displaying error diagnostics and doesn't derail 
			while (!stream.isAtEnd() && !stream.match(Token::TokenType::SEMICOLON))
			{
				stream.advance();
			}
		}
	}

	// Return the statement list
	return statementList;
}

StmtPtr Parser::parseStatement()
{
	// Block statement
	if (stream.match( Token::TokenType::LEFT_BRACE ))
	{
		return parseBlockStmt();
	}

	// Return statement
	if (stream.match(Token::TokenType::RETURN))
	{
		return parseReturnStmt();
	}

	// Assignment statement
	if (stream.check(Token::TokenType::IDENTIFIER)
		|| stream.check(Token::TokenType::STAR))
	{
		return parseAssignmentStmt();
	}

	// If statement
	if (stream.match(Token::TokenType::IF))
	{
		return parseIfStmt();
	}

	// While statement
	if (stream.match(Token::TokenType::WHILE))
	{
		return parseWhileStmt();
	}

	if (stream.match(Token::TokenType::FOR))
	{
		return parseForStmt();
	}

	// Unexpected token discovered
	throw ParserException(
		"Unexpected token, '" + std::string( stream.peek().getLexeme()) + "' at",
		getSource(),
		stream.peek()
	);
}

/// @brief Parses a block statement by collecting contained statements until a closing brace is found.
/// @return A `StmtPtr` to a block statement containing all parsed statements
/// @throws `ParserException` if the block is unterminated.
/// @author Nicholas J. Griebel
StmtPtr Parser::parseBlockStmt()
{
	std::vector<StmtPtr> statementList {};

	// Get the starting brace token for exception diagnostics
	const Token blockStart = stream.previous();

	// Get all statements contained in the block until
	// we reach the terminating brace or the end of the source string
	while (!stream.match(Token::TokenType::RIGHT_BRACE))
	{
		// Reached end of source string without a terminating brace
		if (stream.isAtEnd())
		{
			throw ParserException(
				"Unterminated block starting at",
				getSource(),
				blockStart
			);
		}

		statementList.push_back( parseStatement() );
	}

	return std::make_unique<Stmt>(
		Stmt {
			.node = BlockStmt {
				.stmtList = std::move(statementList)
			}
		}
	);
}

StmtPtr Parser::parseAssignmentStmt()
{
	const Token stmtStart = stream.peek();

	// Reuse our assignment expression parser
	const ExprPtr assignmentExpr = assignment();

	if (stream.match(Token::TokenType::SEMICOLON))
	{
		// Make sure our assignment expression is not null
		if (assignmentExpr != nullptr)
		{
			// Make sure our assignmentExpr is really an assignment expression type
			if (std::holds_alternative<AssignmentExpr>( assignmentExpr->node ))
			{
				return std::make_unique<Stmt>(
					Stmt {
						.node = AssignmentStmt {
							.assignment = std::move(
								std::get<AssignmentExpr>( assignmentExpr->node )
							)
						}
					}
				);
			}

			throw ParserException(
				"Unexpected expression in assignment statement at",
				getSource(),
				stmtStart
			);
		}

		throw ParserException(
			"Expected expression in assignment statement, got nullptr at",
			getSource(),
			stmtStart
		);
	}

	// Missing semicolon
	throw ParserException(
		"Expected ';', but got '" + std::string( stream.peek().getLexeme() ) + "' at",
		getSource(),
		stream.peek()
	);
}

StmtPtr Parser::parseIfStmt()
{
	// Get the IF token for exception diagnostics
	const Token& start = stream.previous();

	if (stream.match( Token::TokenType::LEFT_PAREN ))
	{
		// Get the if condition
		ExprPtr condition = parseExpression();
		if (stream.match( Token::TokenType::RIGHT_PAREN ))
		{
			// Get the then body
			StmtPtr thenBody = parseStatement();

			if (stream.match( Token::TokenType::ELSE ))
			{
				// If statement with then body and else body
				return std::make_unique<Stmt>(
					Stmt {
						.node = IfStmt {
							.condition = std::move( condition ),
							.thenBody = std::move( thenBody ),
							.elseBody = parseStatement()
						}
					}
				);
			}

			// If statement with then body and no else body
			return std::make_unique<Stmt>(
				Stmt {
					.node = IfStmt {
						.condition = std::move( condition ),
						.thenBody = std::move( thenBody ),
						.elseBody = nullptr
					}
				}
			);
		}

		// Missing right parenthesis
		throw ParserException(
			"Expected ')', but got '" + std::string( stream.peek().getLexeme() ) + "' at",
			getSource(),
			start,
			stream.peek()
		);
	}
	// Missing left parenthesis
	throw ParserException(
		"Expected '(', but got '" + std::string( stream.peek().getLexeme() ) + "' at",
		getSource(),
		start,
		stream.peek()
	);
}

StmtPtr Parser::parseWhileStmt()
{
	const Token& start = stream.previous();

	if (stream.match(Token::TokenType::LEFT_PAREN))
	{
		ExprPtr condition = parseExpression();

		if (stream.match(Token::TokenType::RIGHT_PAREN))
		{
			return std::make_unique<Stmt>(
				Stmt {
					.node = WhileStmt {
						.condition = std::move( condition ),
						.loopBody = parseStatement()
					}
				}
			);
		}

		// Missing right parenthesis
		throw ParserException(
			"Expected ')', but got '" + std::string( stream.peek().getLexeme() ) + "' at",
			getSource(),
			start,
			stream.peek()
		);
	}

	// Missing left parenthesis
	throw ParserException(
		"Expected '(', but got '" + std::string( stream.peek().getLexeme() ) + "' at",
		getSource(),
		start,
		stream.peek()
	);
}

bool isTypeOrModifier(const Token &token)
{
	// /* When the custom type list is implemented, include me here */
	//
	// #include <algorithm> // (required)
	//
	// // Check if this identifier is a custom type 
	// if (token.getType() == Token::TokenType::IDENTIFIER)
	// {
	//		return std::find(customTypes.begin(), customTypes.end(), token.getLexeme()) != customTypes.end();
	// }
	//

	// NOTE: The below code can be replaced by a data structure
	//			lookup for (potentially) much higher speed and 
	//			less comparisons
	return (
		   token.getType() == Token::TokenType::CONST
        || token.getType() == Token::TokenType::STATIC
		|| token.getType() == Token::TokenType::DYNAMIC
		|| token.getType() == Token::TokenType::BOOL
		|| token.getType() == Token::TokenType::INT
		|| token.getType() == Token::TokenType::LONG
		|| token.getType() == Token::TokenType::FLOAT
		|| token.getType() == Token::TokenType::DOUBLE
		|| token.getType() == Token::TokenType::CHAR
		|| token.getType() == Token::TokenType::STRING
		|| token.getType() == Token::TokenType::VOID
		|| token.getType() == Token::TokenType::AUTO
		|| token.getType() == Token::TokenType::OBJECT
		|| token.getType() == Token::TokenType::STRUCT
		|| token.getType() == Token::TokenType::ENUM
	);
}

// TODO: Implement declaration statements

StmtPtr Parser::parseDeclarationStmt()
{
	return StmtPtr();
}

FunctionDeclarationStmt Parser::parseFunctionDeclarationStmt()
{
	// TODO: Implement
	return FunctionDeclarationStmt();
}

VariableDeclarationStmt Parser::parseVariableDeclarationStmt()
{
	return VariableDeclarationStmt();

	// Implementation note: Do not consume the trailing semicolon
	//	instead leave it so that either parseForStmt or parseDeclarationStmt
	//	can consume it 
}

StmtPtr Parser::parseForStmt()
{
	const Token& start = stream.previous();

	if (stream.match( Token::TokenType::LEFT_PAREN ))
	{
		ForInitializer initializer;

		// get the initializer stmt(or expr, or empty)
		if (stream.check( Token::TokenType::SEMICOLON ))
		{
			// empty initializer (e.g for (; ...)
			initializer = std::monostate { };
		}
		else if (isTypeOrModifier( stream.peek() ))
		{
			initializer = parseVariableDeclarationStmt();
		}
		else
		{
			// expression initializer (e.g x = 3)
			initializer = parseExpression();
		}

		if (stream.match(Token::TokenType::SEMICOLON))
		{
			// Check if the condition is empty or not
			ExprPtr condition;
			if (stream.check( Token::TokenType::SEMICOLON ))
			{
				condition = nullptr;
			}
			else
			{
				condition = parseExpression();
			}

			// Make sure the second semicolon exists
			if (stream.match( Token::TokenType::SEMICOLON ))
			{
				// Empty action
				if (stream.match( Token::TokenType::RIGHT_PAREN ))
				{
					// Add the for statement to the tree
					return std::make_unique<Stmt>(
						Stmt {
							.node = ForStmt {
								.initializer = std::move( initializer ),
								.condition = std::move( condition ),
								.action = nullptr,
								.loopBody = parseStatement()
							}
						}
					);
				}

				// !Empty action
				ExprPtr action = parseExpression();
				if (stream.match( Token::TokenType::RIGHT_PAREN ))
				{
					return std::make_unique<Stmt>(
						Stmt {
							.node = ForStmt {
								.initializer = std::move( initializer ),
								.condition = std::move( condition ),
								.action = std::move( action ),
								.loopBody = parseStatement()
							}
						}
					);
				}

				// Missing closing parenthesis
				throw ParserException(
					"Expected ')', but got '" + std::string( stream.peek().getLexeme() ) + "' at",
					getSource(),
					stream.peek()
				);
			}

			// Missing second semicolon
			throw ParserException(
				"Missing second semicolon in for header at",
				getSource(),
				stream.peek()
			);
		}

		throw ParserException(
			"Missing first semicolon in for header at",
			getSource(),
			stream.peek()
		);
	}

	// Missing opening parenthesis
	throw ParserException(
		"Expected '(', but got '" + std::string( stream.peek().getLexeme() ) + "' at",
		getSource(),
		start,
		stream.peek()
	);
}

StmtPtr Parser::parseReturnStmt()
{
	const Token& start = stream.previous();

	// Empty return
	if (stream.match(Token::TokenType::SEMICOLON))
	{
		return std::make_unique<Stmt>(
			Stmt {
				.node = ReturnStmt {
					.expression = nullptr
				}
			}
		);
	}

	ExprPtr expression = parseExpression();

	if (!stream.match(Token::TokenType::SEMICOLON))
	{
		throw ParserException(
			stream.isAtEnd()
				? "Missing ';' in return statement at " + std::string(start.getLexeme())
				: "Expected ';', but got '" + std::string( stream.peek().getLexeme() ) + "' at",
			getSource(),
			stream.isAtEnd()
				? start
				: stream.peek()
		);
	}

	// Return with expression
	return std::make_unique<Stmt>(
		Stmt {
			.node = ReturnStmt {
				.expression = std::move(expression)
			}
		}
	);
}
