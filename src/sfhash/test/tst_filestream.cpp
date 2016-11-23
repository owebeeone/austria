#include "sfhash.h"

#include "system_file.h"

#include "at_unit_test.h"

#include <map>
#include <fstream>

#include <direct.h>
#include <cstdio>

AT_TestArea(FileStreamDedupe, "file stream dedupe");

namespace {

const std::map<std::string, std::string> filesToWrite {
  {"tst_filestream.a.jnk", "aaa"},
  {"tst_filestream.b.jnk", "aaa"},
  {"tst_filestream.c.jnk", "aaa"},
  {"tst_filestream.d.jnk", "aaa"},
  {"tst_filestream.e.jnk", "aae"},
  {"tst_filestream.f.jnk", "aae"},
  {"tst_filestream.g.jnk", "aaa"},
  {"tst_filestream.h.jnk", "aah"},
  {"tst_filestream.i.jnk", "aai"},
};

const char dirname[] = "test_files/";

class TestSystemFileProvider : public sfhash::FileProvider {
public:

  TestSystemFileProvider() {
    mkdir(dirname);
    for (auto entry : filesToWrite) {
      writeFile(dirname + entry.first, entry.second);
    }
  }

  ~TestSystemFileProvider() {
    for (auto entry : filesToWrite) {
      std::remove((dirname + entry.first).c_str());
    }
    rmdir(dirname);
  }

  void writeFile(const std::string& fn, const std::string& data) {
    std::ofstream out;
    out.open(fn.c_str(), std::ofstream::trunc | std::ofstream::binary);
    AT_TCAssert(out.is_open(), "Expected open ofstream.");
    out << data;
  }

  virtual bool hasNext() {
    return iter != end;
  }

  virtual std::shared_ptr<sfhash::File> next() override {
    return std::shared_ptr<sfhash::File>(new sfhash::FileStream(dirname + (iter++)->first));
  }

  std::map<std::string, std::string>::const_iterator iter{filesToWrite.cbegin()};
  std::map<std::string, std::string>::const_iterator end{filesToWrite.cend()};

};


AT_DefineTest(Basic, FileStreamDedupe, "Basic") {

  void Run()
  {
    std::shared_ptr<sfhash::CollisionDataMem> collisionData{ new sfhash::CollisionDataMem() };
    std::shared_ptr<TestSystemFileProvider> fileProvider{ new TestSystemFileProvider() };
    std::shared_ptr<sfhash::FileUtilsStream> fileUtils{ new sfhash::FileUtilsStream() };

    sfhash::Deduper deduper{ fileProvider, collisionData, fileUtils };

    deduper.run();

    AT_TCAssert(collisionData->collisionData->size() == 4, "Expected open ofstream.");
  }

};
AT_RegisterTest(Basic, FileStreamDedupe);

class TestCollisionDeduper : public sfhash::Deduper {
public:
  TestCollisionDeduper(
    const std::shared_ptr<sfhash::FileProvider>& fileProvider,
    const std::shared_ptr<sfhash::CollisionData>& collisionData,
    const std::shared_ptr<sfhash::FileUtils>& fileUtils)
    : sfhash::Deduper(fileProvider, collisionData, fileUtils)
  {}
  virtual sfhash::HashType hashFile(const std::shared_ptr<sfhash::BlockReader>& reader) {
    return 911;
  }
};

AT_DefineTest(Collisions, FileStreamDedupe, "Hash collision") {

  void Run()
  {
    std::shared_ptr<sfhash::CollisionDataMem> collisionData{ new sfhash::CollisionDataMem() };
    std::shared_ptr<TestSystemFileProvider> fileProvider{ new TestSystemFileProvider() };
    std::shared_ptr<sfhash::FileUtilsStream> fileUtils{ new sfhash::FileUtilsStream() };

    TestCollisionDeduper deduper{ fileProvider, collisionData, fileUtils };

    deduper.run();

    AT_TCAssert((*(collisionData->collisionData))[911].size() == 4, "Expected open ofstream.");
  }

};
AT_RegisterTest(Collisions, FileStreamDedupe);

}  // namespace anon
