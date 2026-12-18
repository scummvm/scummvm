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
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/tokenizer.h"

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/ngi32.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/utils.h"
#include "ngi/adv/mdream/loose.h"
#include "ngi/adv/mdream/rules.h"

namespace NGI {

namespace Mdream {

namespace {

struct Result {
	uint _files = 0;
	uint _agree = 0;
};

struct Row {
	Common::String _kind;
	Common::String _path;
	bool _ok;
	Common::String _size;
};

Common::String listPath(const char *key) {
	Common::StringTokenizer actions(ConfMan.hasKey("start_movie") ? ConfMan.get("start_movie") : Common::String(), ";");
	const Common::String prefix = Common::String(key) + "=";

	while (!actions.empty()) {
		const Common::String action = actions.nextToken();

		if (action.hasPrefix(prefix))
			return action.substr(prefix.size());
	}

	return Common::String();
}

// the name as the exe has it
Common::String exeName(const Common::String &path) {
	Common::String name(path);

	for (uint i = 0; i < name.size(); i++) {
		if (name[i] == '/')
			name.setChar('\\', i);
	}

	return name;
}

class Loader {
public:
	explicit Loader(Common::Archive *lib) : _lib(lib) {}

	// true when the loader of the port reads the whole file
	bool load(const Row &row);

private:
	Common::Archive *_lib;
	Common::HashMap<int, AniObject *> _anis;
	Graphics::ManagedSurface _screen;

	AniObject *ani(int id);
	bool loadAni(Common::SeekableReadStream &stream, int id);
	bool loadMov(Common::SeekableReadStream &stream, const Common::String &name);
	bool loadQueue(Common::SeekableReadStream &stream);
	bool loadPicture(const Common::String &path);
};

bool Loader::loadAni(Common::SeekableReadStream &stream, int id) {
	AniObject *object = new AniObject();
	MfcArchive archive(&stream);

	if (!object->load(archive) || archive.pos() != archive.size()) {
		delete object;

		return false;
	}

	_anis[id] = object;

	return true;
}

AniObject *Loader::ani(int id) {
	Common::HashMap<int, AniObject *>::const_iterator it = _anis.find(id);

	if (it != _anis.end())
		return it->_value;

	Common::ScopedPtr<Common::SeekableReadStream> stream(_lib->createReadStreamForMember(genFileName(0, id, "ani")));

	return stream && loadAni(*stream, id) ? _anis[id] : nullptr;
}

// the movement of the file NNNNMMMM.MOV belongs to the animation NNNN
bool Loader::loadMov(Common::SeekableReadStream &stream, const Common::String &name) {
	AniObject *owner = ani(atoi(name.substr(0, 4).c_str()));

	if (!owner)
		return false;

	Movement *movement = new Movement();
	MfcArchive archive(&stream);

	const bool ok = movement->load(archive, owner) && archive.pos() == archive.size();

	delete movement;

	return ok;
}

// u16 1, u16 id, u16 count, then count commands of 54 bytes: the older 22 byte files are no queues
bool Loader::loadQueue(Common::SeekableReadStream &stream) {
	if (stream.size() < 6)
		return false;

	stream.seek(4);

	const uint count = stream.readUint16LE();

	stream.seek(0);

	if (stream.size() != (int)(6 + 54 * count))
		return false;

	MfcArchive archive(&stream);

	archive.readUint16LE();

	MessageQueue queue;

	return queue.load(archive) && archive.pos() == archive.size();
}

// the picture is read as a record of a scene file: name, position, size, the name of the grid
bool Loader::loadPicture(const Common::String &path) {
	Common::MemoryWriteStreamDynamic record(DisposeAfterUse::YES);

	record.writeByte(path.size());
	record.write(path.c_str(), path.size());
	record.writeSint32LE(0);
	record.writeSint32LE(0);
	record.writeUint16LE(0);

	if (g_ngi->_gameProjectVersion >= 2) {
		record.writeUint32LE(0);
		record.writeUint32LE(0);
	}

	record.writeByte(0);

	Common::MemoryReadStream stream(record.getData(), record.size());
	MfcArchive archive(&stream);
	Texture texture;

	texture.load(archive);

	const Bitmap *bitmap = texture.getPixelData();

	if (!bitmap || bitmap->_width <= 0 || bitmap->_height <= 0)
		return false;

	const uint tag = (uint)bitmap->_type & 0xffff0000;

	if (tag != 0x43420000 && tag != 0x52420000)
		return false;

	if (_screen.w == 0)
		_screen.create(640, 480, Graphics::PixelFormat::createFormatCLUT8());

	bitmap->putDib8To(_screen, 0, 0, -1);

	return true;
}

bool Loader::load(const Row &row) {
	const Common::String name = exeName(row._path);

	if (row._kind == "SC") {
		SceneTag *tag = nullptr;

		return g_ngi->_gameLoader->getSceneTagBySceneId(atoi(row._path.c_str()), &tag) >= 0 && tag->_scene;
	}

	if (row._kind == "DIB" || row._kind == "FRAME")
		return loadPicture(name);

	Common::ScopedPtr<Common::SeekableReadStream> stream(_lib->createReadStreamForMember(Common::Path(name)));

	if (!stream)
		return false;

	if (row._kind == "ANI")
		return loadAni(*stream, atoi(row._path.c_str()));
	if (row._kind == "MOV")
		return loadMov(*stream, row._path);
	if (row._kind == "QU")
		return loadQueue(*stream);

	if (row._kind == "NGB") {
		Common::Array<byte> data(stream->size());
		Ngb frame;

		stream->read(data.data(), data.size());

		return frame.load(data.data(), data.size());
	}

	// the palettes and the grids are read whole
	return row._size.empty() || stream->size() == atoi(row._size.c_str());
}

} // End of anonymous namespace

// every file of the folder that the loaders know is read with them: the result is the table
bool selfTestLoad() {
	if (!looseTree()) {
		debug("DT looseload: the game has no loose files");
		return false;
	}

	const Common::String path = listPath("parselist");
	Common::File list;

	if (path.empty() || !list.open(Common::FSNode(Common::Path(path)))) {
		debug("DT looseload: no list of files (parselist=PATH)");
		return false;
	}

	Common::Archive *saved = g_ngi->_currArchive;
	Common::ScopedPtr<Common::Archive> lib(g_ngi->_game->createLibrary(Common::Path("0001.nl")));
	Loader loader(lib.get());
	Common::HashMap<Common::String, Result> results;
	Common::Array<Common::String> order;
	uint disagree = 0;

	while (!list.eos()) {
		const Common::String line = list.readLine();

		if (line.empty())
			continue;

		Common::StringTokenizer fields(line, "\t");
		Row row;

		row._kind = fields.nextToken();
		row._path = fields.nextToken();
		row._ok = fields.nextToken() == "ok";
		row._size = fields.empty() ? Common::String() : fields.nextToken();

		if (!results.contains(row._kind))
			order.push_back(row._kind);

		Result &result = results[row._kind];

		result._files++;

		if (loader.load(row) == row._ok) {
			result._agree++;
		} else {
			disagree++;
			debug("DT looseload %s %s: the port says %s, the table %s", row._kind.c_str(), row._path.c_str(), row._ok ? "fail" : "ok", row._ok ? "ok" : "fail");
		}
	}

	uint files = 0;

	for (uint i = 0; i < order.size(); i++) {
		const Result &result = results[order[i]];

		debug("DT looseload %s: %u files, %u agree with the table", order[i].c_str(), result._files, result._agree);
		files += result._files;
	}

	lib.reset();
	g_ngi->_currArchive = saved;

	debug("DT looseload: %u files, %u disagree", files, disagree);

	return disagree == 0;
}

} // End of namespace Mdream

} // End of namespace NGI
