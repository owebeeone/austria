
#include "sfhash.h"


#include "at_unit_test.h"

AT_TestArea(ATGrayCode, "sfhash");


AT_DefineTest(ATGrayCode, ATGrayCode, "Basic sfhash") {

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
AT_RegisterTest(ATGrayCode, ATGrayCode);