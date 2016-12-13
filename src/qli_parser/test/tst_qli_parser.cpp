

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


AT_DefineTest( Pooling, QLI_Parser, "Test object re-use" )
{
  void Run()
  {
    qli::Parser* paddr0;
    qli::Parser* paddr1;
    qli::Parser* paddr2;
    qli::Parser* paddr3;
    qli::Parser* paddr4;
    {
      std::shared_ptr<qli::Parser> parser0 = qli::createParser();
      std::shared_ptr<qli::Parser> parser1 = qli::createParser();
      std::shared_ptr<qli::Parser> parser2 = qli::createParser();
      std::shared_ptr<qli::Parser> parser3 = qli::createParser();
      std::shared_ptr<qli::Parser> parser4 = qli::createParser();

      paddr0 = &*parser0;
      paddr1 = &*parser1;
      paddr2 = &*parser2;
      paddr3 = &*parser3;
      paddr4 = &*parser4;
    }

    std::vector<char> stuff0(sizeof qli::Parser);
    std::vector<char> stuff1(sizeof qli::Parser);
    std::vector<char> stuff2(sizeof qli::Parser);
    std::vector<char> stuff3(sizeof qli::Parser);

    std::shared_ptr<qli::Parser> parser0 = qli::createParser();
    std::shared_ptr<qli::Parser> parser1 = qli::createParser();
    std::shared_ptr<qli::Parser> parser2 = qli::createParser();
    std::shared_ptr<qli::Parser> parser3 = qli::createParser();
    std::shared_ptr<qli::Parser> parser4 = qli::createParser();

    AT_TCAssert(paddr0 == &*parser0, "Expected object re-use");
    AT_TCAssert(paddr1 == &*parser1, "Expected object re-use");
    AT_TCAssert(paddr2 == &*parser2, "Expected object re-use");
    AT_TCAssert(paddr3 == &*parser3, "Expected object re-use");
    AT_TCAssert(paddr4 == &*parser4, "Expected object re-use");
  }
};
AT_RegisterTest(Pooling, QLI_Parser);