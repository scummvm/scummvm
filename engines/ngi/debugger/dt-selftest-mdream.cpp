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

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/adv/mdream/rules.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-animations-data.h"
#include "ngi/debugger/dt-archives-data.h"
#include "ngi/debugger/dt-graphics-data.h"
#include "ngi/debugger/dt-scenedesign-data.h"
#include "ngi/debugger/dt-sounds-data.h"
#include "ngi/adv/mdream/rules.h"

namespace NGI {
namespace DT {

namespace {

struct Check {
	uint _failures = 0;
	uint _checks = 0;

	void expect(const char *tool, const Common::String &what, bool ok) {
		debug("DT mdream %s %s: %s", tool, what.c_str(), ok ? "ok" : "FAILED");
		_checks++;

		if (!ok)
			_failures++;
	}
};

// the numbers are those of the RU 199705 data and, where they differ, of the Czech 199907 data
void checkArchives(Check &check) {
	ArchiveIndex &index = sharedArchiveIndex();
	uint broken = 0;
	uint soundLibs = 0;
	const bool czech = Mdream::czechRules();

	for (uint i = 0; i < index.size(); i++) {
		broken += index.at(i)._broken ? 1 : 0;
		soundLibs += index.at(i)._soundLib ? 1 : 0;
	}

	check.expect("archives", Common::String::format("%u archives, %u files, %u broken", index.size(), index.totalFiles(), broken),
		index.size() == 7 && index.totalFiles() == (czech ? 5499 : 5468) && broken == 0);
	check.expect("archives", Common::String::format("%u sound libraries", soundLibs), soundLibs == 3);

	const int forest = index.findMember("NIKITA.DIB", 1);
	const int construct = index.findMember("INTER.DIB", 232);
	const int cottage = index.findMember("COTTAGE.DIB", 288);

	check.expect("archives", "the scene pictures are in the archives of their scenes",
		forest >= 0 && construct >= 0 && cottage >= 0 && index.at(forest)._sceneId == 1 && index.at(construct)._sceneId == 232 && index.at(cottage)._sceneId == 288);
	check.expect("archives", "the running scene is the forest", currentSceneId() == 1);
}

// the 2004 folder has FADE.NL as its only archive, the pictures and waves are loose files
void checkArchivesLoose(Check &check) {
	ArchiveIndex &index = sharedArchiveIndex();

	check.expect("archives", Common::String::format("%u archives, %u files, FADE.NL only", index.size(), index.totalFiles()),
		index.size() == 1 && index.totalFiles() == 1 && !index.at(0)._broken);
	check.expect("archives", "the running scene is the forest", currentSceneId() == 1);
}

void checkGraphicsLoose(Check &check) {
	GfxPicture picture;
	Common::String error;

	check.expect("graphics", "NIKITA.DIB 5682x480", gfxLoadPicture(Common::String(), "NIKITA.DIB", nullptr, GfxPaletteChoice(), picture, error) &&
		picture.width == 5682 && picture.height == 480);
	check.expect("graphics", "the picture of a frame in a folder of its animation", gfxLoadPicture(Common::String(), "0002\\Boy01p.5", nullptr, GfxPaletteChoice(), picture, error) &&
		picture.width == 66 && picture.height == 165);

	GfxSceneInfo info;
	uint sceneFailed = 0;

	gfxCollectScene(info, 0);

	for (uint i = 0; i < info.entries.size(); i++) {
		GfxPaletteChoice choice;

		choice.kind = GfxPaletteChoice::kScene;
		choice.scene = info.palette;

		if (!gfxHasLooseFile(info.entries[i].member) || !gfxLoadPicture(Common::String(), info.entries[i].member, nullptr, choice, picture, error))
			sceneFailed++;
	}

	check.expect("graphics", Common::String::format("scene %d: %u pictures, %u not decoded", info.sceneId, info.entries.size(), sceneFailed),
		info.sceneId == 1 && info.entries.size() == 2853 && sceneFailed == 0);
}

void checkGraphics(Check &check) {
	GfxPicture picture;
	Common::String error;
	const bool czech = Mdream::czechRules();

	check.expect("graphics", "NIKITA.DIB 5682x480", gfxLoadPicture("0001.NL", "NIKITA.DIB", nullptr, GfxPaletteChoice(), picture, error) &&
		picture.width == 5682 && picture.height == 480 && picture.checksum() == (czech ? 0xf90801be : 0xee6b750d));
	check.expect("graphics", "INTER.DIB 640x480 with INTER.COL", gfxLoadPicture("0232.NL", "INTER.DIB", nullptr, GfxPaletteChoice(), picture, error) &&
		picture.width == 640 && picture.height == 480 && picture.facts.palette == "0232.NL/INTER.COL");
	check.expect("graphics", "BOY01P.5 66x165 with a mask", gfxLoadPicture("0001.NL", "BOY01P.5", nullptr, GfxPaletteChoice(), picture, error) &&
		picture.width == 66 && picture.height == 165 && picture.facts.hasMask && picture.checksum() == (czech ? 0xea119619 : 0x282f0e1c));

	// every picture of the three scene archives
	uint decoded = 0;
	uint failed = 0;
	uint all = 0;

	for (const char *name : {"0001.NL", "0232.NL", "0288.NL"}) {
		GfxArchive *archive = gfxOpenArchive(name);

		gfxClassify(*archive);
		all += archive->pictures.size();

		for (uint i = 0; i < archive->pictures.size(); i++) {
			if (gfxLoadPicture(name, archive->members[archive->pictures[i]].name, nullptr, GfxPaletteChoice(), picture, error))
				decoded++;
			else
				failed++;
		}
	}

	check.expect("graphics", Common::String::format("%u of %u pictures of the scene archives decode, %u failed", decoded, all, failed),
		all == (czech ? 2651 + 1605 + 285 : 2643 + 1575 + 276) && failed == 0);

	// the pictures of the scene in memory
	GfxSceneInfo info;
	uint sceneFailed = 0;

	gfxCollectScene(info, 0);

	for (uint i = 0; i < info.entries.size(); i++) {
		GfxPaletteChoice choice;

		choice.kind = GfxPaletteChoice::kScene;
		choice.scene = info.palette;

		if (!gfxLoadPicture(gfxSceneArchiveName(info.sceneId), info.entries[i].member, nullptr, choice, picture, error))
			sceneFailed++;
	}

	check.expect("graphics", Common::String::format("scene %d: %u pictures, %u not decoded", info.sceneId, info.entries.size(), sceneFailed),
		info.sceneId == 1 && info.entries.size() == 2853 && sceneFailed == 0);
}

void checkAnimations(Check &check) {
	AnimData data;
	const Common::Array<AnimSceneInfo> scenes = data.scenes();
	const int expected[3][2] = {{1, 17}, {232, 16}, {288, 11}};

	check.expect("animations", Common::String::format("%u scenes in memory", scenes.size()), scenes.size() == 3);

	for (const auto &scene : expected) {
		Common::Array<AnimObjectInfo> objects;
		const bool ok = data.objects(scene[0], objects);

		check.expect("animations", Common::String::format("scene %d has %u objects", scene[0], objects.size()), ok && objects.size() == (uint)scene[1]);
	}

	AnimRef boy;

	boy.sceneId = 1;
	boy.objectId = 2;

	Common::Array<AnimStaticsInfo> statics;
	Common::Array<AnimMovementInfo> movements;
	Graphics::ManagedSurface picture;

	check.expect("animations", "the boy has 44 statics and 136 movements", data.statics(boy, statics) && statics.size() == 44 && data.movements(boy, movements) && movements.size() == 136);
	check.expect("animations", "statics 4 is a picture of 75x163", data.renderStatics(boy, 4, picture) && picture.w == 75 && picture.h == 163 &&
		AnimData::checksum(picture) == 0xa1075785);
	check.expect("animations", "phase 0 of movement 3 is a picture of 93x163", data.renderPhase(boy, 3, 0, picture) && picture.w == 93 && picture.h == 163);
}

void checkSounds(Check &check) {
	ArchiveIndex &index = sharedArchiveIndex();
	const Common::Array<SceneSound> sounds = collectSceneSounds();
	uint missing = 0;
	uint lists[3] = {};

	for (uint i = 0; i < sounds.size(); i++) {
		if (!sourceOfSceneSound(index, sounds[i]).valid())
			missing++;

		lists[sounds[i]._list == 1 ? 0 : (sounds[i]._list == 232 ? 1 : (sounds[i]._list == 288 ? 2 : 0))]++;
	}

	// the folder of 2004 has 320 of the 321 waves, so has the Czech library (33.wav, id 736)
	const bool loose = Mdream::looseTree();
	const bool czech = Mdream::czechRules() && !loose;

	check.expect("sounds", Common::String::format("%u sounds in the lists of the scenes, %u not in a library", sounds.size(), missing),
		loose ? (sounds.size() == 321 && missing <= 1) : czech ? (sounds.size() == 321 && missing == 1) : (sounds.size() == 319 && missing == 0));
	check.expect("sounds", Common::String::format("lists of the scenes 1, 232, 288: %u, %u, %u", lists[0], lists[1], lists[2]),
		lists[0] + lists[1] + lists[2] == sounds.size() && lists[1] > 0 && lists[2] > 0);

	// the first of each list is read and decoded
	uint decodable = 0;
	int seen = 0;

	for (uint i = 0; i < sounds.size(); i++) {
		if (sounds[i]._list == seen)
			continue;

		seen = sounds[i]._list;

		Common::Array<byte> data;
		SoundFormat format;
		const SoundSource source = sourceOfSceneSound(index, sounds[i]);

		if (readSoundSource(index, source, data)) {
			delete decodeSound(data, format);
			decodable += format._decodable ? 1 : 0;
		}
	}

	check.expect("sounds", Common::String::format("the first sound of %u lists decodes", decodable), decodable == 3);
}

void checkSceneDesign(Check &check) {
	SceneDesign design;
	const bool ok = sceneDesignCollect(design);

	check.expect("scenedesign", "the scene of the forest", ok && design._sceneId == 1 && design._width == 5682 && design._height == 480);
	check.expect("scenedesign", Common::String::format("layers: %u pictures, %u animations", design._counts[kSdPicture], design._counts[kSdAnimation]),
		design._counts[kSdPicture] == 1 && design._counts[kSdAnimation] == 17);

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
		surface.w == 5682 && surface.h == 480 && opaque == (uint)(surface.w * surface.h));
}

} // End of anonymous namespace

void selfTestMdream(const Common::String &tool) {
	Check check;
	const bool all = tool == "mdream";

	if (!g_ngi->usesEngine1997()) {
		debug("DT mdream: the game is not the 1997 engine");
		return;
	}

	if (all || tool == "mdream_archives") {
		if (Mdream::looseTree())
			checkArchivesLoose(check);
		else
			checkArchives(check);
	}

	if (all || tool == "mdream_graphics") {
		if (Mdream::looseTree())
			checkGraphicsLoose(check);
		else
			checkGraphics(check);
	}

	if (all || tool == "mdream_animations")
		checkAnimations(check);
	if (all || tool == "mdream_sounds")
		checkSounds(check);
	if (all || tool == "mdream_scenedesign")
		checkSceneDesign(check);

	debug("DT mdream %s: %u checks, %u failures", tool.c_str(), check._checks, check._failures);
}

} // namespace DT
} // namespace NGI
