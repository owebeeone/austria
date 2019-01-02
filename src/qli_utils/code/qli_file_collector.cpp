
#include "qli_file_collector.h"

#include "at_assert.h"
#include "at_file.h"
#include "at_dir.h"
#include <list>

namespace qli {

namespace {
  class FileCollectorImpl : public FileCollector {
   public:
    FileCollectorImpl(const std::vector<std::string>& patterns) : patterns(patterns) {}

    void fetchNextEntry(bool first) {
      if (has_next) return;

      if (dir_iter) {
        while (first ? dir_iter->First() : dir_iter->Next()) {
          first = false;
          const at::DirEntry& entry = dir_iter->GetEntry();
          const at::FilePath& name = entry.m_entry_name;
          
          if (name.str() == "." || name.str() == "..") {
            continue;
          }

          const at::FilePath full_path(dir_iter->DirName() / name);
          if (!at::Directory::Exists(full_path)) {
            if (matchAny(name)) {
              current = full_path;
              has_next = true;
              return;
            }
          }
          else {
            dirs.push_front(full_path);
          }
        }
      }

      dir_iter = nullptr;
      curdir.clear();
    }

    bool matchAny(const at::FilePath& name) {
      for (auto i = patterns.cbegin(); i != patterns.cend(); ++i) {
        if (name.Match(*i)) {
          return true;
        }
      }
      return false;
    }

    // Check for the next file.
    void checkForNext() {
      if (has_next) return;

      fetchNextEntry(false);
      if (has_next) return;

      do {
        while (!dirs.empty()) {
          at::Directory front = dirs.front();
          curdir.splice(curdir.begin(), dirs, dirs.begin());

          dir_iter = front.ListEntries();

          fetchNextEntry(true);
          if (has_next) return;
        }

        if (!supplied.empty()) {
          at::Directory dir{ supplied.front() };
          supplied.pop_front();

          if (!dir.IsDirectory()) {
            current = dir.GetFilePath();
            has_next = true;
            return;
          }

          if (is_recursive) {
            dirs.push_back(dir);
          }
        }
      } while (!dirs.empty());
    }

    virtual bool hasNext() {
      checkForNext();
      return has_next;
    }

    virtual at::FilePath get() override {
      if (!hasNext()) {
        AT_Abort();
      }
      has_next = false;
      return current;
    }

    virtual void addFileSpec(const at::FilePath& path) override {
      supplied.push_back(path);
    }

    virtual void setRecursive(bool is_recursive) override {
      this->is_recursive = is_recursive;
    }

    at::Ptr<at::DirIterator *> dir_iter;

    bool is_recursive{ true };
    bool has_next{ false };
    at::FilePath current;
    std::list<at::Directory> curdir;
    std::list<at::Directory> dirs;
    std::list<at::FilePath> supplied;
    const std::vector<std::string> patterns;
  };
}

std::shared_ptr<FileCollector> createFileCollector(
  std::initializer_list<std::string> patterns) {
  return std::shared_ptr<FileCollector>(
    new FileCollectorImpl(std::vector<std::string>(patterns)));
}

std::shared_ptr<FileCollector> createFileCollector(
  const std::vector<std::string>& patterns) {
  return std::shared_ptr<FileCollector>(new FileCollectorImpl(patterns));
}


}  // namespace qli
