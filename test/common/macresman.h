#include <cxxtest/TestSuite.h>

#include "common/macresman.h"
#include "common/memstream.h"
#include "common/system.h"

class MacResManTestSuite : public CxxTest::TestSuite {
	typedef Common::MacResManager::NewResource NewResource;

	static NewResource makeResource(uint32 type, uint16 id, const char *name, const char *data, byte attributes = 0) {
		NewResource res;
		res.type = type;
		res.id = id;
		res.name = name;
		res.attributes = attributes;
		for (; *data; data++)
			res.data.push_back(*data);
		return res;
	}

public:
	void test_write_res_fork() {
		Common::Array<NewResource> resources;
		resources.push_back(makeResource(MKTAG('V', 'W', 'C', 'I'), 1025, "", "second"));
		resources.push_back(makeResource(MKTAG('s', 'n', 'd', ' '), 0xfffe, "Beep", "sound", 0x24));
		resources.push_back(makeResource(MKTAG('V', 'W', 'C', 'I'), 1024, "First", ""));

		Common::MemoryWriteStreamDynamic fork(DisposeAfterUse::YES), file(DisposeAfterUse::YES);
		TS_ASSERT(Common::MacResManager::writeResFork(fork, resources));

		Common::MemoryReadStream forkStream(fork.getData(), fork.size());
		TimeDate date = {};
		date.tm_mday = 1;
		date.tm_year = 90;
		Common::MacFinderInfo info;
		info.flags = 0x0104;
		Common::MacResManager::writeMacBinary(&file, nullptr, &forkStream, "Test", info, &date, &date);

		TS_ASSERT_EQUALS(file.size() % 128, 0);
		Common::MemoryReadStream header(file.getData(), file.size());
		Common::MacFinderInfo savedInfo;
		Common::MacFinderExtendedInfo extendedInfo;
		TS_ASSERT(Common::MacResManager::getFinderInfoFromMacBinary(&header, savedInfo, extendedInfo));
		TS_ASSERT_EQUALS(savedInfo.flags, 0x0104);

		Common::MacResManager manager;
		TS_ASSERT(manager.loadFromMacBinary(new Common::MemoryReadStream(file.getData(), file.size())));
		TS_ASSERT_EQUALS(manager.getResIDArray(MKTAG('s', 'n', 'd', ' ')).size(), 1u);
		const Common::MacResIDArray ids = manager.getResIDArray(MKTAG('V', 'W', 'C', 'I'));
		TS_ASSERT_EQUALS(ids.size(), 2u);
		TS_ASSERT_EQUALS(ids[0], 1025);
		TS_ASSERT_EQUALS(ids[1], 1024);
		TS_ASSERT_EQUALS(manager.getResName(MKTAG('V', 'W', 'C', 'I'), 1024), "First");
		TS_ASSERT_EQUALS(manager.getResName(MKTAG('s', 'n', 'd', ' '), 0xfffe), "Beep");
		TS_ASSERT_EQUALS(manager.getResAttributes(MKTAG('s', 'n', 'd', ' '), 0xfffe), 0x24);
		TS_ASSERT_EQUALS(manager.getResAttributes(MKTAG('V', 'W', 'C', 'I'), 1025), 0);

		Common::SeekableReadStream *data = manager.getResource(MKTAG('s', 'n', 'd', ' '), 0xfffe);
		TS_ASSERT(data);
		TS_ASSERT_EQUALS(data->readString(), "sound");
		delete data;
		TS_ASSERT_EQUALS(manager.getResLength(MKTAG('V', 'W', 'C', 'I'), 1024), 0u);
	}

	void test_write_res_fork_too_large() {
		Common::Array<NewResource> resources;
		resources.push_back(makeResource(MKTAG('B', 'I', 'T', 'D'), 1, "", ""));
		resources[0].data.resize(0x1000000);
		Common::MemoryWriteStreamDynamic fork(DisposeAfterUse::YES);
		TS_ASSERT(!Common::MacResManager::writeResFork(fork, resources));
	}
};
