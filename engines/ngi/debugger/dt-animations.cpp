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


#include "common/debug.h"

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/scene.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-animations-data.h"

namespace NGI {
namespace DT {

struct AnimationsState {
	AnimData data;
};

void initAnimations() {
	_state->_animations = new AnimationsState();
}

void showAnimations() {
	if (!_state->_showAnimations)
		return;

	if (ImGui::Begin("Animations", &_state->_showAnimations))
		ImGui::TextDisabled("not written yet");

	ImGui::End();
}

// one object: its statics and movements, the first phases, the first and the last picture
static void selfTestObject(AnimData &data, const AnimObjectInfo &object, int maxMovements) {
	Common::Array<AnimStaticsInfo> statics;
	Common::Array<AnimMovementInfo> movements;

	data.statics(object.ref, statics);
	data.movements(object.ref, movements);

	debug("DT animations obj %s id %d copy %d statics %u movements %u pos %d,%d z %g flags %x%s", object.name.c_str(), object.ref.objectId, object.ref.copyId,
		object.staticsCount, object.movementsCount, object.pos.x, object.pos.y, object.z, object.flags, object.hero ? " hero" : "");

	for (uint i = 0; i < statics.size() && i < 3; i++) {
		Graphics::ManagedSurface picture;
		const bool ok = data.renderStatics(object.ref, statics[i].id, picture);

		debug("DT animations statics %d %s size %dx%d anchor %d,%d flags %x picture %s sum %08x", statics[i].id, statics[i].name.c_str(), statics[i].size.x, statics[i].size.y,
			statics[i].anchor.x, statics[i].anchor.y, statics[i].flags, ok ? "ok" : "none", ok ? AnimData::checksum(picture) : 0);
	}

	for (uint i = 0; i < movements.size() && (int)i < maxMovements; i++) {
		const AnimMovementInfo &movement = movements[i];
		Common::Array<AnimPhaseInfo> phases;

		data.phases(object.ref, movement.id, phases);

		debug("DT animations mov %d %s phases %u loop %d ms %d link %d from %d to %d mirrorOf %d dur %d", movement.id, movement.name.c_str(), movement.phases,
			movement.loopDelay, movement.durationMs, movement.link, movement.fromId, movement.toId, movement.mirrorOfId, movement.durationMs);

		for (uint j = 0; j < phases.size() && j < 4; j++)
			debug("DT animations phase %d %g %g %dx%d anchor %d,%d top %d,%d delay %d flags %x", phases[j].index, phases[j].dx, phases[j].dy, phases[j].size.x, phases[j].size.y,
				phases[j].anchor.x, phases[j].anchor.y, phases[j].topLeft.x, phases[j].topLeft.y, phases[j].delay, phases[j].flags);

		if (phases.empty())
			continue;

		Graphics::ManagedSurface first, last;
		const bool okFirst = data.renderPhase(object.ref, movement.id, 0, first);
		const bool okLast = data.renderPhase(object.ref, movement.id, phases.size() - 1, last);

		debug("DT animations sum mov %d first %s %08x last %s %08x", movement.id, okFirst ? "ok" : "none", okFirst ? AnimData::checksum(first) : 0,
			okLast ? "ok" : "none", okLast ? AnimData::checksum(last) : 0);
	}
}

static void selfTestScene(AnimData &data, int sceneId, int maxObjects, int maxMovements) {
	Common::Array<AnimObjectInfo> objects;

	if (!data.objects(sceneId, objects)) {
		debug("DT animations scene %d not available: %s", sceneId, data.lastError().c_str());

		return;
	}

	debug("DT animations scene %d objects %u", sceneId, objects.size());

	for (uint i = 0; i < objects.size() && (int)i < maxObjects; i++)
		selfTestObject(data, objects[i], maxMovements);
}

void selfTestAnimations() {
	AnimData data;
	const Common::Array<AnimSceneInfo> scenes = data.scenes();
	int current = 0;

	debug("DT animations game %d version %u scenes %u: %s", g_ngi->getGameGID(), g_ngi->_gameVersion, scenes.size(), data.describeSupport().c_str());

	for (const AnimSceneInfo &scene : scenes) {
		debug("DT animations scene-list %d %s source %d%s", scene.sceneId, scene.name.c_str(), (int)scene.source, scene.current ? " current" : "");

		if (scene.current)
			current = scene.sceneId;
	}

	if (!current && g_ngi->_currentScene)
		current = g_ngi->_currentScene->_sceneId;

	selfTestScene(data, current, 6, 3);

	// a scene that is not in memory
	for (const AnimSceneInfo &scene : scenes) {
		if (scene.source == kAnimScenePrivate && !scene.current) {
			selfTestScene(data, scene.sceneId, 3, 2);
			break;
		}
	}

	data.dropPrivate();
}

void cleanupAnimations() {
	delete _state->_animations;
	_state->_animations = nullptr;
}

} // namespace DT
} // namespace NGI
