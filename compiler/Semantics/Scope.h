#ifndef SCOPE_H_
#define SCOPE_H_

#include <unordered_map>
#include <vector>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <string>

#include "..\Scanner\Location.h"
#include "..\Scanner\Token.h"
#include "..\Parser\Expr.h"

struct Type
{
	std::vector<Token> modifiers;
	Token type;
	std::size_t ptrDepth = 0;
};

struct Variable
{
	Type type;
	std::string name;
	Location location;
	ExprPtr defaultValue;	// Default value literal
};

struct Function
{
	Type returnType;					// Function return type
	std::string name;					// Function name
	std::vector<Variable> parameters;	// Function parameters
	std::uint64_t signatureHash = 0;	// Function's hash identifier
};

[[nodiscard]] std::uint64_t hashFunctionSignature(const Function& function);

class Scope
{
	Scope* parent = nullptr;
	std::unordered_map<std::string, Variable> variables;
	std::unordered_map<std::string, std::vector<Function>> functions;
	
	public:
		Scope(Scope* PARENT = nullptr) 
			: parent(PARENT) {}

		bool declare(Variable&& VARIABLE);
		const Variable* lookupLocal( const std::string& name ) const;
		const Variable* lookup( const std::string& name ) const;
};

#endif
