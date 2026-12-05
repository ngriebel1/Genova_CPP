#ifndef TOKENSTREAM_H_
#define TOKENSTREAM_H_

#include <string_view>
#include <vector>

#include "..\Scanner\Token.h"

/// @brief A token stream that provides cursor-based access to tokens (peek, consume, advance, and inspect position).
/// @author Nicholas J. Griebel
/// @date <b>12/2/2026</b>
class TokenStream
{
	std::vector<Token> tokenList;
	std::vector<Token>::size_type pointer;
	std::string_view source;

	public:
		explicit TokenStream(
			const std::vector<Token>& TOKENLIST,
			const std::string_view SOURCE )
			: tokenList( TOKENLIST ), pointer( 0 ), source( SOURCE ) { }

		// Parameter pack used here
		template <typename... Args>
		bool match( Args... types );
			
		[[nodiscard]] const Token& consume( const Token::TokenType &TYPE, const std::string &MESSAGE );
		[[nodiscard]] bool check(Token::TokenType TYPE) const;
		[[nodiscard]] const Token& peek() const;
					  const Token& get();
					  void advance();
		[[nodiscard]] const Token& previous() const;
		[[nodiscard]] std::vector<Token>::size_type location() const;
		[[nodiscard]] bool isAtEnd() const;

		[[nodiscard]] const std::vector<Token>& getTokenList() const {return tokenList;}
};

// Definition of the match function template that uses
// parameter packs to match against multiple types
template <typename... Args>
bool TokenStream::match( Args... types )
{
	const auto currentType = peek().getType();

	if (((currentType == types) || ...))
	{
		advance();
		return true;
	}

	return false;
}

#endif
