#if !defined(__QLI_EXPL_TOKENIZER_H__)
#define __QLI_EXPL_TOKENIZER_H__

#include <cctype>
#include <string>
#include <unordered_set>

namespace qli_expl_internal {
/**
 * Tokenizes a collection of strings and creates a string suitable 
 * for searching in windows explorer.
 */
class tokenizer {
public:

  tokenizer() = default;
  tokenizer(const tokenizer&) = delete;
  tokenizer& operator=(const tokenizer&) = delete;

  void add(const std::string& str) {
    std::string builder;

    for (char ch : str) {
      if (std::isblank(ch)) {
        if (!builder.empty()) {
          tokens.insert(builder);
          builder.clear();
        }
      }
      else {
        builder.push_back(ch);
      }
    }
  }

  std::string get() const {
    std::string tokens_out;
    for (const std::string& i : tokens) {
      tokens_out.append(i);
      tokens_out.push_back(';');
    }
    return tokens_out;
  }

private:
  std::unordered_set<std::string> tokens;
};

}

#endif  // __QLI_EXPL_TOKENIZER_H__