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

#include "common/array.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/fs.h"

#include "ngi/ngi.h"
#include "ngi/ngi32vrt.h"
#include "ngi/ngiarchive.h"
#include "ngi/debugger/dt-archives-data.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/newrobinson/module.h"
#include "ngi/adv/newrobinson/newrobinson.h"

namespace NGI {
namespace DT {

namespace {

uint32 fnv(const byte *data, uint size, uint32 hash = 0x811C9DC5) {
	for (uint i = 0; i < size; i++)
		hash = (hash ^ data[i]) * 0x01000193;

	return hash;
}

// ---- the data: dttest=nrload ----

struct LoadTotals {
	uint _files = 0;
	uint _failed = 0;
	uint _statements = 0;
};

Common::Array<Common::String> listFolder(const Common::String &folder, const char *suffix) {
	Common::Array<Common::String> names;
	Common::FSNode dir(ConfMan.getPath("path"));
	Common::FSList list;
	Common::StringArray parts;

	parts.push_back("data");
	parts.push_back(folder);

	for (uint i = 0; i < parts.size(); i++) {
		Common::FSList children;
		bool found = false;

		if (!dir.getChildren(children, Common::FSNode::kListAll))
			return names;

		for (uint j = 0; j < children.size(); j++) {
			if (children[j].getName().equalsIgnoreCase(parts[i])) {
				dir = children[j];
				found = true;
				break;
			}
		}

		if (!found)
			return names;
	}

	if (!dir.getChildren(list, Common::FSNode::kListFilesOnly))
		return names;

	for (uint i = 0; i < list.size(); i++) {
		Common::String name = list[i].getName();
		Common::String lower = name;

		lower.toLowercase();

		if (lower.hasSuffix(suffix))
			names.push_back(name);
	}

	Common::sort(names.begin(), names.end());

	return names;
}

// the .FS members of an archive, each parsed by Script_load
void loadScripts(Newrobinson::Game &game, const Common::Path &path, const Common::String &stem, LoadTotals &totals) {
	Newrobinson::LibraryPtr lib(new NlLibrary(path));

	if (!lib->isOpen()) {
		debug("DT nr %s does not open", path.toString().c_str());

		return;
	}

	for (int i = 0; i < lib->count(); i++) {
		uint32 size;
		Common::String member;

		if (!lib->getInfo(i, size, member) || !member.hasSuffixIgnoreCase(".fs"))
			continue;

		Newrobinson::Script script;
		const Common::String name = member.substr(0, member.size() - 3);
		const bool ok = script.load(game, name, lib);
		uint statements = 0;
		uint32 hash = 0x811C9DC5;

		for (uint f = 0; f < script._frames.size(); f++) {
			const Newrobinson::Frame &frame = script._frames[f];

			for (uint s = 0; s < frame._statements.size(); s++) {
				const Newrobinson::Statement &statement = frame._statements[s];

				statements++;
				hash = fnv(reinterpret_cast<const byte *>(statement._keyword.c_str()), statement._keyword.size(), hash);
				hash = fnv(reinterpret_cast<const byte *>("\t"), 1, hash);
				hash = fnv(reinterpret_cast<const byte *>(statement._args.c_str()), statement._args.size(), hash);
				hash = fnv(reinterpret_cast<const byte *>("\n"), 1, hash);
			}
		}

		Common::String key = stem + "/" + member;

		key.toUppercase();
		debug("DT nr fs %s %s frames=%u statements=%u hash=%08x", key.c_str(), ok ? "ok" : "FAILED", script._frames.size(), statements, hash);

		totals._files++;
		totals._statements += statements;

		if (!ok)
			totals._failed++;
	}
}

// the .OB members of a scene archive, each parsed by Object_load
void loadObjects(Newrobinson::Game &game, const Common::Path &path, const Common::String &stem, uint &files, uint &failed) {
	Newrobinson::LibraryPtr lib(new NlLibrary(path));

	if (!lib->isOpen())
		return;

	for (int i = 0; i < lib->count(); i++) {
		uint32 size;
		Common::String member;

		if (!lib->getInfo(i, size, member) || !member.hasSuffixIgnoreCase(".ob"))
			continue;

		Newrobinson::Object object;
		const bool ok = object.load(game, lib, member.substr(0, member.size() - 3), 0, 0);

		debug("DT nr ob %s/%s %s zones=%u vert=%u dir=%u cursor=%d", stem.c_str(), member.c_str(), ok ? "ok" : "FAILED", object._zones.size(),
			object._closedVert.size(), object._closedDir.size(), object._cursor);

		files++;

		if (!ok)
			failed++;
	}
}

void selfTestNrLoad() {
	Newrobinson::Game *game = Newrobinson::activeGame();

	if (!game) {
		debug("DT nr: the game is not New Robinson");

		return;
	}

	uint objects = 0;
	uint objectsLoaded = 0;
	uint scenesLoaded = 0;

	for (uint i = 0; i < game->_scenes.size(); i++) {
		const Newrobinson::Scene &scene = game->_scenes[i];

		scenesLoaded += scene._loaded ? 1 : 0;
		objects += scene._objects.size();

		for (uint j = 0; j < scene._objects.size(); j++)
			objectsLoaded += scene._objects[j]._loaded ? 1 : 0;

		debug("DT nr scene %s %s objects=%u sounds=%u texts=%u grid=%dx%d z=%d", scene._name.c_str(), scene._loaded ? "ok" : "FAILED",
			scene._objects.size(), scene._soundVars.size(), scene._textVars.size(), scene._gridColumns, scene._gridRows, scene._zPerGrid);
	}

	debug("DT nr scenes %u loaded %u objects %u loaded %u", game->_scenes.size(), scenesLoaded, objects, objectsLoaded);

	for (uint i = 0; i < game->_characters.size(); i++) {
		const Newrobinson::Character &person = game->_characters[i];

		debug("DT nr char %s %s fon=%d do=%u items=%u grid=%u pos=%d,%d,%d visible=%d", person._name.c_str(), person._loaded ? "ok" : "FAILED", person._fonCount,
			person._doScripts.size(), person._items.size(), person._gridToClose.size(), person._x, person._y, person._z, person._visible);
	}

	debug("DT nr bar %s items=%u advanced=%u displayed=%d", game->_bar._loaded ? "ok" : "FAILED", game->_bar._items.size(),
		game->_bar._advancedItems.size(), game->_bar._itemsDisplayed);
	debug("DT nr variables int=%u char=%u current=%d", game->_intVars.size(), game->_charVars.size(), game->_currentChar);

	LoadTotals totals;
	const Common::Array<Common::String> scenes = listFolder("SCEN", ".dan");
	const Common::Array<Common::String> chars = listFolder("CHAR", ".dan");

	uint objectFiles = 0;
	uint objectsFailed = 0;

	for (uint i = 0; i < scenes.size(); i++) {
		Common::String stem = scenes[i].substr(0, scenes[i].size() - 4);

		loadObjects(*game, Common::Path("data/SCEN").appendComponent(scenes[i]), stem, objectFiles, objectsFailed);
	}

	debug("DT nr ob total files %u failed %u", objectFiles, objectsFailed);

	for (uint i = 0; i < scenes.size(); i++) {
		Common::String stem = scenes[i].substr(0, scenes[i].size() - 4);

		loadScripts(*game, Common::Path("data/SCEN").appendComponent(scenes[i]), stem, totals);
	}

	for (uint i = 0; i < chars.size(); i++) {
		Common::String stem = chars[i].substr(0, chars[i].size() - 4);

		loadScripts(*game, Common::Path("data/CHAR").appendComponent(chars[i]), stem, totals);
	}

	// the mini game scripts (MiniGame.dll) lie in minigame.sdt, their movies in the game folder
	const Common::Path movies = game->_movieDir;

	game->_movieDir = Common::Path();
	loadScripts(*game, Common::Path("minigame.sdt"), "MINIGAME", totals);
	game->_movieDir = movies;

	debug("DT nr fs total files %u failed %u statements %u", totals._files, totals._failed, totals._statements);
}

// ---- Ngi32: dttest=nrngi32, the lines of a Python transcription of the DLL ----

Common::Array<byte> makeRle(int w, int h) {
	Common::Array<byte> rows;
	Common::Array<uint32> offsets;
	const uint32 start = 16 + 4 * h;

	for (int r = 0; r < h; r++) {
		offsets.push_back(start + rows.size());

		const int c1 = 4 + (r % 5);
		const uint32 first = (r % 3) | (c1 << 16);
		const uint32 second = (2 + (r % 2)) | (3 << 16);

		for (int k = 0; k < 4; k++)
			rows.push_back((first >> (8 * k)) & 0xFF);

		for (int i = 0; i < c1; i++)
			rows.push_back((r * 13 + i * 7 + 1) & 0xFF);

		for (int k = 0; k < 4; k++)
			rows.push_back((second >> (8 * k)) & 0xFF);

		for (int i = 0; i < 3; i++)
			rows.push_back((r * 5 + i * 11 + 200) & 0xFF);

		rows.push_back(0x00);
		rows.push_back(0x80);
		rows.push_back(0x00);
		rows.push_back(0x00);
	}

	Common::Array<byte> file;

	file.resize(start);
	WRITE_LE_UINT16(&file[0], 0);
	WRITE_LE_UINT16(&file[2], 0);
	WRITE_LE_UINT16(&file[4], w - 1);
	WRITE_LE_UINT16(&file[6], h - 1);
	file[8] = 0;
	file[9] = 0;
	WRITE_LE_UINT16(&file[10], 0);
	WRITE_LE_UINT32(&file[12], 0x01EFCDAB);

	for (int r = 0; r < h; r++)
		WRITE_LE_UINT32(&file[16 + 4 * r], offsets[r]);

	for (uint i = 0; i < rows.size(); i++)
		file.push_back(rows[i]);

	return file;
}

Common::Array<byte> makeRaw(int w, int h) {
	Common::Array<byte> file;

	file.resize(16 + w * h);
	WRITE_LE_UINT16(&file[0], 0);
	WRITE_LE_UINT16(&file[2], 0);
	WRITE_LE_UINT16(&file[4], w - 1);
	WRITE_LE_UINT16(&file[6], h - 1);
	file[8] = 0;
	file[9] = 1;
	WRITE_LE_UINT16(&file[10], 0);
	WRITE_LE_UINT32(&file[12], 0x01F0CDAB);

	for (int i = 0; i < w * h; i++)
		file[16 + i] = i % 5 == 0 ? 0 : (i * 37 + 11) & 0xFF;

	return file;
}

uint32 contextHash(Vrt &vrt) {
	uint32 hash = 0x811C9DC5;
	const Graphics::ManagedSurface &surface = vrt.surface();

	for (int y = 0; y < surface.h; y++)
		hash = fnv(static_cast<const byte *>(surface.getBasePtr(0, y)), surface.w, hash);

	return hash;
}

uint32 pixelHash(const Ngb &ngb, int w, int h) {
	uint32 hash = 0x811C9DC5;

	for (int y = -2; y < h + 2; y++) {
		for (int x = -2; x < w + 2; x++) {
			byte value[4];

			WRITE_LE_UINT32(value, ngiGetNgbPixel(ngb, x, y));
			hash = fnv(value, 4, hash);
		}
	}

	return hash;
}

// vrtRedrawRect sends the picture of the last flush in groups of 4 columns;
// without the compare buffer it sends the current picture
bool checkRedraw() {
	Graphics::ManagedSurface screen(128, 96, Graphics::PixelFormat::createFormatCLUT8());
	Vrt vrt(16, 8, 64, 32, Vrt::kFlagOrigin);
	bool ok = true;

	screen.clear(0);
	vrt.rectangle(5, 0, 0, 63, 31);
	vrt.flush(screen);
	ok = ok && vrt.drawCount() == 0 && *static_cast<byte *>(screen.getBasePtr(20, 10)) == 5;

	screen.clear(0);
	vrt.rectangle(9, 0, 0, 63, 31);

	const Common::Rect redone = vrt.redrawRect(21, 10, 22, 10, screen);

	ok = ok && redone == Common::Rect(20, 10, 24, 11);

	for (int x = 19; x <= 24; x++)
		ok = ok && *static_cast<byte *>(screen.getBasePtr(x, 10)) == (x >= 20 && x <= 23 ? 5 : 0);

	screen.clear(0);
	vrt.setBuffer(1);
	vrt.redrawRect(21, 10, 22, 10, screen);
	ok = ok && *static_cast<byte *>(screen.getBasePtr(21, 10)) == 9 && !vrt.hasCompareBuffer();

	vrt.setBuffer(2);
	ok = ok && vrt.hasCompareBuffer();

	return ok;
}

void selfTestNrNgi32() {
	NlLibrary lib(Common::Path("data/SCEN/INT0.DAT"));
	Common::Array<byte> int00Data;
	Common::Array<byte> fadData;

	if (!lib.loadByName("INT00.NGB", int00Data) || !lib.loadByName("INT00.FAD", fadData)) {
		debug("DT nrngi32: INT0.DAT does not have INT00.NGB and INT00.FAD");

		return;
	}

	Ngb int00;
	Ngb rle;
	Ngb raw;
	FadeTable fade;
	Common::Array<byte> rleData = makeRle(24, 10);
	Common::Array<byte> rawData = makeRaw(16, 12);

	if (!int00.load(int00Data.data(), int00Data.size()) || !rle.load(rleData.data(), rleData.size()) || !raw.load(rawData.data(), rawData.size()) ||
			!fade.load(fadData.data(), fadData.size())) {
		debug("DT nrngi32: a frame does not load");

		return;
	}

	{
		Vrt vrt(0, 0, 128, 96, Vrt::kFlagOrigin);
		vrt.stretchNgb(int00, 0, 0, 128, 96);
		debug("DT nrngi32 stretch_raw_full %08x", contextHash(vrt));
	}
	{
		Vrt vrt(0, 0, 128, 96, Vrt::kFlagOrigin);
		vrt.stretchNgb(int00, -30, -10, 128, 96);
		debug("DT nrngi32 stretch_raw_clip_left_top %08x", contextHash(vrt));
	}
	{
		Vrt vrt(0, 0, 128, 96, Vrt::kFlagOrigin);
		vrt.stretchNgb(int00, 60, 40, 128, 96);
		debug("DT nrngi32 stretch_raw_clip_right_bottom %08x", contextHash(vrt));
	}
	{
		Vrt vrt(0, 0, 128, 96, Vrt::kFlagOrigin);
		vrt.stretchNgb(int00, 10, 10, 40, 30);
		debug("DT nrngi32 stretch_raw_small %08x", contextHash(vrt));
	}
	{
		Vrt vrt(0, 0, 128, 96, Vrt::kFlagOrigin);
		vrt.stretchNgb(rle, 5, 5, 90, 60);
		debug("DT nrngi32 stretch_rle %08x", contextHash(vrt));
	}
	{
		Vrt vrt(0, 0, 128, 96, Vrt::kFlagOrigin);
		vrt.stretchNgb(rle, -20, -8, 150, 100);
		debug("DT nrngi32 stretch_rle_clip %08x", contextHash(vrt));
	}

	Common::Array<byte> cmp;
	{
		Vrt vrt(0, 0, 128, 96, Vrt::kFlagOrigin);
		vrt.setFadeTable(&fade);
		vrt.setFadeRatio(0.3f);
		vrt.stretchNgb(rle, 0, 0, 100, 80);
		debug("DT nrngi32 stretch_rle_fade %08x", contextHash(vrt));
		vrt.getCmp(cmp);
	}
	{
		Vrt vrt(0, 0, 128, 96, Vrt::kFlagOrigin);
		vrt.setFadeTable(&fade);
		vrt.setFadeRatio(0.55f);
		vrt.stretchNgb(raw, 10, 10, 80, 60);
		debug("DT nrngi32 stretch_raw_keyed_fade %08x", contextHash(vrt));
	}
	{
		Vrt vrt(0, 0, 128, 96, Vrt::kFlagOrigin);
		vrt.setClipRect(20, 15, 100, 70);
		vrt.stretchNgb(int00, 0, 0, 128, 96);
		debug("DT nrngi32 stretch_raw_cliprect %08x", contextHash(vrt));
	}
	{
		struct Line {
			int _color;
			uint32 _pattern;
			int _x1;
			int _y1;
			int _x2;
			int _y2;
		};
		static const Line lines[] = {
			{ 200, 0xFFFFFFFF, 5, 10, 100, 10 }, { 7, 0xAAAAAAAA, 30, 2, 30, 90 }, { 255, 0xFFFFFFFF, 2, 2, 120, 50 },
			{ 1, 0x0F0F0F0F, 120, 90, 3, 30 }, { 99, 0xFFFFFFFF, 10, 0, 40, 95 }, { 33, 0x33333333, 100, 95, 60, 3 },
			{ 44, 0xFFFFFFFF, -20, -10, 150, 120 }, { 66, 0xFFFF0000, 127, 0, 0, 95 }
		};

		Vrt vrt(0, 0, 128, 96, Vrt::kFlagOrigin);
		vrt.stretchNgb(int00, 0, 0, 128, 96);

		for (uint i = 0; i < ARRAYSIZE(lines); i++)
			vrt.line(lines[i]._color, nullptr, lines[i]._pattern, lines[i]._x1, lines[i]._y1, lines[i]._x2, lines[i]._y2);

		debug("DT nrngi32 lines %08x", contextHash(vrt));

		vrt.setClipRect(10, 10, 90, 60);
		vrt.line(17, nullptr, 0xFFFFFFFF, 0, 30, 127, 30);
		vrt.line(18, nullptr, 0xFFFFFFFF, 50, 0, 50, 95);
		vrt.line(19, nullptr, 0xFFFFFFFF, 0, 0, 127, 95);
		vrt.line(0, fade.table(5), 0xFFFFFFFF, 12, 58, 88, 12);
		debug("DT nrngi32 lines_clip_table %08x", contextHash(vrt));
	}

	debug("DT nrngi32 getcmp %08x %u", fnv(cmp.data(), cmp.size()), cmp.size());
	debug("DT nrngi32 pixel_raw %08x", pixelHash(int00, 640, 480));
	debug("DT nrngi32 pixel_rle %08x", pixelHash(rle, 24, 10));
	debug("DT nrngi32 pixel_raw_keyed %08x", pixelHash(raw, 16, 12));

	Common::Array<byte> levels;
	static const int counts[] = { 2, 3, 16, 32, 100, 256 };

	for (uint n = 0; n < ARRAYSIZE(counts); n++) {
		for (int k = 0; k <= 40; k++)
			levels.push_back(FadeTable::levelFor(counts[n], static_cast<float>(k * 0.025)));
	}

	debug("DT nrngi32 fade_levels %08x", fnv(levels.data(), levels.size()));

	// the functions the Python transcription does not have: the results are known from the DLL code
	debug("DT nrngi32check %s", checkRedraw() ? "redraw ok" : "redraw FAILED");

	Common::Array<byte> font;

	font.resize(36 + 8 * 256);
	memset(font.data(), 0, font.size());
	WRITE_LE_UINT32(&font[36 + 8 * 'A'], 7);
	WRITE_LE_UINT32(&font[36 + 8 * 'B'], 9);
	debug("DT nrngi32check %s", ngiStrLength(font, "ABBA", 4) == 32 && ngiStrLength(font, "ABBA", 2) == 16 ? "strlength ok" : "strlength FAILED");
	debug("DT nrngi32check %s", ngiGetMemSize(cmp) == cmp.size() && cmp.size() == 16 + 128 * 96 ? "memsize ok" : "memsize FAILED");

	const int member = lib.find("int00.ngb");
	uint32 size = 0;
	Common::String memberName;

	lib.getInfo(member, size, memberName);
	debug("DT nrngi32check %s", member >= 0 && member == lib.find("INT00.NGB") && lib.find("a_very_long_name.ngb") == -1 && size == int00Data.size() &&
		memberName == "INT00.NGB" ? "library ok" : "library FAILED");
}

// ---- the Archives tool: dttest=nrarchives ----

void selfTestNrArchives() {
	ArchiveIndex &index = sharedArchiveIndex();
	uint broken = 0;
	uint kinds[kFileKindCount] = {};

	index.indexAll();

	for (uint i = 0; i < index.size(); i++) {
		const ArchiveInfo &info = index.at(i);

		broken += info._broken ? 1 : 0;

		for (uint k = 0; k < kFileKindCount; k++)
			kinds[k] += info._kindCount[k];
	}

	debug("DT nr archives %u archives, %u files, %u broken", index.size(), index.totalFiles(), broken);

	for (uint k = 0; k < kFileKindCount; k++)
		debug("DT nr archives kind %s %u", fileKindName(static_cast<FileKind>(k)), kinds[k]);

	debug("DT nr archives startup.dan at %d, INT0.NGB at %d", index.find("data/startup.dan"), index.findMember("INT00.NGB", -1));
}

} // End of anonymous namespace

void selfTestNewrobinson(const Common::String &tool) {
	if (tool == "nrload")
		selfTestNrLoad();
	else if (tool == "nrngi32")
		selfTestNrNgi32();
	else if (tool == "nrarchives")
		selfTestNrArchives();
	else
		debug("DT nr: unknown test %s", tool.c_str());
}

} // namespace DT
} // namespace NGI
