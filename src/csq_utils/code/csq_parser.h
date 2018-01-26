#if !defined(__CSQ_CSQ_PARSER_H__)
#define __CSQ_CSQ_PARSER_H__

#include "csq_model.h"

#include <memory>
#include <string>

namespace csq {

// Parses CSQ files.
class Parser {
 public:
  
  // Starts a new file.
  virtual void startFile(const std::string& filename) = 0;

  // Parses one line of CSQ file.
  // The str parameter must contain the entire line and
  // this must be called for each successive line.
  virtual bool parse_next_line(const std::string& str) = 0;

  // Fetch the program.
  virtual std::shared_ptr<CsqProgram> get_program() = 0;

  // Parse a csq file.
  virtual std::shared_ptr<CsqProgram> parse(
    std::istream& infile, const std::string& filename, std::ostream& err_out) = 0;

  // Returns true if the parser is unable to continue.
  virtual bool hasTooManyErrors() = 0;
};

std::shared_ptr<Parser> createParser();

} // namespace qli

#endif // __CSQ_CSQ_PARSER_H__