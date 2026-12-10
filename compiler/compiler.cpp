// Library dependencies
#include <iostream>
#include <string>
#include <vector>

// Local dependencies
#include "Scanner/Scanner.h"
#include "Scanner/Token.h"
#include "Parser/Parser.h"
#include "Parser/PrettyPrinter.h"

int main()
{
	std::string str {};

	// TODO: We need to correct exception outputs -- 
	//		 currently the test string "x >> 44" tells me that 
	//		 it expected a variable, a literal or a '(', but instead got '>>'.
	//		 That is an incorrect exception message (misleading)
	str = "const int *testFunc(int *x, int &y) { return *x + *y; }";

	// Initialize our scanner
	Scanner s( str );

	const std::vector<Token> tokenList = s.scan();

	// Initialize our parser
	Parser p( tokenList, str );

	const std::vector<StmtPtr> stmtList = p.parse();

	if (!p.hadExceptions())
	{
		std::cout << PrettyPrinter::format( stmtList ) << "\n";	
	}

	return 0;
}
