
#if !defined(__SFHASH_COLLISION_MEM_H__)
#define __SFHASH_COLLISION_MEM_H__

#include "dedupe_files.h"

#include "at_assert.h"
#include <map>
#include <list>
#include <set>
#include <vector>

namespace sfhash {

typedef std::map<sfhash::HashType, std::vector<std::set<std::string>>> CollisionContainerType;

class CollisionDataIterMem : public CollisionDataIter {
public:
  CollisionDataIterMem(const std::shared_ptr<CollisionContainerType>& data)
    : collisionData(data) {
  }

  virtual bool hasNext() override {
    while (iter != end) {
      if (index >= iter->second.size()) {
        index = 0;
        ++iter;
      } else {
        return true;
      }
    }
    return false;
  }

  virtual const std::set<std::string>& next() override {
    AT_Assert(hasNext());
    return iter->second[index++];
  }

  std::shared_ptr<CollisionContainerType> collisionData{new CollisionContainerType()};
  CollisionContainerType::const_iterator iter{collisionData->cbegin()};
  const CollisionContainerType::const_iterator end{collisionData->cend()};
  int index = 0;
};

// Memory based collision data impl.
class CollisionDataMem : public CollisionData {
public:

  virtual std::set<std::string> getListAt(sfhash::HashType hash, int index) override {
    auto iter = collisionData->find(hash);
    if (iter == collisionData->end()) {
      return std::set<std::string>();
    }

    std::vector<std::set<std::string>>& vec = iter->second;

    if (vec.size() > index) {
      std::set<std::string>& names = vec[index];
      return std::set<std::string>(names.begin(), names.end());
    }
    return std::set<std::string>();
  }

  virtual void addFileAt(const std::shared_ptr<sfhash::File>& file, sfhash::HashType hash, int index) {
    std::vector<std::set<std::string>>& vec = (*collisionData)[hash];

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

  virtual std::shared_ptr<CollisionDataIter> iter() {
    return std::shared_ptr<CollisionDataIter>(new CollisionDataIterMem(collisionData));
  }

  std::shared_ptr<CollisionContainerType> collisionData{new CollisionContainerType()};
};

}  // namepsace sfhash

#endif  // __SFHASH_COLLISION_MEM_H__