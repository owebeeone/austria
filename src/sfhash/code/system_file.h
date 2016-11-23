
#if !defined(__SFHASH_SYSTEM_FILE_H__)
#define __SFHASH_SYSTEM_FILE_H__

#include "collision_mem.h"
#include "dedupe_files.h"

#include <fstream>

namespace sfhash {

class BlockReaderStream : public BlockReader {
 public:
  BlockReaderStream(const std::string& filename) : in(filename, std::ifstream::binary) {}

  virtual const Block& read() override {
    auto reader = in.rdbuf();
    block.len = reader->sgetn(data, sizeof(data));
    return block;
  }

  virtual bool eof() override {
    return block.len == 0;
  }

  std::ifstream in;
  char data[1 << 14];
  sfhash::BlockReader::Block block{ 1, data };
};

class FileStream : public File {
public:
  FileStream(std::string filenameIn) : filename_(filenameIn) {}

  virtual const std::string& filename() override {
    return filename_;
  }

  virtual std::shared_ptr<BlockReader> open() {
    std::shared_ptr<BlockReaderStream> retval(new BlockReaderStream(filename()));
    lasterr = errno;
    if (retval->in.is_open()) {
      return retval;
    }
    return std::shared_ptr<BlockReader>();
  }

  virtual std::string errorStr() {
    return std::strerror(errno);
  }


  virtual void duplicatesFound(const std::set<std::string>& dupes) {
    // Nothing to do here.
  }

  int lasterr{ 0 };
  std::string filename_;
};

class FileUtilsStream : public FileUtils {
public:
  virtual bool areEqual(const std::string& file1, const std::string& file2) override {
    std::ifstream in1{file1, std::ifstream::binary};
    if (!in1.is_open()) {
      return false;
    }
    std::ifstream in2{file2, std::ifstream::binary};
    if (!in2.is_open()) {
      return false;
    }
    std::vector<char> buf1(1 << 14);
    std::vector<char> buf2(buf1.size());

    int size1;
    int size2;
    do {
      size1 = in1.rdbuf()->sgetn(&buf1[0], buf1.size());
      size2 = in2.rdbuf()->sgetn(&buf2[0], buf1.size());
      if (size1 != size2) {
        return false;
      }
      if (std::memcmp(&buf1[0], &buf2[0], size1) != 0) {
        return false;
      }
    } while (size1);

    // Should both be at end of file.
    return true;
  }
};

}

#endif  // __SFHASH_SYSTEM_FILE_H__