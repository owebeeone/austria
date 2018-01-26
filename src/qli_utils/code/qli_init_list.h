
#if !defined(__QLI_QLI_INIT_LIST_H__)
#define __QLI_QLI_INIT_LIST_H__

#include <initializer_list>
#include <vector>
#include <ostream>

namespace qli {

template <typename R, typename T>
std::vector<R> convert_initializer(std::initializer_list<T> in) {
  std::vector<R> builder;
  for (auto i = in.begin(); i != in.end(); ++i) {
    builder.push_back(R(*i));
  }
  return builder;
}

template <typename C>
std::ostream& container_out(std::ostream& out, const C& container, const std::string& sep = ", ") {
  bool printSep = false;
  for (auto i = container.cbegin(); i != container.cend(); ++i) {
    if (printSep) {
      out << sep;
    } else {
      printSep = true;
    }
    out << *i;
  }
  return out;
}

}  // namespace qli
#endif  // __QLI_QLI_INIT_LIST_H__