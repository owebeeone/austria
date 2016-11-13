
#if !defined(__QLI_QLI_FILE_COLLECTOR_H__)
#define __QLI_QLI_FILE_COLLECTOR_H__

#include "at_file.h"
#include "at_dir.h"

#include <memory>

namespace qli {

class FileCollector {
 public:
  ~FileCollector() {}

  virtual bool hasNext() = 0;

  virtual at::FilePath get() = 0;

  virtual void addFileSpec(const at::FilePath& i_dirpath) = 0;
};

std::shared_ptr<FileCollector> createFileCollector(const std::string& pattern);

}  // namespace qli
#endif  // __QLI_QLI_FILE_COLLECTOR_H__