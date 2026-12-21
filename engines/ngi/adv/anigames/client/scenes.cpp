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


#include "ngi/adv/anigames/client/client.h"
#include "ngi/adv/anigames/client/cutscenes.h"
#include "ngi/adv/anigames/client/foto.h"
#include "ngi/adv/anigames/client/office.h"
#include "ngi/adv/anigames/client/sea.h"
#include "ngi/adv/anigames/client/talks.h"

namespace NGI {

namespace AniGames {

namespace {

// a scene whose class is not in the port yet: it starts and stops, it does nothing else
class UnportedScene : public ClientScene {
public:
	UnportedScene(GameSystem *system, uint16 dataScene) : ClientScene(system, dataScene) {}

	void handleMessage(const Message *message) override {
		if (message->_cmd == kMsgSceneStart)
			warning("STUB/untested: the scene %d is not ported", _dataScene);
	}
};

class DefaultFactory : public SceneFactory {
public:
	DefaultFactory() : _foto(new FotoData) {}

	ClientScene *create(SceneSlot slot, GameSystem *system) override {
		const uint16 *scenes = sceneDataScenes(slot);

		if (ClientScene *scene = createCutScene(slot, system))
			return scene;

		switch (slot) {
		case kSlotOffice:
			return new Office(system);

		case kSlotTalks:
			return new Talks(system);

		case kSlotFotoPanorama:
			return new Foto(system, scenes, _foto);

		case kSlotFotoZone:
			return new FotoZone(system, scenes, _foto);

		case kSlotFotoResult:
			return new FotoResult(system, _foto);

		case kSlotSea:
			return new Sea(system, scenes[0]);

		default:
			return new UnportedScene(system, scenes[0]);
		}
	}

private:
	// the photos of the hunt are shared by the three scenes
	Common::SharedPtr<FotoData> _foto;
};

} // End of anonymous namespace

SceneFactory *createSceneFactory() {
	return new DefaultFactory();
}

} // End of namespace AniGames

} // End of namespace NGI
