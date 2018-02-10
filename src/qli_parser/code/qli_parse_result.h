#if !defined(__QLI_QLI_PARSE_RESULT_H__)
#define __QLI_QLI_PARSE_RESULT_H__

#include <memory>
#include <string>

namespace qli {

// Common parser result interface.
class ParseResult {
public:
  virtual ~ParseResult() = default;
  virtual bool has_errors() const = 0;
};

// Provided by clients, one per file.
class ProcessorResource {
public:
  virtual ~ProcessorResource() {}

  virtual const std::string& filename() = 0;
  virtual std::istream& inputStream() = 0;
  virtual std::ostream& errorOutStream() = 0;
  virtual std::ostream& logOutStream() = 0;

  virtual void parseResult(const std::shared_ptr<ParseResult>& result) = 0;
};

}

#endif // __QLI_QLI_PARSE_RESULT_H__