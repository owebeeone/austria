
#include "streambuf_adapter.h"

#include "at_string_conv.h"
#include "at_unit_test.h"
#include "at_status_report_basic.h"

namespace {

AT_TestArea(StreambufAdapter, "streambuf adapter");

struct com_istream_mock {
  enum { OK = 0, NOT_OK = -1 };

  com_istream_mock(const std::string& content) 
    : content(content)
  {}

  unsigned long AddRef() { return ++ref_count; }
  unsigned long Release() { return --ref_count; }

  int Read(void *pv, unsigned long cb, unsigned long* bread) {
    if (fail_next_read) {
      return NOT_OK;
    }
    int count_left = end - cur;
    if (count_left <= 0) {
      *bread = 0;
      return OK;
    }

    unsigned long left_us = static_cast<unsigned long>(count_left);
    unsigned long to_read = left_us <= cb ? left_us : cb;

    std::memmove(pv, &*cur, to_read);
    cur += to_read;
    *bread = to_read;
    
    return OK;
  }

  bool fail_next_read{ false };
  int ref_count{ 1 };
  std::string content;
  std::string::const_iterator cur{ content.cbegin() };
  std::string::const_iterator end{ content.cend() };
};


AT_DefineTest(Basic, StreambufAdapter, "Test SVG output")
{
  void Run() {

    com_istream_mock ismock("0123456789\nabcdefghij\n0123456789\nabcdefghij");

    strm::istream_adapted<
        com_istream_mock, 
        strm::com_istream_proxy<com_istream_mock>,
        char> 
      is(&ismock, 5, 6);

    std::string str;
    std::getline(is, str);

    AT_TCAssert(bool(is), "Should not be at eof");
    AT_TCAssert(str == "0123456789", "Content mismatch");

    std::getline(is, str);
    AT_TCAssert(bool(is), "Should not be at eof");
    AT_TCAssert(str == "abcdefghij", "Content mismatch");

    std::getline(is, str);
    AT_TCAssert(bool(is), "Should not be at eof");
    AT_TCAssert(str == "0123456789", "Content mismatch");

    std::getline(is, str);
    AT_TCAssert(bool(is), "Should not be at eof.");
    AT_TCAssert(str == "abcdefghij", "Content mismatch");

    std::getline(is, str);
    AT_TCAssert(!bool(is), "Should be at eof.");
  }
};
AT_RegisterTest(Basic, StreambufAdapter);

}
