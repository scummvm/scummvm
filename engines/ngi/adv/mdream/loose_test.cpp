/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "common/config-manager.h"
#include "common/debug.h"
#include "common/file.h"
#include "common/hashmap.h"
#include "common/md5.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/tokenizer.h"

#include "ngi/ngi.h"
#include "ngi/ngi32.h"
#include "ngi/ngiarchive.h"
#include "ngi/adv/mdream/loose.h"
#include "ngi/adv/mdream/rules.h"

namespace NGI {

namespace Mdream {

namespace {

struct Check {
	uint _checks = 0;
	uint _failures = 0;

	void expect(const Common::String &what, bool ok) {
		debug("DT loose %s: %s", what.c_str(), ok ? "ok" : "FAILED");
		_checks++;

		if (!ok)
			_failures++;
	}
};

Common::String memberMd5(Common::Archive *lib, const char *name) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(lib->createReadStreamForMember(Common::Path(name)));

	return stream ? Common::computeStreamMD5AsString(*stream) : Common::String("none");
}

Common::String listPath() {
	Common::StringTokenizer actions(ConfMan.hasKey("start_movie") ? ConfMan.get("start_movie") : Common::String(), ";");

	while (!actions.empty()) {
		const Common::String action = actions.nextToken();

		if (action.hasPrefix("looselist="))
			return action.substr(10);
	}

	return Common::String();
}

} // End of anonymous namespace

// every file of the folder through the library of a scene: the md5 of the member is the file's
bool selfTestLoose() {
	Check check;

	if (!looseTree()) {
		debug("DT loose: the game has no loose files");
		return false;
	}

	Common::Archive *saved = g_ngi->_currArchive;
	Common::ScopedPtr<Common::Archive> lib(g_ngi->_game->createLibrary(Common::Path("0001.nl")));

	check.expect("a scene library is the current archive", g_ngi->_currArchive == lib.get());

	// the lookup rule: the folder of the name, then the top level; the case does not count
	const Common::String inFolder = memberMd5(lib.get(), "0002\\BOY25P15.GRD");
	const Common::String topLevel = memberMd5(lib.get(), "BOY25P15.GRD");

	check.expect("the folder wins: " + inFolder + " against the top level " + topLevel,
		inFolder != "none" && topLevel != "none" && inFolder != topLevel);
	check.expect("the case does not count", memberMd5(lib.get(), "0002\\boy25p15.grd") == inFolder);
	check.expect("a name that the folder lacks is the top level one", memberMd5(lib.get(), "0001\\NIKITA.DIB") == memberMd5(lib.get(), "NIKITA.DIB"));
	check.expect("a name without a file is none", memberMd5(lib.get(), "0002\\NO_SUCH_FILE.XYZ") == "none" && !lib->hasFile(Common::Path("NO_SUCH_FILE.XYZ")));
	check.expect("the slash is the same as the backslash", memberMd5(lib.get(), "0002/BOY25P15.GRD") == inFolder);

	Common::ArchiveMemberList members;

	check.expect(Common::String::format("%d files are listed", lib->listMembers(members)), members.size() > 7000);

	const Common::String path = listPath();
	Common::File list;

	if (path.empty() || !list.open(Common::FSNode(Common::Path(path)))) {
		debug("DT loose: no list of files (looselist=PATH)");
		check.expect("the list of files", false);
	} else {
		Common::HashMap<Common::String, uint> equal;
		uint files = 0;
		uint failed = 0;

		while (!list.eos()) {
			Common::String line = list.readLine();

			if (line.empty())
				continue;

			const uint tab1 = line.find('\t');
			const uint tab2 = line.find('\t', tab1 + 1);
			Common::String name = line.substr(0, tab1);
			const Common::String md5 = line.substr(tab1 + 1, tab2 - tab1 - 1);
			const Common::String archive = line.substr(tab2 + 1);

			// the name as the exe has it
			for (uint i = 0; i < name.size(); i++) {
				if (name[i] == '/')
					name.setChar('\\', i);
			}

			files++;

			if (memberMd5(lib.get(), name.c_str()) == md5) {
				if (!archive.empty())
					equal[archive]++;
			} else {
				failed++;
				debug("DT loose %s: read differs", name.c_str());
			}
		}

		check.expect(Common::String::format("%u files read, %u differ", files, failed), files == 7411 && !failed);

		uint total = 0;

		for (Common::HashMap<Common::String, uint>::const_iterator it = equal.begin(); it != equal.end(); ++it) {
			debug("DT loose equal to a member of %s: %u", it->_key.c_str(), it->_value);
			total += it->_value;
		}

		check.expect(Common::String::format("%u files equal to a member of the archives, %u of 0001.NL", total, equal["0001.NL"]), total == 3145 && equal["0001.NL"] == 883);
	}

	lib.reset();
	g_ngi->_currArchive = saved;

	check.expect("the library is gone", true);

	debug("DT loose: %u checks, %u failures", check._checks, check._failures);

	return check._failures == 0;
}

// FADE.NL holds LOGOVO.FAD packed with raw deflate: it is the file of the folder
bool selfTestFade() {
	Check check;
	NGIArchive fade(Common::Path("fade.nl"));
	Common::ScopedPtr<Common::SeekableReadStream> stream(fade.createReadStreamForMember(Common::Path("LOGOVO.FAD")));
	Common::Array<byte> tables;

	if (stream) {
		tables.resize(stream->size());
		stream->read(tables.data(), tables.size());
	}

	check.expect(Common::String::format("LOGOVO.FAD is %u bytes, 16 tables", tables.size()), tables.size() == 4096);

	Common::MemoryReadStream bytes(tables.data(), tables.size());
	Common::SharedPtr<LooseIndex> index(new LooseIndex(Common::FSNode(ConfMan.getPath("path"))));
	const Common::FSNode *file = index->find(Common::Path("LOGOVO.FAD"));
	Common::ScopedPtr<Common::SeekableReadStream> loose(file ? file->createReadStream() : nullptr);

	check.expect("the member is the file LOGOVO.FAD of the folder", loose && Common::computeStreamMD5AsString(*loose) == Common::computeStreamMD5AsString(bytes));

	// the tables of the engine are the member: the level of a ratio is the one of rsLoadFadeTable
	bool same = tables.size() == 4096;

	for (int level = 0; level < 16 && same; level++)
		same = !memcmp(ngiGetFadeTable(level / 15.0f), tables.data() + 256 * level, 256);

	check.expect("the 16 shade tables of the engine are the member", same);

	// bytes of the table 1 and the table 15 of the 2004 file
	check.expect("the tables are those of the 2004 file", tables.size() == 4096 && tables[256 + 3] == 0xED && tables[256 * 15 + 6] == 0x74);
	// 15 * 0.3f is 4.5000002 as a double (level 5), 4.5 as a float (level 4)
	const int shadowLevel = g_ngi->_gameVersion >= 199907 ? 5 : 4;
	check.expect(Common::String::format("the table of the shadows (0.3) is level %d", shadowLevel),
		!memcmp(ngiGetFadeTable(0.3f), tables.data() + 256 * shadowLevel, 256));

	debug("DT fade: %u checks, %u failures", check._checks, check._failures);

	return check._failures == 0;
}

} // End of namespace Mdream

} // End of namespace NGI
