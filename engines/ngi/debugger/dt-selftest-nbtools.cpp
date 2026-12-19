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
#include "common/debug.h"
#include "common/hashmap.h"
#include "common/ptr.h"

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/newbarmalei/module.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/debugger/dt-animations-data.h"
#include "ngi/debugger/dt-archives-data.h"
#include "ngi/debugger/dt-graphics-data.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-scenedesign-data.h"
#include "ngi/debugger/dt-sounds-data.h"

namespace NGI {
namespace DT {

// The five tools on the data of New Barmalei; a failed check prints "check ... FAILED"

namespace {

uint32 fnvStep(uint32 hash, uint32 value) {
	for (int i = 0; i < 4; i++)
		hash = (hash ^ ((value >> (8 * i)) & 0xff)) * 0x01000193;

	return hash;
}

struct Checks {
	uint _failed = 0;
	uint _done = 0;

	void check(const char *tool, const char *what, bool ok) {
		_done++;

		if (!ok) {
			_failed++;
			debug("DT %s check %s FAILED", tool, what);
		}
	}
};

// every scene of the project is read with the loader of the game
uint loadAllScenes(Newbarmalei::Game &game) {
	GameLoader *loader = g_ngi->_gameLoader.get();
	uint loaded = 0;

	for (SceneTagList::const_iterator it = loader->_gameProject->_sceneTagList->begin(); it != loader->_gameProject->_sceneTagList->end(); ++it) {
		if (game.sceneById(it->_sceneId))
			loaded++;
	}

	return loaded;
}

Scene *sceneOfTag(const SceneTag &tag) {
	return tag._scene && tag._initialized ? tag._scene : nullptr;
}

// ---- Archives ----

void testArchives(Checks &checks) {
	ArchiveIndex &index = sharedArchiveIndex();
	uint broken = 0;
	uint outside = 0;
	uint movies = 0;
	uint movieFrames = 0;
	uint sceneArchives = 0;
	uint soundArchives = 0;
	uint others = 0;
	uint sceneOther = 0;
	uint kinds[kFileKindCount] = {};

	for (uint i = 0; i < index.size(); i++) {
		const ArchiveInfo &info = index.at(i);

		broken += info._broken;
		outside += info._outside;

		for (int k = 0; k < kFileKindCount; k++)
			kinds[k] += info._kindCount[k];

		if (info._group.hasPrefix("Movies")) {
			Common::Array<byte> script;
			uint ngb = 0;
			uint frames = 0;
			uint scripts = 0;

			for (uint f = 0; f < info._files.size(); f++) {
				if (info._files[f]._name.hasSuffixIgnoreCase(".ngb"))
					ngb++;

				if (info._files[f]._name.hasSuffixIgnoreCase(".scr")) {
					scripts++;

					if (index.readMember(i, info._files[f]._name, script) && script.size() >= 12 && !memcmp(&script[4], "Movi", 4))
						frames = READ_LE_UINT32(&script[8]);
				}
			}

			movies++;
			movieFrames += frames;
			debug("DT nbarchives movie %s members %u ngb %u frames %u", info._name.c_str(), info._files.size(), ngb, frames);
			checks.check("nbarchives", "a movie has one script", scripts == 1);
		} else if (info._soundLib) {
			soundArchives++;
		} else if (info._group.hasPrefix("Scene")) {
			sceneArchives++;
			sceneOther += info._kindCount[kFileOther];

			// the archive of a scene has one .SC and the picture of its palette
			checks.check("nbarchives", "a scene archive has one scene file", info._kindCount[kFileScene] == 1);
		} else {
			others++;
		}
	}

	debug("DT nbarchives total archives %u files %u broken %u outside %u", index.size(), index.totalFiles(), broken, outside);
	debug("DT nbarchives groups scene %u sound %u movie %u other %u, movie frames %u, members of a scene archive of no kind %u", sceneArchives, soundArchives, movies,
		others, movieFrames, sceneOther);

	Common::String text;

	for (int k = 0; k < kFileKindCount; k++) {
		if (kinds[k])
			text += Common::String::format(" %s=%u", fileKindName((FileKind)k), kinds[k]);
	}

	debug("DT nbarchives kinds%s", text.c_str());
	checks.check("nbarchives", "no archive is broken", !broken && !outside);
	checks.check("nbarchives", "every member of a scene archive has a kind", !sceneOther);

	// the scenes of the project have their archives and the sounds of them
	GameLoader *loader = g_ngi->_gameLoader.get();
	uint withSounds = 0;

	for (SceneTagList::const_iterator it = loader->_gameProject->_sceneTagList->begin(); it != loader->_gameProject->_sceneTagList->end(); ++it) {
		bool scene = false;
		bool sounds = false;

		for (uint i = 0; i < index.size(); i++) {
			if (index.at(i)._sceneId != it->_sceneId)
				continue;

			scene = scene || (!index.at(i)._soundLib && index.at(i)._group.hasPrefix("Scene"));
			sounds = sounds || index.at(i)._soundLib;
		}

		withSounds += sounds;
		checks.check("nbarchives", "a scene of the project has its archive", scene);
	}

	debug("DT nbarchives scenes %u with a sound library %u", (uint)loader->_gameProject->_sceneTagList->size(), withSounds);

	// the scene that runs: its archive is the one of the tool
	Newbarmalei::Game *game = Newbarmalei::activeGame();

	if (game && game->_scene) {
		const int running = currentSceneId();

		debug("DT nbarchives running scene %d", running);
		checks.check("nbarchives", "the running scene is the one of the game", running == game->_scene->_sceneId);
	}
}

// ---- Graphics ----

void testGraphics(Checks &checks) {
	Newbarmalei::Game *game = Newbarmalei::activeGame();
	GameLoader *loader = g_ngi->_gameLoader.get();

	loadAllScenes(*game);

	const Common::Array<Common::String> sources = gfxSceneSources();

	debug("DT nbgfx sources %u", sources.size());
	checks.check("nbgfx", "a source for every scene and the running one", sources.size() == loader->_gameProject->_sceneTagList->size() + 1);

	uint entries = 0;
	uint decoded = 0;
	uint failed = 0;

	for (uint s = 1; s < sources.size(); s++) {
		GfxSceneInfo info;

		if (!gfxCollectScene(info, s)) {
			debug("DT nbgfx source %u %s: not in memory", s, sources[s].c_str());

			continue;
		}

		SceneTag *tag = nullptr;

		loader->getSceneTagBySceneId(info.sceneId, &tag);

		const Scene *scene = tag ? tag->_scene : nullptr;
		uint expected = 0;

		if (scene) {
			expected = scene->_pictureObjects.size() + scene->_bigPictureArray.size();

			for (uint i = 0; i < scene->_aniObjects.size(); i++) {
				const AniObject *ani = scene->_aniObjects[i];

				expected += ani->_staticsList.size();

				for (uint m = 0; m < ani->_movements.size(); m++)
					expected += ani->_movements[m]->_currMovement ? 0 : ani->_movements[m]->_phases.size();
			}
		}

		uint ok = 0;
		uint bad = 0;
		uint missing = 0;

		for (uint i = 0; i < info.entries.size(); i++) {
			const GfxSceneEntry &entry = info.entries[i];
			int member = -1;
			GfxArchive *archive = gfxFindMemberArchive(entry.member, entry.sceneId, member);
			GfxPicture picture;
			Common::String error;
			GfxPaletteChoice choice;

			if (!archive) {
				missing++;

				continue;
			}

			choice.scene = info.palette;

			if (gfxLoadPicture(archive->name, entry.member, entry.ownPalette ? &entry.palette : nullptr, choice, picture, error) && picture.valid())
				ok++;
			else
				bad++;
		}

		entries += info.entries.size();
		decoded += ok;
		failed += bad + missing;
		debug("DT nbgfx scene %d entries %u expected %u big %u decoded %u failed %u in no archive %u palette %u", info.sceneId, (uint)info.entries.size(), expected,
			scene ? (uint)scene->_bigPictureArray.size() : 0, ok, bad, missing, info.palette.count);
		checks.check("nbgfx", "every picture of a scene decodes", !bad && !missing);
		checks.check("nbgfx", "the list has what the scene has", info.entries.size() == expected);
	}

	debug("DT nbgfx scenes entries %u decoded %u failed %u", entries, decoded, failed);

	// every picture of every archive: the pictures of the scenes and the frames of the movies
	const Common::Array<Common::String> names = gfxListArchives();
	uint pictures = 0;
	uint pictureFailed = 0;
	uint movieFrames = 0;
	uint types[3] = {};

	for (uint i = 0; i < names.size(); i++) {
		GfxArchive *archive = gfxOpenArchive(names[i]);

		gfxClassify(*archive);

		for (uint p = 0; p < archive->pictures.size(); p++) {
			const GfxMember &member = archive->members[archive->pictures[p]];
			GfxPicture picture;
			Common::String error;
			GfxPaletteChoice choice;

			pictures++;
			movieFrames += names[i].hasSuffixIgnoreCase(".mv");

			if (!gfxLoadPicture(names[i], member.name, nullptr, choice, picture, error) || !picture.valid()) {
				pictureFailed++;

				if (pictureFailed <= 8)
					debug("DT nbgfx archive %s/%s FAILED %s", names[i].c_str(), member.name.c_str(), error.c_str());

				continue;
			}

			types[picture.facts.typeName.hasPrefix("CB") ? 0 : (picture.facts.typeName.hasPrefix("RB") ? 1 : 2)]++;
		}
	}

	debug("DT nbgfx archives %u pictures %u failed %u (frames of movies %u; CB %u RB %u NGB %u)", names.size(), pictures, pictureFailed, movieFrames, types[0], types[1], types[2]);
	checks.check("nbgfx", "every picture of every archive decodes", !pictureFailed);

	if (game) {
		// a palette is found for every scene archive
		uint noPalette = 0;

		for (uint i = 0; i < names.size(); i++) {
			GfxArchive *archive = gfxOpenArchive(names[i]);

			if (names[i].hasSuffixIgnoreCase(".nl") && !archive->pictures.empty() && archive->palettes.empty())
				noPalette++;
		}

		debug("DT nbgfx archives with pictures and no palette %u", noPalette);
	}

	gfxCleanup();
}

// ---- Animations ----

struct AnimSummary {
	uint _objects = 0;
	uint _statics = 0;
	uint _movements = 0;
	uint _phases = 0;
	uint _drawn = 0;
	uint _notDrawn = 0;
	uint32 _hash = 0;
};

// what the tool tells about the animations of a scene; the hash does not depend on the order
AnimSummary summarize(AnimData &data, int sceneId, bool &found) {
	AnimSummary summary;
	Common::Array<AnimObjectInfo> objects;

	found = data.objects(sceneId, objects);

	for (uint o = 0; o < objects.size(); o++) {
		const AnimRef &ref = objects[o].ref;
		Common::Array<AnimStaticsInfo> statics;
		Common::Array<AnimMovementInfo> movements;
		uint32 hash = fnvStep(0x811C9DC5, ref.objectId);

		data.statics(ref, statics);
		data.movements(ref, movements);
		summary._objects++;
		summary._statics += statics.size();
		summary._movements += movements.size();

		for (uint s = 0; s < statics.size(); s++) {
			Graphics::ManagedSurface surface;
			const bool ok = data.renderStatics(ref, statics[s].id, surface);

			hash = fnvStep(fnvStep(fnvStep(hash, statics[s].id), ok ? AnimData::checksum(surface) : 0), (statics[s].size.x << 16) | statics[s].size.y);
			summary._drawn += ok;
			summary._notDrawn += !ok;
		}

		for (uint m = 0; m < movements.size(); m++) {
			Common::Array<AnimPhaseInfo> phases;

			data.phases(ref, movements[m].id, phases);
			summary._phases += phases.size();
			hash = fnvStep(fnvStep(hash, movements[m].id), phases.size());

			for (uint p = 0; p < phases.size(); p++) {
				Graphics::ManagedSurface surface;
				const bool ok = data.renderPhase(ref, movements[m].id, p, surface);

				hash = fnvStep(fnvStep(hash, ok ? AnimData::checksum(surface) : 0), (phases[p].delay << 8) ^ phases[p].message ^ (phases[p].topLeft.x << 16) ^ phases[p].topLeft.y);
				summary._drawn += ok;
				summary._notDrawn += !ok;
			}
		}

		summary._hash += hash;
	}

	return summary;
}

void logSummary(const char *kind, int sceneId, const AnimSummary &summary) {
	debug("DT nbanim scene %d %s objects %u statics %u movements %u phases %u drawn %u not drawn %u hash %08x", sceneId, kind, summary._objects, summary._statics,
		summary._movements, summary._phases, summary._drawn, summary._notDrawn, summary._hash);
}

void testAnimations(Checks &checks) {
	Newbarmalei::Game *game = Newbarmalei::activeGame();
	GameLoader *loader = g_ngi->_gameLoader.get();
	AnimData data;
	Common::HashMap<int, AnimSummary> before;

	// the scenes that are not in memory are read from their archives first
	for (SceneTagList::const_iterator it = loader->_gameProject->_sceneTagList->begin(); it != loader->_gameProject->_sceneTagList->end(); ++it) {
		if (sceneOfTag(*it))
			continue;

		bool found = false;
		const AnimSummary summary = summarize(data, it->_sceneId, found);

		before[it->_sceneId] = summary;
		logSummary("private", it->_sceneId, summary);
		checks.check("nbanim", "a scene is read from its archive", found);
	}

	data.dropPrivate();

	const uint loaded = loadAllScenes(*game);
	const Common::Array<AnimSceneInfo> scenes = data.scenes();
	uint totals[5] = {};

	debug("DT nbanim scenes listed %u in memory %u", (uint)scenes.size(), loaded);
	checks.check("nbanim", "every scene is listed", scenes.size() == loader->_gameProject->_sceneTagList->size());

	for (uint i = 0; i < scenes.size(); i++)
		checks.check("nbanim", "every scene is in memory now", scenes[i].source == kAnimSceneMemory);

	for (SceneTagList::const_iterator it = loader->_gameProject->_sceneTagList->begin(); it != loader->_gameProject->_sceneTagList->end(); ++it) {
		bool found = false;
		const AnimSummary summary = summarize(data, it->_sceneId, found);

		logSummary("memory", it->_sceneId, summary);
		checks.check("nbanim", "a scene in memory has its objects", found);
		checks.check("nbanim", "the objects are those of the scene", summary._objects == sceneOfTag(*it)->_aniObjects.size());
		totals[0] += summary._objects;
		totals[1] += summary._statics;
		totals[2] += summary._movements;
		totals[3] += summary._phases;
		totals[4] += summary._notDrawn;

		if (before.contains(it->_sceneId)) {
			const AnimSummary &other = before[it->_sceneId];
			const bool same = other._objects == summary._objects && other._statics == summary._statics && other._movements == summary._movements &&
				other._phases == summary._phases && other._hash == summary._hash;

			debug("DT nbanim scene %d private and memory %s", it->_sceneId, same ? "same" : "DIFFER");
			checks.check("nbanim", "the private copy shows what the scene in memory shows", same);
		}
	}

	debug("DT nbanim total objects %u statics %u movements %u phases %u not drawn %u", totals[0], totals[1], totals[2], totals[3], totals[4]);
	checks.check("nbanim", "every picture is drawn", !totals[4]);
	data.dropPrivate();
}

// ---- Sounds ----

void testSounds(Checks &checks) {
	Newbarmalei::Game *game = Newbarmalei::activeGame();
	ArchiveIndex &index = sharedArchiveIndex();
	SoundSources sources;

	sources.build(index);
	debug("DT nbsnd waves in archives %u loose %u", sources.archiveCount(), sources.fileCount());
	loadAllScenes(*game);

	const Common::Array<SceneSound> rows = collectSceneSounds();
	Common::HashMap<int, uint> perScene;
	Common::HashMap<int, uint> found;
	Common::HashMap<int, uint> decodable;

	for (uint i = 0; i < rows.size(); i++) {
		const SoundSource source = sourceOfSceneSound(index, rows[i]);

		perScene[rows[i]._list]++;

		if (!source.valid())
			continue;

		found[rows[i]._list]++;

		SoundPlayer player;

		decodable[rows[i]._list] += player.load(index, source);
	}

	GameLoader *loader = g_ngi->_gameLoader.get();
	uint total = 0;
	uint notFound = 0;
	uint notDecoded = 0;

	for (SceneTagList::const_iterator it = loader->_gameProject->_sceneTagList->begin(); it != loader->_gameProject->_sceneTagList->end(); ++it) {
		const int id = it->_sceneId;

		debug("DT nbsnd scene %d sounds %u found %u decodable %u", id, perScene[id], found[id], decodable[id]);
		total += perScene[id];
		notFound += perScene[id] - found[id];
		notDecoded += found[id] - decodable[id];
	}

	debug("DT nbsnd lists %u sounds %u not in a library %u not decodable %u", (uint)perScene.size(), total, notFound, notDecoded);
	checks.check("nbsnd", "the rows are those of the lists", total == rows.size());
	checks.check("nbsnd", "every sound of a list is in a library", !notFound);
}

// ---- Scene design ----

void testSceneDesign(Checks &checks) {
	Newbarmalei::Game *game = Newbarmalei::activeGame();
	GameLoader *loader = g_ngi->_gameLoader.get();
	Scene *running = game->_scene;

	loadAllScenes(*game);

	uint picks = 0;
	uint pickMisses = 0;
	uint noBackground = 0;

	for (SceneTagList::const_iterator it = loader->_gameProject->_sceneTagList->begin(); it != loader->_gameProject->_sceneTagList->end(); ++it) {
		Scene *scene = sceneOfTag(*it);
		SceneDesign design;

		game->_scene = static_cast<Newbarmalei::Scene *>(scene);

		if (!sceneDesignCollect(design)) {
			debug("DT nbdesign scene %d FAILED", it->_sceneId);
			checks.check("nbdesign", "a scene is collected", false);

			continue;
		}

		uint commands = 0;

		for (uint q = 0; q < scene->_messageQueues.size(); q++)
			commands += scene->_messageQueues[q]->getCount();

		debug("DT nbdesign scene %d size %d x %d pictures %u animations %u hit %u queues %u grids %u commands %u screen %d, %d, %d x %d", design._sceneId, design._width,
			design._height, design._counts[kSdPicture], design._counts[kSdAnimation], design._counts[kSdHit], design._counts[kSdTrigger], (uint)design._grids.size(),
			commands, design._screen.left, design._screen.top, design._screen.width(), design._screen.height());
		checks.check("nbdesign", "the pictures are those of the scene", design._counts[kSdPicture] == scene->_pictureObjects.size());
		checks.check("nbdesign", "the animations are those of the scene", design._counts[kSdAnimation] == scene->_aniObjects.size());
		checks.check("nbdesign", "the queues are those of the scene", design._counts[kSdTrigger] == scene->_messageQueues.size());

		// the background of the scene is drawn and the objects are found by the point
		Graphics::ManagedSurface surface;
		const SceneBackgroundOptions options;
		uint opaque = 0;

		if (sceneDesignRenderBackground(design, options, surface)) {
			for (int y = 0; y < surface.h; y++) {
				const uint32 *row = static_cast<const uint32 *>(surface.getBasePtr(0, y));

				for (int x = 0; x < surface.w; x++)
					opaque += (row[x] >> 24) != 0;
			}
		}

		debug("DT nbdesign scene %d background %d x %d opaque %u", design._sceneId, surface.w, surface.h, opaque);
		noBackground += opaque == 0;

		for (uint e = 0; e < design._elements.size(); e++) {
			const SceneElement &element = design._elements[e];
			float left = 0;
			float top = 0;
			float right = 0;
			float bottom = 0;

			if (element._layer != kSdAnimation || !element._shape.bounds(left, top, right, bottom) || right <= left || bottom <= top)
				continue;

			Common::Array<int> hits;

			picks++;
			sceneDesignPick(design, nullptr, (left + right) / 2, (top + bottom) / 2, 1.0f, hits);

			bool own = false;

			for (uint h = 0; h < hits.size(); h++)
				own = own || hits[h] == (int)e;

			pickMisses += !own;
		}
	}

	game->_scene = static_cast<Newbarmalei::Scene *>(running);
	debug("DT nbdesign picks %u missed %u scenes without a background %u", picks, pickMisses, noBackground);
	checks.check("nbdesign", "an object is found at its middle", !pickMisses);
}

} // End of anonymous namespace

bool selfTestNbTools(const Common::String &tool) {
	Newbarmalei::Game *game = Newbarmalei::activeGame();
	Checks checks;

	if (tool != "nbarchives" && tool != "nbgfx" && tool != "nbanim" && tool != "nbsnd" && tool != "nbdesign" && tool != "nbtools")
		return false;

	if (!game || !g_ngi->_gameLoader || !g_ngi->_gameLoader->_gameProject) {
		debug("DT %s FAILED: no game", tool.c_str());

		return true;
	}

	const bool all = tool == "nbtools";

	// the animations first: they read the scenes that are not in memory, the others load every scene
	if (all || tool == "nbanim")
		testAnimations(checks);

	if (all || tool == "nbarchives")
		testArchives(checks);

	if (all || tool == "nbgfx")
		testGraphics(checks);

	if (all || tool == "nbsnd")
		testSounds(checks);

	if (all || tool == "nbdesign")
		testSceneDesign(checks);

	debug("DT %s checks %u failed %u", tool.c_str(), checks._done, checks._failed);

	return true;
}

} // namespace DT
} // namespace NGI
