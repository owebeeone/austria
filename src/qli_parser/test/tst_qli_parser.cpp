

#include "qli_parser.h"

#include "at_unit_test.h"
#include "at_status_report_basic.h"

AT_TestArea( QLI_Parser, "Basic QLI parser test" );

#include <iostream>
#include <fstream>

AT_DefineTest( BasicCommand, QLI_Parser, "Test basic parser primitives" )
{
	void Run()
	{
    std::shared_ptr<qli::Parser> parser = qli::createParser();

    parser->startFile("test");

    AT_TCAssert(parser->parse_next_line("REM a remark!"), "REM test");

    std::shared_ptr<qli::QliProgram> prog = parser->get_program();

    AT_TCAssert(!prog->has_errors(), "Should have no errors");

    AT_TCAssert(prog->instruction_count() == 1, "Should have one instruction");

	}
};

AT_RegisterTest(BasicCommand, QLI_Parser);
