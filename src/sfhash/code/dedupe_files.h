
#if !defined(__SFHASH_DEDUPE_H__)
#define __SFHASH_DEDUPE_H__

#include "file_sfhash.h"

#include <set>
#include <memory>
#include <string>

namespace sfhash {
// The file hash value type.
typedef unsigned long long HashType;

// The interface to files.
class File {
public:

  // Provides the file name.
  virtual const std::string& filename() = 0;

  // Provides a block reader.
  virtual std::shared_ptr<BlockReader> open() = 0;

  // Error message for open fails.
  virtual std::string errorStr() = 0;

  // Feedback for files when duplicates are found. The file names
  // of all duplicates are provided.
  virtual void duplicatesFound(const std::set<std::string>& dupes) = 0;

  virtual ~File() {}
};

// Provides a list of files.
class FileProvider {
public:
  virtual bool hasNext() = 0;
  virtual std::shared_ptr<File> next() = 0;

  virtual ~FileProvider() {}
};

// Interface to find all lists of equivalent files.
class CollisionDataIter {
public:
  virtual bool hasNext() = 0;

  virtual const std::set<std::string>& next() = 0;

  virtual ~CollisionDataIter() {}
};

// Interface for managing collision data.
class CollisionData {
public:

  // Get the collission list for a given hash. There may be multiple collisions
  // hence we need a different list of files for all of them.
  virtual std::set<std::string> getListAt(HashType hash, int index) = 0;

  virtual void addFileAt(const std::shared_ptr<File>& file, HashType hash, int index) = 0;

  virtual void alreadySameFileAt(const std::shared_ptr<File>& file, HashType hash, int index) = 0;

  // Indicate there was an error with the given file.
  virtual void error(const std::shared_ptr<File>& file) = 0;

  // Returns a new iterator pointing to the beginning.
  virtual std::shared_ptr<CollisionDataIter> iter() = 0;

  virtual ~CollisionData() {}
};

// Provides utils for managing files.
class FileUtils {
public:
  // Compares for same contents of two files.
  virtual bool areEqual(const std::string& file1, const std::string& file2) = 0;

  // Get the collission list for this hash. There may be multiple collisions
  // hence we need to scan all of them.

  virtual ~FileUtils() {}
};

class Deduper {
public:
  Deduper(
    const std::shared_ptr<FileProvider>& fileProvider,
    const std::shared_ptr<CollisionData>& collisionData,
    const std::shared_ptr<FileUtils>& fileUtils)
    : fileProvider(fileProvider), collisionData(collisionData), fileUtils(fileUtils)
  {}

  inline void run() {
    while (fileProvider->hasNext()) {
      dedupeCheck(fileProvider->next());
    }
  }

  // Allow overriding in tests for testing has hcollisions.
  virtual HashType hashFile(const std::shared_ptr<BlockReader>& reader) {
    return FileSfhash<HashType>(reader);
  }

  void dedupeCheck(const std::shared_ptr<File>& file) {
    std::shared_ptr<BlockReader> reader = file->open();
    if (!reader) {
      collisionData->error(file);
      return;
    }
    HashType hash = hashFile(reader);
    reader.reset();  // Closes reader.

    // First check if the full filename is already in the list. (same physical
    // file). In this case we're already done so exit quickly.
    for (int i = 0; true; ++i) {
      std::set<std::string> collisions = collisionData->getListAt(hash, i);
      if (collisions.empty()) {
        break;
      } else {
        // We have a collision, verify file equality.

        if (collisions.find(file->filename()) != std::end(collisions)) {
          // File is already in the list.
          collisionData->alreadySameFileAt(file, hash, i);
          return;
        }
      }
    }

    for (int i = 0; true; ++i) {
      std::set<std::string> collisions = collisionData->getListAt(hash, i);
      if (collisions.empty()) {
        // No collision here. We're done.
        collisionData->addFileAt(file, hash, i);
        break;
      } else {
        // We have a collision, verify file equality.

        if (collisions.find(file->filename()) != std::end(collisions)) {
          // File is already in the list.
          collisionData->alreadySameFileAt(file, hash, i);

          break;
        } else if (fileUtils->areEqual(file->filename(), *(collisions.begin()))) {
          // OK - we have collision. Files are same but different names.
          collisionData->addFileAt(file, hash, i);
          break;
        }
      }
    }
  }

  const std::shared_ptr<FileProvider> fileProvider;
  const std::shared_ptr<CollisionData> collisionData;
  const std::shared_ptr<FileUtils> fileUtils;
};

}  // namespace sfhash

#endif  // __SFHASH_DEDUPE_H__