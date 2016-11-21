
#if !defined(__SFHASH_FILE_SFHASH_H__)
#define __SFHASH_FILE_SFHASH_H__

#include "sfhash.h"

#include <memory>

namespace sfhash {


// Basic block read interface.  Allows for any file interface.
class BlockReader {
 public:
  // Describes a block of data. Ownershit of data pointer is not transferred.
  struct Block {
    int len;
    const char* data;  // Only valid for life of BlockReader and before next call to read().
  };
  
  // Read a block of data. The block size is determined.
  virtual const Block& read() = 0;

  // Returns true if at end of file.
  virtual bool eof() = 0;

  virtual ~BlockReader() {}
};

// Computes the sfhash of a file.
template <typename T>
T FileSfhash(const std::shared_ptr<BlockReader>& reader) {
  SFHash<T> hasher;
  while (!reader->eof()) {
    const BlockReader::Block& block = reader->read();
    if (block.len) {
      hasher.add(block.data, block.len);
    }
  }
  return hasher.get();
}

}  // namespace sfhash


#endif  // __SFHASH_FILE_SFHASH_H__