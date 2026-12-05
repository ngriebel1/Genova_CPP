#include <cmath>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include <CppUnitTest.h>

#include "Scanner/Location.h"
#include "Scanner/Scanner.h"
#include "Scanner/ScannerException.h"
#include "Scanner/SourceReader.h"
#include "Scanner/Token.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

TEST_CLASS( ScannerTests )
{
	using TokenType = Token::TokenType;
	using ExpectedToken = std::pair<TokenType, std::string_view>;

	static void AssertTokens(
		const std::vector<Token>& actual,
		const std::initializer_list<ExpectedToken> expected )
	{
		Assert::IsTrue( actual.size() == expected.size(), L"Unexpected token count." );

		size_t index = 0;
		for (const auto& [type, lexeme] : expected)
		{
			Assert::IsTrue( actual[index].getType() == type, L"Unexpected token type." );
			Assert::IsTrue( actual[index].getLexeme() == lexeme, L"Unexpected token lexeme." );
			++index;
		}
	}

	static void AssertScannerException( const std::string& source )
	{
		Scanner scanner( source );
		bool threw = false;

		try
		{
			(void)scanner.scanLine();
		}
		catch (const ScannerException&)
		{
			threw = true;
		}

		Assert::IsTrue( threw, L"Expected ScannerException." );
	}

public:
	TEST_METHOD( EmptyAndSpaceOnlyInputProducesNoTokens )
	{
		const std::string empty;
		Scanner emptyScanner( empty );
		Assert::IsTrue( emptyScanner.scanLine().empty() );

		const std::string spaces = "     ";
		Scanner spacesScanner( spaces );
		Assert::IsTrue( spacesScanner.scanLine().empty() );

		const std::string tabs = "\t\t";
		Scanner tabsScanner( tabs );
		Assert::IsTrue( tabsScanner.scanLine().empty() );
	}

	TEST_METHOD( ScansSingleCharacterOperators )
	{
		const std::string source = "+ - * / % = ! & | ^ ~ < >";
		Scanner scanner( source );

		AssertTokens( scanner.scanLine(), {
			{TokenType::PLUS, "+"},
			{TokenType::MINUS, "-"},
			{TokenType::STAR, "*"},
			{TokenType::SLASH, "/"},
			{TokenType::PERCENT, "%"},
			{TokenType::EQUAL, "="},
			{TokenType::NOT, "!"},
			{TokenType::AMPERSAND, "&"},
			{TokenType::BAR, "|"},
			{TokenType::CARET, "^"},
			{TokenType::TILDE, "~"},
			{TokenType::LESS, "<"},
			{TokenType::GREATER, ">"}
			} );
	}

	TEST_METHOD( ScansCompoundOperators )
	{
		const std::string source =
			"++ -- += -= *= /= %= &= |= ^= <<= >>= == != <= >= && || << >> -> => ::";
		Scanner scanner( source );

		AssertTokens( scanner.scanLine(), {
			{TokenType::PLUS_PLUS, "++"},
			{TokenType::MINUS_MINUS, "--"},
			{TokenType::PLUS_EQUAL, "+="},
			{TokenType::MINUS_EQUAL, "-="},
			{TokenType::STAR_EQUAL, "*="},
			{TokenType::SLASH_EQUAL, "/="},
			{TokenType::PERCENT_EQUAL, "%="},
			{TokenType::AMPERSAND_EQUAL, "&="},
			{TokenType::BAR_EQUAL, "|="},
			{TokenType::CARET_EQUAL, "^="},
			{TokenType::LESS_LESS_EQUAL, "<<="},
			{TokenType::GREATER_GREATER_EQUAL, ">>="},
			{TokenType::EQUAL_EQUAL, "=="},
			{TokenType::NOT_EQUAL, "!="},
			{TokenType::LESS_EQUAL, "<="},
			{TokenType::GREATER_EQUAL, ">="},
			{TokenType::AND, "&&"},
			{TokenType::OR, "||"},
			{TokenType::LESS_LESS, "<<"},
			{TokenType::GREATER_GREATER, ">>"},
			{TokenType::ARROW_DASH, "->"},
			{TokenType::ARROW_EQUAL, "=>"},
			{TokenType::DOUBLE_COLON, "::"}
			} );
	}

	TEST_METHOD( ScansPunctuationAndGroupingSymbols )
	{
		const std::string source = "; , . : ? ( ) { } [ ]";
		Scanner scanner( source );

		AssertTokens( scanner.scanLine(), {
			{TokenType::SEMICOLON, ";"},
			{TokenType::COMMA, ","},
			{TokenType::DOT, "."},
			{TokenType::COLON, ":"},
			{TokenType::QUESTION, "?"},
			{TokenType::LEFT_PAREN, "("},
			{TokenType::RIGHT_PAREN, ")"},
			{TokenType::LEFT_BRACE, "{"},
			{TokenType::RIGHT_BRACE, "}"},
			{TokenType::LEFT_BRACKET, "["},
			{TokenType::RIGHT_BRACKET, "]"}
			} );
	}

	TEST_METHOD( RecognizesEveryReservedWord )
	{
		const std::string source =
			"if else while for do return break continue fn class super sub inherits "
			"const template static dynamic override null auto include true false "
			"typeof instanceof this public private protected object int float double "
			"string char bool void struct enum long";
		Scanner scanner( source );

		AssertTokens( scanner.scanLine(), {
			{TokenType::IF, "if"},
			{TokenType::ELSE, "else"},
			{TokenType::WHILE, "while"},
			{TokenType::FOR, "for"},
			{TokenType::DO, "do"},
			{TokenType::RETURN, "return"},
			{TokenType::BREAK, "break"},
			{TokenType::CONTINUE, "continue"},
			{TokenType::FN, "fn"},
			{TokenType::CLASS, "class"},
			{TokenType::SUPER, "super"},
			{TokenType::SUB, "sub"},
			{TokenType::INHERITS, "inherits"},
			{TokenType::CONST, "const"},
			{TokenType::TEMPLATE, "template"},
			{TokenType::STATIC, "static"},
			{TokenType::DYNAMIC, "dynamic"},
			{TokenType::OVERRIDE, "override"},
			{TokenType::NULLSYMBOL, "null"},
			{TokenType::AUTO, "auto"},
			{TokenType::INCLUDE, "include"},
			{TokenType::TRUE, "true"},
			{TokenType::FALSE, "false"},
			{TokenType::TYPEOF, "typeof"},
			{TokenType::INSTANCEOF, "instanceof"},
			{TokenType::THIS, "this"},
			{TokenType::PUBLIC, "public"},
			{TokenType::PRIVATE, "private"},
			{TokenType::PROTECTED, "protected"},
			{TokenType::OBJECT, "object"},
			{TokenType::INT, "int"},
			{TokenType::FLOAT, "float"},
			{TokenType::DOUBLE, "double"},
			{TokenType::STRING, "string"},
			{TokenType::CHAR, "char"},
			{TokenType::BOOL, "bool"},
			{TokenType::VOID, "void"},
			{TokenType::STRUCT, "struct"},
			{TokenType::ENUM, "enum"},
			{TokenType::LONG, "long"}
			} );
	}

	TEST_METHOD( ScansIdentifiersAndDoesNotSplitReservedWordPrefixes )
	{
		const std::string source = "myInt _private value_2 ifx returnValue";
		Scanner scanner( source );

		AssertTokens( scanner.scanLine(), {
			{TokenType::IDENTIFIER, "myInt"},
			{TokenType::IDENTIFIER, "_private"},
			{TokenType::IDENTIFIER, "value_2"},
			{TokenType::IDENTIFIER, "ifx"},
			{TokenType::IDENTIFIER, "returnValue"}
			} );
	}

	TEST_METHOD( IdentifierStopsBeforeMemberAccessDot )
	{
		const std::string source = "myClass.myMethod()";
		Scanner scanner( source );

		AssertTokens( scanner.scanLine(), {
			{TokenType::IDENTIFIER, "myClass"},
			{TokenType::DOT, "."},
			{TokenType::IDENTIFIER, "myMethod"},
			{TokenType::LEFT_PAREN, "("},
			{TokenType::RIGHT_PAREN, ")"}
			} );
	}

	TEST_METHOD( ScansIntegerLiteralsAsLongLongValues )
	{
		const std::string source = "0 42 9223372036854775807";
		Scanner scanner( source );
		const auto tokens = scanner.scanLine();

		AssertTokens( tokens, {
			{TokenType::INTEGER_LITERAL, "0"},
			{TokenType::INTEGER_LITERAL, "42"},
			{TokenType::INTEGER_LITERAL, "9223372036854775807"}
			} );
		Assert::IsTrue( std::get<long long>( tokens[0].getLiteral() ) == 0 );
		Assert::IsTrue( std::get<long long>( tokens[1].getLiteral() ) == 42 );
		Assert::IsTrue( std::get<long long>( tokens[2].getLiteral() ) == 9223372036854775807LL );
	}

	TEST_METHOD( ScansFloatingPointLiterals )
	{
		const std::string source = "3.14 0.5 10.01";
		Scanner scanner( source );
		const auto tokens = scanner.scanLine();

		AssertTokens( tokens, {
			{TokenType::FLOAT_LITERAL, "3.14"},
			{TokenType::FLOAT_LITERAL, "0.5"},
			{TokenType::FLOAT_LITERAL, "10.01"}
			} );
		Assert::IsTrue( std::fabs( std::get<double>( tokens[0].getLiteral() ) - 3.14 ) < 1e-12 );
		Assert::IsTrue( std::fabs( std::get<double>( tokens[1].getLiteral() ) - 0.5 ) < 1e-12 );
		Assert::IsTrue( std::fabs( std::get<double>( tokens[2].getLiteral() ) - 10.01 ) < 1e-12 );
	}

	TEST_METHOD( RejectsMalformedAndOutOfRangeNumbers )
	{
		AssertScannerException( "1." );
		AssertScannerException( "1.2.3" );
		AssertScannerException( "9223372036854775808" );
	}

	TEST_METHOD( IntegerOverflowReportsIntegerRangeError )
	{
		const std::string source = "9223372036854775808";
		Scanner scanner( source );

		try
		{
			(void)scanner.scanLine();
			Assert::Fail( L"Expected ScannerException." );
		}
		catch (const ScannerException& error)
		{
			Assert::IsTrue(
				std::string( error.what() ).find( "Number literal out of range" ) != std::string::npos,
				L"Expected an integer range diagnostic."
			);
		}
	}

	TEST_METHOD( ScansStringLiteralAndCommonEscapes )
	{
		const std::string source = R"("hello\n\t\r\b")";
		Scanner scanner( source );
		const auto tokens = scanner.scanLine();

		AssertTokens( tokens, { {TokenType::STRING_LITERAL, R"(hello\n\t\r\b)"} } );
		Assert::IsTrue( std::get<std::string>( tokens[0].getLiteral() ) == "hello\n\t\r\b" );
		Assert::IsTrue( tokens[0].getLocation().getLength() == source.size() );
	}

	TEST_METHOD( ScansEscapedQuoteAndBackslashWithoutDroppingFollowingCharacters )
	{
		const std::string source = R"("a\"b" "a\\b")";
		Scanner scanner( source );
		const auto tokens = scanner.scanLine();

		AssertTokens( tokens, {
			{TokenType::STRING_LITERAL, R"(a\"b)"},
			{TokenType::STRING_LITERAL, R"(a\\b)"}
			} );
		Assert::IsTrue( std::get<std::string>( tokens[0].getLiteral() ) == "a\"b" );
		Assert::IsTrue( std::get<std::string>( tokens[1].getLiteral() ) == "a\\b" );
	}

	TEST_METHOD( ScansCharacterLiteralsAndEscapes )
	{
		const std::string source = R"('A' '\n' '\t' '\\' '\'')";
		Scanner scanner( source );
		const auto tokens = scanner.scanLine();

		AssertTokens( tokens, {
			{TokenType::CHAR_LITERAL, "A"},
			{TokenType::CHAR_LITERAL, R"(\n)"},
			{TokenType::CHAR_LITERAL, R"(\t)"},
			{TokenType::CHAR_LITERAL, R"(\\)"},
			{TokenType::CHAR_LITERAL, R"(\')"}
			} );
		Assert::IsTrue( std::get<char>( tokens[0].getLiteral() ) == 'A' );
		Assert::IsTrue( std::get<char>( tokens[1].getLiteral() ) == '\n' );
		Assert::IsTrue( std::get<char>( tokens[2].getLiteral() ) == '\t' );
		Assert::IsTrue( std::get<char>( tokens[3].getLiteral() ) == '\\' );
		Assert::IsTrue( std::get<char>( tokens[4].getLiteral() ) == '\'' );
		Assert::IsTrue( tokens[0].getLocation().getLength() == 3 );
		Assert::IsTrue( tokens[1].getLocation().getLength() == 4 );
	}

	TEST_METHOD( ReportsMalformedLiteralsAndUnexpectedCharacters )
	{
		AssertScannerException( "\"unterminated" );
		AssertScannerException( "\"bad\\q\"" );
		AssertScannerException( "'ab'" );
		AssertScannerException( "@" );
	}

	TEST_METHOD( ScannerExceptionFormatsLocationAndTokenSpan )
	{
		const std::string source = "abc @ xyz";
		const SourceReader reader( source );
		const ScannerException error(
			"Unexpected character",
			reader,
			Location( 1, 5, 4, 1 )
		);

		const std::string diagnostic = error.what();
		Assert::IsTrue( diagnostic.find( "Unexpected character [Line 1: Char 5]" ) != std::string::npos );
		Assert::IsTrue( diagnostic.find( "@L1:C5" ) != std::string::npos );
		Assert::IsTrue( diagnostic.find( "\033[90m|\033[0m\t" ) != std::string::npos );
		Assert::IsTrue( diagnostic.find( "\033[38;2;220;90;90m~\033[0m" ) != std::string::npos );
		Assert::IsTrue( error.getLocation().has_value() );
		Assert::IsTrue( error.getLocation()->getLength() == 1 );
	}

	TEST_METHOD( ScannerExceptionCanContainOnlyAMessage )
	{
		const ScannerException error( "Scanner has already run." );

		Assert::IsTrue( std::string( error.what() ) == "Scanner has already run." );
		Assert::IsFalse( error.getLocation().has_value() );
	}

	TEST_METHOD( ScannerExceptionPreservesTokenUnderlineLength )
	{
		const std::string source = "  token\r\nnext";
		const SourceReader reader( source );
		const ScannerException error(
			"Malformed token",
			reader,
			Location( 1, 3, 2, 5 )
		);

		const std::string diagnostic = error.what();
		Assert::IsTrue( diagnostic.find( "@L1:C3" ) != std::string::npos );
		Assert::IsTrue( diagnostic.find( "\033[38;2;220;90;90m~~~~~\033[0m" ) != std::string::npos );
	}

	TEST_METHOD( ScanLineStopsAtNewlineAndCanContinueWithTheNextLine )
	{
		const std::string source = "first\nsecond";
		Scanner scanner( source );

		AssertTokens( scanner.scanLine(), { {TokenType::IDENTIFIER, "first"} } );
		AssertTokens( scanner.scanLine(), { {TokenType::IDENTIFIER, "second"} } );
		Assert::IsTrue( scanner.scanLine().empty() );
	}

	TEST_METHOD( TokenLocationsPointToTheStartOfEachToken )
	{
		const std::string source = "alpha + 5";
		Scanner scanner( source );
		const auto tokens = scanner.scanLine();

		AssertTokens( tokens, {
			{TokenType::IDENTIFIER, "alpha"},
			{TokenType::PLUS, "+"},
			{TokenType::INTEGER_LITERAL, "5"}
			} );
		Assert::IsTrue( tokens[0].getLine() == 1 && tokens[0].getChar() == 1 );
		Assert::IsTrue( tokens[1].getLine() == 1 && tokens[1].getChar() == 7 );
		Assert::IsTrue( tokens[2].getLine() == 1 && tokens[2].getChar() == 9 );
	}

	TEST_METHOD( ScanEmitsEofAndFlagsScannerErrors )
	{
		Scanner validScanner( std::string( "name" ) );
		const auto validTokens = validScanner.scan();
		AssertTokens( validTokens, {
			{TokenType::IDENTIFIER, "name"},
			{TokenType::EOFSYMBOL, ""}
			} );
		Assert::IsFalse( validScanner.hasExceptions() );

		Scanner invalidScanner( std::string( "@" ) );
		const auto invalidTokens = invalidScanner.scan();
		Assert::IsTrue( invalidScanner.hasExceptions() );
		Assert::IsTrue( !invalidTokens.empty() );
		Assert::IsTrue( invalidTokens.back().getType() == TokenType::EOFSYMBOL );
	}

	TEST_METHOD( ScanCanOnlyBeCalledOnce )
	{
		Scanner scanner( std::string( "name" ) );
		(void)scanner.scan();

		bool threw = false;
		try
		{
			(void)scanner.scan();
		}
		catch (const ScannerException& error)
		{
			threw = true;
			Assert::IsFalse( error.getLocation().has_value() );
			Assert::IsTrue( std::string( error.what() ).find( "already scanned" ) != std::string::npos );
		}

		Assert::IsTrue( threw, L"Expected a location-free ScannerException on a second scan." );
	}

	TEST_METHOD( TokenLexemesRemainValidAfterScannerAndSourceAreDestroyed )
	{
		std::vector<Token> tokens;
		{
			Scanner scanner( std::string( "temporary" ) );
			tokens = scanner.scan();
		}

		Assert::IsTrue( tokens[0].getLexeme() == "temporary" );
	}
};
