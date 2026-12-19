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
#include "common/fs.h"
#include "common/util.h"
#include "common/debug.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/system.h"

#include "image/png.h"

#include "ngi/ngi.h"
#include "ngi/ngi32vrt.h"
#include "ngi/ngiarchive.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/newbarmalei/module.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"

namespace NGI {
namespace DT {

namespace {

uint32 fnv(const byte *data, uint size, uint32 hash = 0x811C9DC5) {
	for (uint i = 0; i < size; i++)
		hash = (hash ^ data[i]) * 0x01000193;

	return hash;
}

// ---- Ngi32: dttest=nbngi32, the lines of a Python transcription of the DLL ----

Common::Array<byte> readMember(const char *archive, const char *member) {
	Common::Array<byte> data;
	NGIArchive lib{Common::Path(archive)};
	Common::ScopedPtr<Common::SeekableReadStream> stream(lib.createReadStreamForMember(Common::Path(member)));

	if (stream) {
		data.resize(stream->size());
		stream->read(data.data(), data.size());
	}

	return data;
}

// RLE8 rows: runs, a shadow run of the colour 1, literals, a delta, the end
Common::Array<byte> makeRb(int w, int h) {
	Common::Array<byte> out;

	for (int r = 0; r < h; r++) {
		const int n = 3 + r % 4;
		const int lit = 3 + r % 3;
		const int rest = w - n - 2 - lit;

		out.push_back(n);
		out.push_back(10 + r);
		out.push_back(2);
		out.push_back(1);
		out.push_back(0);
		out.push_back(lit);

		for (int i = 0; i < lit; i++)
			out.push_back((r * 17 + i * 5 + 1) & 0xFF);

		if (lit & 1)
			out.push_back(0);

		if (r % 4 == 1) {
			out.push_back(0);
			out.push_back(2);
			out.push_back(1);
			out.push_back(0);
			out.push_back(1);
			out.push_back(1);
		} else {
			out.push_back(rest > 0 ? rest : 1);
			out.push_back(99);
		}

		out.push_back(0);
		out.push_back(0);
	}

	out.push_back(0);
	out.push_back(1);

	return out;
}

Common::Array<byte> makeCb(int w, int h) {
	const int stride = (w + 3) & ~3;
	Common::Array<byte> out(stride * h);

	for (int r = 0; r < h; r++) {
		for (int i = 0; i < w; i++)
			out[stride * r + i] = (r + i) % 3 ? (r * 31 + i * 7) % 6 : (r * 3 + i) & 0xFF;
	}

	return out;
}

Common::Array<byte> makeTexture(int size) {
	Common::Array<byte> t(size * size);

	for (int y = 0; y < size; y++) {
		for (int x = 0; x < size; x++) {
			const int v = ((x * 7 + y * 13) ^ (x >> 2)) & 0xFF;

			t[y * size + x] = (x + y * 3) % 11 == 0 ? 0 : v;
		}
	}

	return t;
}

Dib16 makeDib(uint32 type, const Common::Array<byte> &data, int w, int h, int x, int y, uint32 flags = 0) {
	Dib16 dib;

	dib._x = x;
	dib._y = y;
	dib._width = w;
	dib._height = h;
	dib._data = data.data();
	dib._size = data.size();
	dib._type = type;
	dib._flags = flags;

	return dib;
}

// a picture of a scene archive: the data, then the descriptor x, y, w, h, ptr, tag, size, flags
bool realDib(const Common::Array<byte> &file, Dib16 &dib) {
	if (file.size() <= 32)
		return false;

	const byte *trailer = &file[file.size() - 32];
	const uint32 tag = READ_LE_UINT32(trailer + 20);

	dib._x = READ_LE_UINT32(trailer);
	dib._y = READ_LE_UINT32(trailer + 4);
	dib._width = READ_LE_UINT32(trailer + 8);
	dib._height = READ_LE_UINT32(trailer + 12);
	dib._data = file.data();
	dib._size = file.size() - 32;
	dib._type = tag;
	dib._flags = READ_LE_UINT32(trailer + 28);

	return tag == MKTAG('R', 'B', 0, 0) || tag == MKTAG('C', 'B', 0, 0);
}

uint32 contextHash(Vrt &vrt) {
	uint32 hash = 0x811C9DC5;
	const Graphics::ManagedSurface &surface = vrt.surface();

	for (int y = 0; y < surface.h; y++)
		hash = fnv(static_cast<const byte *>(surface.getBasePtr(0, y)), surface.w, hash);

	return hash;
}

void background(Vrt &vrt) {
	Graphics::ManagedSurface &surface = vrt.surface();

	for (int y = 0; y < surface.h; y++) {
		byte *row = static_cast<byte *>(surface.getBasePtr(0, y));

		for (int x = 0; x < surface.w; x++)
			row[x] = static_cast<byte>((y * surface.w + x) * 5 + 3);
	}
}

void emit(const char *name, Vrt &vrt) {
	debug("DT nbngi32 %s %08x %u", name, contextHash(vrt), static_cast<uint32>(vrt.drawCount()) - 0x80000000u);
}

void selfTestNbNgi32() {
	const Common::Array<byte> fadData = readMember("fade.nl", "TROPIC.FAD");
	const Common::Array<byte> realData = readMember("0135.nl", "01360112.1");
	FadeTable fade;
	Dib16 real;

	if (!fade.load(fadData.data(), fadData.size()) || !realDib(realData, real)) {
		debug("DT nbngi32: fade.nl does not have TROPIC.FAD or 0135.nl does not have 01360112.1");

		return;
	}

	const uint32 typeRb = MKTAG('R', 'B', 0, 0);
	const uint32 typeCb = MKTAG('C', 'B', 0, 0);
	const uint32 typeFb = MKTAG('F', 'B', 0, 0);
	const Common::Array<byte> rb = makeRb(24, 10);
	const Common::Array<byte> cb = makeCb(21, 9);
	const Common::Array<byte> none;

	struct PlainCase {
		const char *_name;
		const Dib16 _dib;
		bool _origin;
		bool _big;
	};
	Dib16 realPlain = real;

	realPlain._x = 7;
	realPlain._y = 5;

	const PlainCase plain[] = {
		{"dib_cb_plain", makeDib(typeCb, cb, 21, 9, 5, 7), false, false},
		{"dib_cb_key", makeDib(typeCb, cb, 21, 9, 5, 7, 0x1000002), false, false},
		{"dib_rb_plain", makeDib(typeRb, rb, 24, 10, 10, 10), false, false},
		{"dib_rb_clip_left_bottom", makeDib(typeRb, rb, 24, 10, -6, 90), false, false},
		{"dib_rb_clip_right_top", makeDib(typeRb, rb, 24, 10, 120, -4), false, false},
		{"dib_cb_clip", makeDib(typeCb, cb, 21, 9, -8, 92), false, false},
		{"dib_origin", makeDib(typeRb, rb, 24, 10, 3, 4), true, false},
		{"dib_real", realPlain, false, true},
		{"dib_fill", makeDib(typeFb, none, 20, 8, 4, 4, 77), false, false}
	};

	for (uint i = 0; i < ARRAYSIZE(plain); i++) {
		Vrt vrt(plain[i]._origin ? 16 : 0, plain[i]._origin ? 40 : 0, plain[i]._origin ? 64 : plain[i]._big ? 400 : 128,
			plain[i]._origin ? 48 : plain[i]._big ? 300 : 96, plain[i]._origin ? Vrt::kFlagOrigin : 0);

		background(vrt);
		vrt.putDib(plain[i]._dib);
		emit(plain[i]._name, vrt);
	}

	{
		Vrt vrt(0, 0, 128, 96, 0);

		background(vrt);
		vrt.setClipRect(20, 15, 100, 70);
		vrt.putDib(makeDib(typeRb, rb, 24, 10, 10, 10));
		vrt.putDib(makeDib(typeCb, cb, 21, 9, 90, 60));
		emit("dib_cliprect", vrt);
	}

	struct ShadowCase {
		const char *_name;
		float _ratio;
		const Dib16 _dib;
		bool _big;
	};
	Dib16 realShadow = real;

	realShadow._x = 7;
	realShadow._y = 5;

	const ShadowCase shadow[] = {
		{"shadow_rb", 0.3f, makeDib(typeRb, rb, 24, 10, 10, 10), false},
		{"shadow_rb_full", 1.0f, makeDib(typeRb, rb, 24, 10, 10, 10), false},
		{"shadow_rb_clip", 0.55f, makeDib(typeRb, rb, 24, 10, -6, 90), false},
		{"shadow_rb_clip_right", 0.8f, makeDib(typeRb, rb, 24, 10, 120, 80), false},
		{"shadow_cb", 0.3f, makeDib(typeCb, cb, 21, 9, 5, 7), false},
		{"shadow_cb_key", 0.3f, makeDib(typeCb, cb, 21, 9, 5, 7, 0x1000000), false},
		{"shadow_cb_clip", 0.6f, makeDib(typeCb, cb, 21, 9, -8, 92, 0x1000000), false},
		{"shadow_fill", 0.5f, makeDib(typeFb, none, 20, 8, 4, 4, 77), false},
		{"shadow_fill_unmapped", 0.5f, makeDib(typeFb, none, 20, 8, 4, 4, 77 | 0x10000), false},
		{"shadow_real", 0.4f, realShadow, true}
	};

	for (uint i = 0; i < ARRAYSIZE(shadow); i++) {
		Vrt vrt(0, 0, shadow[i]._big ? 400 : 128, shadow[i]._big ? 300 : 96, 0);

		vrt.setFadeTable(&fade);
		vrt.setFadeRatio(shadow[i]._ratio);
		background(vrt);
		vrt.putDibWithShadow(shadow[i]._dib);
		emit(shadow[i]._name, vrt);
	}

	{
		Vrt vrt(0, 0, 128, 96, 0);

		background(vrt);
		vrt.putDibWithShadow(makeDib(typeRb, rb, 24, 10, 10, 10));
		emit("shadow_nofade", vrt);
	}

	{
		Vrt vrt(16, 40, 64, 48, Vrt::kFlagOrigin);

		vrt.setFadeTable(&fade);
		vrt.setFadeRatio(0.3f);
		background(vrt);
		vrt.putDibWithShadow(makeDib(typeCb, cb, 21, 9, 6, 6, 0x1000000));
		emit("shadow_origin", vrt);
	}

	const Common::Array<byte> texture = makeTexture(256);

	struct RotateCase {
		const char *_name;
		bool _fade;
		float _ratio;
		int _x;
		int _y;
		int _degrees;
		int _w;
		int _h;
		int _clip[4];
		bool _origin;
	};
	const RotateCase rotate[] = {
		{"rot_plain", false, 1.0f, 20, 20, 30, 256, 256, {0, 0, 0, 0}, false},
		{"rot_zero", false, 1.0f, 20, 20, 0, 256, 256, {0, 0, 0, 0}, false},
		{"rot_90", false, 1.0f, 20, 20, 90, 256, 256, {0, 0, 0, 0}, false},
		{"rot_200", false, 1.0f, 20, 20, 200, 256, 256, {0, 0, 0, 0}, false},
		{"rot_fade", true, 0.5f, 20, 20, 77, 256, 256, {0, 0, 0, 0}, false},
		{"rot_small", false, 1.0f, 30, 40, 123, 100, 60, {0, 0, 0, 0}, false},
		{"rot_odd", true, 0.25f, 10, 10, 300, 99, 151, {0, 0, 0, 0}, false},
		{"rot_clip_left_top", false, 1.0f, -40, -30, 45, 256, 256, {0, 0, 0, 0}, false},
		{"rot_clip_right_bottom", false, 1.0f, 100, 90, 10, 256, 256, {0, 0, 0, 0}, false},
		{"rot_cliprect", false, 1.0f, 20, 20, 60, 256, 256, {50, 40, 200, 180}, false},
		{"rot_outside", false, 1.0f, 400, 20, 60, 256, 256, {0, 0, 0, 0}, false},
		{"rot_origin", true, 0.7f, 5, 5, 33, 120, 120, {0, 0, 0, 0}, true},
		{"rot_tiny", false, 1.0f, 50, 50, 17, 3, 2, {0, 0, 0, 0}, false}
	};

	for (uint i = 0; i < ARRAYSIZE(rotate); i++) {
		const RotateCase &c = rotate[i];
		Vrt vrt(c._origin ? 16 : 0, c._origin ? 40 : 0, c._origin ? 200 : 300, c._origin ? 160 : 300, c._origin ? Vrt::kFlagOrigin : 0);
		float cs[2];

		if (c._fade) {
			vrt.setFadeTable(&fade);
			vrt.setFadeRatio(c._ratio);
		}

		background(vrt);

		if (c._clip[2])
			vrt.setClipRect(c._clip[0], c._clip[1], c._clip[2], c._clip[3]);

		ngiGetSinCos(c._degrees * 0.017453294, cs);
		vrt.rotateImageOld(texture.data(), texture.size(), 256, 0, c._x, c._y, cs, c._w, c._h);
		emit(c._name, vrt);
	}

	debug("DT nbngi32check %s", ngiFixedMemMaxBlock() > 0 ? "memory ok" : "memory FAILED");
}

// ---- the data: dttest=nbload, every scene of the project is read to its last byte ----

struct LoadTotals {
	uint _scenes = 0;
	uint _failed = 0;
	uint _ani = 0;
	uint _statics = 0;
	uint _movements = 0;
	uint _phases = 0;
	uint _queues = 0;
	uint _commands = 0;
	uint _pictures = 0;
	uint _leftover = 0;
	uint _pictureFiles = 0;
	uint _badPictures = 0;
	uint _aniFiles = 0;
	uint _movFiles = 0;
	uint _quFiles = 0;
};

void selfTestNbLoad() {
	Newbarmalei::Game *game = Newbarmalei::activeGame();
	GameLoader *loader = g_ngi->_gameLoader.get();

	if (!game || !loader || !loader->_gameProject) {
		debug("DT nbload FAILED: no game");

		return;
	}

	LoadTotals totals;

	game->dropQueues();

	for (SceneTagList::const_iterator it = loader->_gameProject->_sceneTagList->begin(); it != loader->_gameProject->_sceneTagList->end(); ++it) {
		const int id = it->_sceneId;

		totals._scenes++;

		if (!loader->loadScene(id)) {
			totals._failed++;
			debug("DT nbload scene %d FAILED", id);

			continue;
		}

		SceneTag *tag = nullptr;
		loader->getSceneTagBySceneId(id, &tag);
		Scene *scene = tag->_scene;
		uint statics = 0;
		uint movements = 0;
		uint phases = 0;
		uint commands = 0;

		for (uint i = 0; i < scene->_aniObjects.size(); i++) {
			const AniObject *ani = scene->_aniObjects[i];

			statics += ani->_staticsList.size();
			movements += ani->_movements.size();

			for (uint j = 0; j < ani->_movements.size(); j++)
				phases += ani->_movements[j]->_phases.size();
		}

		for (uint i = 0; i < scene->_messageQueues.size(); i++)
			commands += scene->_messageQueues[i]->getCount();

		// the members of the library of the scene: the files of the records the scene has read
		Common::ArchiveMemberList members;
		uint aniFiles = 0;
		uint movFiles = 0;
		uint quFiles = 0;

		scene->_libHandle->listMembers(members);

		for (Common::ArchiveMemberList::const_iterator m = members.begin(); m != members.end(); ++m) {
			const Common::String name = (*m)->getName();

			aniFiles += name.hasSuffixIgnoreCase(".ani");
			movFiles += name.hasSuffixIgnoreCase(".mov");
			quFiles += name.hasSuffixIgnoreCase(".qu");
		}

		// the pictures: the trailer of 32 bytes tells the kind (RB, CB) and the size of the picture
		uint pictureFiles = 0;
		uint badPictures = 0;

		for (Common::ArchiveMemberList::const_iterator m = members.begin(); m != members.end(); ++m) {
			const Common::String name = (*m)->getName();
			const uint dot = name.findLastOf('.');
			const Common::String ext = dot == Common::String::npos ? Common::String() : name.substr(dot + 1);

			if (ext.empty() || !(ext.equalsIgnoreCase("dib") || Common::isDigit(ext[0])))
				continue;

			Common::ScopedPtr<Common::SeekableReadStream> stream((*m)->createReadStream());
			Common::Array<byte> bytes(stream->size());
			Dib16 dib;

			stream->read(bytes.data(), bytes.size());
			pictureFiles++;

			if (!realDib(bytes, dib) || dib._width <= 0 || dib._height <= 0)
				badPictures++;
		}

		// the records are read again from their files: nothing may be left after the last field
		uint leftover = 0;

		g_ngi->_currArchive = scene->_libHandle.get();

		for (Common::ArchiveMemberList::const_iterator m = members.begin(); m != members.end(); ++m) {
			const Common::String name = (*m)->getName();

			if (name.hasSuffixIgnoreCase(".ani")) {
				Common::ScopedPtr<Common::SeekableReadStream> stream((*m)->createReadStream());
				MfcArchive archive(stream.get());
				Common::ScopedPtr<AniObject> ani(new AniObject());

				ani->load(archive);
				leftover += archive.size() != archive.pos();
			} else if (name.hasSuffixIgnoreCase(".mov") && name.size() == 12) {
				const int aniId = atoi(name.substr(0, 4).c_str());
				AniObject *owner = nullptr;

				for (uint i = 0; i < scene->_aniObjects.size(); i++) {
					if (scene->_aniObjects[i]->_id == aniId)
						owner = scene->_aniObjects[i];
				}

				if (!owner) {
					leftover++;

					continue;
				}

				Common::ScopedPtr<Common::SeekableReadStream> stream((*m)->createReadStream());
				MfcArchive archive(stream.get());
				Common::ScopedPtr<Movement> mov(new Movement());

				mov->load(archive, owner);
				leftover += archive.size() != archive.pos();
			} else if (name.hasSuffixIgnoreCase(".qu")) {
				Common::ScopedPtr<Common::SeekableReadStream> stream((*m)->createReadStream());
				MfcArchive archive(stream.get());
				Common::ScopedPtr<MessageQueue> queue(new MessageQueue());

				archive.readUint16LE();
				queue->load(archive);
				leftover += archive.size() != archive.pos();
			}
		}

		g_ngi->_currArchive = nullptr;
		totals._leftover += leftover;

		if (leftover)
			debug("DT nbload scene %d records with bytes left: %u", id, leftover);

		totals._pictureFiles += pictureFiles;
		totals._badPictures += badPictures;

		if (badPictures)
			debug("DT nbload scene %d pictures with a bad trailer: %u of %u", id, badPictures, pictureFiles);

		totals._aniFiles += aniFiles;
		totals._movFiles += movFiles;
		totals._quFiles += quFiles;

		if (aniFiles != scene->_aniObjects.size() || movFiles != movements || quFiles != scene->_messageQueues.size())
			debug("DT nbload scene %d files differ: ani %u mov %u qu %u", id, aniFiles, movFiles, quFiles);

		totals._ani += scene->_aniObjects.size();
		totals._statics += statics;
		totals._movements += movements;
		totals._phases += phases;
		totals._queues += scene->_messageQueues.size();
		totals._commands += commands;
		totals._pictures += scene->_pictureObjects.size();

		debug("DT nbload scene %d ani %u statics %u mov %u phases %u qu %u cmd %u pic %u", id, scene->_aniObjects.size(), statics, movements, phases,
			scene->_messageQueues.size(), commands, scene->_pictureObjects.size());
	}

	debug("DT nbload total scenes %u failed %u ani %u statics %u mov %u phases %u qu %u cmd %u pic %u", totals._scenes, totals._failed, totals._ani,
		totals._statics, totals._movements, totals._phases, totals._queues, totals._commands, totals._pictures);
	debug("DT nbload files ani %u mov %u qu %u pictures %u bad %u leftover %u", totals._aniFiles, totals._movFiles, totals._quFiles,
		totals._pictureFiles, totals._badPictures, totals._leftover);
	// the cue lists of the movies (.fls) in the folder
	Common::FSNode folder(ConfMan.getPath("path"));
	Common::FSList files;
	uint cueFiles = 0;
	uint cues = 0;
	uint cueBad = 0;

	folder.getChildren(files, Common::FSNode::kListFilesOnly);

	for (uint i = 0; i < files.size(); i++) {
		if (!files[i].getName().hasSuffixIgnoreCase(".fls"))
			continue;

		Common::ScopedPtr<Common::SeekableReadStream> stream(files[i].createReadStream());
		Common::Array<Newbarmalei::FlsCue> list;

		cueFiles++;

		if (!stream || !Newbarmalei::loadFlsCues(*stream, list) || stream->pos() != stream->size())
			cueBad++;

		cues += list.size();
	}

	debug("DT nbload fls files %u cues %u bad %u", cueFiles, cues, cueBad);

	// the fade tables and a font: the tables of the library, the glyphs go to a context of the display
	for (int i = 0; i < 2; i++) {
		const char *library = i ? "fadel.nl" : "fade.nl";

		debug("DT nbload fade %s %s tables %d", library, game->loadFadeTables(library) ? "ok" : "FAILED", game->_fade.count());
	}

	{
		SceneTag *tag = nullptr;

		if (loader->getSceneTagBySceneId(135, &tag) >= 0 && tag->_scene) {
			Common::Array<byte> font = readMember("0135.nl", "SMALL.NFT");
			const Common::Rect text = game->_top->textOut(font, "AaBb", 4, 4, 4);

			debug("DT nbload font bytes %u glyphs %d x %d text %d x %d", font.size(), font.size() > 12 ? READ_LE_UINT32(&font[8]) : 0,
				font.size() > 12 ? READ_LE_UINT32(&font[12]) : 0, text.width(), text.height());
		}
	}

	debug("DT nbload texts fixed %u riddles %u base %u heroes %u difficulty %d progress %d", game->_texts.fixedCount(), game->_texts.riddleCount(),
		game->_texts.riddleBase(), game->_heroes.count(), game->_difficulty, game->_progress);
}

// ---- the scenes: dttest=nbscenes, every scene is entered and drawn once ----

// dttest=nbscenes:12,15 writes PNG files of those scenes, nbscenes:all of every scene
bool wantsShot(const Common::String &shotList, int id) {
	if (shotList.empty())
		return false;

	const Common::String text = Common::String::format(",%s,", shotList.c_str());

	return text.contains(Common::String::format(",%d,", id)) || text.contains(",all,");
}

void saveShot(Newbarmalei::Game &game, int id) {
	Common::String name = Common::String::format("nb_scene_%d.png", id);
	Common::FSNode dir(ConfMan.getPath("savepath"));
	Common::ScopedPtr<Common::WriteStream> out(dir.getChild(name).createWriteStream());

	if (out)
		Image::writePNG(*out, game._play->surface().rawSurface(), &game._colors[0][0], 256);
}

void selfTestNbScenes(const Common::String &shotList) {
	Newbarmalei::Game *game = Newbarmalei::activeGame();
	GameLoader *loader = g_ngi->_gameLoader.get();

	if (!game || !loader || !loader->_gameProject) {
		debug("DT nbscenes FAILED: no game");

		return;
	}

	uint count = 0;
	uint failed = 0;
	uint32 all = 0x811C9DC5;

	game->dropQueues();

	for (SceneTagList::const_iterator it = loader->_gameProject->_sceneTagList->begin(); it != loader->_gameProject->_sceneTagList->end(); ++it) {
		const int id = it->_sceneId;

		count++;

		if (!loader->loadScene(id)) {
			failed++;
			debug("DT nbscenes scene %d FAILED", id);

			continue;
		}

		SceneTag *tag = nullptr;
		loader->getSceneTagBySceneId(id, &tag);
		Newbarmalei::Scene *scene = static_cast<Newbarmalei::Scene *>(tag->_scene);

		g_ngi->_sceneRect = Common::Rect(0, 0, 799, 479);
		scene->reset();
		game->_ctx = game->_play.get();
		game->_ctx->rectangle(0, 0, 0, 799, 479);

		const byte *colors = scene->colors();

		if (colors)
			game->setPalette(colors);

		scene->render();

		const uint32 hash = contextHash(*game->_play);

		all = (all ^ hash) * 0x01000193;
		debug("DT nbscenes scene %d pictures %u ani %u shadows %d palette %d hash %08x", id, scene->_pictureObjects.size(), scene->_aniObjects.size(),
			scene->findShadow(100) ? 1 : 0, colors ? 1 : 0, hash);

		if (wantsShot(shotList, id))
			saveShot(*game, id);

		delete tag->_scene;
		tag->_scene = nullptr;
		tag->_initialized = false;
	}

	// the loop freed the scenes of the game too
	game->_scene = nullptr;
	game->_status = nullptr;

	debug("DT nbscenes total %u failed %u hash %08x", count, failed, all);
}

// ---- the stages: dttest=nbstages, the table of the steps, every stage entered, game.lvl ----

void selfTestNbStages() {
	Newbarmalei::Game *game = Newbarmalei::activeGame();

	if (!game) {
		debug("DT nbstages FAILED: no game");

		return;
	}

	uint failed = 0;

	// the story from the start to the last step
	game->_step = -1;
	game->advance(1);

	for (int i = 0; i < Newbarmalei::Game::kSteps; i++) {
		const int scene = game->_scene ? game->_scene->_sceneId : 0;

		debug("DT nbstages walk step %d stage %d scene %d music %d prev %d load %d", game->_step, game->_stage, scene, game->musicTrack(), game->_prevStep,
			game->_loadScreen ? 1 : 0);

		if (!game->_scene)
			failed++;

		game->advance(-1);
	}

	// every start of a run through the first steps of the story
	for (int start = 1; start <= 23; start++) {
		game->_step = -1;
		game->advance(start);

		const int scene = game->_scene ? game->_scene->_sceneId : 0;

		debug("DT nbstages start %d step %d stage %d scene %d music %d prev %d pace %d", start, game->_step, game->_stage, scene, game->musicTrack(),
			game->_prevStep, game->_sound._ticksPerSecond);

		if (!game->_scene)
			failed++;
	}

	// game.lvl: written by the progress, read by a new game
	game->_difficulty = 2;
	game->_progress = 11;
	game->saveProgress();

	Newbarmalei::Game other;

	other.init();
	debug("DT nbstages game.lvl difficulty %d progress %d (written 2 11)", other._difficulty, other._progress);

	if (other._difficulty != 2 || other._progress != 11)
		failed++;

	debug("DT nbstages failed %u", failed);
}

// ---- the queues: dttest=nbqueues, the commands run and the parents go on ----

Common::Array<int> *queueTrace = nullptr;

void recordMessage(Newbarmalei::Game &game, Message *message) {
	if (queueTrace)
		queueTrace->push_back(message->_cmd);
}

Common::String traceText(const Common::Array<int> &trace) {
	Common::String text;

	for (uint i = 0; i < trace.size(); i++) {
		if (i)
			text += ",";

		text += Common::String::format("%d", trace[i]);
	}

	return text.empty() ? Common::String("-") : text;
}

// a queue of messages: the kinds with their wait flag
MessageQueue *makeQueue(int dataId, const int *kinds, const int *waits, uint count) {
	MessageQueue *queue = new MessageQueue(dataId);

	for (uint i = 0; i < count; i++) {
		Command *command = new Command(0, 17, kinds[i], 0, 0, 0, waits[i], 0, 0, 0);

		queue->addCommandToEnd(command);
	}

	g_ngi->_globalMessageQueueList->addMessageQueue(queue);

	return queue;
}

void reportQueue(const char *scenario, const char *step, const Common::Array<int> &trace, int id, const char *name) {
	MessageQueue *queue = g_ngi->_globalMessageQueueList->getMessageQueueById(id);

	if (queue)
		debug("DT nbqueues %s %s %s trace=%s counter=%d finished=%d parent=%d commands=%u", scenario, step, name, traceText(trace).c_str(), queue->_counter,
			queue->_isFinished, queue->_parId, queue->getCount());
	else
		debug("DT nbqueues %s %s %s trace=%s gone", scenario, step, name, traceText(trace).c_str());
}

void selfTestNbQueues() {
	Newbarmalei::Game *game = Newbarmalei::activeGame();

	if (!game) {
		debug("DT nbqueues FAILED: no game");

		return;
	}

	Common::Array<int> trace;
	GlobalMessageQueueList *list = g_ngi->_globalMessageQueueList.get();
	Newbarmalei::MessageHandler saved = game->_handler;

	queueTrace = &trace;
	game->_handler = recordMessage;

	{
		// the commands do not wait: all of them run, then the queue is finished
		const int kinds[] = { 11, 12, 13 };
		const int waits[] = { 0, 0, 0 };
		MessageQueue *queue = makeQueue(1001, kinds, waits, 3);
		const int id = queue->_listId;

		queue->next();
		reportQueue("S1", "run", trace, id, "A");
		list->deleteQueueById(id);
	}

	trace.clear();

	{
		// the commands wait for update
		const int kinds[] = { 21, 22, 23 };
		const int waits[] = { 1, 1, 0 };
		MessageQueue *queue = makeQueue(1002, kinds, waits, 3);
		const int id = queue->_listId;

		queue->next();
		reportQueue("S2", "step0", trace, id, "A");
		queue->update();
		reportQueue("S2", "step1", trace, id, "A");
		queue->update();
		reportQueue("S2", "step2", trace, id, "A");
		list->deleteQueueById(id);
	}

	for (int flag = 0; flag < 2; flag++) {
		// a parent queue goes on when the child is finished (flag 0) or has no waiting children (flag 1)
		trace.clear();

		const int parentKinds[] = { 31 + 20 * flag, 32 + 20 * flag };
		const int parentWaits[] = { 1, 0 };
		const int childKinds[] = { 41 + 20 * flag };
		const int childWaits[] = { 0 };
		MessageQueue *parent = makeQueue(1003, parentKinds, parentWaits, 2);
		const int parentId = parent->_listId;
		MessageQueue *child = makeQueue(1004, childKinds, childWaits, 1);
		const int childId = child->_listId;
		const char *scenario = flag ? "S4" : "S3";

		child->_parId = parentId;
		child->_flag1 = flag;
		parent->next();
		reportQueue(scenario, "parent", trace, parentId, "P");
		child->next();
		reportQueue(scenario, "child", trace, parentId, "P");
		reportQueue(scenario, "child", trace, childId, "C");

		if (flag) {
			parent->update();
			reportQueue(scenario, "parent2", trace, parentId, "P");
		}

		list->deleteQueueById(childId);
		list->deleteQueueById(parentId);
	}

	{
		// the list that deletes the parents
		trace.clear();

		const int parentKinds[] = { 71 };
		const int parentWaits[] = { 1 };
		const int childKinds[] = { 81 };
		const int childWaits[] = { 0 };
		MessageQueue *parent = makeQueue(1005, parentKinds, parentWaits, 1);
		const int parentId = parent->_listId;
		MessageQueue *child = makeQueue(1006, childKinds, childWaits, 1);
		const int childId = child->_listId;

		child->_parId = parentId;
		list->_deleteParent = true;
		parent->next();
		child->next();
		reportQueue("S5", "child", trace, parentId, "P");
		reportQueue("S5", "child", trace, childId, "C");
		list->_deleteParent = false;
		list->deleteQueueById(childId);
	}

	{
		// the picker gives each number once in a round
		Newbarmalei::RandomPicker picker(10);
		bool good = true;

		for (int round = 0; round < 3; round++) {
			int seen[10] = {};

			for (int i = 0; i < 10; i++) {
				const int number = picker.pick();

				if (number < 0 || number > 9 || seen[number]++)
					good = false;
			}
		}

		debug("DT nbpicker rounds 3 permutations %d", good);
	}

	queueTrace = nullptr;
	game->_handler = saved;
	debug("DT nbqueues done");
}

// ---- the motion: dttest=nbmotion, every movement of every animation runs end to end ----

Common::Array<int> *motionKinds = nullptr;

void recordKind(Newbarmalei::Game &game, Message *message) {
	if (motionKinds)
		motionKinds->push_back(message->_cmd);
}

void selfTestNbMotion() {
	Newbarmalei::Game *game = Newbarmalei::activeGame();
	GameLoader *loader = g_ngi->_gameLoader.get();

	if (!game || !loader || !loader->_gameProject) {
		debug("DT nbmotion FAILED: no game");

		return;
	}

	Common::Array<int> kinds;
	Newbarmalei::MessageHandler saved = game->_handler;
	uint total = 0;
	uint failed = 0;

	motionKinds = &kinds;
	game->_handler = recordKind;

	// a queue that starts a movement and waits for its end: the next message comes when it stops
	if (game->_scene) {
		for (uint a = 0; a < game->_scene->_aniObjects.size(); a++) {
			AniObject *ani = static_cast<AniObject *>(game->_scene->_aniObjects[a]);
			Movement *movement = nullptr;

			for (uint m = 0; m < ani->_movements.size() && !movement; m++) {
				if (ani->_movements[m]->_prevStatic && ani->_movements[m]->_nextStatic)
					movement = ani->_movements[m];
			}

			if (!movement)
				continue;

			Newbarmalei::Ani::reset(ani);
			ani->setCurStatics(movement->_prevStatic);
			kinds.clear();

			MessageQueue *queue = new MessageQueue(1010);
			Command *start = new Command(ani->_id, 1, movement->_id, 0, 0, 0, 1, 0, 0, 0);
			Command *after = new Command(0, 17, 99, 0, 0, 0, 0, 0, 0, 0);

			start->_param = ani->_copyId;
			queue->addCommandToEnd(start);
			queue->addCommandToEnd(after);
			g_ngi->_globalMessageQueueList->addMessageQueue(queue);

			const int queueId = queue->_listId;

			queue->next();

			const bool waits = kinds.size() == 1 && kinds[0] == 1011 && g_ngi->_globalMessageQueueList->getMessageQueueById(queueId);

			for (uint turns = 0; (ani->_flags & 1) && turns < 5000; turns++)
				Newbarmalei::Ani::update(ani);

			debug("DT nbmotion queue scene %d ani %d movement %d waits %d messages %s", game->_scene->_sceneId, ani->_id, movement->_id, waits, traceText(kinds).c_str());

			if (!waits || kinds.size() != 3 || kinds[1] != 1012 || kinds[2] != 99)
				failed++;

			Newbarmalei::Ani::reset(ani);
			break;
		}
	}

	game->dropQueues();

	for (SceneTagList::const_iterator it = loader->_gameProject->_sceneTagList->begin(); it != loader->_gameProject->_sceneTagList->end(); ++it) {
		const int id = it->_sceneId;

		if (!loader->loadScene(id))
			continue;

		SceneTag *tag = nullptr;
		loader->getSceneTagBySceneId(id, &tag);
		Scene *scene = tag->_scene;
		uint sceneRuns = 0;
		uint sceneFailed = 0;
		uint frames = 0;

		for (uint a = 0; a < scene->_aniObjects.size(); a++) {
			AniObject *ani = static_cast<AniObject *>(scene->_aniObjects[a]);

			for (uint m = 0; m < ani->_movements.size(); m++) {
				Movement *movement = ani->_movements[m];

				if (!movement->_prevStatic || !movement->_nextStatic)
					continue;

				Newbarmalei::Ani::reset(ani);
				ani->setCurStatics(movement->_prevStatic);
				ani->setPos(300, 300);
				ani->_flags |= 4;
				kinds.clear();
				sceneRuns++;

				if (!Newbarmalei::Ani::startAnim(ani, movement->_id, 0)) {
					sceneFailed++;
					debug("DT nbmotion scene %d ani %d movement %d FAILED: does not start", id, ani->_id, movement->_id);

					continue;
				}

				uint turns = 0;

				while ((ani->_flags & 1) && turns < 5000) {
					Newbarmalei::Ani::update(ani);
					turns++;
				}

				frames += turns;

				const bool stopped = !(ani->_flags & 1);
				const bool ends = ani->currStatics() == movement->_nextStatic;
				const bool messages = kinds.size() >= 2 && kinds.front() == 1011 && kinds.back() == 1012;

				if (!stopped || !ends || !messages || ani->currMovement()) {
					sceneFailed++;
					debug("DT nbmotion scene %d ani %d movement %d FAILED: stopped %d statics %d messages %d turns %u", id, ani->_id, movement->_id,
						stopped, ends, messages, turns);
				}

				Newbarmalei::Ani::reset(ani);
			}
		}

		debug("DT nbmotion scene %d runs %u failed %u turns %u", id, sceneRuns, sceneFailed, frames);

		total += sceneRuns;
		failed += sceneFailed;
		delete tag->_scene;
		tag->_scene = nullptr;
		tag->_initialized = false;
	}

	// the loop freed the scenes of the game too
	game->_scene = nullptr;
	game->_status = nullptr;

	motionKinds = nullptr;
	game->_handler = saved;
	debug("DT nbmotion total %u failed %u", total, failed);
}

// ---- the hit test: dttest=nbhit, the points of the animations and pictures of the scene ----

void selfTestNbHit() {
	Newbarmalei::Game *game = Newbarmalei::activeGame();
	GameLoader *loader = g_ngi->_gameLoader.get();

	if (!game || !loader || !loader->_gameProject) {
		debug("DT nbhit FAILED: no game");

		return;
	}

	uint totalHits = 0;
	uint totalWrong = 0;

	game->dropQueues();

	for (SceneTagList::const_iterator it = loader->_gameProject->_sceneTagList->begin(); it != loader->_gameProject->_sceneTagList->end(); ++it) {
		const int id = it->_sceneId;

		if (!loader->loadScene(id))
			continue;

		SceneTag *tag = nullptr;
		loader->getSceneTagBySceneId(id, &tag);

		if (tag->_scene == game->_scene || tag->_scene == game->_status)
			continue;

		Newbarmalei::Scene *scene = static_cast<Newbarmalei::Scene *>(tag->_scene);
		uint anis = 0;
		uint hits = 0;
		uint wrong = 0;

		g_ngi->_sceneRect = Common::Rect(0, 0, 799, 479);
		scene->reset();

		// the animations stand at one point with their first statics, each is hit at its first solid spot
		for (uint i = 0; i < scene->_aniObjects.size(); i++) {
			AniObject *ani = static_cast<AniObject *>(scene->_aniObjects[i]);

			if (ani->_staticsList.empty())
				continue;

			Statics *statics = ani->_staticsList[0];

			ani->setCurStatics(statics);
			ani->setPos(300, 300);
			ani->_flags |= 4;
			anis++;

			const Dims size = statics->getTexture()->getDimensions();
			bool found = false;

			for (int y = 0; y < size.y && !found; y += 4) {
				for (int x = 0; x < size.x && !found; x += 4) {
					int objectId = 0;
					const int px = ani->pivotX() - statics->_someX + x;
					const int py = ani->pivotY() - statics->_someY + y;

					if (!scene->aniPixelAt(ani, px, py, objectId))
						continue;

					found = true;
					hits++;

					if (!scene->hitTest(px, py, nullptr))
						wrong++;
				}
			}
		}

		debug("DT nbhit scene %d anis %u hits %u wrong %u", id, anis, hits, wrong);

		totalHits += hits;
		totalWrong += wrong;
		delete tag->_scene;
		tag->_scene = nullptr;
		tag->_initialized = false;
	}

	// the loop freed the scenes of the game too
	game->_scene = nullptr;
	game->_status = nullptr;

	debug("DT nbhit total hits %u wrong %u", totalHits, totalWrong);
}

} // End of anonymous namespace

bool selfTestNbScenes6(const Common::String &tool);
bool selfTestNbScenes5(const Common::String &tool);
bool selfTestNbScenes3(const Common::String &tool);
bool selfTestNbScenes2(const Common::String &tool);
bool selfTestNbScenes4(const Common::String &tool);
bool selfTestNbScenes1(const Common::String &tool);

void selfTestNewbarmalei(const Common::String &tool) {
	if (tool == "nbngi32")
		selfTestNbNgi32();
	else if (tool == "nbstages")
		selfTestNbStages();
	else if (tool == "nbqueues")
		selfTestNbQueues();
	else if (tool == "nbmotion")
		selfTestNbMotion();
	else if (tool == "nbhit")
		selfTestNbHit();
	else if (tool.hasPrefix("nbscenes")) {
		selfTestNbScenes(tool.size() > 9 ? Common::String(tool.c_str() + 9) : Common::String());
	} else if (tool == "nbload")
		selfTestNbLoad();
	else if (!selfTestNbAudio(tool) && !selfTestNbShell(tool) && !selfTestNbState(tool) && !selfTestNbCore(tool) &&
			!selfTestNbTools(tool) && !selfTestNbVrt(tool) && !selfTestNbScenes6(tool) && !selfTestNbScenes5(tool) && !selfTestNbScenes3(tool) && !selfTestNbScenes2(tool) && !selfTestNbScenes4(tool) && !selfTestNbScenes1(tool))
		debug("DT nb: unknown test %s", tool.c_str());
}

} // namespace DT
} // namespace NGI
