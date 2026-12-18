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
#include "common/hashmap.h"
#include "common/hash-str.h"
#include "common/ptr.h"

#include "audio/audiostream.h"

#include "ngi/ngi.h"
#include "ngi/ngi32vrt.h"
#include "ngi/ngiarchive.h"
#include "ngi/debugger/dt-animations-data.h"
#include "ngi/debugger/dt-archives-data.h"
#include "ngi/debugger/dt-graphics-data.h"
#include "ngi/debugger/dt-scenedesign-data.h"
#include "ngi/debugger/dt-sounds-data.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/newrobinson/module.h"
#include "ngi/adv/newrobinson/newrobinson.h"
#include "ngi/adv/newrobinson/minigames/minigame.h"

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

// ---- the scenes: dttest=nrscenes, every scene of the game is entered and drawn ----

uint32 hashScreen(const Graphics::ManagedSurface &surface) {
	uint32 hash = 0x811C9DC5;

	for (int y = 0; y < surface.h; y++)
		hash = fnv(static_cast<const byte *>(surface.getBasePtr(0, y)), surface.w, hash);

	return hash;
}

void selfTestNrScenes() {
	Newrobinson::Game *game = Newrobinson::activeGame();

	if (!game) {
		debug("DT nr: the game is not New Robinson");

		return;
	}

	uint failed = 0;

	game->loadBegin();

	for (uint i = 0; i < game->_scenes.size(); i++) {
		const Common::String name = game->_scenes[i]._name;

		game->sceneGo(name, 0, 0);

		for (int frame = 0; frame < 4; frame++) {
			game->_now += 100;
			game->idleStep();
			game->present();
		}

		const Newrobinson::Scene &place = game->scene();
		uint active = 0;

		for (uint j = 0; j < place._objects.size(); j++)
			active += place._objects[j]._active ? 1 : 0;

		const bool ok = place._started && place._loaded;

		failed += ok ? 0 : 1;
		debug("DT nr scene %s %s (index %d started %d loaded %d) size=%dx%d objects=%u active=%u hash=%08x", name.c_str(), ok ? "ok" : "FAILED", game->_sceneIndex,
			place._started ? 1 : 0, place._loaded ? 1 : 0, place._screenWidth, place._screenHeight,
			place._objects.size(), active, hashScreen(game->_indexed));
	}

	debug("DT nr scenes %u entered, %u failed", game->_scenes.size(), failed);
}

// ---- the interpreter: dttest=nrscripts, every statement of every script runs once ----

struct KeywordCount {
	const char *_name;
	uint _count;
};

KeywordCount g_keywords[] = {
	{ "If", 0 }, { "EndIf", 0 }, { "Set", 0 }, { "Shift", 0 }, { "Aproach", 0 }, { "CreateObject", 0 }, { "DelObject", 0 }, { "GoScene", 0 },
	{ "AddItem", 0 }, { "DeleteItem", 0 }, { "Text", 0 }, { "Sound", 0 }, { "SetVert", 0 }, { "SetDir", 0 }, { "ShiftScreen", 0 },
	{ "SetActive", 0 }, { "SetMouse", 0 }, { "SetVar", 0 }, { "AddVar", 0 }, { "SetCharVar", 0 }, { "StartGame", 0 }, { "HideChar", 0 },
	{ "ShowChar", 0 }, { "SetRest", 0 }, { "SetMusic", 0 }, { "ShowNav", 0 }, { "SetMap", 0 }, { "SetBar", 0 }, { "Interrupt", 0 },
	{ "LockBar", 0 }, { "ShowCursor", 0 }, { "EndGame", 0 }, { "ClearScreen", 0 }
};

void runScripts(Newrobinson::Game &game, const Common::Path &path, const Common::String &stem, uint &scripts, uint &statements,
		uint &unknown, Common::HashMap<Common::String, uint> &unknownNames) {
	Newrobinson::LibraryPtr lib(new NlLibrary(path));

	if (!lib->isOpen())
		return;

	for (int i = 0; i < lib->count(); i++) {
		uint32 size;
		Common::String member;

		if (!lib->getInfo(i, size, member) || !member.hasSuffixIgnoreCase(".fs"))
			continue;

		Newrobinson::Script script;

		if (!script.load(game, member.substr(0, member.size() - 3), lib))
			continue;

		scripts++;

		for (uint f = 0; f < script._frames.size(); f++) {
			for (uint k = 0; k < script._frames[f]._statements.size(); k++) {
				const Newrobinson::Statement &statement = script._frames[f]._statements[k];
				Common::String keyword = statement._keyword;
				bool known = false;

				if (keyword.lastChar() == ';')
					keyword.deleteLastChar();

				for (uint w = 0; w < ARRAYSIZE(g_keywords); w++) {
					const bool caseless = w < 2;

					if (caseless ? keyword.equalsIgnoreCase(g_keywords[w]._name) : keyword == g_keywords[w]._name) {
						g_keywords[w]._count++;
						known = true;

						break;
					}
				}

				if (!known) {
					unknown++;
					unknownNames[keyword]++;
				}

				statements++;
				game._scriptAbort = 0;
				game._endGame = 0;
				game.runStatement(statement._keyword, statement._args, stem.c_str());
			}
		}
	}

	// the depth of the If of a script that stops in the middle of one is not part of the state
	game._ifDepth = 0;
}

// the StartGame statements of the scripts: the game is cancelled at once
class CancelProbe : public Newrobinson::MiniGameProbe {
public:
	void pass(Newrobinson::MiniGame &game, int count) override {
		game._state = Newrobinson::MiniGame::kCancelled;
	}

	bool skipMovie() override {
		return true;
	}
};

void selfTestNrScripts() {
	Newrobinson::Game *game = Newrobinson::activeGame();

	if (!game) {
		debug("DT nr: the game is not New Robinson");

		return;
	}

	uint scripts = 0;
	uint statements = 0;
	uint unknown = 0;
	Common::HashMap<Common::String, uint> unknownNames;

	game->loadBegin();

	CancelProbe cancel;

	game->_miniProbe = &cancel;

	const Common::Array<Common::String> scenes = listFolder("SCEN", ".dan");
	const Common::Array<Common::String> chars = listFolder("CHAR", ".dan");

	for (uint i = 0; i < scenes.size(); i++)
		runScripts(*game, Common::Path("data/SCEN").appendComponent(scenes[i]), "Roby", scripts, statements, unknown, unknownNames);

	for (uint i = 0; i < chars.size(); i++)
		runScripts(*game, Common::Path("data/CHAR").appendComponent(chars[i]), "Roby", scripts, statements, unknown, unknownNames);

	game->_miniProbe = nullptr;

	for (uint w = 0; w < ARRAYSIZE(g_keywords); w++)
		debug("DT nr script keyword %s %u", g_keywords[w]._name, g_keywords[w]._count);

	for (Common::HashMap<Common::String, uint>::const_iterator it = unknownNames.begin(); it != unknownNames.end(); ++it)
		debug("DT nr script unknown keyword \"%s\" %u", it->_key.c_str(), it->_value);

	debug("DT nr scripts %u scripts, %u statements, %u unknown keywords, scene now %d", scripts, statements, unknown, game->_sceneIndex);
}

// ---- the pathfinding: dttest=nrpath, random grids checked against a model of the original ----

struct PathRandom {
	uint32 _state;

	explicit PathRandom(uint32 seed) : _state(seed) {}

	uint32 next() {
		_state = (_state * 1103515245u + 12345u) & 0x7fffffffu;

		return _state >> 8;
	}
};

void selfTestNrPath() {
	PathRandom generator(20261218);
	uint32 hash = 0x811C9DC5;

	for (int test = 0; test < 400; test++) {
		Newrobinson::Scene scene;
		const int columns = 2 + generator.next() % 13;
		const int rows = 2 + generator.next() % 9;
		const int moveType = generator.next() % 2;

		scene._gridColumns = columns;
		scene._gridRows = rows;
		scene._grid.resize(columns * rows + 1);

		for (int cell = 0; cell < columns * rows; cell++) {
			scene._grid[cell]._closed = generator.next() % 100 < 25 ? 1 : 0;

			for (int dir = 1; dir < 10; dir++)
				scene._grid[cell]._dir[dir] = generator.next() % 100 < 8 ? 1 : 0;
		}

		const int startX = generator.next() % columns;
		const int startY = generator.next() % rows;
		const int targetX = generator.next() % columns;
		const int targetY = generator.next() % rows;
		int steps[600] = {};
		int ok = 1;
		const int count = Newrobinson::findPath(scene, moveType, targetX, targetY, steps, startX, startY, ok);
		Common::String line = Common::String::format("%d %dx%d t%d s%d,%d g%d,%d ok%d n%d:", test, columns, rows, moveType, startX, startY, targetX, targetY, ok, count);

		for (int i = 0; i < count; i++)
			line += Common::String::format(" %d", steps[i]);

		debug("DT nr path %s", line.c_str());
		hash = fnv(reinterpret_cast<const byte *>(line.c_str()), line.size(), hash);
	}

	debug("DT nr path hash %08x", hash);
}

// ---- the Graphics tool: dttest=nrgraphics, every NGB frame of every archive decodes ----

void selfTestNrGraphics() {
	const Common::Array<Common::String> archives = gfxListArchives();
	uint total = 0;
	uint failed = 0;
	uint empty = 0;
	uint32 hash = 0x811C9DC5;

	for (uint i = 0; i < archives.size(); i++) {
		GfxArchive *archive = gfxOpenArchive(archives[i]);

		if (!archive || !archive->valid) {
			debug("DT nr graphics %s does not open", archives[i].c_str());
			failed++;

			continue;
		}

		gfxClassify(*archive);

		for (uint j = 0; j < archive->pictures.size(); j++) {
			const GfxMember &member = archive->members[archive->pictures[j]];
			GfxPicture picture;
			Common::String error;

			total++;

			if (!gfxLoadPicture(archives[i], member.name, nullptr, GfxPaletteChoice(), picture, error) || !picture.valid()) {
				debug("DT nr graphics FAILED %s/%s: %s", archives[i].c_str(), member.name.c_str(), error.c_str());
				failed++;

				continue;
			}

			uint opaque = 0;

			for (uint k = 0; k < picture.pixels.size(); k++)
				opaque += (picture.pixels[k] >> 24) ? 1 : 0;

			empty += opaque ? 0 : 1;

			const uint32 sum = picture.checksum();

			hash = fnv(reinterpret_cast<const byte *>(&sum), sizeof(sum), hash);

			if (member.name.equalsIgnoreCase("INT00.NGB") || member.name.equalsIgnoreCase("BAR.NGB") || (total % 2500) == 1) {
				debug("DT nr graphics %s/%s %dx%d %s %s checksum=%08x", archives[i].c_str(), member.name.c_str(), picture.width, picture.height,
					picture.facts.typeName.c_str(), picture.facts.palette.c_str(), sum);
				gfxSavePng(picture, "nr_" + archives[i] + "_" + member.name + ".png");
			}
		}
	}

	debug("DT nr graphics %u archives, %u pictures, %u failed, %u fully transparent, hash %08x", archives.size(), total, failed, empty, hash);
}

// ---- the Sounds tool: dttest=nrsounds, the library waves and the scene sound variables ----

void selfTestNrSounds() {
	ArchiveIndex &index = sharedArchiveIndex();
	SoundSources sources;

	index.indexAll();
	sources.build(index);

	uint waves = 0;
	uint decoded = 0;
	uint32 milliseconds = 0;
	uint32 hash = 0x811C9DC5;

	for (uint i = 0; i < sources.archiveCount(); i++) {
		const SoundSource &source = sources.at(i);
		Common::Array<byte> data;
		SoundFormat format;

		waves++;

		if (!readSoundSource(index, source, data))
			continue;

		Common::ScopedPtr<Audio::SeekableAudioStream> stream(decodeSound(data, format));

		if (!stream)
			continue;

		decoded++;
		milliseconds += format._lengthMs;
		hash = fnv(data.data(), data.size(), hash);
	}

	debug("DT nr sounds %u waves in archives, %u decoded, %u ms, hash %08x", waves, decoded, milliseconds, hash);

	const Common::Array<SceneSound> rows = collectSceneSounds();
	uint found = 0;

	for (uint i = 0; i < rows.size(); i++) {
		const SoundSource source = sourceOfSceneSound(index, rows[i]);

		found += source.isArchive() ? 1 : 0;

		if (!source.isArchive())
			debug("DT nr sounds no wave for %s: %s", rows[i]._name.c_str(), rows[i]._file.c_str());
	}

	debug("DT nr sounds %u scene sounds, %u found in a library", rows.size(), found);
}

// ---- the Animations tool: dttest=nranimations, the scripts of the objects and the characters ----

void selfTestNrAnimations() {
	AnimData data;
	const Common::Array<AnimSceneInfo> scenes = data.scenes();
	uint objects = 0;
	uint movements = 0;
	uint phases = 0;
	uint rendered = 0;
	uint renderFailed = 0;
	uint32 hash = 0x811C9DC5;

	for (uint i = 0; i < scenes.size(); i++) {
		Common::Array<AnimObjectInfo> list;

		if (!data.objects(scenes[i].sceneId, list)) {
			debug("DT nr animations %s: no objects (%s)", scenes[i].name.c_str(), data.lastError().c_str());

			continue;
		}

		for (uint j = 0; j < list.size(); j++) {
			// the characters are the same in every scene: the first scene stands for them
			if (list[j].hero && i != 0)
				continue;

			Common::Array<AnimMovementInfo> moves;

			objects++;

			if (!data.movements(list[j].ref, moves))
				continue;

			for (uint k = 0; k < moves.size(); k++) {
				Common::Array<AnimPhaseInfo> frames;

				movements++;

				if (!data.phases(list[j].ref, moves[k].id, frames))
					continue;

				phases += frames.size();

				if (frames.empty())
					continue;

				Graphics::ManagedSurface surface;

				if (data.renderPhase(list[j].ref, moves[k].id, 0, surface)) {
					rendered++;

					const uint32 sum = AnimData::checksum(surface);

					hash = fnv(reinterpret_cast<const byte *>(&sum), sizeof(sum), hash);
				} else {
					renderFailed++;
				}
			}
		}

		debug("DT nr animations scene %s objects %u", scenes[i].name.c_str(), list.size());
	}

	debug("DT nr animations %u scenes, %u objects, %u scripts, %u frames, first frames drawn %u, not drawn %u, hash %08x", scenes.size(), objects,
		movements, phases, rendered, renderFailed, hash);
}

// ---- the Scene design tool: dttest=nrscenedesign, the design of every scene ----

void selfTestNrSceneDesign() {
	Newrobinson::Game *game = Newrobinson::activeGame();

	if (!game) {
		debug("DT nr: the game is not New Robinson");

		return;
	}

	game->loadBegin();

	uint failed = 0;
	uint elements = 0;
	uint32 hash = 0x811C9DC5;

	for (uint i = 0; i < game->_scenes.size(); i++) {
		game->sceneGo(game->_scenes[i]._name, 0, 0);

		SceneDesign design;
		const bool ok = sceneDesignCollect(design);
		Graphics::ManagedSurface background;
		const bool drawn = ok && sceneDesignRenderBackground(design, SceneBackgroundOptions(), background);

		failed += ok && drawn ? 0 : 1;
		elements += design._elements.size();

		uint32 sum = ok && drawn ? AnimData::checksum(background) : 0;

		hash = fnv(reinterpret_cast<const byte *>(&sum), sizeof(sum), hash);
		debug("DT nr scenedesign %s %s %dx%d elements=%u grids=%u (animation %u hit %u grid %u hero %u) background %08x", design._sceneName.c_str(),
			ok && drawn ? "ok" : "FAILED", design._width, design._height, design._elements.size(), design._grids.size(), design._counts[kSdAnimation],
			design._counts[kSdHit], design._counts[kSdWalkGrid], design._counts[kSdHero], sum);
	}

	debug("DT nr scenedesign %u scenes, %u failed, %u elements, hash %08x", game->_scenes.size(), failed, elements, hash);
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
	else if (tool == "nrscenes")
		selfTestNrScenes();
	else if (tool == "nrgraphics")
		selfTestNrGraphics();
	else if (tool == "nrsounds")
		selfTestNrSounds();
	else if (tool == "nranimations")
		selfTestNrAnimations();
	else if (tool == "nrscenedesign")
		selfTestNrSceneDesign();
	else if (tool == "nrpath")
		selfTestNrPath();
	else if (tool == "nrscripts")
		selfTestNrScripts();
	else if (tool == "nrngi32")
		selfTestNrNgi32();
	else if (tool == "nrarchives")
		selfTestNrArchives();
	else if (tool.hasPrefix("nrmini"))
		selfTestNrMini(tool);
	else
		debug("DT nr: unknown test %s", tool.c_str());
}

} // namespace DT
} // namespace NGI
