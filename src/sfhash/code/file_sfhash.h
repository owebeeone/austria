
#if !defined(__SFHASH_FILE_SFHASH_H__)
#define __SFHASH_FILE_SFHASH_H__

#include "sfhash.h"

namespace sfhash {
// Basic block read interface.  Allows for many different 
class BlockReader {
 public:
  // Describes a block of data. Ownershit of data pointer is not transferred.
  struct Block {
    int len;
    const char* data;
  };
  
  // Read a block of data. The block size is determined.
  virtual const Block& read() = 0;

  // Returns true if at end of file.
  virtual bool eof() = 0;
};

// Computes the sfhash of a file.
template <typename T>
inline T FileSfhash(BlockReader* reader) {
  SFHash<T> hasher;
  while (!reader->eof()) {
    const BlockReader::Block& block = reader->read();
    if (block.len) {
      hasher.add(block.data, block.len);
    }
  }
  return hasher.get();
}

}


#endif  // __SFHASH_FILE_SFHASH_H__