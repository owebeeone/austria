#include "sfhash.h"

#include "system_file.h"


#include "at_unit_test.h"

AT_TestArea(FileStreamDedupe, "file stream dedupe");

class TestSystemFileProvider : public sfhash::FileProvider {
public:
  virtual bool hasNext() {
    return false;
  }

  virtual std::shared_ptr<sfhash::File> next() override {
    return std::shared_ptr<sfhash::File>();
  }
};


AT_DefineTest(Basic, FileStreamDedupe, "Basic") {

  void Run()
  {
    std::shared_ptr<sfhash::CollisionDataMem> collisionData{ new sfhash::CollisionDataMem() };
    std::shared_ptr<TestSystemFileProvider> fileProvider{ new TestSystemFileProvider() };
    std::shared_ptr<sfhash::FileUtilsStream> fileUtils{ new sfhash::FileUtilsStream() };

    sfhash::Deduper deduper{ fileProvider, collisionData, fileUtils };

    deduper.run();
  }

};
AT_RegisterTest(Basic, FileStreamDedupe);
