
#include "sfhash.h"
#include "file_sfhash.h"
#include "dedupe_files.h"

#include <map>
#include <vector>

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


struct TestBlockReader : sfhash::BlockReader {

  TestBlockReader(const std::string& data, int blocksize)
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

    std::shared_ptr<TestBlockReader> file{ new TestBlockReader(data, bs) };
    return sfhash::FileSfhash<T>(file);
  }

};
AT_RegisterTest(FileSFHash, SFHash);


class TestFile : public sfhash::File {
public:
  TestFile(const std::string& filename, const std::string& data)
    : filename_(filename), data(data)
  {}

  virtual std::string filename() override {
    return filename_;
  }

  virtual std::shared_ptr<sfhash::BlockReader> open() override {
    return std::shared_ptr<sfhash::BlockReader>(new TestBlockReader(data, 10));
  }

  virtual std::string errorStr() override {
    return "";
  }

  virtual void duplicatesFound(std::list<std::string>& dupes) override {

  }

  std::string filename_;
  std::string data;
};

class TestFileProvider : public sfhash::FileProvider {
public:
  TestFileProvider(std::map <std::string, std::string>& files) 
    : files(files) {
  }

  TestFileProvider(const TestFileProvider&) = delete;
  TestFileProvider& operator=(const TestFileProvider&) = delete;

  virtual bool hasNext() override {
    return iter != files.end();
  }

  virtual std::shared_ptr<sfhash::File> next() override {
    std::map <std::string, std::string>::iterator tmp = iter++;
    return std::shared_ptr<sfhash::File>(new TestFile(tmp->first, tmp->second));
  }

  std::map <std::string, std::string> files;
  std::map <std::string, std::string>::iterator iter = files.begin();
};

class TestCollisionData : public sfhash::CollisionData {
public:
  virtual std::list<std::string> getListAt(sfhash::HashType hash, int index) override {
    auto iter = collisionData.find(hash);
    if (iter == collisionData.end()) {
      return std::list<std::string>();
    }

    std::vector<std::list<std::string>>& vec = iter->second;

    if (vec.size() > index) {
      return vec[index];
    }
    return std::list<std::string>();
  }

  virtual void addFileAt(const std::shared_ptr<sfhash::File>& file, sfhash::HashType hash, int index) {
    std::vector<std::list<std::string>>& vec = collisionData[hash];

    if (vec.size() <= index) {
      vec.resize(index + 1);
    }
    std::list<std::string>& collisions = vec[index];
    collisions.push_back(file->filename());
  }

  virtual void alreadySameFileAt(const std::shared_ptr<sfhash::File>& file, sfhash::HashType hash, int index) {
    // Nothing to do here.
  }

  virtual void error(const std::shared_ptr<sfhash::File>& file) override {
    // Nothing to do here.
  }

  std::map<sfhash::HashType, std::vector<std::list<std::string>>> collisionData;
};

class TestFileUtils : public sfhash::FileUtils {
public:
  TestFileUtils(std::map <std::string, std::string>& files)
    : files(files)
  {}

  // Compares for same contents of two files.
  virtual bool areEqual(const std::string& file1, const std::string& file2) override {
    auto iter1 = files.find(file1);
    auto iter2 = files.find(file2);

    if (iter1 == files.end()) {
      return false;
    }
    if (iter2 == files.end()) {
      return false;
    }

    return iter1->second == iter2->second;
  }

  std::map <std::string, std::string>& files;
};

std::map <std::string, std::string> files = {
  { "file1", "content AA" },
  { "file2", "content AB" },
  { "file3", "content AC" },
  { "file4", "content AA" },
  { "file5", "content AB" },
};

AT_DefineTest(Dedupe, SFHash, "dedupe") {
  void Run()
  {
    std::shared_ptr<TestCollisionData> collisionData{ new TestCollisionData() };
    std::shared_ptr<TestFileProvider> fileProvider{ new TestFileProvider(files) };
    std::shared_ptr<TestFileUtils> fileUtils{ new TestFileUtils(files) };

    sfhash::Deduper deduper{ fileProvider, collisionData, fileUtils };

    deduper.run();

    auto colls = collisionData->getListAt(sfhash::SFHash<sfhash::HashType>(files["file1"]).get(), 0);
    AT_Assert(colls.size() == 2, "Expected file1 and file4 in list");

    colls = collisionData->getListAt(sfhash::SFHash<sfhash::HashType>(files["file2"]).get(), 0);
    AT_Assert(colls.size() == 2, "Expected file2 and file5 in list");

    colls = collisionData->getListAt(sfhash::SFHash<sfhash::HashType>(files["file3"]).get(), 0);
    AT_Assert(colls.size() == 1, "Expected only file3 in list");
  }
};
AT_RegisterTest(Dedupe, SFHash);