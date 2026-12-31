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


#include "hollywood/tnbt/engine.h"

namespace Hollywood {
namespace NextBigThing {

enum { kSarcophagusChunk = 1, kDanChunk };

class Scene310 final : public NextBigThingScene {
public:
	void adjustRoom(const NextBigThingEngine &vm, RoomInfo &room) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void draw(NextBigThingEngine &vm) const override;
	bool canSave() const override { return false; }
};

static const Scene310 kTheaterBoothScene;

const Room kScene310 = {kTheaterBooth, -1, {}, {}, nullptr, 0, nullptr, 0, kTheaterBoothScene};

void Scene310::adjustRoom(const NextBigThingEngine &, RoomInfo &room) const {
	// A close-up is a part of another room, and has its lines. This one has only a picture.
	room.texts = kBedroom;
	room.maps = 0;
}

void Scene310::enter(NextBigThingEngine &vm, uint, bool) const {
	vm.playMovie("VC01");
	if (!vm._musics[kCharacterMusic].isPlaying())
		vm.playTheme(6, kMusicVolume, 2500, 0, kCharacterMusic);
	vm._dialogue.clear();
	vm._dialogue.setOption(0, 0, true, 0, 80, 0, 0, 0, true, true);
	vm._dialogue.setOption(0, 1, true, 0, 80, 2, 0, 0, true, true);
	vm._dialogue.setOption(0, 2, true, 0, 80, 3, 0, 0, true, true);
	vm._dialogue.setOption(0, 3, true, 0, 81, 5, 0, 0, true, true);
	// Dan does not say what one reads, and Krom-Ha wants to hear the first three lines.
	vm._inConversation = true;
	while (vm.running() && (vm._dialogue.isVisible(0, 0) || vm._dialogue.isVisible(0, 1) || vm._dialogue.isVisible(0, 2))) {
		switch (vm.choose()) {
		case 0:
			vm.say(81, 0);
			vm.say(82, vm._dialogue.isVisible(0, 1) ? 0 : 1);
			break;
		case 1:
			vm.say(81, 2);
			vm.say(82, 2);
			break;
		case 2:
			vm.say(81, 3);
			vm.say(82, vm._dialogue.isVisible(0, 0) || vm._dialogue.isVisible(0, 1) ? 3 : 4);
			break;
		case 3:
			vm.say(81, 5);
			vm.say(82, 5);
			vm.say(81, 6);
			break;
		default:
			continue;
		}
		vm._dialogue.advance();
	}
	vm._inConversation = false;
	vm.say(82, 10);
	vm.wait(160);
	vm.say(82, 11);
	vm._musics[kCharacterMusic].fadeOut(3000);
	vm.showGoal(7, TextStore::textId(vm._room.texts, 83, 0));
	vm.playMovie("VC02");
	vm.enter(kBedroom, 1);
}

void Scene310::draw(NextBigThingEngine &vm) const {
	vm.drawAnimation(kSarcophagusChunk, 0);
	vm.drawAnimation(kDanChunk, 22 + vm.face(vm.isPlayerTalking()));
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
