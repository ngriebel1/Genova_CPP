#ifndef PARSEREXCEPTION_H_
#define PARSEREXCEPTION_H_

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#include "..\Scanner\Token.h"
#include "..\Scanner\Location.h"

class ParserException : public std::runtime_error
{
	std::optional<Location> where;

	static std::optional<std::size_t> getLineStart(
		const std::string_view source,
		const int lineNumber )
	{
		if (lineNumber < 1)
			return std::nullopt;

		std::size_t start = 0;
		for (int line = 1; line < lineNumber; ++line)
		{
			const auto newline = source.find( '\n', start );
			if (newline == std::string_view::npos)
				return std::nullopt;

			start = newline + 1;
		}

		return start;
	}

	static std::optional<std::string_view> getSourceLine(
		const std::string_view source,
		const int lineNumber )
	{
		const auto start = getLineStart( source, lineNumber );
		if (!start)
			return std::nullopt;

		const auto newline = source.find( '\n', *start );
		const auto end = newline == std::string_view::npos
			? source.size()
			: newline;

		std::size_t length = end - *start;
		if (length > 0 && source[*start + length - 1] == '\r')
			--length;

		return source.substr( *start, length );
	}

	static std::size_t getTokenRangeLength(
		const Token& first,
		const Token& last )
	{
		const Location firstLocation = first.getLocation();
		const Location lastLocation = last.getLocation();

		if (firstLocation.getIndex() < 0
			|| lastLocation.getIndex() < firstLocation.getIndex())
		{
			return 0;
		}

		const auto start = static_cast<std::size_t>( firstLocation.getIndex() );
		const auto lastStart = static_cast<std::size_t>( lastLocation.getIndex() );
		const auto end = lastStart + lastLocation.getLength();

		return end > start ? end - start : 0;
	}

	static std::string formatMessage(
		const std::string_view message,
		const std::string_view source,
		const Location& location,
		const std::size_t underlineLength )
	{
		std::string formatted( message );
		formatted.append( " [Line " );
		formatted.append( std::to_string( location.getLine() ) );
		formatted.append( ": Char " );
		formatted.append( std::to_string( location.getChar() ) );
		formatted.push_back( ']' );

		const auto firstLineStart = getLineStart( source, location.getLine() );
		if (!firstLineStart)
			return formatted;

		const std::size_t start = location.getIndex() > 0
			? static_cast<std::size_t>( location.getIndex() )
			: 0;
		const std::size_t clampedStart = std::min( start, source.size() );
		const std::size_t end = underlineLength > source.size() - clampedStart
			? source.size()
			: clampedStart + underlineLength;

		std::size_t lineStart = *firstLineStart;
		int lineNumber = location.getLine();

		for (;;)
		{
			const auto sourceLine = getSourceLine( source, lineNumber );
			if (!sourceLine)
				break;

			const std::size_t lineEnd = lineStart + sourceLine->size();
			std::size_t underlineStart = clampedStart > lineStart
				? clampedStart - lineStart
				: 0;
			std::size_t underlineEnd = end > lineStart
				? std::min( end - lineStart, sourceLine->size() )
				: 0;

			underlineStart = std::min( underlineStart, sourceLine->size() );

			formatted.push_back( '\n' );
			formatted.append( "@L" + std::to_string( lineNumber ) );
			formatted.append( ":C" + std::to_string( underlineStart + 1 ) );
			formatted.append( "\t  \033[90m|\033[0m" );
			formatted.append( "\n\t  \033[90m|\033[0m\t" );
			formatted.append( *sourceLine );

			if (underlineEnd > underlineStart)
			{
				formatted.append( "\n\t  \033[90m|\033[0m\t" );

				for (std::size_t index = 0; index < underlineStart; ++index)
					formatted.push_back( (*sourceLine)[index] == '\t' ? '\t' : ' ' );

				formatted.append( "\033[38;2;220;90;90m" );
				formatted.append( underlineEnd - underlineStart, '~' );
				formatted.append( "\033[0m" );
			}

			if (underlineLength == 0 || lineEnd >= end)
				break;

			const auto newline = source.find( '\n', lineStart );
			if (newline == std::string_view::npos)
				break;

			lineStart = newline + 1;
			++lineNumber;
		}

		return formatted;
	}

	public:
		explicit ParserException( const std::string_view message )
			: std::runtime_error( std::string( message ) )
		{}

		// A source location with no token to underline, such as an error at EOF.
		ParserException(
			const std::string_view message,
			const std::string_view source,
			const Location& location )
			: std::runtime_error( formatMessage( message, source, location, 0 ) ),
			where( location )
		{}

		ParserException(
			const std::string_view message,
			const std::string_view source,
			const Token& token )
			: std::runtime_error( formatMessage(
				message,
				source,
				token.getLocation(),
				std::max<std::size_t>( token.getLocation().getLength(), 1 ) ) ),
			where( token.getLocation() )
		{}

		// The range is inclusive: both first and last are underlined.
		ParserException(
			const std::string_view message,
			const std::string_view source,
			const Token& first,
			const Token& last )
			: std::runtime_error( formatMessage(
				message,
				source,
				first.getLocation(),
				getTokenRangeLength( first, last ) ) ),
			where( first.getLocation() )
		{}

		[[nodiscard]] const std::optional<Location>& getLocation() const noexcept
		{
			return where;
		}
};

#endif