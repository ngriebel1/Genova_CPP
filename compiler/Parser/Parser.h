#ifndef PARSER_H_
#define PARSER_H_

#include <vector>
#include <string>
#include <string_view>

#include "..\Scanner\Token.h"
#include "TokenStream.h"
#include "Expr.h"
#include "Stmt.h"

struct Stmt;

class Parser
{
	TokenStream stream;
	std::string_view source;
	bool exceptions;

	// Expression recursive-descent methods
	[[nodiscard]] ExprPtr assignment();			// =
	[[nodiscard]] ExprPtr logicalOr();			// ||
	[[nodiscard]] ExprPtr logicalAnd();			// &&
	[[nodiscard]] ExprPtr equality();			// ==, !=
	[[nodiscard]] ExprPtr bitwiseOr();			// |
	[[nodiscard]] ExprPtr bitwiseXor();			// ^
	[[nodiscard]] ExprPtr bitwiseAnd();			// &
	[[nodiscard]] ExprPtr bitShift();			// << and >>
	[[nodiscard]] ExprPtr relational();			// <, <=, >, >=
	[[nodiscard]] ExprPtr addition();			// +, -
	[[nodiscard]] ExprPtr factor();				// *, /, %
	[[nodiscard]] ExprPtr unary();				// +, -, *, &, ++, --
	[[nodiscard]] ExprPtr term();				// Identifiers, Literals, ( Expr* ) groupings

	// Expression parser
	[[nodiscard]] ExprPtr parseExpression();

	// Statement methods
	[[nodiscard]] StmtPtr parseBlockStmt();
	[[nodiscard]] StmtPtr parseReturnStmt();
	[[nodiscard]] StmtPtr parseAssignmentStmt();
	[[nodiscard]] StmtPtr parseIfStmt();
	[[nodiscard]] StmtPtr parseWhileStmt();
	[[nodiscard]] StmtPtr parseDeclarationStmt();
	[[nodiscard]] VariableDeclarationStmt parseVariableDeclarationStmt();
	[[nodiscard]] FunctionDeclarationStmt parseFunctionDeclarationStmt();
	[[nodiscard]] StmtPtr parseForStmt();

	// Statement parser
	[[nodiscard]] StmtPtr parseStatement();

	// Return a reference to the source string
	[[nodiscard]] std::string_view getSource() const
	{
		return this->source;
	}

	public:
		// Primary constructor - Needs: vector<Token> tokenList, string &sourceString
		[[nodiscard]] Parser(const std::vector<Token> &TOKENLIST, const std::string &SOURCE)
			: stream(TOKENLIST, SOURCE), source(SOURCE)
		{
			// No exceptions encountered yet
			exceptions = false;
		}

		[[nodiscard]] std::vector<StmtPtr> parse();	// Public Statement parser entry point

		// Determine if we have reached the end of the token stream
		[[nodiscard]] bool isAtEnd() const
		{
			return stream.isAtEnd();
		}

		[[nodiscard]] bool hadExceptions() const {
			return exceptions;
		}
		
		void setExceptionOccurred()
		{
			this->exceptions = true;
		}
};

#endif
