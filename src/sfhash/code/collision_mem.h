
#if !defined(__SFHASH_COLLISION_MEM_H__)
#define __SFHASH_COLLISION_MEM_H__

#include "dedupe_files.h"

#include <map>
#include <list>
#include <set>
#include <vector>

namespace sfhash {

// Memory based collision data impl.
class CollisionDataMem : public CollisionData {
public:

  virtual std::list<std::string> getListAt(sfhash::HashType hash, int index) override {
    auto iter = collisionData.find(hash);
    if (iter == collisionData.end()) {
      return std::list<std::string>();
    }

    std::vector<std::set<std::string>>& vec = iter->second;

    if (vec.size() > index) {
      std::set<std::string>& names = vec[index];
      return std::list<std::string>(names.begin(), names.end());
    }
    return std::list<std::string>();
  }

  virtual void addFileAt(const std::shared_ptr<sfhash::File>& file, sfhash::HashType hash, int index) {
    std::vector<std::set<std::string>>& vec = collisionData[hash];

    if (vec.size() <= index) {
      vec.resize(index + 1);
    }
    std::set<std::string>& collisions = vec[index];
    collisions.insert(file->filename());
  }

  virtual void alreadySameFileAt(const std::shared_ptr<sfhash::File>& file, sfhash::HashType hash, int index) {
    // Nothing to do here.
  }

  virtual void error(const std::shared_ptr<sfhash::File>& file) override {
    // Nothing to do here.
  }

  std::map<sfhash::HashType, std::vector<std::set<std::string>>> collisionData;
};

}  // namepsace sfhash

#endif  // __SFHASH_COLLISION_MEM_H__