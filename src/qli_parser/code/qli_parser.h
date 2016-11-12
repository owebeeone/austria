

#if !defined(__QLI_QLI_PARSER_H__)
#define __QLI_QLI_PARSER_H__

#include "qli_model.h"

#include <memory>
#include <istream>
#include <ostream>

namespace qli {

// Parses QLI files.
// Parser object are expensive to constuct. Re-use multiple times (in a single thread).
class Parser {
 public:
  
  // Starts a new QliProgramBuilderString
  virtual void startFile(const std::string& filename) = 0;

  // Parses one line of QLI program.
  // The str parameter must contain the entire line and
  // this must be called for each successive line.
  virtual bool parse_next_line(const std::string& str) = 0;

  // Fetch the program.
  virtual std::shared_ptr<QliProgram>& get_program() = 0;

  // Parse a qli file.
  virtual std::shared_ptr<QliProgram>& parse(
    std::istream& infile, const std::string& filename, std::ostream& err_out) = 0;
};

std::shared_ptr<Parser> createParser();

}  // namespace qli


#endif  // __QLI_QLI_PARSER_H__