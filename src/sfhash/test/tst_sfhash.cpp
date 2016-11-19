
#include "sfhash.h"
#include "file_sfhash.h"


#include "at_unit_test.h"

AT_TestArea(SFHash, "sfhash");


AT_DefineTest(BasicSFHash, SFHash, "Basic sfhash") {

  void Run()
  {
    doTest<uint32_t>();
    doTest<uint64_t>();
  }

  template <typename T>
  void doTest() {
    auto hash = sfhash::SFHash<T>("AAABBBCCCDDDX").get();

    AT_TCAssert(sfhash::SFHash<T>("A").add("AABBBCCCDDDX").get() == hash, "Hashes should equal");
    AT_TCAssert(sfhash::SFHash<T>("AA").add("ABBBCCCDDDX").get() == hash, "Hashes should equal");
    AT_TCAssert(sfhash::SFHash<T>("AAA").add("BBBCCCDDDX").get() == hash, "Hashes should equal");
    AT_TCAssert(sfhash::SFHash<T>("AAAB").add("BBCCCDDDX").get() == hash, "Hashes should equal");
    AT_TCAssert(sfhash::SFHash<T>("AAABB").add("BCCCDDDX").get() == hash, "Hashes should equal");
    AT_TCAssert(sfhash::SFHash<T>("AAABBB").add("CCCDDDX").get() == hash, "Hashes should equal");
    AT_TCAssert(sfhash::SFHash<T>("AAABBBC").add("CCDDDX").get() == hash, "Hashes should equal");
    AT_TCAssert(sfhash::SFHash<T>("AAABBBCC").add("CDDDX").get() == hash, "Hashes should equal");
    AT_TCAssert(sfhash::SFHash<T>("AAABBBCCC").add("DDDX").get() == hash, "Hashes should equal");
    AT_TCAssert(sfhash::SFHash<T>("AAABBBCCCD").add("DDX").get() == hash, "Hashes should equal");
    AT_TCAssert(sfhash::SFHash<T>("AAABBBCCCDD").add("DX").get() == hash, "Hashes should equal");
    AT_TCAssert(sfhash::SFHash<T>("AAABBBCCCDDD").add("X").get() == hash, "Hashes should equal");

    sfhash::SFHash<T> a("AAA");

    AT_TCAssert(a.get() == sfhash::SFHash<T>("AAA").get(), "Hashes should equal");
    AT_TCAssert(a.add("same!").get() == sfhash::SFHash<T>("same!").get(), "Hashes should equal");
  }

};
AT_RegisterTest(BasicSFHash, SFHash);


struct TestFile : sfhash::BlockReader {

  TestFile(const std::string& data, int blocksize)
    : data(data), blocksize(blocksize) {
  }

  virtual const Block& read() override {
    block.data = data.data() + nread;
    if (data.size() > nread + blocksize) {
      block.len = blocksize;
      nread += blocksize;
    } else {
      block.len = data.size() - nread;
      nread = data.size();
    }
    return block;
  }

  virtual bool eof() override {
    return nread >= data.size();
  }

  std::string data;
  int blocksize;
  int nread{ 0 };
  sfhash::BlockReader::Block block;
};


AT_DefineTest(FileSFHash, SFHash, "file sfhash") {

  void Run()
  {
    doTest<uint32_t>();
    doTest<uint64_t>();
  }

  template <typename T>
  void doTest() {
    const std::string data = "This is file content";
    auto hash = sfhash::SFHash<T>(data).get();

    AT_TCAssert(hashByFile<T>(data, 1) == hash, "Hashes should equal");
    AT_TCAssert(hashByFile<T>(data, 2) == hash, "Hashes should equal");
    AT_TCAssert(hashByFile<T>(data, 3) == hash, "Hashes should equal");
    AT_TCAssert(hashByFile<T>(data, 4) == hash, "Hashes should equal");
    AT_TCAssert(hashByFile<T>(data, 5) == hash, "Hashes should equal");
    AT_TCAssert(hashByFile<T>(data, 5000) == hash, "Hashes should equal");
  }

  template <typename T>
  T hashByFile(const std::string& data, int bs) {

    TestFile file(data, bs);
    return sfhash::FileSfhash<T>(&file);
  }

};
AT_RegisterTest(FileSFHash, SFHash);