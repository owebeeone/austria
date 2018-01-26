
#if !defined(__QLI_QLI_FILE_COLLECTOR_H__)
#define __QLI_QLI_FILE_COLLECTOR_H__

#include "at_file.h"

#include <memory>

namespace qli {

// Returns a list of files, either files (not directly) explicitly
// added or those files matching pattern st or below the directories
// given.
class FileCollector {
 public:
  ~FileCollector() {}

  // Returns true if there is a file available to return.
  virtual bool hasNext() = 0;

  // Returns the next file. hasNext() must be called before get() is called.
  virtual at::FilePath get() = 0;

  virtual void addFileSpec(const at::FilePath& i_dir_or_file_path) = 0;

  virtual void setRecursive(bool is_recursive) = 0;
};

// Creates a FileCollector that filters file with the given patterns.
std::shared_ptr<FileCollector> createFileCollector(
  std::initializer_list<std::string> patterns);

std::shared_ptr<FileCollector> createFileCollector(
  const std::vector<std::string>& patterns);

}  // namespace qli
#endif  // __QLI_QLI_FILE_COLLECTOR_H__