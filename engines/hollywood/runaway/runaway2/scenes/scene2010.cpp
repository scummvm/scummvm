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

#include "hollywood/runaway/runaway2/cutscene.h"

namespace Hollywood {
namespace Runaway2 {

class Scene2010 final : public RunawayScene {
public:
	bool loadExtraGraphics(RunawayEngine &vm) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void update(RunawayEngine &vm, uint elapsed) const override;
	void advance(RunawayEngine &vm) const override;
	void draw(RunawayEngine &vm) const override;
	void startAnimation(RunawayEngine &vm) const override;
	uint animationFrameTime(const RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override { return id >= 3 && id <= 5; }
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	byte replyColor(uint row) const override { return 13; }
	uint topicRow(const RunawayEngine &vm, const Topic &topic) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;
	void cancelDialogue(RunawayEngine &vm) const override;

private:
	static void finishDoorbell(RunawayEngine &vm);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"DOORBELL", {1108, 519}, {990, 480}, 301, 302, 0, -1, 1, 2, "RING #"},
	{"SHRUBBERY", {}, {235, 480}, 303, 304, 0, 0, 1, 2, "GET BERRIES"},
	{"ENVIRONMENTALISTS' CABIN", {30, 560}, {0, 610}, 305, 306, 0, 3, 4, 4, "GO TO THE TOWER"},
	{"PATH TO THE SHELTER", {1900, 560}, {1900, 610}, 307, 308, 0, 3, 4, 4, "GO TO MOUNTAINSIDE"},
	{"FROZEN RIVER", {580, 680}, {600, 1000}, 309, 310, 0, 3, 4, 4, "LOOK TOWARDS FROZEN RIVER"},
	{"GATE", {}, {1211, 480}, 311, 312, 0, 0, 1, 2, "OPEN GATES"},
	{"PATHWAY", {}, {1193, 900}, 313, 314, 0, 0, 1, 4, "RETURN TO MAIN ROAD"},
	{"CAMERA", {}, {1410, 480}, 315, 316, 0, 0, 1, 2, "DISABLE #"},
};

const ItemAction kItems[] = {
	{kBottle, 2, 317, nullptr}, // Use the bottle on the shrubs.
	{kChainsaw, 6, 319, "BREAK @ WITH #"}, // Cut through the gates with the chainsaw.
	{kStick, 8, 318, "BREAK @ WITH #"}, // Break the camera with the hockey stick.
	{kChainsaw, 8, 318, "BREAK @ WITH #"}, // Break the camera with the chainsaw.
	{kAntlers, 8, 318, "BREAK @ WITH #"}, // Break the camera with the antlers.
	{kFirewood, 8, 318, "BREAK @ WITH #"}, // Break the camera with the firewood.
};

const Response kResponses[] = {
	{305, 14}, // Look towards the tower.
	{309, 16}, // Look towards the frozen river.
	{313, 19}, // Look at the path.
	{316, 22}, // Disable the camera.
};

const Topic kTopics[] = {
	{0, 0, 10, 0, 1, true, true},
	{0, 1, 10, 0, 1, true, true},
	{0, 2, 10, 1, 1, true, true},
	{0, 3, 10, 2, 1, true, true},
	{0, 4, 10, 3, 1, true, true},
	{0, 5, 10, 4, 1, true, true},
	{0, 6, 10, 5, 1, true, true},
	{0, 7, 10, 6, 1, true, true},
	{0, 8, 255, 7, 0, true, false},
	{10, 0, 255, 8, 1, true, true},
	{10, 1, 255, 9, 1, true, true},
	{10, 2, 255, 10, 1, true, true},
	{10, 3, 255, 11, 1, true, true},
	{10, 4, 255, 12, 1, true, true},
	{10, 5, 255, 13, 1, true, true},
	{10, 6, 255, 14, 1, true, true},
	{10, 7, 255, 15, 1, true, true},
	{10, 8, 255, 7, 0, true, false},
};

} // End of anonymous namespace

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kPatch}, {5, RoomGraphic::kMask}, {6, RoomGraphic::kAnimation}, {8, RoomGraphic::kAnimation},
	{10, RoomGraphic::kAnimation}, {12, RoomGraphic::kAnimation}, {18, RoomGraphic::kAnimation}
};

static const Scene2010 kSimonsHouseScene;

const Room kScene2010 = {
	kSimonsHouse, 1924, 700, 36, {100, 0, 800, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 101, 80, kSimonsHouseScene
};

bool Scene2010::loadExtraGraphics(RunawayEngine &vm) const {
	static const SceneGraphic arrival[] = {
		{20, RoomGraphic::kAnimation}, {22, RoomGraphic::kAnimation}, {24, RoomGraphic::kAnimation},
		{26, RoomGraphic::kAnimation}, {28, RoomGraphic::kAnimation}
	};

	static const SceneGraphic departure[] = {
		{16, RoomGraphic::kAnimation}, {30, RoomGraphic::kAnimation}, {32, RoomGraphic::kAnimation},
		{34, RoomGraphic::kAnimation}
	};

	if (vm._entry == 2010)
		return vm.loadBanks(arrival, ARRAYSIZE(arrival));
	if (vm._entry == 2014)
		return vm.loadBanks(departure, ARRAYSIZE(departure));
	return true;
}

void Scene2010::enter(RunawayEngine &vm, uint entry) const {
	switch (entry) {
	case 2010:
		vm._position = Common::Point(1108, 519);
		vm._facing = 7;
		vm.movie(11);
		vm.effect(43);
		vm.animate(16, 12, 31);
		vm.setPosition(1108, 519, 7);
		vm.reply(3);
		vm.say(2);
		vm.reply(3, 1);
		vm.say(2, 1);
		vm.reply(90, 1);
		vm.startWalk(1108, 519, 5);
		vm.reply(0, 2, 29);
		vm.waitForWalk();
		vm.say(2, 2);
		vm.approach(370, 484, 5);
		vm.say(2, 5);
		vm.animate(24, 13, 26);
		vm.reply(0, 3, 29);
		vm.animate(24, 37, 129);
		vm.animate(24, 167, 167);
		vm.reply(0, 4, 29);
		vm.animate(24, 130, 166, true);
		vm.say(2, 3);
		vm.animate(24, 167, 167);
		vm.reply(0, 5, 29);
		vm.animate(24, 94, 94);
		vm.animate(24, 167, 167);
		vm.reply(0, 6, 29);
		vm.animate(24, 178, 264);
		vm.say(2, 4);
		vm.animate(24, 265, 273);
		vm.goTo(2061);
		break;
	case 2011:
		vm._position = Common::Point(30, 560);
		vm._facing = 3;
		vm.approach(205, 560, 3);
		break;
	case 2012:
		vm._position = Common::Point(799, 644);
		vm._facing = 1;
		vm.approach(900, 565, 1);
		break;
	case 2013:
		vm._position = Common::Point(1890, 560);
		vm._facing = 5;
		vm.approach(1750, 550, 5);
		break;
	case 2014:
		vm._position = Common::Point(1108, 519);
		vm._facing = 7;
		vm.effect(31);
		vm.say(30);
		vm.animate(32, 35, 54);
		vm.animate(32, 0, 28);
		vm.animate(32, 29, 85, true);
		vm.reply(3, 1);
		vm.reply(30, 2, 29);
		vm.animate(32, 96, 97);
		vm.animate(32, 98, 146, true);
		vm.reply(30, 3);
		vm.animate(32, 147, 178, true);
		vm.say(30, 4);
		vm.animate(32, 179, 188, true);
		vm.reply(30, 5, 29);
		vm.movie(10);
		vm.movie(26);
		vm.goTo(2200);
		break;
	}
}

void Scene2010::update(RunawayEngine &vm, uint elapsed) const {
	if (vm._roomTime % 250 < elapsed)
		vm._audio.playHouseSound(vm._position.x);
}

void Scene2010::advance(RunawayEngine &vm) const {
	// The camera sweeps the gate until Brian rings, then turns towards him.
	const bool ringing = vm._animation == 6 || (vm._animation == 14 && vm._animationFrame >= 17) ||
		(vm._animation == 16 && vm._animationFrame >= 15) ||
		(vm._animation == 32 && vm._animationLast == 85 && vm._animationFrame >= 16);
	if (ringing)
		vm._npcHold = 1;
	else if ((vm._entry == 2014 && vm._animation == 32 && vm._animationLast == 146) ||
			(vm._entry != 2014 && !vm._dialogue && vm._commands.empty()))
		vm._npcHold = 0;

	if (vm._npcHold) {
		if (vm._npcFrame == 51)
			vm._audio.playEffect(32);
		if (vm._npcFrame < 73)
			++vm._npcFrame;
	} else {
		if (vm._npcFrame >= 43)
			vm._npcDirection = -1;
		else if (!vm._npcFrame)
			vm._npcDirection = 1;
		if (vm._npcFrame == 40 && vm._npcDirection < 0)
			vm._audio.playEffect(31);
		vm._npcFrame += vm._npcDirection;
	}
}

void Scene2010::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const bool departure = vm._entry == 2014 && anim == 32;
	// Joshua turns first. His walk restarts at frame 0 and skips the mouth poses at 86-95.
	uint time = 0;
	if (departure) {
		if (vm._animationLast == 54)
			time = frame - 34;
		else
			time = frame < 86 ? frame + 21 : frame + 11;
	}
	if (time < 53)
		vm.drawGraphic(8);
	else
		vm.drawGraphic(34, time > 160 ? time - 160 : 0);

	// Brian holds his hand still while the doorbell completes its own movement.
	int bell = 0;
	if (departure)
		bell = 12 - ABS((int)time - 48);
	else if (anim == 6)
		bell = frame;
	else if (anim == 14)
		bell = frame <= 21 ? (int)frame - 17 : 33 - (int)frame;
	else if (anim == 16 && vm._entry == 2010)
		bell = 12 - ABS((int)frame - 27);
	else if (anim == 16)
		bell = frame <= 18 ? (int)frame - 15 : 30 - (int)frame;
	vm.drawGraphic(6, MAX(0, bell));
	vm.drawGraphic(vm._roomTime / 80 % 10 < 3 ? 10 : 12, vm._npcFrame);
	if (departure) {
		if (time < 53)
			vm.drawGraphic(16, time > 21 ? time - 21 : 0);
		else
			vm.drawGraphic(30, time < 156 ? CLIP<int>((int)time - 121, 0, 14) : time - 141);
		vm.drawGraphic(32, frame == 85 && vm._speechColor == 29 && vm._speechIndex >= 0 ?
			85 + vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : frame);
	} else if (anim == 6) {
		if (vm._position.x < 991)
			vm.drawGraphic(14, 21);
		else
			vm.drawGraphic(16, 18);
	} else {
		if (vm._entry == 2010 && anim == 24 && frame >= 178) {
			// Both actors walk away in sync. Brian pauses for his last line.
			uint brian = frame <= 189 ? 0 : MIN<uint>(68, frame - 189);
			if (frame >= 265)
				brian = frame - 161;
			else if (frame == 264 && vm._speechIndex >= 0)
				brian += vm._audio.mouth(vm._system->getMillis() - vm._speechStart);
			vm.drawGraphic(20, brian);
			vm.drawGraphic(24, frame);
		} else {
			if (vm._entry == 2010) {
				uint joshua = anim == 24 ? frame : (vm._roomTime / 80) % 13;
				if (vm._speechIndex >= 0 && vm._npcSpeaking && vm._speechColor == 29)
					joshua = (joshua == 167 ? 167 : 26) + vm._audio.mouth(vm._system->getMillis() - vm._speechStart);
				vm.drawGraphic(24, joshua);
			} else if (vm._entry == 2014) {
				vm.drawGraphic(32, 35);
			}
			if (anim == 24)
				vm.drawBrian();
			else
				vm.drawActor();
		}
	}
	if (vm._position.y < 550)
		vm.drawGraphic(5);
	vm.drawGraphic(4, 0, 25 - vm._camera.x / 4);
}

void Scene2010::startAnimation(RunawayEngine &vm) const {
	if (vm._animation == 16 && vm._animationFrame < 15)
		vm.startFootprints(18, 60);
	else if (vm._animation == 24 && vm._animationFrame == 13)
		vm.startFootprints(26, 80, 0, 199);
}

uint Scene2010::animationFrameTime(const RunawayEngine &vm) const {
	if (vm._animation == 24)
		return 80;
	return kAnimationFrameTime;
}

void Scene2010::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const FootstepCue steps[] = {
		{16, 3, -1, 0, {10, 27}},
		{24, 3, -1, 0, {21, 204, 207, 219, 225, 230}},
		{32, 3, 1100, 519, {12, 27, 70, 75, 79, 125, 179, 184}}
	};
	vm.playFootstepCues(steps, ARRAYSIZE(steps), first, last);

	if (vm._animation == 24) {
		if (first <= 195 && last >= 195)
			vm.startFootprints(26, 80, 311, 411);
		if (first <= 201 && last >= 201)
			vm.startFootprints(22, 60);
	}

	static const AnimationCue cues[] = {
		{14, 17, 30, 1}, {16, 15, 30, 1},
		{32, 16, 30, 1}, {32, 99, 44, 1}, {32, 165, 45, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

int Scene2010::actorHeight(const RunawayEngine &, Common::Point p) const {
	return 317 + (p.y - 519) * 28 / 81;
}

const char *Scene2010::actionCaption(const RunawayEngine &, byte id, bool use) const {
	if (!use && id >= 3 && id <= 5)
		return "LOOK AT MOUNTAINSIDE";
	if (!use && id == 6)
		return "LOOK AT HOUSE ENTRANCE";
	if (!use && id == 7)
		return "LOOK AT PATH";
	return nullptr;
}

bool Scene2010::performAction(RunawayEngine &vm, uint action) const {
	switch (action) {
	case 301: // Look at the doorbell.
		vm.say(10, vm.flag(kAteSushi) ? 2 : vm.randomVariant(2));
		break;
	case 302: // Ring the doorbell.
		vm.say(11, vm.randomVariant(2));
		if (vm.position().x < 991) {
			vm.approach(903, 496, 1);
			vm.animate(14, 0, 21);
			vm.animate(6, 5, 12);
			vm.animate(14, 22, 37);
			vm.setPosition(903, 496, 1);
		} else {
			vm.approach(1108, 519, 7);
			vm.animate(16, 0, 18);
			vm.animate(6, 4, 12);
			vm.animate(16, 19, 31);
			vm.setPosition(1108, 519, 7);
		}
		vm.reply(3);
		vm.converse();
		break;
	case 303: // Examine the shrubs.
		vm.say(12, vm.randomVariant(2));
		break;
	case 304: // Pick the berries.
		if (vm.randomVariant(10) < 7)
			vm.say(13);
		else
			vm.sayGlobal(4);
		break;
	case 306: // Go to the tower.
		vm.goTo(2041);
		break;
	case 307: // Look towards the shelter.
		vm.say(15, vm.flag(kAteSushi));
		break;
	case 308: // Take the path to the mountainside.
		vm.goTo(2082);
		break;
	case 310: // Head towards the frozen river.
		vm.goTo(2032);
		break;
	case 311: { // Look at the entrance to the house.
		const uint choice = vm.randomVariant(5);
		vm.say(17, choice < 2 ? choice : choice - 1);
		break;
	}
	case 312: // Open the gates.
	case 314: // Return to the main road.
	case 315: // Look at the camera.
	case 317: // Use the bottle on the shrubs.
		vm.say(action - 294, vm.randomVariant(2));
		break;
	case 318: // Try to smash the camera.
		vm.say(vm.randomVariant(2) ? 24 : 22);
		break;
	case 319: // Cut through the gates with the chainsaw.
		vm.say(25);
		if (vm.restoredContentEnabled())
			vm.say(25, 1);
		break;
	default:
		return false;
	}
	return true;
}

uint Scene2010::topicRow(const RunawayEngine &vm, const Topic &topic) const {
	return !vm._page && !topic.slot ? 2 : 80;
}

void Scene2010::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	vm.say(!vm._page && !topic.slot ? 2 : 80, topic.question);
	if (topic.question != 7)
		vm.reply(!vm._page ? 3 : 90, topic.answer);
	vm._page = topic.next;
	if (vm._page != 255)
		vm.converse(255);
	else
		finishDoorbell(vm);
}

void Scene2010::cancelDialogue(RunawayEngine &vm) const {
	vm.say(80, 7);
	vm.reply(90);
	finishDoorbell(vm);
}

void Scene2010::finishDoorbell(RunawayEngine &vm) {
	vm.approach(vm._position.x, vm._position.y, 4);
	vm.say(11, 2 + vm.randomVariant(2));
}

#ifdef USE_BINK

bool RunawayEngine::Cutscene::professorSimon() {
	static const Face faces[] = {
		{Common::Rect(384, 191, 417, 219), Common::Rect(399, 176, 410, 186), 12},
		{Common::Rect(543, 201, 584, 231), Common::Rect(554, 188, 570, 199), 27},
		{Common::Rect(838, 225, 970, 356), Common::Rect(877, 191, 908, 221), 12},
		{Common::Rect(54, 263, 251, 392), Common::Rect(159, 213, 199, 255), 27},
		{Common::Rect(452, 278, 596, 462), Common::Rect(455, 204, 573, 270), 29},
		{Common::Rect(498, 267, 643, 465), Common::Rect(526, 205, 640, 266), 29},
		{Common::Rect(367, 285, 599, 507), Common::Rect(418, 244, 556, 275), 27},
		{Common::Rect(395, 293, 619, 505), Common::Rect(457, 245, 589, 285), 27},
		{Common::Rect(336, 236, 583, 599), Common::Rect(344, 146, 541, 234), 29},
		{Common::Rect(411, 239, 675, 599), Common::Rect(447, 128, 664, 238), 29},
		{Common::Rect(130, 318, 403, 532), Common::Rect(305, 253, 343, 306), 27},
		{Common::Rect(666, 305, 864, 505), Common::Rect(659, 230, 826, 304), 29},
		{Common::Rect(194, 304, 218, 317), Common::Rect(185, 291, 209, 303), 28},
		{Common::Rect(204, 292, 223, 312), Common::Rect(190, 294, 203, 303), 28},
		{Common::Rect(282, 246, 308, 263), Common::Rect(281, 233, 305, 243), 28},
		{Common::Rect(287, 243, 313, 259), Common::Rect(286, 233, 313, 241), 28},
		{Common::Rect(481, 212, 511, 247), Common::Rect(), 29}
	};
	static const uint16 shots[] = {1, 1, 67, 67, 67, 133, 199, 265, 331, 397, 463, 463, 529, 540, 551, 562, 1};
	_poses = faces;
	auto speak = [&](uint line, uint pose) {
		if (_clip != "B26.000" && !openMovie("B26.000"))
			return false;
		return closeUp(shots[pose], line, pose);
	};
	auto clip = [&](const char *name, uint first, uint last, const Cue *cues, uint count) {
		if ((_clip != name && !openMovie(name)) || !play(first, last, cues, count))
			return false;
		waitLine();
		return playing();
	};

	if (!openFaces("B26.000") || !openMovie("B26.001") || !play(1, 1))
		return false;
	say(4100);
	for (uint i = 1; i <= 6; ++i)
		say(4100 + i, i % 2 ? 27 : 29);
	static const Cue arrival[] = {{2, 4107, 12}, {2, 4108, 27}};
	if (!clip("B26.001", 2, 370, arrival, ARRAYSIZE(arrival)))
		return false;
	music(7, 128);
	say(4109, 27);

	for (uint i = 0; i <= 4; ++i) {
		if (!speak(4200 + i, 3 + i % 2))
			return false;
	}
	if (!speak(4205, 6) || !speak(4206, 8) || !clip("B26.002", 1, 8, nullptr, 0) ||
			!speak(4207, 9) || !speak(4208, 6))
		return false;
	startLine(4209, 29);
	if (!clip("B26.003", 1, 8, nullptr, 0) || !clip("B26.004", 1, 72, nullptr, 0) ||
			!speak(4210, 7) || !speak(4211, 8))
		return false;
	startLine(4212, 27);
	if (!clip("B26.005", 1, 100, nullptr, 0) || !clip("B26.002", 1, 8, nullptr, 0) ||
			!speak(4213, 9) || !speak(4214, 7))
		return false;
	say(4215, 29);
	if (!speak(4216, 16) || !speak(4217, 0) || !speak(4300, 1) || !speak(4301, 6))
		return false;
	startLine(4302, 29);
	if (!clip("B26.003", 1, 8, nullptr, 0) || !speak(4303, 7))
		return false;
	startLine(4304, 27);
	if (!clip("B26.006", 1, 59, nullptr, 0))
		return false;
	static const byte discussion[] = {2, 3, 4, 10, 11, 10};
	for (uint i = 0; i < ARRAYSIZE(discussion); ++i) {
		if (!speak(4305 + i, discussion[i]))
			return false;
	}
	startLine(4311, 27);
	if (!clip("B26.005", 1, 41, nullptr, 0) || !speak(4312, 2) || !speak(4313, 2) ||
			!speak(4314, 3) || !speak(4315, 2) || !speak(4316, 4) ||
			!clip("B26.001", 371, 378, nullptr, 0) || !speak(4317, 5))
		return false;

	static const Cue explanation[] = {
		{380, 4318, 29}, {424, 4400, 12}, {432, 4401, 27}, {441, 4402, 27},
		{477, 4403, 12}, {477, 4404, 29}, {485, 4405, 27}, {2135, 4500, 38}
	};
	static const Cue flashback[] = {{2415, 4501, 12}, {2663, 4502, 38}};
	static const Cue returnToHouse[] = {
		{2909, 4503, 38}, {3162, 4600, 12}, {3208, 4601, 12}, {3208, 4602, 27}, {3208, 4603, 29}
	};
	if (!clip("B26.001", 379, 2214, explanation, ARRAYSIZE(explanation)) ||
			!clip("B26.007", 1, 140, nullptr, 0) || !clip("B26.001", 2215, 2783, flashback, ARRAYSIZE(flashback)) ||
			!clip("B26.007", 1, 140, nullptr, 0) || !clip("B26.001", 2784, 3556, returnToHouse, ARRAYSIZE(returnToHouse)))
		return false;
	if (!speak(4700, 1) || !speak(4701, 0) || !speak(4702, 8) || !clip("B26.006", 1, 59, nullptr, 0) ||
			!speak(4703, 8) || !clip("B26.002", 1, 8, nullptr, 0) || !speak(4704, 9))
		return false;
	say(4705);
	if (!play(199, 199))
		return false;
	say(4706);
	if (!speak(4707, 6) || !speak(4708, 2) || !speak(4709, 6))
		return false;
	say(4710);

	static const Cue computer[] = {{3594, 4711, 12}, {3658, 4712, 29}};
	static const Cue reply[] = {{1, 4801, 27}, {1, 4802, 29}};
	Chat chat(*this);
	if (!openMovie("B26.001") || !play(3557, 3712, computer, ARRAYSIZE(computer)) ||
			!chat.open() || !chat.firstMessage(4800))
		return false;
	if (!clip("I18.001", 1, 195, reply, ARRAYSIZE(reply)) || !speak(4900, 10) || !speak(4901, 11))
		return false;

	music(14, 128);
	static const Cue call[] = {
		{2, 5000, 28}, {2, 5001, 36}, {2, 5002, 28}, {2, 5003, 36}, {2, 5004, 28}, {2, 5005, 36}
	};
	static const Cue books[] = {{3714, 5100, 27}, {3714, 5101, 29}, {3714, 5102, 27}};
	if (!clip("B26.008", 1, 750, call, ARRAYSIZE(call)) ||
			!clip("B26.001", 3713, 4062, books, ARRAYSIZE(books)) || !chat.view(Chat::kHands))
		return false;
	startLine(5200);
	chat.type();
	chat.pressEnter();
	if (!chat.view(Chat::kFront))
		return false;
	chat.draw(0);
	chat.leanBack();
	chat.reply(5201);
	chat.leanForward();
	if (!chat.view(Chat::kHands))
		return false;
	startLine(5202, 20);
	chat.type();
	_effect.stop();

	static const Cue visitors[] = {{4064, 6000, 20}, {4064, 6001, 34}, {4064, 6002, 20}, {4064, 6003, 34}};
	if (!clip("B26.001", 4063, 4427, visitors, ARRAYSIZE(visitors)) || !speak(6004, 12))
		return false;
	say(6005, 20);
	if (!clip("B26.001", 4428, 4448, nullptr, 0) || !speak(6006, 13))
		return false;
	startLine(6007, 17);
	if (!clip("B26.001", 4449, 4492, nullptr, 0) || !speak(6008, 14) ||
			!clip("B26.001", 4493, 4508, nullptr, 0) || !speak(6009, 15))
		return false;
	static const Cue departure[] = {
		{4571, 6100, 28}, {4718, 6101, 17}, {4718, 6102, 28}, {4998, 6103, 28},
		{5167, 6200, 27}, {5167, 6201, 12}, {5167, 6202, 27}, {5167, 6203, 12},
		{5167, 6204, 27}, {5535, 6205, 29}, {5535, 6206, 12}
	};
	return clip("B26.001", 4509, 5805, departure, ARRAYSIZE(departure));
}

#endif

} // End of namespace Runaway2
} // End of namespace Hollywood
