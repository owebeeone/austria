#if !defined(__WIN_UTILS_CLEANUP_UTILS_H__)
#define __WIN_UTILS_CLEANUP_UTILS_H__

/**
* Utils for cleaning up windows objects.
*/
namespace win_utils {

/**
 * Closer of handles.
 */
template<typename T, typename TT=handle_closer_traits<T>>
class handle_closer {
public:
  using type = T;
  using traits = TT;

  handle_closer(type value)
    : value(value) {}

  ~handle_closer()
  {
    traits::close(value);
  }

  handle_closer operator=(const type& value) {
    type old_value{ this->value };
    this->value = value;
    traits::close(old_value);
  }

  /**
   * Releases the contained from this handle_closer.
   */
  type release() {
    type old_value{ this->value };
    this->value = type();
    return old_value;
  }

  bool operator !() const {
    return !traits::to_bool(value);
  }

  operator bool() const {
    return traits::to_bool(value);
  }

  operator type() const {
    return value;
  }

  type get() const {
    return value;
  }

private:
  type value{};
};

// Only spcializations of the traits class are used.
template <typename T>
class handle_closer_traits;

// Arbitrarily, pointer types are GDI handles by default.
template <typename GDI_HANDLE>
class handle_closer_traits<GDI_HANDLE*> {
public:
  using type = GDI_HANDLE*;

  static bool to_bool(const type& value) {
    return value;
  }

  static void close(type& value) {
    if (value) {
      DeleteObject(value);
    }
  }
};

}  // namespace win_utils

#endif  // __WIN_UTILS_CLEANUP_UTILS_H__