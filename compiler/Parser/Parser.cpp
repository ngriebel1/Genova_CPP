#include <vector>
#include <variant>
#include <memory>
#include <utility>
#include <iostream>

#include "..\Scanner\Token.h"
#include "ParserException.h"
#include "Parser.h"
#include "Stmt.h"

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
	if (stream.check(Token::TokenType::IDENTIFIER))
	{
		return parseAssignmentStmt();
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
	Token stmtStart = stream.peek();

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

StmtPtr Parser::parseReturnStmt()
{
	Token start = stream.previous();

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