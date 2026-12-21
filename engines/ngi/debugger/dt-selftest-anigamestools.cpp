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

#include "audio/audiostream.h"

#include "common/debug.h"
#include "common/hashmap.h"
#include "common/ptr.h"

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/ngiarchive.h"
#include "ngi/scene.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-animations-data.h"
#include "ngi/debugger/dt-archives-data.h"
#include "ngi/debugger/dt-graphics-data.h"
#include "ngi/debugger/dt-scenedesign-data.h"
#include "ngi/debugger/dt-sounds-data.h"
#include "ngi/adv/anigames/core.h"

namespace NGI {
namespace DT {

namespace {

// the checks of one tool: a line for each, the totals at the end of the tool
struct ToolCheck {
	uint _checks = 0;
	uint _failures = 0;

	void expect(const char *tool, const Common::String &what, bool ok) {
		debug("DT anigames %s %s: %s", tool, what.c_str(), ok ? "ok" : "FAILED");
		_checks++;
		_failures += ok ? 0 : 1;
	}
};

// the scene that the game plays now: the tools ask for it
void play(int sceneId) {
	AniGames::core()->_scene = AniGames::core()->sceneById(sceneId);
}

// the 27 data scenes of the project with their tags, sizes and animations
struct SceneFacts {
	int _id;
	const char *_name;
	int _width;
	int _height;
	uint _pictures;
	uint _anis;
	uint _queues;
};

const SceneFacts kSceneFacts[] = {
	{ 1, "SC_OFFICE2", 1024, 768, 7, 4, 0 },
	{ 55, "SC_OFFICE1", 1024, 768, 6, 4, 0 },
	{ 77, "SC_COMMON", 533, 435, 81, 8, 0 },
	{ 168, "SC_TALKS1", 1024, 768, 2, 1, 0 },
	{ 205, "SC_FOTO", 4810, 768, 20, 1, 1 },
	{ 241, "SC_FZ_TREE", 1998, 768, 2, 0, 0 },
	{ 243, "SC_FZ_FOREST", 2067, 768, 4, 0, 0 },
	{ 247, "SC_FZ_ROCK", 2130, 768, 4, 0, 0 },
	{ 251, "SC_FZ_HEAP", 2126, 768, 3, 0, 0 },
	{ 272, "SC_HUNTER_SWAMP", 3194, 768, 4, 0, 0 },
	{ 273, "SC_HUNTER_ROCK", 3207, 768, 4, 0, 0 },
	{ 277, "SC_HUNTER_FOREST", 3123, 768, 11, 0, 0 },
	{ 288, "SC_FOTO_RESULT", 1024, 768, 6, 0, 0 },
	{ 294, "SC_SEA", 1024, 768, 25, 3, 0 },
	{ 324, "SC_INTRO_RUSSIA", 1024, 768, 1, 0, 0 },
	{ 325, "SC_INTRO_HASAN", 1024, 768, 1, 0, 0 },
	{ 328, "SC_INTRO_SCHEME", 1024, 768, 2, 2, 0 },
	{ 334, "SC_SPRING", 1024, 768, 1, 5, 0 },
	{ 335, "SC_AUTUNM", 1024, 768, 1, 5, 0 },
	{ 336, "SC_SUMMER", 1024, 768, 1, 1, 0 },
	{ 337, "SC_WINTER1", 1024, 768, 2, 1, 0 },
	{ 338, "SC_WINTER2", 1024, 768, 2, 1, 0 },
	{ 339, "SC_WINTER_LONG", 3226, 768, 3, 1, 0 },
	{ 448, "SC_TALKS2", 1024, 768, 2, 1, 0 },
	{ 468, "SC_TALKS3", 1024, 768, 2, 1, 0 },
	{ 572, "SC_OUTRO_GOOD", 2052, 768, 2, 0, 0 },
	{ 575, "SC_OUTRO_BAD", 15, 21, 4, 0, 0 }
};

void checkArchives(ToolCheck &check) {
	ArchiveIndex &index = sharedArchiveIndex();
	uint broken = 0;
	uint scenes = 0;
	uint libraries = 0;
	uint soundLibs = 0;
	uint outside = 0;
	uint kinds[kFileKindCount] = {};

	for (uint i = 0; i < index.size(); i++) {
		const ArchiveInfo &info = index.at(i);

		broken += info._broken ? 1 : 0;
		scenes += info._group.hasPrefix("Scene archives") ? 1 : 0;
		libraries += info._group.hasPrefix("Libraries") ? 1 : 0;
		soundLibs += info._soundLib ? 1 : 0;
		outside += info._outside;

		for (uint k = 0; k < kFileKindCount; k++)
			kinds[k] += info._kindCount[k];
	}

	check.expect("archives", Common::String::format("%u archives, %u files, %u broken", index.size(), index.totalFiles(), broken),
		index.size() == 36 && index.totalFiles() == 4025 && broken == 0);
	check.expect("archives", Common::String::format("%u scene archives, %u libraries, %u sound library", scenes, libraries, soundLibs),
		scenes == 33 && libraries == 3 && soundLibs == 1);
	check.expect("archives", Common::String::format("%u members that reach over the end of their archive", outside), outside == 1);
	check.expect("archives", Common::String::format("kinds: %u pictures, %u phase pictures, %u movements, %u statics, %u animations, %u queues",
		kinds[kFilePicture], kinds[kFileBitmap], kinds[kFileMovement], kinds[kFileStatics], kinds[kFileAnimation], kinds[kFileQueue]),
		kinds[kFilePicture] == 583 && kinds[kFileBitmap] == 2816 && kinds[kFileMovement] == 233 && kinds[kFileStatics] == 133 &&
		kinds[kFileAnimation] == 39 && kinds[kFileQueue] == 1);
	check.expect("archives", Common::String::format("kinds: %u scenes, %u fonts, %u palettes, %u sounds, %u other",
		kinds[kFileScene], kinds[kFileFont], kinds[kFilePalette], kinds[kFileSound], kinds[kFileOther]),
		kinds[kFileScene] == 33 && kinds[kFileFont] == 38 && kinds[kFilePalette] == 53 && kinds[kFileSound] == 96 && kinds[kFileOther] == 0);

	const int office = index.find("AniGames/0001.nl");
	const int gfx = index.find("data/gfx.pak");
	const int fonts = index.find("data/fnt.pak");
	const int sounds = index.find("data/snd.pak");

	check.expect("archives", "the scene archive and the three paks are found", office >= 0 && gfx >= 0 && fonts >= 0 && sounds >= 0);

	if (office < 0 || gfx < 0 || fonts < 0 || sounds < 0)
		return;

	check.expect("archives", Common::String::format("AniGames/0001.nl: %u files of scene %d", (uint)index.at(office)._files.size(), index.at(office)._sceneId),
		index.at(office)._files.size() == 283 && index.at(office)._sceneId == 1);
	check.expect("archives", Common::String::format("gfx.pak: %u files, %u pictures, %u palettes", (uint)index.at(gfx)._files.size(),
		index.at(gfx)._kindCount[kFilePicture], index.at(gfx)._kindCount[kFilePalette]),
		index.at(gfx)._files.size() == 327 && index.at(gfx)._kindCount[kFilePicture] == 313 && index.at(gfx)._kindCount[kFilePalette] == 14);
	check.expect("archives", Common::String::format("fnt.pak: %u fonts", index.at(fonts)._kindCount[kFileFont]),
		index.at(fonts)._files.size() == 5 && index.at(fonts)._kindCount[kFileFont] == 5);
	check.expect("archives", Common::String::format("snd.pak: %u waves", index.at(sounds)._kindCount[kFileSound]),
		index.at(sounds)._files.size() == 96 && index.at(sounds)._kindCount[kFileSound] == 96 && index.at(sounds)._soundLib);

	uint found = 0;

	for (uint i = 0; i < ARRAYSIZE(kSceneFacts); i++) {
		const int archive = index.find(Common::String::format("AniGames/%04d.nl", kSceneFacts[i]._id));

		found += archive >= 0 && index.at(archive)._sceneId == kSceneFacts[i]._id ? 1 : 0;
	}

	check.expect("archives", Common::String::format("%u of the 27 scenes of the project have their archive", found), found == 27);
	check.expect("archives", "the background of scene 1 is in the archive of the scene", index.findMember("1NV00.DIB", 1) == office);

	play(77);
	check.expect("archives", "the running scene is 77", currentSceneId() == 77);
}

void checkGraphics(ToolCheck &check) {
	GfxPicture picture;
	Common::String error;

	// a picture with the palette of its animation, a frame with the .pal of its library, a 565 frame
	check.expect("graphics", "00020006.6 255x470 with 00020000.COL",
		gfxLoadPicture("AniGames/0001.nl", "00020006.6", nullptr, GfxPaletteChoice(), picture, error) && picture.width == 255 && picture.height == 470 &&
		picture.facts.palette == "AniGames/0001.nl/00020000.COL" && picture.indexed && picture.palette.rgb888);
	check.expect("graphics", "LPAN.NGB 381x768 with LPAN.PAL",
		gfxLoadPicture("data/gfx.pak", "LPAN.NGB", nullptr, GfxPaletteChoice(), picture, error) && picture.width == 381 && picture.height == 768 &&
		picture.facts.palette == "data/gfx.pak/LPAN.PAL");
	check.expect("graphics", "TIGER01.NGB 549x740 as RGB 565",
		gfxLoadPicture("data/gfx.pak", "TIGER01.NGB", nullptr, GfxPaletteChoice(), picture, error) && picture.width == 549 && picture.height == 740 &&
		!picture.indexed && picture.facts.typeName == "NGB 565");
	check.expect("graphics", "MAP1.DIB 1024x1536 RGB 565 (CB 05 65)",
		gfxLoadPicture("data/gfx.pak", "MAP1.DIB", nullptr, GfxPaletteChoice(), picture, error) && picture.facts.typeName == "CB 05 65" && !picture.indexed);

	// pictures to look at in the save path: DIBs, frames, frames with a .PAL, a scene picture
	static const char *const looks[][2] = { { "data/gfx.pak", "MAP1.DIB" }, { "data/gfx.pak", "TIGER01.NGB" }, { "data/gfx.pak", "LPAN.NGB" },
		{ "data/gfx.pak", "RPBTN1.DIB" }, { "data/gfx.pak", "APT_ICN.NGB" }, { "data/gfx.pak", "TITLE.NGB" }, { "AniGames/0001.nl", "00020006.6" },
		{ "AniGames/0001.nl", "1NV00.DIB" }
	};

	for (uint i = 0; i < ARRAYSIZE(looks); i++) {
		if (gfxLoadPicture(looks[i][0], looks[i][1], nullptr, GfxPaletteChoice(), picture, error))
			gfxSavePng(picture, Common::String::format("anigames_%s.png", looks[i][1]));
	}

	// the colors are those of the 0x00RRGGBB words, not a 565 reading of them
	gfxLoadPicture("AniGames/0001.nl", "00020006.6", nullptr, GfxPaletteChoice(), picture, error);

	uint wrong = 0;

	for (uint i = 0; i < picture.pixels.size(); i += 97) {
		const uint32 argb = picture.pixels[i];
		bool found = !(argb >> 24);

		for (uint j = 0; !found && j < picture.palette.count; j++)
			found = (argb & 0xffffff) == picture.palette.words[j];

		wrong += found ? 0 : 1;
	}

	check.expect("graphics", "the sampled pixels are colors of the palette", wrong == 0);

	// every picture of every archive
	uint decoded = 0;
	uint failed = 0;
	uint pictures = 0;
	uint palettes = 0;
	uint frames565 = 0;
	uint indexed = 0;
	uint ownerColors = 0;
	uint libraryPalettes = 0;
	Common::HashMap<Common::String, uint> types;
	ArchiveIndex &index = sharedArchiveIndex();

	for (uint i = 0; i < index.size(); i++) {
		GfxArchive *archive = gfxOpenArchive(index.at(i)._name);

		if (!archive->valid)
			continue;

		gfxClassify(*archive);
		pictures += archive->pictures.size();
		palettes += archive->palettes.size();

		for (uint k = 0; k < archive->pictures.size(); k++) {
			const Common::String &name = archive->members[archive->pictures[k]].name;

			if (gfxLoadPicture(archive->name, name, nullptr, GfxPaletteChoice(), picture, error)) {
				decoded++;
				frames565 += picture.facts.typeName == "NGB 565" ? 1 : 0;
				indexed += picture.indexed ? 1 : 0;
				types[picture.facts.typeName]++;

				// an 8 bit scene picture has the .COL of its animation, one of gfx.pak a .PAL of the library
				if (picture.indexed && archive->name.hasPrefix("data/"))
					libraryPalettes += picture.facts.palette.hasPrefix("data/gfx.pak/") && picture.facts.palette.hasSuffixIgnoreCase(".pal") ? 1 : 0;
				else if (picture.indexed)
					ownerColors += picture.facts.palette.equalsIgnoreCase(archive->name + "/" + name.substr(0, 4) + "0000.COL") ? 1 : 0;
			} else {
				failed++;
				debug("DT anigames graphics FAILED %s/%s %s", archive->name.c_str(), name.c_str(), error.c_str());
			}
		}
	}

	check.expect("graphics", Common::String::format("%u of %u pictures decode, %u failed, %u palettes", decoded, pictures, failed, palettes),
		pictures == 3532 && decoded == pictures && failed == 0 && palettes == 53);
	check.expect("graphics", Common::String::format("%u RGB 565 frames, %u pictures with a palette", frames565, indexed), frames565 == 127 && indexed == 3041);

	check.expect("graphics", Common::String::format("%u pictures of the scenes have the palette of their animation, %u of gfx.pak the palette of the library", ownerColors, libraryPalettes),
		ownerColors == 2949 && libraryPalettes == 92);

	for (Common::HashMap<Common::String, uint>::const_iterator it = types.begin(); it != types.end(); ++it)
		debug("DT anigames graphics type %s: %u", it->_key.c_str(), it->_value);

	// the scene as a source of the scene view
	play(77);

	GfxSceneInfo info;
	const bool ok = gfxCollectScene(info, 0);

	uint sceneFailed = 0;

	for (uint i = 0; i < info.entries.size(); i++) {
		int member;
		GfxArchive *archive = gfxFindMemberArchive(info.entries[i].member, info.entries[i].sceneId, member);

		sceneFailed += archive && gfxLoadPicture(archive->name, info.entries[i].member, nullptr, GfxPaletteChoice(), picture, error) ? 0 : 1;
	}

	check.expect("graphics", Common::String::format("the running scene %d lists %u pictures, %u not decoded", info.sceneId, (uint)info.entries.size(), sceneFailed),
		ok && info.sceneId == 77 && info.entries.size() == 777 && sceneFailed == 0);
}

void checkAnimations(ToolCheck &check) {
	AnimData data;
	const Common::Array<AnimSceneInfo> scenes = data.scenes();

	check.expect("animations", Common::String::format("%u scenes in the list", (uint)scenes.size()), scenes.size() == 27);

	uint anis = 0;
	uint statics = 0;
	uint movements = 0;
	uint phases = 0;
	uint noPicture = 0;

	for (uint s = 0; s < scenes.size(); s++) {
		Common::Array<AnimObjectInfo> objects;

		if (!data.objects(scenes[s].sceneId, objects))
			continue;

		anis += objects.size();

		for (uint i = 0; i < objects.size(); i++) {
			Common::Array<AnimStaticsInfo> list;
			Common::Array<AnimMovementInfo> moves;
			Graphics::ManagedSurface picture;

			if (data.statics(objects[i].ref, list)) {
				statics += list.size();

				for (uint j = 0; j < list.size(); j++)
					noPicture += data.renderStatics(objects[i].ref, list[j].id, picture) ? 0 : 1;
			}

			if (data.movements(objects[i].ref, moves)) {
				movements += moves.size();

				for (uint j = 0; j < moves.size(); j++) {
					phases += moves[j].phases;
					noPicture += data.renderPhase(objects[i].ref, moves[j].id, 0, picture) ? 0 : 1;
				}
			}
		}
	}

	check.expect("animations", Common::String::format("%u animations, %u statics, %u movements, %u phases", anis, statics, movements, phases),
		anis == 39 && statics == 156 && movements == 233 && phases == 3582);
	check.expect("animations", Common::String::format("%u statics and first phases have no picture", noPicture), noPicture == 0);
}

void checkSounds(ToolCheck &check) {
	ArchiveIndex &index = sharedArchiveIndex();
	SoundSources sources;

	sources.build(index);

	uint decodable = 0;
	uint waves = 0;

	for (uint i = 0; i < sources.size(); i++) {
		Common::Array<byte> data;
		SoundFormat format;

		waves++;

		if (readSoundSource(index, sources.at(i), data)) {
			delete decodeSound(data, format);
			decodable += format._decodable ? 1 : 0;
		}
	}

	check.expect("sounds", Common::String::format("%u of %u sources decode (%u loose)", decodable, waves, sources.fileCount()),
		waves == 96 && decodable == 96 && sources.archiveCount() == 96 && sources.fileCount() == 0);

	// the table of Leo.exe (46C960): 25 ids with the wave of snd.pak, the backgrounds loop
	const Common::Array<SceneSound> list = collectSceneSounds();
	uint looped = 0;
	uint missing = 0;

	for (uint i = 0; i < list.size(); i++) {
		const SoundSource source = sourceOfSceneSound(index, list[i]);

		looped += list[i]._looped ? 1 : 0;
		missing += source.isArchive() && source._group == "data/snd.pak" && source.valid() ? 0 : 1;
	}

	check.expect("sounds", Common::String::format("%u sounds of the table, %u looped, %u not in snd.pak", (uint)list.size(), looped, missing),
		list.size() == 25 && looped == 4 && missing == 0);
	check.expect("sounds", "ids and names of the table", list.size() == 25 && list[0]._id == 0 && list[0]._name == "checkvol.wav" && !list[0]._looped &&
		list[1]._id == 1 && list[1]._name == "map3_sbk.wav" && list[1]._looped && list[7]._id == 7 && list[7]._name == "map3_f1.wav" &&
		list[19]._id == 19 && list[19]._name == "msg.wav" && list[24]._id == 24 && list[24]._name == "vp_gov.wav");
}

void checkSceneDesign(ToolCheck &check) {
	SceneDesign design;

	play(1);

	const bool ok = sceneDesignCollect(design);

	check.expect("scenedesign", Common::String::format("scene %d %s is %d x %d, the screen %d x %d at %d, %d", design._sceneId, design._sceneName.c_str(), design._width, design._height,
		design._screen.width(), design._screen.height(), design._toScreen.x, design._toScreen.y),
		ok && design._sceneId == 1 && design._sceneName == "SC_OFFICE2" && design._width == 1024 && design._height == 768 && design._screen.width() == 1024 && design._screen.height() == 768 &&
		design._toScreen.x == 0 && design._toScreen.y == 0);
	check.expect("scenedesign", Common::String::format("layers: %u pictures, %u animations, %u hit tables, %u queues", design._counts[kSdPicture], design._counts[kSdAnimation],
		design._counts[kSdHit], design._counts[kSdTrigger]),
		design._counts[kSdPicture] == 7 && design._counts[kSdAnimation] == 4 && design._counts[kSdHit] == 0 && design._counts[kSdTrigger] == 0);

	Graphics::ManagedSurface surface;
	SceneBackgroundOptions options;
	uint opaque = 0;

	options._animations = true;

	if (sceneDesignRenderBackground(design, options, surface)) {
		for (int y = 0; y < surface.h; y++) {
			const uint32 *row = static_cast<const uint32 *>(surface.getBasePtr(0, y));

			for (int x = 0; x < surface.w; x++)
				opaque += (row[x] >> 24) ? 1 : 0;
		}
	}

	check.expect("scenedesign", Common::String::format("the background has %u of %d opaque pixels", opaque, surface.w * surface.h),
		surface.w == 1024 && surface.h == 768 && opaque == (uint)(surface.w * surface.h));

	uint wrong = 0;

	for (uint i = 0; i < ARRAYSIZE(kSceneFacts); i++) {
		const SceneFacts &facts = kSceneFacts[i];
		SceneDesign other;

		play(facts._id);

		const bool same = sceneDesignCollect(other) && other._sceneId == facts._id && other._sceneName == facts._name && other._width == facts._width && other._height == facts._height &&
			other._counts[kSdPicture] == facts._pictures && other._counts[kSdAnimation] == facts._anis && other._counts[kSdTrigger] == facts._queues &&
			other._screen.width() == 1024 && other._screen.height() == 768;

		wrong += same ? 0 : 1;

		if (!same)
			debug("DT anigames scenedesign scene %d \"%s\": %d x %d, %u pictures, %u animations, %u queues", facts._id, other._sceneName.c_str(), other._width, other._height,
				other._counts[kSdPicture], other._counts[kSdAnimation], other._counts[kSdTrigger]);
	}

	check.expect("scenedesign", Common::String::format("%u of %u scenes differ from the tags, sizes and counts of the project", wrong, (uint)ARRAYSIZE(kSceneFacts)), wrong == 0);

	// a scene that scrolls: the photo hunt is 4810 wide, the screen shows 1024 of it
	SceneDesign wide;

	play(205);
	check.expect("scenedesign", "scene 205 is 4810 x 768, the screen 1024 x 768", sceneDesignCollect(wide) && wide._width == 4810 && wide._height == 768 &&
		wide._screen.width() == 1024 && wide._screen.height() == 768);
}

} // namespace

void selfTestAniGamesTools(const Common::String &what) {
	const bool all = what == "anigames";

	if (what == "agtools") {
		// the generic tests of the five tools, a line of totals at the end
		selfTestAnimations();
		selfTestArchives();
		selfTestGraphics();
		selfTestSounds();
		selfTestSceneDesign();
		debug("DT agtools done");

		return;
	}

	static const struct {
		const char *_name;
		void (*_check)(ToolCheck &);
	} tools[] = {
		{ "archives", checkArchives },
		{ "graphics", checkGraphics },
		{ "animations", checkAnimations },
		{ "sounds", checkSounds },
		{ "scenedesign", checkSceneDesign }
	};

	for (const auto &tool : tools) {
		if (!all && what != Common::String("anigames_") + tool._name)
			continue;

		ToolCheck check;

		tool._check(check);
		debug("DT anigames %s: %u checks, %u failures", tool._name, check._checks, check._failures);
	}
}

} // namespace DT
} // namespace NGI
