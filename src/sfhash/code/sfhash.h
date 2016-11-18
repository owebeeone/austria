
/*
 * A variant of superfasthash.
 * 
 * Licenced under LGPL.
 */


#if !defined(__SFHASH_SFHASH_H__)
#define __SFHASH_SFHASH_H__

#include <string>
#include <cstdint> /* Replace with <stdint.h> if appropriate */

namespace sfhash {

template <typename HashT = uint32_t>
class SFHash {

 public:
  SFHash() = default;

  explicit SFHash(const std::string& data) {
    add(data);
  }

  SFHash(const char * data, int len) {
    add(data, len);
  }

  SFHash& add(const std::string& data) {
    return add(data.data(), data.size());
  }

  SFHash& add(const char * data, int len) {
    if (len <= 0 || data == nullptr) {
      return *this;
    }

    switch (rem_data_size) {
      case 3:
        rem_data[3] = data[0];
        --len;
        ++data;
        rem_data_size = 0;
        hash_value = kernel(rem_data, hash_value);
        break;
      case 2:
        if (len >= 2) {
          rem_data[2] = data[0];
          rem_data[3] = data[1];
          data += 2;
          len -= 2;
        } else {
          // Only one byte given.
          rem_data_size = 3;
          rem_data[2] = data[0];
          return *this;
        }
        rem_data_size = 0;
        hash_value = kernel(rem_data, hash_value);
        break;
      case 1:
        if (len >= 3) {
          rem_data[1] = data[0];
          rem_data[2] = data[1];
          rem_data[3] = data[2];
          data += 3;
          len -= 3;
        } else {
          // Only one or two bytes given.
          rem_data_size += len;
          rem_data[1] = data[0];
          if (len >= 2) {
            rem_data[2] = data[1];
          }
          if (len == 3) {
            rem_data[2] = data[2];
          }
          return *this;
        }
        rem_data_size = 0;
        hash_value = kernel(rem_data, hash_value);
        break;
      case -1:
        rem_data_size = 0;
        hash_value = 0;
        break;
    }

    rem_data_size = len & (KERNEL_SIZE - 1);
    len >>= KERNEL_BITS;

    for (; len > 0; len--) {
      hash_value = kernel(data, hash_value);
      data += KERNEL_SIZE;
    }

    // Save the last bytes in rem_data.
    switch (rem_data_size) {
    case 3: 
      rem_data[2] = data[2];
      // Fall through.
    case 2:
      rem_data[1] = data[1];
      // Fall through.
    case 1:
      rem_data[0] = data[0];
    }

    return *this;
  }

  // Once get() is called, add() will initiate a new string hash.
  HashT get() {

    // Handle the final partial chunk.
    switch (rem_data_size) {
      case 3: {
        hash_value += get_uint32 (rem_data);
        hash_value ^= hash_value << 16;
        hash_value ^= ((signed char)rem_data[sizeof (uint16_t)]) << 18;
        hash_value += hash_value >> 11;
        break;
      }
      case 2: {
        hash_value += get_uint32 (rem_data);
        hash_value ^= hash_value << 11;
        hash_value += hash_value >> 17;
        break;
      }
      case 1: {
        hash_value += (signed char)*rem_data;
        hash_value ^= hash_value << 10;
        hash_value += hash_value >> 1;
        break;
      }
      case -1: {
        return hash_value;
      }
    }

    // Force "avalanching" of final bits.
    hash_value ^= hash_value << 3;
    hash_value += hash_value >> 5;
    hash_value ^= hash_value << 4;
    hash_value += hash_value >> 17;
    hash_value ^= hash_value << 25;
    hash_value += hash_value >> 6;

    rem_data_size = -1;  // Indicates hash is complete.
    return hash_value;
  }

 private:

  enum {
    KERNEL_BITS = 2,
    KERNEL_SIZE = 1 << KERNEL_BITS
  };

  // This should optimize to a constant.
  static inline bool IsBigEndian()
  {
    union { int m_ival; char m_cval; } l_uval;
    l_uval.m_ival = 1;
    return 0 == l_uval.m_cval;
  }

  inline uint32_t get_uint32(const char * data) {
    return 
      (((uint32_t)(((const uint8_t *)(data))[IsBigEndian() ? 0 : 1])) << 8)
      + (uint32_t)(((const uint8_t *)(data))[IsBigEndian() ? 1 : 0]);
  }

  HashT kernel(const char * data, register HashT hash_value) {
    hash_value += get_uint32 (data);
    HashT tmp = (get_uint32(data + 2) << 11) ^ hash_value;
    hash_value = (hash_value << 16) ^ tmp;
    hash_value += hash_value >> 11;
    return hash_value;
  }

  HashT hash_value{ 0 };
  int rem_data_size{ 0 };
  char rem_data[KERNEL_SIZE];
};

}

#endif  // __SFHASH_SFHASH_H__