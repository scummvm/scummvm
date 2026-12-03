#include <cxxtest/TestSuite.h>

#include "common/array.h"
#include "common/stablemap.h"
#include "common/str.h"

class StableMapTestSuite : public CxxTest::TestSuite
{
	public:
	void test_move_construct() {
		Common::StableMap<Common::String, int> *source = new Common::StableMap<Common::String, int>();
		(*source)["a"] = 1;
		(*source)["b"] = 2;

		Common::StableMap<Common::String, int> moved(Common::move(*source));
		TS_ASSERT(source->empty());
		delete source;

		TS_ASSERT_EQUALS(moved.size(), 2u);
		TS_ASSERT_EQUALS(moved["a"], 1);
		TS_ASSERT_EQUALS(moved["b"], 2);
	}

	void test_array_growth() {
		// Growing an array moves its elements to new storage and destroys the old ones.
		Common::Array<Common::StableMap<int, int> > maps;
		for (int i = 0; i < 64; ++i) {
			Common::StableMap<int, int> map;
			map[i] = i * 2;
			maps.push_back(map);
		}

		for (int i = 0; i < 64; ++i) {
			TS_ASSERT_EQUALS(maps[i].size(), 1u);
			TS_ASSERT_EQUALS(maps[i][i], i * 2);
		}
	}
};
