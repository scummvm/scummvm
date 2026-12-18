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

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/adv/newrobinson/module.h"
#include "ngi/adv/newrobinson/newrobinson.h"
#include "ngi/debugger/dt-animations-data.h"
#include "ngi/debugger/dt-graphics-data.h"

namespace NGI {
namespace DT {

// New Robinson: the objects (.OB) of a scene and the two characters play .FS scripts, a script is a
// movement of the tool and its frames are the phases (the pictures are the NGB members of the .MV).

namespace {

enum {
	kCharacterBase = 1000,
	kFonBase = 100
};

Newrobinson::Game *nrGame() {
	return Newrobinson::activeGame();
}

// the script of a movement id of an object or a character, null when there is none
Newrobinson::Script *nrScript(Newrobinson::Game &game, const AnimRef &ref, int movementId, Common::String &name) {
	if (ref.sceneId < 0 || ref.sceneId >= static_cast<int>(game._scenes.size()))
		return nullptr;

	if (ref.objectId >= kCharacterBase) {
		const uint index = ref.objectId - kCharacterBase;

		if (index >= game._characters.size())
			return nullptr;

		Newrobinson::Character &person = game._characters[index];

		if (movementId >= kFonBase) {
			const uint fon = movementId - kFonBase;

			if (fon >= person._fonScripts.size())
				return nullptr;

			name = person._fonScripts[fon]._name;

			return &person._fonScripts[fon];
		}

		if (movementId < 1 || movementId > static_cast<int>(person._doScripts.size()))
			return nullptr;

		name = person._doScripts[movementId - 1]._name;

		return &person._doScripts[movementId - 1];
	}

	Newrobinson::Scene &place = game._scenes[ref.sceneId];

	if (ref.objectId < 0 || ref.objectId >= static_cast<int>(place._objects.size()) || movementId != 1)
		return nullptr;

	name = place._objects[ref.objectId]._script._name;

	return &place._objects[ref.objectId]._script;
}

} // End of anonymous namespace

void nrScenes(Common::Array<AnimSceneInfo> &result) {
	Newrobinson::Game *game = nrGame();

	if (!game)
		return;

	for (uint i = 0; i < game->_scenes.size(); i++) {
		AnimSceneInfo info;

		info.sceneId = i;
		info.name = game->_scenes[i]._name;
		info.current = game->_sceneIndex == static_cast<int>(i);
		info.source = game->_scenes[i]._loaded ? kAnimSceneMemory : kAnimSceneNone;
		result.push_back(info);
	}
}

bool nrObjects(int sceneId, Common::Array<AnimObjectInfo> &result) {
	Newrobinson::Game *game = nrGame();

	if (!game || sceneId < 0 || sceneId >= static_cast<int>(game->_scenes.size()))
		return false;

	const Newrobinson::Scene &place = game->_scenes[sceneId];

	for (uint i = 0; i < place._objects.size(); i++) {
		const Newrobinson::Object &object = place._objects[i];
		AnimObjectInfo info;

		info.ref.sceneId = sceneId;
		info.ref.objectId = i;
		info.name = object._name;
		info.pos = Common::Point(object._x, object._y);
		info.z = object._z;
		info.visible = object._active != 0;
		info.movementsCount = object._hasScript ? 1 : 0;
		info.curMovementId = object._hasScript ? 1 : 0;
		info.curFrame = object._hasScript ? object._script._currentFrame : -1;
		result.push_back(info);
	}

	// the characters walk in every scene: the grid position is shown
	for (uint i = 0; i < game->_characters.size(); i++) {
		const Newrobinson::Character &person = game->_characters[i];
		AnimObjectInfo info;

		info.ref.sceneId = sceneId;
		info.ref.objectId = kCharacterBase + i;
		info.name = person._name;
		info.pos = Common::Point(person._x, person._y);
		info.z = person._z;
		info.hero = true;
		info.visible = person._visible == 1 && game->_sceneIndex == sceneId;
		info.movementsCount = person._doScripts.size() + person._fonScripts.size();
		result.push_back(info);
	}

	return true;
}

bool nrMovements(const AnimRef &ref, Common::Array<AnimMovementInfo> &result) {
	Newrobinson::Game *game = nrGame();

	result.clear();

	if (!game || ref.sceneId < 0 || ref.sceneId >= static_cast<int>(game->_scenes.size()))
		return false;

	if (ref.objectId >= kCharacterBase) {
		const uint index = ref.objectId - kCharacterBase;

		if (index >= game->_characters.size())
			return false;

		const Newrobinson::Character &person = game->_characters[index];

		for (uint i = 0; i < person._doScripts.size() + person._fonScripts.size(); i++) {
			const bool fon = i >= person._doScripts.size();
			const Newrobinson::Script &script = fon ? person._fonScripts[i - person._doScripts.size()] : person._doScripts[i];
			AnimMovementInfo info;

			info.id = fon ? kFonBase + i - person._doScripts.size() : i + 1;
			info.name = script._name;
			info.label = fon ? "rest script" : "action script";
			info.phases = script._frames.size();
			result.push_back(info);
		}

		return true;
	}

	const Newrobinson::Scene &place = game->_scenes[ref.sceneId];

	if (ref.objectId < 0 || ref.objectId >= static_cast<int>(place._objects.size()))
		return false;

	if (place._objects[ref.objectId]._hasScript) {
		AnimMovementInfo info;

		info.id = 1;
		info.name = place._objects[ref.objectId]._script._name;
		info.label = "object script";
		info.phases = place._objects[ref.objectId]._script._frames.size();
		result.push_back(info);
	}

	return true;
}

bool nrPhases(const AnimRef &ref, int movementId, Common::Array<AnimPhaseInfo> &result) {
	Newrobinson::Game *game = nrGame();
	Common::String name;

	result.clear();

	if (!game)
		return false;

	Newrobinson::Script *script = nrScript(*game, ref, movementId, name);

	if (!script)
		return false;

	for (uint i = 0; i < script->_frames.size(); i++) {
		const Newrobinson::Frame &frame = script->_frames[i];
		AnimPhaseInfo info;

		info.index = i;
		info.delay = frame._delay;
		info.durationMs = frame._delay;
		info.commandKind = frame._statements.empty() ? -1 : 0;
		info.commandMessage = frame._statements.size();
		info.loaded = !frame._picture.empty();
		result.push_back(info);
	}

	return true;
}

AnimLiveState nrLive(const AnimRef &ref) {
	Newrobinson::Game *game = nrGame();
	AnimLiveState state;
	Common::String name;

	if (!game)
		return state;

	if (ref.objectId >= kCharacterBase) {
		const uint index = ref.objectId - kCharacterBase;

		if (index < game->_characters.size() && ref.sceneId == game->_sceneIndex) {
			const Newrobinson::Character &person = game->_characters[index];

			state.found = true;
			state.pos = Common::Point(person._x, person._y);
			state.moving = person._action._playing;
			state.movementId = 0;
			state.frame = person._action._currentFrame;
			state.frames = person._action._totalFrames;
		}

		return state;
	}

	if (ref.sceneId < 0 || ref.sceneId >= static_cast<int>(game->_scenes.size()) || ref.objectId < 0 ||
			ref.objectId >= static_cast<int>(game->_scenes[ref.sceneId]._objects.size()))
		return state;

	const Newrobinson::Object &object = game->_scenes[ref.sceneId]._objects[ref.objectId];

	state.found = true;
	state.pos = Common::Point(object._x, object._y);
	state.moving = object._hasScript && object._script._playing;
	state.movementId = object._hasScript ? 1 : 0;
	state.frame = object._script._currentFrame;
	state.frames = object._script._totalFrames;
	state.cycled = object._script._loop;

	return state;
}

bool nrRenderPhase(const AnimRef &ref, int movementId, int phase, Graphics::ManagedSurface &out) {
	Newrobinson::Game *game = nrGame();
	Common::String name;

	if (!game)
		return false;

	Newrobinson::Script *script = nrScript(*game, ref, movementId, name);

	if (!script || phase < 0 || phase >= static_cast<int>(script->_frames.size()))
		return false;

	Common::Array<byte> data = script->_frames[phase]._picture;

	// the frames that are not preloaded are the members of the movie, after its two first ones
	if (data.empty()) {
		if (!script->_movie._lib || !script->_movie._lib->load(phase + 2, data))
			return false;
	}

	GfxPalette palette;
	const Newrobinson::Scene &place = game->_scenes[ref.sceneId];

	palette.count = 256;
	palette.name = "scene";

	if (place._palette.size() >= 1024) {
		for (uint i = 0; i < 256; i++)
			palette.words[i] = READ_LE_UINT32(&place._palette[4 * i]);
	} else {
		palette.setGray();
	}

	GfxPicture picture;
	Common::String error;
	GfxPaletteChoice choice;

	choice.kind = GfxPaletteChoice::kScene;
	choice.scene = palette;

	if (!gfxDecode(Common::String(), "FRAME.NGB", data.data(), data.size(), nullptr, choice, picture, error) || !picture.valid())
		return false;

	gfxPictureToSurface(picture, false, out);

	return true;
}

} // End of namespace DT
} // End of namespace NGI
