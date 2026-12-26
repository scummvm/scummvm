#include <cxxtest/TestSuite.h>

#include "common/xpfloat.h"

class XPFloatTestSuite : public CxxTest::TestSuite {
public:
	void test_rounding() {
		const Common::XPFloat::Semantics sane = Common::XPFloat::kSemanticsSANE;
		// Rounded up, down, and up into the next exponent
		TS_ASSERT_EQUALS(Common::XPFloat(0x3ffb, 0xcccccccccccccccdULL).toDouble(sane), 0.1);
		TS_ASSERT_EQUALS(Common::XPFloat(0x3ffd, 0x999999999999999aULL).toDouble(sane), 0.3);
		TS_ASSERT_EQUALS(Common::XPFloat(0x3ffe, 0xffffffffffffffffULL).toDouble(sane), 1.0);
		TS_ASSERT_EQUALS(Common::XPFloat(0xbffb, 0xcccccccccccccccdULL).toDouble(sane), -0.1);
		// Ties go to even
		TS_ASSERT_EQUALS(Common::XPFloat(0x3fff, 0x8000000000000400ULL).toDouble(sane), 1.0);
		TS_ASSERT(Common::XPFloat(0x3fff, 0x8000000000000c00ULL).toDouble(sane) > 1.0000000000000002);
		// Exact values stay
		TS_ASSERT_EQUALS(Common::XPFloat(0x4000, 0xc000000000000000ULL).toDouble(sane), 3.0);
		TS_ASSERT_EQUALS(Common::XPFloat(0x0000, 0).toDouble(sane), 0.0);
	}
};
