
#include "csq_parser.h"
#include "csq_model.h"

#include <algorithm>
#include <regex>
#include <string>
#include <cstdio>


namespace csq {

enum class ParserState {
  FILE_IDENTIFIER,
  COMMAND_START,
  CURVETO_SECOND,
  CURVETO_THIRD,
  UNRECOVERABLE_ERROR,
};

enum class CommandType : char {
  MOVE_TO = '0',
  LINE_TO = '1',
  CURVE_TO = '3',
  UNKNOWN = 0
};

template <typename T>
class FormatStr;

template <>
class FormatStr<float> {
public:
  enum { COMMENT_SIZE = 300 };
  static const char* const fmt;
};
const char* const FormatStr<float>::fmt = "%f,%f,%c # %299c";

template <>
class FormatStr<double> {
public:
  enum { COMMENT_SIZE = 300 };
  static const char* const fmt;
};
const char* const FormatStr<double>::fmt = "%lf,%lf,%c # %299c";

template <>
class FormatStr<long double> {
public:
  enum { COMMENT_SIZE = 300 };
  static const char* const fmt;
};
const char* const FormatStr<long double>::fmt = "%Lf,%Lf,%c # %299c";

const int TOO_MANY_ERRORS_COUNT = 5;

// The first 6 characters of a CSQ file must be "#CSQLI".
// The following characters can be comments.
const std::regex CSQLI_PREFIX{ "^#CSQLI\\s*(\\S.*)?" };

#define M_COMMENT_REGEX "\\s*(?:#|(?:[Nn][Oo](?:\\s*[Ii][Nn][Ff][Oo])?))\\s*(\\S.*)?"
const std::regex COMMENT_REGEX{ "^" M_COMMENT_REGEX };

#define FLOAT_REGEX \
  "([\\-\\+]?(?:(?:[0-9]*\\.?[0-9]+)|(?:[0-9]+\\.?[0-9]*))(?:[eE][\\-\\+]?[0-9]+)?)"
const std::regex COMMAND_REGEX{ 
  "^\\s*" FLOAT_REGEX "," FLOAT_REGEX ",([013])(?:" M_COMMENT_REGEX ")?" };

#undef M_COMMENT_REGEX
#undef FLOAT_REGEX

class CsqParserImpl : public Parser {

  virtual void startFile(const std::string& filename) {
    this->filename = filename;
    lineno = 0;
    state = ParserState::FILE_IDENTIFIER;
    builder.reset(filename);
  }

  virtual bool parse_next_line(const std::string& str) {
    ++lineno;
    switch (state) {
      case ParserState::FILE_IDENTIFIER: {
        if (isCsQliString(str)) {
          state = ParserState::COMMAND_START;
        } else {
          builder.report_error(
            getLocation(), 
            QliError::SYNTAX_ERROR, 
            "File does not start with: #CSQLI");
          state = ParserState::UNRECOVERABLE_ERROR;
        }
        break;
      }

      case ParserState::COMMAND_START:
      case ParserState::CURVETO_THIRD:
      case ParserState::CURVETO_SECOND: {
        if (isComment(str)) {
          return true;
        }
        Vec point;
        CommandType command = CommandType::UNKNOWN;
        if (!isCommand(str, point, command)) {

          builder.report_error(
            getLocation(),
            QliError::SYNTAX_ERROR,
            "Malformed command line");
          return false;
        }
        switch (state) {
          case ParserState::COMMAND_START: {
            switch (command) {
              case CommandType::MOVE_TO: {
                builder.addMoveTo(point);
                break;
              }
              case CommandType::LINE_TO: {
                builder.addLineTo(point);
                break;
              }
              case CommandType::CURVE_TO: {
                curveToState[0] = point;
                state = ParserState::CURVETO_SECOND;
                break;
              }
            }
            break;
          }
          case ParserState::CURVETO_SECOND: {
            if (command != CommandType::CURVE_TO) {
              builder.report_error(
                getLocation(),
                QliError::SYNTAX_ERROR,
                "Expected second specifier point in curve (3)");
              state = ParserState::COMMAND_START;
              return false;
            }
            curveToState[1] = point;
            state = ParserState::CURVETO_THIRD;
            break;
          }
          case ParserState::CURVETO_THIRD: {
            if (command != CommandType::CURVE_TO) {
              builder.report_error(
                getLocation(),
                QliError::SYNTAX_ERROR,
                "Expected third specifier point in curve (3)");
              state = ParserState::COMMAND_START;
              return false;
            }
            builder.addCurveTo(curveToState[0], curveToState[1], point);
            state = ParserState::COMMAND_START;
            break;
          }
        }
        break;
      }

      case ParserState::UNRECOVERABLE_ERROR: {
        // No point in doing anything.
        return false;
      }
    }
    return true;
  }

  virtual bool hasTooManyErrors() {
    return ParserState::UNRECOVERABLE_ERROR == state 
      || builder.errorCount() > TOO_MANY_ERRORS_COUNT;
  }

  SourceLocation getLocation(int start_position = 0, int end_position = 0) {
    return SourceLocation{ lineno, start_position, end_position };
  }

  // Parses command line and returns point and command on success.
  // Also adds comments in file if line has comments.
  bool isCommandOld(const std::string& str, Vec& point, CommandType& command) {
    std::smatch match;
    if (!std::regex_search(str, match, COMMAND_REGEX)) {
      return false;
    }

    const std::string commandStr = match[3];
    char commandValue = commandStr.c_str()[0];
    switch (commandValue) {
      case '0':
      case '1':
      case '3': {
        command = static_cast<CommandType>(commandValue);
        break;
      }
      default: {
        return false;
      }
    }

    point.val[0] = std::stod(match[1]);
    point.val[1] = std::stod(match[2]);

    // Each command line may have a comment.
    const auto& commentMatch = match[4];
    if (commentMatch.matched && commentMatch.length() > 0) {
      const std::string& comment = commentMatch;
      builder.addComment(comment);
    }

    return true;
  }

  // Parses command line and returns point and command on success.
  // Also adds comments in file if line has comments.
  bool isCommand(const std::string& str, Vec& point, CommandType& command) {
    Vec::type* p0 = &point.val[0];
    Vec::type* p1 = &point.val[1];
    char commandValue;
    char comment[FormatStr<Vec::type>::COMMENT_SIZE];

    int count = sscanf(
      str.c_str(), FormatStr<Vec::type>::fmt, p0, p1, &commandValue, &comment);

    if (count < 3) {
      return false;
    }
    switch (commandValue) {
      case '0':
      case '1':
      case '3': {
        command = static_cast<CommandType>(commandValue);
        break;
      }
      default: {
        return false;
      }
    }

    // Each command line may have a comment.
    if (count > 3) {
      builder.addComment(comment);
    }

    return true;
  }

  bool isComment(const std::string& str) {
    return isCommentRegex(str, COMMENT_REGEX);
  }

  bool isCsQliString(const std::string& line) {
    return isCommentRegex(line, CSQLI_PREFIX);
  }

  bool isCommentRegex(const std::string& str, const std::regex& commentRegex) {
    std::smatch match;
    if (std::regex_search(str, match, commentRegex)) {
      auto& comment = *(match.begin() + 1);
      if (comment.length() > 0) {
        builder.addComment(comment);
      }
      return true;
    }
    return false;
  }

  virtual std::shared_ptr<CsqProgram> get_program() {
    if (state != ParserState::COMMAND_START) {
      builder.report_error(
        getLocation(),
        QliError::SYNTAX_ERROR,
        "File is empty or has incomplete data.");
      state = ParserState::COMMAND_START;  // Don't report the error again.
    }
    return builder.get();
  }

  // Parse a csq file.
  virtual std::shared_ptr<CsqProgram> parse(
    std::istream& infile, const std::string& filename, std::ostream& err_out) {

    startFile(filename);

    int next_error = 0;
    std::string line;
    while (std::getline(infile, line))
    {
      if (!parse_next_line(line)) {
        if (hasTooManyErrors()) {
          get_program();
        }

        while (next_error < builder.errorCount()) {
          builder.print_error(next_error, err_out);
          ++next_error;
        }

        if (hasTooManyErrors()) {
          return get_program();
        }
      }
    }

    get_program();
    
    while (next_error < builder.errorCount()) {
      builder.print_error(next_error, err_out);
      ++next_error;
    }

    return get_program();
  }
  
  ParserState state;
  std::string filename;
  int lineno = 0;
  Vec curveToState[2];

  CsqProgramBuilder builder;
};

std::shared_ptr<Parser> createParser() {
  return std::shared_ptr<Parser>(new CsqParserImpl());
}

}
