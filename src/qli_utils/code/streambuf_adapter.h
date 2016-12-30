
#if !defined(__STRM_STREAMBUF_ADAPTER_H__)
#define __STRM_STREAMBUF_ADAPTER_H__

#include <algorithm>
#include <istream>
#include <streambuf>
#include <vector>

namespace strm {

// This adapter works for COM IStream types.
template <typename I, typename BSZ = unsigned long>
class com_istream_proxy {
public:

  explicit com_istream_proxy(I* com_istream)
    : com_istream(com_istream)
  {
    com_istream->AddRef();
  }

  ~com_istream_proxy() {
    com_istream->Release();
  }

  struct op_result {
    bool op_succeeded{ false };
    BSZ count{ 0 };
  };

  op_result read(void* buffer, BSZ read_size) {
    op_result result;
    auto hresult = com_istream->Read(buffer, read_size, &result.count);
    result.op_succeeded = hresult >= 0;
    return result;
  }

  I* const com_istream;
};


template <typename I, typename PXY, typename E, typename Traits=std::char_traits<E>>
class streambuf_readadapter : public std::basic_streambuf<E,  Traits> {
public:
  using base = std::basic_streambuf<E,  Traits>;
  using char_type = typename base::char_type;

  streambuf_readadapter(I* istream, std::size_t buff_sz, std::size_t put_back_sz_in)
    : stream_adapter_pxy(istream),
      put_back_sz(std::max(put_back_sz_in, std::size_t(1))),
      buffer(std::max(buff_sz, put_back_sz) + put_back_sz)
  {}

  std::streambuf::int_type underflow() override {
    if (gptr() < egptr()) // buffer not exhausted
      return traits_type::to_int_type(*gptr());

    char_type *base = &buffer.front();
    char_type *start = base;

    if (eback() == base) // True when this isn't the first fill.
    {
      // Make arrangements for putback characters
      std::memmove(base, egptr() - put_back_sz, put_back_sz);
      start += put_back_sz;
    }

    // Start is now the start of the buffer, proper.
    auto result = stream_adapter_pxy.read(start, buffer.size() - (start - base));
    if (!result.op_succeeded || result.count == 0) 
      return traits_type::eof();

    // Set buffer pointers
    setg(base, start, start + result.count);

    return traits_type::to_int_type(*gptr());
  }

private:
  PXY stream_adapter_pxy;
  const std::size_t put_back_sz;
  std::vector<char_type> buffer;
};


template <typename I, typename PXY, typename E, typename Traits=std::char_traits<E>>
class streambuf_readadapter_container {
public:
  streambuf_readadapter_container(I* istream, std::size_t buff_sz, std::size_t put_back_sz)
    : sb(istream, buff_sz, put_back_sz)
  {}

protected:
  streambuf_readadapter<I, PXY, E, Traits> sb;
};


template <typename I, typename PXY, typename E, typename Traits=std::char_traits<E>>
class istream_adapted : 
    private streambuf_readadapter_container<I, PXY, E, Traits>,
    public std::basic_istream<E, Traits> {
  using sb_base = streambuf_readadapter_container<I, PXY, E, Traits>;
  using base = std::basic_istream<E, Traits>;
public:
  explicit istream_adapted(
    I* istream, std::size_t buff_sz = 1 << 14, std::size_t put_back_sz = 1 << 4)
    : sb_base(istream, buff_sz, put_back_sz), base(&sb)
  {}
};

}

#endif  // __STRM_STREAMBUF_ADAPTER_H__