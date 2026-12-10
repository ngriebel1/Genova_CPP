#include "Scope.h"

#include <string_view>
#include <cstdint>
#include <string>
#include <type_traits>
#include "..\Scanner\Token.h"
#include "..\Parser\Stmt.h"

namespace
{
	constexpr std::uint64_t FnvOffsetBasis = 14695981039346656037ull;
	constexpr std::uint64_t FnvPrime = 1099511628211ull;

	/// @brief Mixes one byte into the running FNV-1a hash.
	/// @param hash The hash value to update.
	/// @param byte The byte to incorporate.
	void hashByte(std::uint64_t& hash, const unsigned char byte)
	{
		hash ^= byte;
		hash *= FnvPrime;
	}

	/// @brief Adds the eight bytes of a 64-bit integer to the running hash in little-endian order.
	/// @param hash The hash value to update.
	/// @param value The integer value to hash.
	void hashU64(std::uint64_t& hash, const std::uint64_t value)
	{
		for (unsigned int shift = 0; shift < 64; shift += 8)
			hashByte(hash, static_cast<unsigned char>(value >> shift));
	}

	/// @brief Adds a string's length and bytes to the running hash.
	/// @param hash The hash value to update.
	/// @param value The string whose contents will be hashed.
	void hashString(std::uint64_t& hash, const std::string_view value)
	{
		hashU64(hash, static_cast<std::uint64_t>(value.size()));
		for (unsigned char byte : value)
			hashByte(hash, byte);
	}

	/// @brief Adds a type's base token, pointer depth, and modifiers to the running hash.
	/// @param hash The hash value to update.
	/// @param type The type metadata to hash.
	void hashType(std::uint64_t& hash, const Type& type)
	{
		using TokenValue = std::underlying_type_t<Token::TokenType>;
		const auto tokenType = static_cast<TokenValue>(type.type.getType());

		hashU64(hash, static_cast<std::uint64_t>(tokenType));
		hashU64(hash, static_cast<std::uint64_t>(type.ptrDepth));
		hashU64(hash, static_cast<std::uint64_t>(type.modifiers.size()));

		for (const Token& modifier : type.modifiers)
		{
			const auto modifierValue = static_cast<TokenValue>(modifier.getType());
			hashU64(hash, static_cast<std::uint64_t>(modifierValue));
		}
	}
}

/// @brief Computes a 64-bit hash for a function signature using the function name, parameter count, and parameter types.
/// @param function The function metadata to hash, including its name and parameter list.
/// @return A 64-bit hash value representing the function signature.
std::uint64_t hashFunctionSignature(const Function& function)
{
	std::uint64_t hash = FnvOffsetBasis;
	hashString(hash, function.name);
	hashU64(hash, static_cast<std::uint64_t>(function.parameters.size()));

	for (const Variable& parameter : function.parameters)
		hashType(hash, parameter.type);

	return hash;
}

/// @brief Adds a variable to this scope if its name is not already declared here.
/// @param VARIABLE The variable to move into the scope on successful insertion.
/// @return `true` if the variable was added; `false` if this scope already contains that name.
bool Scope::declare( Variable&& VARIABLE )
{
	return variables.try_emplace( VARIABLE.name, std::move( VARIABLE ) ).second;
}

/// @brief Finds a variable declared in this scope only.<br>
/// @param name The identifier to find.<br>
/// @return A pointer to the variable, or `nullptr` if it is not declared in this scope.
const Variable* Scope::lookupLocal( const std::string& name ) const
{
	const auto it = variables.find( name );
	return it != variables.end() ? &it->second : nullptr;
}

/// @brief Looks up a variable by name in the current scope, then recursively in parent scopes.<br>
/// @param name The identifier to search for.<br>
/// @return A pointer to the matching <b>Variable</b> if found; otherwise <b>nullptr</b>.
const Variable* Scope::lookup( const std::string& name ) const
{
	// If we find the variable, return a pointer to it
	if (const Variable* variable = lookupLocal(name))
	{
		return variable;
	}

	// return nullptr if we reach the end,
	// or recurse into the parent and check it
	return parent != nullptr
		? parent->lookup( name )
		: nullptr;
}