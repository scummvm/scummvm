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

#include "common/system.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

class Scene7010 final : public RunawayScene {
public:
	bool loadMap(RunawayEngine &vm) const override;
	void init(RunawayEngine &vm, bool restore) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void updateAmbient(RunawayEngine &vm, uint elapsed) const override;
	void advance(RunawayEngine &vm) const override;
	void adjustCamera(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	void finishAnimation(RunawayEngine &vm) const override;
	bool canWalkInRoom(const RunawayEngine &vm) const override { return false; }
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	SceneId speechRoom(const RunawayEngine &vm) const override;

private:
	static void panColiseum(RunawayEngine &vm, bool up);
	static void tarantulaFootsteps(RunawayEngine &vm, uint first, uint last);
	static void advanceSpiders(RunawayEngine &vm);
	static void advanceTarantula(RunawayEngine &vm);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"COLISEUM", {}, {}, 301, 302, -1, -1, 1, 4, "ENTER THE COLISEUM"},
	{"TARANTULA", {}, {}, 303, 304, -1, -1, 1, 3, "TALK TO #"},
	{"SOLDIER", {}, {}, 305, 306, -1, -1, 1, 3, "TALK TO #"},
	{"SOLDIER", {}, {}, 305, 306, -1, -1, 1, 3, "TALK TO #"},
	{"WALKIE-TALKIE", {}, {}, 307, 308, -1, -1, 1, 2, nullptr},
	{"TERRARIUM", {}, {}, 309, 310, -1, -1, 1, 2, "GET SPIDER"},
	{"CRATE", {}, {}, 311, 312, -1, -1, 1, 2, nullptr},
	{"FAT-HEADED STATUE", {}, {}, 313, 314, -1, -1, 1, 2, "KNOCK OVER STATUE"},
	{"STATUE", {}, {}, 315, 316, -1, -1, 1, 2, "KNOCK OVER STATUE"},
	{"OPENING", {}, {}, 318, 320, -1, -1, 1, 2, nullptr},
	{"OPENING", {}, {}, 319, 320, -1, -1, 1, 2, nullptr},
	{"GALLERY", {}, {}, 322, 321, -1, -1, 4, 4, "GO BACK"},
	{"GALLERY", {}, {}, 322, 321, -1, -1, 4, 4, "GO BACK"},
};

const ItemAction kItems[] = {
	{kAdelina, 0, 329, "THROW ADELINA THROUGH THE SLOT"}, // Throw Adelina through the slot.
	{kNoItem, 0, 330, nullptr}, // Throw another item through the slot.
	{kAdelina, 2, 326, "GIVE SPIDER TO TARANTULA"}, // Give Adelina to Tarantula.
	{kProbes, 2, 1, "GIVE # TO TARANTULA"}, // Give the dental probes to Tarantula.
	{kNoItem, 2, 325, "GIVE # TO TARANTULA"}, // Give Tarantula another item.
};

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{3, RoomGraphic::kAnimation}, {5, RoomGraphic::kAnimation}, {7, RoomGraphic::kAnimation},
	{9, RoomGraphic::kAnimation}, {11, RoomGraphic::kAnimation}, {13, RoomGraphic::kAnimation},
	{15, RoomGraphic::kAnimation}, {17, RoomGraphic::kPatch}, {18, RoomGraphic::kPatch},
	{19, RoomGraphic::kAnimation}, {21, RoomGraphic::kAnimation}, {23, RoomGraphic::kAnimation},
	{25, RoomGraphic::kAnimation}, {27, RoomGraphic::kAnimation}, {29, RoomGraphic::kAnimation},
	{31, RoomGraphic::kAnimation}, {33, RoomGraphic::kPatch}, {34, RoomGraphic::kPatch},
	{35, RoomGraphic::kAnimation}, {37, RoomGraphic::kAnimation}
};

static const Scene7010 kColiseumScene;

const Room kScene7010 = {
	kColiseum, 1024, 872, 39, {0, 0, 0, 272},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), nullptr, 0,
	nullptr, 0,
	kGraphics, ARRAYSIZE(kGraphics), -1, 80, kColiseumScene
};

bool Scene7010::loadMap(RunawayEngine &vm) const {
	return vm.loadWalkMap(vm._archive, 1, false);
}

void Scene7010::init(RunawayEngine &vm, bool) const {
	memset(vm._coliseumActors, 0, sizeof(vm._coliseumActors));
	memset(vm._spiders, 0, sizeof(vm._spiders));
	vm._soldierPause = vm._tarantulaReply = 0;
	vm._npcFrame = 191;
}

void Scene7010::enter(RunawayEngine &vm, uint entry) const {
	vm.setPosition(512, 650, 1);
	if (entry == 7011 || entry == 7012) {
		if (entry == 7011) {
			vm.movie(53);
			vm.animate(35, 0, 66, true);
			vm.reply(4, 9, 36);
			vm.reply(4, 10, 28);
			vm.reply(4, 11, 36);
			vm.reply(4, 31, 36);
			vm.animate(37, 78, 92, true);
			vm.reply(4, 12, 28);
			vm.animate(35, 127, 131, true);
			vm.reply(4, 13, 36);
			vm.reply(4, 14, 28);
			vm.reply(4, 41, 36);
			vm.animate(37, 92, 78, true);
			vm.reply(4, 42, 28);
			vm.reply(4, 43, 36);
			vm.animate(37, 78, 92, true);
			vm.reply(4, 44, 28);
			vm.animate(35, 130, 127);
			vm.animate(35, 66, 73);
			vm.animate(35, 107, 110);
			vm.effect(143);
			vm.reply(4, 15, 44);
			vm.reply(4, 16, 44);
			vm.animate(35, 109, 107);
			vm.animate(35, 73, 73);
			vm.reply(4, 17, 36);
			vm.effect(144);
			vm.reply(4, 18, 28);
			vm.effect(143);
			vm.animate(35, 72, 66);
			vm.animate(35, 127, 131);
			vm.animate(37, 92, 78, true);
			vm.reply(4, 19, 36);
			vm.reply(4, 20, 12);
			vm.reply(4, 21, 36);
			vm.animate(37, 78, 92, true);
			vm.reply(4, 22, 28);
			vm.reply(4, 23, 36);
			vm.reply(4, 24, 28);
			vm.goTo(7082);
		} else {
			vm.animate(35, 0, 66, true);
			vm.replyGlobal(232, 0, 36);
			vm.animate(37, 78, 92, true);
			vm.replyGlobal(232, 1, 28);
			vm.animate(35, 127, 131, true);
			vm.replyGlobal(232, 2, 36);
			vm.replyGlobal(232, 3, 28);
			vm.replyGlobal(232, 4, 36);
			vm.animate(37, 92, 78, true);
			vm.replyGlobal(232, 5, 28);
			vm.replyGlobal(232, 6, 36);
			vm.sayGlobal(235);
			vm.movie(54);
			vm.goTo(7084);
		}
	} else if (!vm.flag(kVisitedColiseum)) {
		vm.animate(31, 0, 0);
		vm.reply(0, 15, 28);
		vm.animate(31, 10, 49);
		for (uint i = 0; i < 5; ++i) {
			vm.footstep(1, 1000, -10);
			vm.delay(360);
		}
		vm.animate(19, 25, 25);
		static const byte colors[] = {34, 28, 43, 34, 17, 43, 28};
		for (uint i = 0; i < ARRAYSIZE(colors); ++i)
			vm.reply(0, i, colors[i]);
		vm.effect(90);
		vm.delay(800);
		vm.effect(91);
		for (uint i = 0; i < 4; ++i) {
			vm.footstep(1, 1000, -10);
			vm.delay(600);
		}
		vm.animate(19, 26, 75, true);
		vm.reply(0, 7, 34);
		vm.animate(19, 76, 143, true);
		vm.reply(0, 8, 17);
		vm.effect(144);
		vm.reply(0, 9, 28);
		vm.effect(143);
		vm.animate(19, 182, 191);
		vm.animate(19, 221, 264);
		vm.animate(19, 296, 304);
		vm.effect(144);
		vm.reply(0, 10, 28);
		vm.effect(143);
		vm.animate(19, 303, 296, true);
		vm.reply(0, 11, 34);
		vm.continueAnimation(19, 264, 264);
		vm.reply(0, 12, 17);
		vm.animate(19, 327, 332);
		vm.reply(0, 13, 28);
		vm.animate(19, 343, 349);
		vm.animate(19, 264, 264);
		vm.say(0, 14);
		vm.setFlag(kVisitedColiseum);
	} else if (!vm.flag(kSwappedSpider) && vm.flag(kVisitedColiseum) == 1) {
		vm.animate(19, 327, 327);
		vm.effect(92);
		vm.delay(4000);
		vm.animate(19, 328, 332);
		vm.delay(3200);
		vm.reply(0, 20, 28);
		vm.reply(0, 21, 44);
		vm.reply(0, 22, 28);
		vm.reply(0, 23, 44);
		vm.animate(19, 343, 349);
		vm.animate(19, 264, 264);
		vm.animate(19, 351, 390);
		vm.animate(19, 191, 203);
		vm.reply(0, 24, 28);
		if (vm.flag(kDroveOffSoldiers) == 2)
			vm.reply(0, 25, 28);
		vm.animate(19, 204, 219);
		vm.setFlag(kVisitedColiseum, 2);
	}
}

void Scene7010::updateAmbient(RunawayEngine &vm, uint elapsed) const {
	if (vm._inventory)
		return;
	// Tarantula's lip-sync frames also update her eyes, independently of her idle animation.
	if ((vm._speechIndex >= 0 && vm._speechColor == 28) || (vm._backgroundLine >= 0 && vm._backgroundColor == 28)) {
		for (uint tick = vm._roomTime % 50; tick < elapsed; tick += 50)
			vm._npcBlink = !vm._npcBlink && !vm.randomVariant(25);
	}
	// Tarantula walks at 60 ms per frame, the soldiers at 80 ms.
	for (uint tick = vm._roomTime % 60; tick < elapsed; tick += 60)
		advanceTarantula(vm);
	for (uint tick = vm._roomTime % 100; tick < elapsed; tick += 100)
		advanceSpiders(vm);
	if (vm._roomTime % 1000 < elapsed) {
		if (!vm.randomVariant(5))
			vm.setFlag(kCallSoldier, !vm.flag(kCallSoldier));
		if (!vm.randomVariant(5))
			vm.setFlag(kLookAtSpiders, !vm.flag(kLookAtSpiders));
	}
}

void Scene7010::advance(RunawayEngine &vm) const {
	if (vm._entry == 7011 || vm._entry == 7012) {
		vm._npcBlink = !vm._npcBlink && vm._animation != 35 && !vm.randomVariant(25);
		vm._otherNpcBlink = !vm._otherNpcBlink && vm._animation != 37 && !vm.randomVariant(25);
	}

	// The first two soldiers can leave together and reappear on opposite sides.
	static const uint starts[] = {1, 52, 134, 227, 292};
	for (uint i = 0; i < ARRAYSIZE(vm._coliseumActors); ++i) {
		uint &frame = vm._coliseumActors[i];
		if (!frame) {
			if (vm.randomVariant(2))
				continue;
			const uint choice = vm.randomVariant(i < 2 ? 30 : 9);
			if (choice < 9) {
				frame = starts[choice / 2];
			} else if (i < 2 && !vm._coliseumActors[1 - i]) {
				vm._coliseumActors[0] = vm._coliseumActors[1] = 375;
				vm._soldierPause = 200;
				i = 1;
			}
		} else if (frame == 431) {
			if (!i && vm._soldierPause)
				--vm._soldierPause;
			if (!vm._soldierPause)
				frame = 440;
		} else if (frame == 51 || frame == 291) {
			frame = vm.randomVariant(5) ? 0 : (frame == 51 ? 1 : 227);
		} else if ((frame == 117 || frame == 205) && !vm.randomVariant(5)) {
			frame = frame == 117 ? 72 : 161;
		} else if (frame == 133 || frame == 226 || frame == 374 ||
				frame + 1 == vm._graphics[5 + i * 2].frameCount()) {
			frame = 0;
		} else {
			++frame;
		}
	}
}

void Scene7010::adjustCamera(RunawayEngine &vm) const {
	vm._camera.y = 272;
}

void Scene7010::draw(RunawayEngine &vm) const {
	vm.drawGraphic(5, vm._coliseumActors[0]);
	vm.drawGraphic(7, vm._coliseumActors[1]);
	vm.drawGraphic(17);
	for (uint i = 2; i < ARRAYSIZE(vm._coliseumActors); ++i)
		vm.drawGraphic(5 + i * 2, vm._coliseumActors[i]);
	if (vm._coliseumActors[1] > 405 && vm._coliseumActors[1] < 441)
		vm.drawGraphic(18);
	vm.drawGraphic(21, 1);
	for (uint i = 0; i < ARRAYSIZE(vm._spiders); ++i)
		vm.drawGraphic(23 + 2 * i, vm._spiders[i].frame);

	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const uint mouth = vm._speechIndex >= 0 ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	if (vm._entry == 7011 || vm._entry == 7012) {
		uint colonel = vm._npcFrame;
		if (vm._animation == 35) {
			vm.drawGraphic(35, frame);
			if (frame <= 66 && vm._animationLast == 66 && !vm._reverseAnimation)
				colonel = frame;
		} else if (vm._overlayFrame == 116 || vm._overlayFrame == 131 || vm._overlayFrame == 73) {
			vm.drawTalkingPose(35, vm._overlayFrame, vm._speechColor == 28 ? mouth : 0, vm._npcBlink);
		} else {
			vm.drawGraphic(35, vm._overlayFrame);
		}
		if (vm._animation == 37)
			vm.drawGraphic(37, frame);
		else if (colonel == 67 || colonel == 92)
			vm.drawTalkingPose(37, colonel, vm._speechColor == 36 ? mouth : 0, vm._otherNpcBlink);
		else
			vm.drawGraphic(37, colonel);
	} else if (vm.flag(kSwappedSpider)) {
		vm.drawGraphic(33);
		if (!vm.flag(kTookRadio))
			vm.drawGraphic(34);
	} else if (anim == 31) {
		vm.drawGraphic(19, 25);
		if (frame)
			vm.drawGraphic(31, frame);
		else
			vm.drawTalkingPose(31, 0, mouth, vm._npcBlink);
	} else if (anim == 19) {
		if (frame == 332)
			vm.drawTalkingPose(19, frame, vm._speechColor == 28 ? mouth : 0, vm._npcBlink);
		else
			vm.drawGraphic(19, frame);
	} else if (vm._npcFrame == 332 && vm._backgroundLine >= 0 && vm._backgroundColor == 28) {
		vm.drawTalkingPose(19, 332, vm._audio.mouth(vm._roomTime - vm._backgroundStart, true), vm._npcBlink);
	} else {
		vm.drawGraphic(19, vm._npcFrame);
	}
	vm.drawGraphic(3, vm.coliseumFrame());
}

uint Scene7010::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 35 || vm._animation == 37)
		return 80;
	return kAnimationFrameTime;
}

void Scene7010::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{31, 1, 470, 0, {19, 26, 32, 38, 44}},
		{35, 1, 470, 0, {9, 16, 23, 28, 34, 40, 46, 52, 58, 65}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	if (vm._animation == 31 && last >= 20)
		vm._camera.y = 271 - (last - 20) * 170 / 29;
	if (vm._animation == 19) {
		tarantulaFootsteps(vm, first, last);
		if (last >= 46 && last <= 143)
			vm._camera.y = 101 + MIN<uint>(last - 46, 65) * 148 / 65;
	}
}

void Scene7010::finishAnimation(RunawayEngine &vm) const {
	if (vm._animation == 19 && (vm._animationLast == 264 || vm._animationLast == 219)) {
		vm._npcFrame = vm._animationLast == 264 ? 264 : 191;
		vm._npcDirection = vm._animationLast == 219 ? -1 : 1;
	} else if (vm._animation == 35) {
		if (vm._animationLast == 66 && !vm._reverseAnimation) {
			vm._overlayFrame = 116;
			vm._npcFrame = 67;
		} else {
			vm._overlayFrame = vm._animationLast;
		}
	} else if (vm._animation == 37) {
		vm._npcFrame = vm._animationLast == 78 ? 67 : 92;
	}
}

byte Scene7010::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (id == 4 && vm._coliseumActors[0] >= 375)
		return 0;
	if (id == 2 || id == 5 || id == 14) {
		if (vm.flag(kSwappedSpider))
			return id == 5 && !vm.flag(kTookRadio) ? 5 : 0;
		if (vm._npcFrame < 221)
			return id == 14 ? 0 : 2;
		return vm._npcFrame >= 264 && vm._npcFrame < 351 && id == 14 ? 2 : 0;
	}
	return RunawayScene::resolveHotspot(vm, id);
}

const char *Scene7010::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if ((id == 3 || id == 4) && use)
		return vm.flag(kCallSoldier) ? "CALL THE SOLDIER" : "SPEAK WITH THE SOLDIER";
	if (id == 6 && !use && vm.flag(kLookAtSpiders))
		return "LOOK AT SPIDERS";
	if (id == 7 && vm.flag(kSawCrate)) {
		if (!vm.flag(kSwappedSpider))
			return use ? "GET GLOVES" : "LOOK AT GLOVES";
		return use ? "GET UNIFORM" : "LOOK AT UNIFORM";
	}
	if (id == 10 || id == 11)
		return use ? "PEEK THROUGH SLOT" : id == 10 ? "LOOK HIGHER UP" : "LOOK LOWER DOWN";
	if (id == 12 || id == 13)
		return use ? "RETURN TO THE GALLERY" : "LOOK TOWARDS THE GALLERY";
	return nullptr;
}

bool Scene7010::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the coliseum.
	case 303: // Look at Tarantula.
	case 313: // Look at the fat-headed statue.
	case 325: // Give Tarantula another item.
		vm.say(action - 300, vm.randomVariant(3));
		break;
	case 302: { // Enter the coliseum.
		const uint choice = vm.flag(kTriedColiseum) ? vm.randomVariant(4) : 0;
		if (choice < 2)
			vm.say(2, choice);
		else if (choice == 2)
			vm.sayGlobal(5);
		else
			vm.sayGlobal(6, vm.randomVariant(2));
		vm.setFlag(kTriedColiseum);
		break;
	}
	case 304: // Talk to Tarantula.
		vm.say(4, vm.randomVariant(4));
		break;
	case 305: // Look at a soldier.
		vm.say(5, vm.randomVariant(vm.flag(kMetSoldiers) ? 5 : 4));
		break;
	case 306: { // Speak to or call a soldier.
		const uint choice = vm.flag(kCallSoldier) ? 0 : vm.randomVariant(6);
		if (vm.flag(kCallSoldier))
			vm.say(6, 3);
		else if (choice < 3)
			vm.say(6, choice);
		else if (choice == 3)
			vm.sayGlobal(1, vm.randomVariant(3));
		else
			vm.sayGlobal(choice == 4 ? 4 : 25);
		break;
	}
	case 307: // Look at the walkie-talkie.
	case 315: // Look at the other statue.
	case 322: // Look towards the gallery.
		vm.say(action - 300);
		break;
	case 308: // Take the walkie-talkie.
		vm.say(8);
		vm.goTo(7085);
		break;
	case 309: // Look at the terrarium or the spiders.
		vm.say(9, vm.flag(kLookAtSpiders));
		break;
	case 310: // Take a spider.
		vm.say(10, vm.flag(kSwappedSpider) ? 2 : vm.flag(kCaughtSpider));
		break;
	case 311: // Inspect the crate and its contents.
		if (!vm.flag(kSawCrate)) {
			vm.say(11);
			vm.say(11, 2);
		} else {
			vm.say(11, vm.flag(kSwappedSpider) ? 3 : 1 + vm.randomVariant(2));
		}
		vm.setFlag(kSawCrate);
		break;
	case 312: // Take the crate, gloves or uniform.
		if (!vm.flag(kSwappedSpider) && !vm.flag(kSawCrate)) {
			vm.say(11);
			vm.say(11, 2);
			vm.setFlag(kSawCrate);
		}
		vm.say(12, vm.flag(kSwappedSpider) ? 2 : vm.flag(kTriedCrate));
		vm.setFlag(kTriedCrate);
		break;
	case 314: // Knock over the fat-headed statue.
	case 316: // Knock over the other statue.
		vm.say(14, vm.randomVariant(4));
		break;
	case 317: { // Inspect the opening.
		const uint choice = vm.flag(kSwappedSpider) ? 1 : vm.flag(kTriedOpening) ? vm.randomVariant(3) : 0;
		if (choice < 2)
			vm.say(17, choice);
		else
			vm.sayGlobal(14, vm.randomVariant(3));
		vm.setFlag(kTriedOpening);
		break;
	}
	case 318: // Look higher up.
	case 319: // Look lower down.
		panColiseum(vm, action == 318);
		break;
	case 320: // Peek through the slot.
		if (vm.flag(kSwappedSpider))
			vm.say(17, 1);
		else
			vm.say(20, vm.randomVariant(2));
		break;
	case 321: // Return to the gallery.
		vm.goTo(7081);
		break;
	case 326: // Give Adelina to Tarantula.
		vm.say(26, vm.randomVariant(2));
		break;
	case 329: // Throw Adelina through the slot.
		if (!vm.flag(kSawCrate)) {
			vm.sayGlobal(230);
		} else if (vm.flag(kDroveOffSoldiers) == 2) {
			vm.goTo(7083);
		} else {
			vm.sayGlobal(230, vm.flag(kNeedDistraction) ? 2 : 1);
			vm.setFlag(kNeedDistraction);
		}
		break;
	default:
		return false;
	}
	return true;
}

SceneId Scene7010::speechRoom(const RunawayEngine &vm) const {
	return vm._entry == 7011 ? kOpening : kColiseum;
}

void Scene7010::panColiseum(RunawayEngine &vm, bool up) {
	const int y = up ? vm._room->cameraLimits.top : vm._room->cameraLimits.bottom;
	if (vm._camera.y != y) {
		vm.panTo(0, y, ABS(vm._camera.y - y) * 2);
		return;
	}
	const uint choice = vm.flag(kSwappedSpider) ? 2 : vm.randomVariant(5);
	if (choice < 3)
		vm.say(18, choice);
	else if (choice == 3)
		vm.sayGlobal(6, vm.randomVariant(2));
	else
		vm.sayGlobal(5);
}

void Scene7010::tarantulaFootsteps(RunawayEngine &vm, uint first, uint last) {
	static const uint steps[] = {26, 36, 46, 56, 66, 76, 86, 96, 106, 116, 124, 198, 217, 236, 250, 263, 365, 378, 388};
	for (uint step : steps) {
		if (first <= step && step <= last)
			vm._audio.playFootstep(1, 470, 0);
	}
}

void Scene7010::advanceSpiders(RunawayEngine &vm) {
	for (uint i = 0; i < ARRAYSIZE(vm._spiders); ++i) {
		RunawayEngine::Spider &spider = vm._spiders[i];
		const uint count = vm._graphics[23 + 2 * i].frameCount();
		if (count < 2)
			continue;

		// The first spider can repeat its full cycle. The others rest at
		// either end of their path before retracing their steps.
		if (i == 0 && spider.frame + 1 == count) {
			spider.frame = vm.randomVariant(5) ? 0 : 1;
			continue;
		}
		if (!spider.frame || spider.frame + 1 == count) {
			if (vm.randomVariant(30))
				continue;
			spider.reverse = spider.frame != 0;
		}
		spider.frame += spider.reverse ? -1 : 1;
	}
}

void Scene7010::advanceTarantula(RunawayEngine &vm) {
	if (vm._entry != 7010 || vm.flag(kSwappedSpider) || (vm._backgroundLine >= 0 && vm._backgroundColor == 28))
		return;
	if (vm._speechIndex < 0 || vm._speechColor != 28)
		vm._npcBlink = !vm._npcBlink && vm._heldAnimation == 19 && vm._heldFrame == 332 && !vm.randomVariant(25);
	if (vm._animation || vm._heldAnimation)
		return;
	if (vm._npcHold) {
		--vm._npcHold;
		return;
	}
	const bool quiet = vm._backgroundLine < 0 && vm._speechIndex < 0 && vm._commands.empty();
	// Tarantula makes the same gesture from either end of the room, between
	// the two halves of her remark. The intervening frames are empty.
	switch (vm._npcFrame) {
	case 143: case 304:
		if (vm._tarantulaReply) {
			vm._npcDirection = 1;
			vm._npcFrame = vm._npcFrame == 143 ? 172 : 305;
		} else if (vm._npcFrame == 304 && vm._npcDirection < 0) {
			--vm._npcFrame;
		} else if (!vm.randomVariant(vm._npcFrame == 143 ? 20 : 5)) {
			if (vm._npcFrame == 143 && vm.randomVariant(4)) {
				vm._npcDirection = 1;
				vm._npcFrame = 182;
			} else if (quiet) {
				const uint32 line = 70128000 + 20 * vm.randomVariant(3);
				vm.startBackgroundDialogue(line, 28);
				vm._tarantulaReply = line + 10;
			}
		}
		break;
	case 176: case 311:
		vm._npcDirection = -1;
		--vm._npcFrame;
		break;
	case 172: case 305:
		if (vm._npcDirection > 0) {
			++vm._npcFrame;
		} else if (quiet) {
			vm._npcFrame = vm._npcFrame == 172 ? 143 : 304;
			vm.startBackgroundDialogue(vm._tarantulaReply, 28);
			vm._tarantulaReply = 0;
		}
		break;
	case 191: case 202: {
		const uint choice = vm._npcFrame == 191 ? vm.randomVariant(7) : 0;
		if (!choice && quiet) {
			if (vm._npcFrame == 202)
				vm._npcFrame = 203;
			// Two remarks about the smell require the Stenchazol.
			const bool smell = vm.flag(kDroveOffSoldiers) == 2;
			const uint line = vm.randomVariant(smell ? 8 : 6);
			vm.startBackgroundDialogue(70128100 + 10 * (!smell && line == 5 ? 7 : line), 28);
		} else if (choice == 1 || choice == 6) {
			vm._npcFrame = 190;
			vm._npcDirection = -1;
		} else if (choice == 2 || choice == 3) {
			vm._npcFrame = 221;
			vm._npcDirection = 1;
		} else if (choice && quiet) {
			vm._npcFrame = 192;
			vm._npcDirection = 1;
		}
		break;
	}
	case 219:
		vm._npcFrame = 190;
		vm._npcDirection = -1;
		break;
	case 264:
		vm._npcDirection = 1;
		if (!vm.randomVariant(20)) {
			static const uint right[] = {265, 296, 351, 327};
			const uint next = right[vm.randomVariant(ARRAYSIZE(right))];
			if (next != 327 || (quiet && vm._guardTopics))
				vm._npcFrame = next;
		}
		break;
	case 295: case 349:
		vm._npcFrame = 264;
		break;
	case 332:
		vm._npcFrame = 343;
		break;
	case 390:
		vm._npcFrame = 191;
		break;
	default:
		vm._npcFrame += vm._npcDirection;
		tarantulaFootsteps(vm, vm._npcFrame, vm._npcFrame);
		if (vm._npcFrame == 181)
			vm._npcFrame = 143;
		else if (vm._npcFrame == 295 && vm._npcDirection < 0)
			vm._npcFrame = 264;
		else if (vm._npcFrame == 176 || vm._npcFrame == 311)
			vm._npcHold = 23;
		else if (vm._npcFrame == 332 && quiet)
			vm.startBackgroundDialogue(vm.randomVariant(2) ? 70128200 : 70100130, 28);
		break;
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
