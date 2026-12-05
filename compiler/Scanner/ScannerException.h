#ifndef SCANNEREXCEPTION_H_
#define SCANNEREXCEPTION_H_

#include <algorithm>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#include "Location.h"
#include "SourceReader.h"

class ScannerException : public std::runtime_error
{
	std::optional<Location> where;

	static std::optional<std::string_view> getSourceLine(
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

		const auto newline = source.find( '\n', start );
		const auto end = newline == std::string_view::npos
			? source.size()
			: newline;

		std::size_t length = end - start;
		if (length > 0 && source[start + length - 1] == '\r')
			--length;

		return source.substr( start, length );
	}

	static std::string formatMessage(
		const std::string_view message,
		const std::string_view source,
		const Location& location )
	{
		std::string formatted( message );
		formatted.append( " [Line " );
		formatted.append( std::to_string( location.getLine() ) );
		formatted.append( ": Char " );
		formatted.append( std::to_string( location.getChar() ) );
		formatted.push_back( ']' );

		const auto sourceLine = getSourceLine( source, location.getLine() );

		if (!sourceLine)
		{
			return formatted;
		}

		formatted.push_back( '\n' );
		formatted.append( "@L" + std::to_string( location.getLine() ) );
		formatted.append( ":C" + std::to_string( location.getChar() ) );
		formatted.append( "\t  \033[90m|\033[0m" );
		formatted.append( "\n\t  \033[90m|\033[0m\t" );
		formatted.append( *sourceLine );
		formatted.push_back( '\n' );

		const std::size_t column = location.getChar() > 0
			? static_cast<std::size_t>(location.getChar() - 1)
			: 0;

		const std::size_t underlineStart = std::min( column, sourceLine->size() );

		formatted.append( "\t  \033[90m|\033[0m\t" );
		for (std::size_t index = 0; index < underlineStart; ++index)
			formatted.push_back( (*sourceLine)[index] == '\t' ? '\t' : ' ' );

		std::size_t underlineLength = std::max<std::size_t>( location.getLength(), 1 );

		if (underlineStart < sourceLine->size())
			underlineLength = std::min( underlineLength, sourceLine->size() - underlineStart );

		formatted.append( "\033[38;2;220;90;90m" );
		formatted.append( underlineLength, '~' );
		formatted.append( "\033[0m" );
		return formatted;
	}

public:
	explicit ScannerException( const std::string_view message )
		: std::runtime_error( std::string( message ) )
	{}

	explicit ScannerException(
		const std::string_view message,
		const SourceReader& reader,
		const Location& location )
		: std::runtime_error( formatMessage( message, reader.getSource(), location ) ),
		where( location )
	{}

	[[nodiscard]] const std::optional<Location>& getLocation() const noexcept
	{
		return where;
	}
};

#endif
