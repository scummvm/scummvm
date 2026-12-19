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
#include "common/ptr.h"
#include "common/stream.h"
#include "common/util.h"

#include "ngi/ngi.h"
#include "ngi/ngi32vrt.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"

namespace NGI {
namespace DT {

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
	uint _faFiles = 0;
	uint _faLists = 0;
	uint _faEntries = 0;
};

// every scene of the project is read to its last byte: the lines carry the prefix of the game
bool selfTestProjectScenes(const char *prefix, uint *sceneCount, uint *faLists) {
	GameLoader *loader = g_ngi->_gameLoader.get();
	LoadTotals totals;

	for (SceneTagList::const_iterator it = loader->_gameProject->_sceneTagList->begin(); it != loader->_gameProject->_sceneTagList->end(); ++it) {
		const int id = it->_sceneId;

		totals._scenes++;

		if (!loader->loadScene(id)) {
			totals._failed++;
			debug("DT %s scene %d FAILED", prefix, id);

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
		uint faFiles = 0;

		scene->_libHandle->listMembers(members);

		for (Common::ArchiveMemberList::const_iterator m = members.begin(); m != members.end(); ++m) {
			const Common::String name = (*m)->getName();

			aniFiles += name.hasSuffixIgnoreCase(".ani");
			movFiles += name.hasSuffixIgnoreCase(".mov");
			quFiles += name.hasSuffixIgnoreCase(".qu");
			faFiles += name.hasSuffixIgnoreCase(".fa");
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
			} else if (name.hasSuffixIgnoreCase(".fa")) {
				Common::ScopedPtr<Common::SeekableReadStream> stream((*m)->createReadStream());
				MfcArchive archive(stream.get());
				Common::ScopedPtr<Fa> fa(new Fa());

				fa->load(archive);
				leftover += archive.size() != archive.pos();
			}
		}

		g_ngi->_currArchive = nullptr;
		totals._leftover += leftover;

		if (leftover)
			debug("DT %s scene %d records with bytes left: %u", prefix, id, leftover);

		totals._pictureFiles += pictureFiles;
		totals._badPictures += badPictures;

		if (badPictures)
			debug("DT %s scene %d pictures with a bad trailer: %u of %u", prefix, id, badPictures, pictureFiles);

		totals._aniFiles += aniFiles;
		totals._movFiles += movFiles;
		totals._quFiles += quFiles;
		totals._faFiles += faFiles;
		totals._faLists += scene->_faObjects.size();

		for (uint i = 0; i < scene->_faObjects.size(); i++)
			totals._faEntries += scene->_faObjects[i]->_entries.size();

		if (faFiles != scene->_faObjects.size())
			debug("DT %s scene %d fa files differ: files %u lists %u", prefix, id, faFiles, (uint)scene->_faObjects.size());

		if (aniFiles != scene->_aniObjects.size() || movFiles != movements || quFiles != scene->_messageQueues.size())
			debug("DT %s scene %d files differ: ani %u mov %u qu %u", prefix, id, aniFiles, movFiles, quFiles);

		totals._ani += scene->_aniObjects.size();
		totals._statics += statics;
		totals._movements += movements;
		totals._phases += phases;
		totals._queues += scene->_messageQueues.size();
		totals._commands += commands;
		totals._pictures += scene->_pictureObjects.size();

		debug("DT %s scene %d ani %u statics %u mov %u phases %u qu %u cmd %u pic %u", prefix, id, scene->_aniObjects.size(), statics, movements, phases,
			scene->_messageQueues.size(), commands, scene->_pictureObjects.size());
	}

	debug("DT %s total scenes %u failed %u ani %u statics %u mov %u phases %u qu %u cmd %u pic %u", prefix, totals._scenes, totals._failed, totals._ani,
		totals._statics, totals._movements, totals._phases, totals._queues, totals._commands, totals._pictures);
	debug("DT %s files ani %u mov %u qu %u pictures %u bad %u leftover %u", prefix, totals._aniFiles, totals._movFiles, totals._quFiles,
		totals._pictureFiles, totals._badPictures, totals._leftover);

	if (totals._faFiles || totals._faLists)
		debug("DT %s fa files %u lists %u entries %u", prefix, totals._faFiles, totals._faLists, totals._faEntries);

	if (sceneCount)
		*sceneCount = totals._scenes;

	if (faLists)
		*faLists = totals._faLists;

	return !totals._failed && !totals._badPictures && !totals._leftover && totals._faFiles == totals._faLists;
}

// the cue lists of the movies (.fls) in the folder of the game
void selfTestFlsFiles(const char *prefix) {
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

	debug("DT %s fls files %u cues %u bad %u", prefix, cueFiles, cues, cueBad);
}

} // namespace DT
} // namespace NGI
