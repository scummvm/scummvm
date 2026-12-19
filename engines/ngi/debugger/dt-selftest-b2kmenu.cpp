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
#include "common/file.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/stream.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/menu.h"
#include "ngi/adv/barmalei2000/savegame.h"
#include "ngi/adv/barmalei2000/scene2887.h"
#include "ngi/adv/barmalei2000/scene3290.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;

struct Check {
	uint _done = 0;
	uint _failed = 0;

	void expect(bool condition, const char *what, int a = 0, int b = 0) {
		_done++;

		if (!condition) {
			_failed++;
			debug("DT b2kmenu FAILED %s %d %d", what, a, b);
		}
	}
};

typedef Common::Array<byte> Bytes;

// the bytes of a file of the save folder, else of the folder of the game
Bytes bytesOf(const Common::String &name) {
	Bytes bytes;
	Common::ScopedPtr<Common::SeekableReadStream> stream(g_system->getSavefileManager()->openForLoading(name));

	if (!stream) {
		Common::File *file = new Common::File();

		if (file->open(Common::Path(name)))
			stream.reset(file);
		else
			delete file;
	}

	if (!stream)
		return bytes;

	bytes.resize(stream->size());

	if (!bytes.empty())
		stream->read(&bytes[0], bytes.size());

	return bytes;
}

// the bytes of a file of the game folder
Bytes gameBytes(const Common::String &name) {
	Bytes bytes;
	Common::File file;

	if (!file.open(Common::Path(name)))
		return bytes;

	bytes.resize(file.size());

	if (!bytes.empty())
		file.read(&bytes[0], bytes.size());

	return bytes;
}

int dwordAt(const Bytes &bytes, uint offset) {
	if (offset + 4 > bytes.size())
		return -99999;

	return static_cast<int>(bytes[offset] | (bytes[offset + 1] << 8) | (bytes[offset + 2] << 16) | (static_cast<uint32>(bytes[offset + 3]) << 24));
}

bool sameBytes(const Bytes &a, const Bytes &b) {
	if (a.size() != b.size())
		return false;

	for (uint i = 0; i < a.size(); i++) {
		if (a[i] != b[i])
			return false;
	}

	return true;
}

// the first byte at which two files differ, -1 for none
int firstDifference(const Bytes &a, const Bytes &b) {
	for (uint i = 0; i < a.size() && i < b.size(); i++) {
		if (a[i] != b[i])
			return i;
	}

	return a.size() == b.size() ? -1 : static_cast<int>(MIN(a.size(), b.size()));
}

// the tables of the menu: the ids of the animations of the five types, the areas and the places
void testTables(Check &check) {
	check.expect(InterfaceMenu::panelId(0) == 2317 && InterfaceMenu::panelId(3) == 2320 && InterfaceMenu::panelId(4) == 4785, "panel ids");
	check.expect(InterfaceMenu::sliderId(0) == 2328 && InterfaceMenu::sliderId(4) == 4786, "level ids");
	check.expect(InterfaceMenu::sliderPictureId(1) == 2325 && InterfaceMenu::sliderPictureId(4) == 4793, "slider picture ids");
	check.expect(InterfaceMenu::yesId(2) == 2726 && InterfaceMenu::noId(2) == 2730 && InterfaceMenu::yesId(4) == 4791 && InterfaceMenu::noId(4) == 4792, "yes and no ids");
	check.expect(InterfaceMenu::buttonId(0, 0) == 2438 && InterfaceMenu::buttonId(2, 1) == 4482 && InterfaceMenu::buttonId(1, 2) == 2443 && InterfaceMenu::buttonId(4, 3) == 4789, "button ids");
	check.expect(InterfaceMenu::isPanelId(2317) && InterfaceMenu::isPanelId(2320) && InterfaceMenu::isPanelId(4785) && !InterfaceMenu::isPanelId(2316) && !InterfaceMenu::isPanelId(2321) && !InterfaceMenu::isPanelId(4786), "panel id test");

	// the areas of the main menu: the four buttons, the two sliders and the three levels
	check.expect(InterfaceMenu::rectOf(false, 0) == Common::Rect(62, 184, 121, 229), "menu area 0");
	check.expect(InterfaceMenu::rectOf(false, 3) == Common::Rect(308, 184, 367, 229), "menu area 3");
	check.expect(InterfaceMenu::rectOf(false, 6) == Common::Rect(80, 117, 128, 166) && InterfaceMenu::rectOf(false, 8) == Common::Rect(316, 115, 354, 164), "menu areas of the levels");
	check.expect(InterfaceMenu::rectOf(true, 0) == Common::Rect(73, 156, 169, 201) && InterfaceMenu::rectOf(true, 1) == Common::Rect(257, 156, 353, 201), "areas of the question");

	check.expect(InterfaceMenu::buttonPlace(false, 2) == Common::Point(257, 208) && InterfaceMenu::buttonPlace(true, 1) == Common::Point(304, 178), "places of the buttons");
	check.expect(InterfaceMenu::levelPlace(0) == Common::Point(70, 141) && InterfaceMenu::levelPlace(2) == Common::Point(304, 141), "places of the levels");
}

// the grid of the slots: five columns of 158 and four rows of 123, the frame is 150 by 99
void testSlots(Check &check) {
	for (int slot = 0; slot < InterfaceMenu::kSlots; slot++) {
		const int left = 8 + 158 * (slot % 5);
		const int top = 10 + 123 * (slot / 5);

		check.expect(slotAt(left, top) == slot && slotAt(left + 149, top + 98) == slot && slotAt(left + 75, top + 50) == slot, "slot grid", slot, slotAt(left, top));
		check.expect(slotAt(left + 150, top) == -1 && slotAt(left, top + 99) == -1 && slotAt(left + 157, top + 98) == -1, "slot gap", slot, slotAt(left + 150, top));
	}

	// the area right of the grid has the slots 5 to the next row: the raw value stays
	check.expect(slotAt(8 + 790, 10) == 5 && slotAt(8, 10 + 123 * 4) == 20, "raw slot beyond the grid", slotAt(8 + 790, 10), slotAt(8, 10 + 123 * 4));
}

// the layout of the file written from the known values
void testFileLayout(Game &game, Check &check) {
	StageVars &vars = stageVars();
	const int stage = game._stage;
	const int exitCode = game._exitCode;
	const bool parrot = game._parrotPresent;
	const int flags = game._progressFlags;

	game._stage = 7;
	game._exitCode = 3;
	vars._keyX = 11;
	vars._keyY = 12;
	vars._parrotX = 21;
	vars._parrotY = 22;
	game._parrotPresent = true;
	game._progressFlags = 0x55;
	vars._houseVariant = 2;
	vars._giftLine = 0x1234;
	vars._flowerState = 5;
	vars._boyBusy = true;
	vars._helperHint = true;
	vars._jungleLeft = 1;
	vars._rightMusicFlag = 1;
	savedSlots().set(0x4F0DB4, 77);
	savedSlots().set(0x4F0D88, -5);

	// the variables that the stages own: they are bound to their addresses
	savedSlots().set(0x4F0E24, 2);
	savedSlots().set(0x4F0E1C, 1);
	savedSlots().set(0x4F0DB0, 1);
	check.expect(savedSlots().isBound(0x4F0E24) && savedSlots().isBound(0x4F0E1C) && savedSlots().isBound(0x4F0DB0) && savedSlots().isBound(0x4F0E44) && savedSlots().isBound(0x4F0E00) && savedSlots().isBound(0x4F0DF8), "stage variables are bound");
	check.expect(savedSlots().isBound(0x4F0DF4) && savedSlots().isBound(0x4F0DE0) && savedSlots().isBound(0x4F0E6C) && savedSlots().isBound(0x4F0D88) && savedSlots().isBound(0x4F0D9C), "variables of the caves and of the end are bound");
	check.expect(!savedSlots().isBound(0x4F0DB4) && !savedSlots().isBound(0x4F0E2C) && !savedSlots().isBound(0x4F0E70) && !savedSlots().isBound(0x4F0E84), "unowned variables are not bound");

	saveVariables(game, "dttest_layout.var");

	Bytes bytes = bytesOf("dttest_layout.var");

	check.expect(bytes.size() == 286, "size of the file", bytes.size());
	check.expect(dwordAt(bytes, 0) == 7 && dwordAt(bytes, 4) == 3, "stage and exit", dwordAt(bytes, 0), dwordAt(bytes, 4));
	check.expect(dwordAt(bytes, 8) == 11 && dwordAt(bytes, 12) == 12 && dwordAt(bytes, 16) == 21 && dwordAt(bytes, 20) == 22, "key and parrot places", dwordAt(bytes, 8), dwordAt(bytes, 16));
	check.expect(dwordAt(bytes, 24) == 1 && dwordAt(bytes, 28) == 0x55, "parrot and flags", dwordAt(bytes, 24), dwordAt(bytes, 28));
	check.expect(dwordAt(bytes, 36) == 77 && dwordAt(bytes, 40) == 2, "dword_4F0DB4 and the house variant", dwordAt(bytes, 36), dwordAt(bytes, 40));
	check.expect(bytes.size() > 61 && bytes[60] == 0x34 && bytes[61] == 0x12, "gift line word");
	check.expect(dwordAt(bytes, 66) == 5 && dwordAt(bytes, 70) == 1, "flower state and busy boy", dwordAt(bytes, 66), dwordAt(bytes, 70));
	check.expect(dwordAt(bytes, 110) == -5, "the first saved point", dwordAt(bytes, 110));
	check.expect(dwordAt(bytes, 114) == -1000 && dwordAt(bytes, 130) == -1000, "the other points stay at -1000", dwordAt(bytes, 114));
	check.expect(dwordAt(bytes, 138) == 1, "helper hint", dwordAt(bytes, 138));
	check.expect(dwordAt(bytes, 142) == 1 && dwordAt(bytes, 142 + 4 * 28) == 1, "jungle and the music flag in the block", dwordAt(bytes, 142), dwordAt(bytes, 254));
	check.expect(dwordAt(bytes, 142 + 0x2C) == 2 && dwordAt(bytes, 142 + 0x24) == 1 && dwordAt(bytes, 32) == 1, "variables of stages in the file", dwordAt(bytes, 186), dwordAt(bytes, 178));

	// the values come back from the file
	vars._keyX = 0;
	vars._parrotY = 0;
	vars._giftLine = 0;
	vars._boyBusy = false;
	vars._helperHint = false;
	game._stage = 0;
	game._progressFlags = 0;
	savedSlots().set(0x4F0DB4, 0);
	savedSlots().set(0x4F0D88, 0);
	loadVariables(game, "dttest_layout.var");

	check.expect(game._stage == 7 && game._exitCode == 3 && vars._keyX == 11 && vars._parrotY == 22 && game._progressFlags == 0x55, "values after the load", game._stage, vars._keyX);
	check.expect(vars._giftLine == 0x1234 && vars._boyBusy && vars._helperHint && savedSlots().get(0x4F0DB4) == 77 && savedSlots().get(0x4F0D88) == -5, "more values after the load", vars._giftLine, savedSlots().get(0x4F0DB4));

	game._stage = stage;
	game._exitCode = exitCode;
	game._parrotPresent = parrot;
	game._progressFlags = flags;
}

// where the dword of a saved variable sits in the file of the variables
int fileOffset(uint32 address) {
	if (address == 0x4F0DB0)
		return 32;

	if (address == 0x4F0DB4)
		return 36;

	if (address == 0x4F0DD8)
		return 94;

	if (address == 0x4F0DF4)
		return 106;

	if (address >= 0x4F0D88 && address <= 0x4F0D9C)
		return 110 + (address - 0x4F0D88);

	if (address == 0x4F0DE0)
		return 134;

	return 142 + (address - SavedSlots::kBlockFirst);
}

// every bound variable goes through a save and a load: the value of the stage is written, the
// stage changes, the load brings the value back
void testBoundRoundTrip(Game &game, Check &check) {
	Common::Array<uint32> addresses;
	Common::Array<int> before;

	addresses.push_back(0x4F0DB0);
	addresses.push_back(0x4F0DB4);
	addresses.push_back(0x4F0DD8);
	addresses.push_back(0x4F0DE0);
	addresses.push_back(0x4F0DF4);

	for (int i = 0; i < 6; i++)
		addresses.push_back(0x4F0D88 + 4 * i);

	for (int i = 0; i < SavedSlots::kBlockCount; i++)
		addresses.push_back(SavedSlots::kBlockFirst + 4 * i);

	for (uint i = 0; i < addresses.size(); i++)
		before.push_back(savedSlots().get(addresses[i]));

	CaveState &cave = caveState();
	EndState &end = endState();
	uint bound = 0;

	// the saved variables are given values (a flag keeps 1)
	for (uint i = 0; i < addresses.size(); i++)
		savedSlots().set(addresses[i], 100 + i);

	// the variables of the stages that the cave and the end own are set through the stage itself
	cave._keyIndex = 2;
	cave._visited = true;
	cave._places[0][0] = 41;
	cave._places[0][1] = 42;
	cave._places[1][0] = 43;
	cave._places[1][1] = 44;
	cave._places[2][0] = 45;
	cave._places[2][1] = 46;
	end._visited = true;

	Common::Array<int> values;

	for (uint i = 0; i < addresses.size(); i++)
		values.push_back(savedSlots().get(addresses[i]));

	saveVariables(game, "dttest_bound.var");

	Bytes bytes = bytesOf("dttest_bound.var");

	check.expect(bytes.size() == 286, "size of the file of the bound variables", bytes.size());

	for (uint i = 0; i < addresses.size(); i++)
		check.expect(dwordAt(bytes, fileOffset(addresses[i])) == values[i], "file value of the saved variable", addresses[i], values[i]);

	check.expect(dwordAt(bytes, 106) == 2 && dwordAt(bytes, 134) == 1 && dwordAt(bytes, 110) == 41 && dwordAt(bytes, 114) == 42 && dwordAt(bytes, 118) == 43 && dwordAt(bytes, 130) == 46, "cave variables in the file", dwordAt(bytes, 106), dwordAt(bytes, 110));
	check.expect(dwordAt(bytes, 142 + (0x4F0E6C - SavedSlots::kBlockFirst)) == 1, "the end variable in the file");

	// the stages change
	for (uint i = 0; i < addresses.size(); i++) {
		if (savedSlots().isBound(addresses[i]))
			savedSlots().set(addresses[i], 0);
	}

	check.expect(cave._keyIndex == 0 && !cave._visited && cave._places[1][0] == 0 && cave._places[2][1] == 0 && !end._visited, "the stages changed");

	loadVariables(game, "dttest_bound.var");

	for (uint i = 0; i < addresses.size(); i++) {
		if (savedSlots().isBound(addresses[i])) {
			bound++;
			check.expect(savedSlots().get(addresses[i]) == values[i], "bound variable after the load", addresses[i], values[i]);
		}
	}

	check.expect(cave._keyIndex == 2 && cave._visited && cave._places[0][0] == 41 && cave._places[0][1] == 42 && cave._places[1][0] == 43 && cave._places[1][1] == 44 && cave._places[2][0] == 45 && cave._places[2][1] == 46 && end._visited, "cave and end variables after the load");
	// 47 saved addresses, 8 without a stage: dword_4F0DB4, dword_4F0E2C, dword_4F0E70 to dword_4F0E84
	check.expect(bound == 39, "number of bound variables", bound);

	for (uint i = 0; i < addresses.size(); i++)
		savedSlots().set(addresses[i], before[i]);
}

// the saves of the original: the file is read and written again, the bytes stay
void testRealFiles(Game &game, Check &check) {
	static const int kSlots[] = { 0, 5, 14, 19 };

	for (uint i = 0; i < ARRAYSIZE(kSlots); i++) {
		const int slot = kSlots[i];
		const Bytes realVar = gameBytes(slotGameFileName(slot, true));
		const Bytes realInv = gameBytes(slotGameFileName(slot, false));

		if (realVar.empty() || realInv.empty()) {
			debug("DT b2kmenu no real files for the slot %d", slot);
			continue;
		}

		check.expect(realVar.size() == 286 && realInv.size() == 108, "size of the real files", realVar.size(), realInv.size());

		const int stage = game._stage;

		loadVariables(game, slotFileName(slot, true), slotGameFileName(slot, true));
		game._statusBar->_inventory->load(slotFileName(slot, false), slotGameFileName(slot, false));
		saveVariables(game, "dttest_copy.var");
		game._statusBar->_inventory->save("dttest_copy.inv");

		const Bytes copyVar = bytesOf("dttest_copy.var");
		const Bytes copyInv = bytesOf("dttest_copy.inv");

		check.expect(sameBytes(realVar, copyVar), "the variables of the slot are written as they were read", slot, firstDifference(realVar, copyVar));
		check.expect(sameBytes(realInv, copyInv), "the inventory of the slot is written as it was read", slot, firstDifference(realInv, copyInv));
		debug("DT b2kmenu slot %d stage %d exit %d bytes %d/%d", slot, game._stage, game._exitCode, static_cast<int>(copyVar.size()), static_cast<int>(copyInv.size()));

		// the slot written by the game is the same file
		const int loadedStage = game._stage;

		game._stage = loadedStage;
		writeSlot(game, slot);
		check.expect(sameBytes(realVar, bytesOf(slotFileName(slot, true))) && sameBytes(realInv, bytesOf(slotFileName(slot, false))), "the slot written by the game", slot);
		check.expect(slotExists(slot), "the slot exists", slot);
		check.expect(g_system->getSavefileManager()->exists(slotFileName(slot, true)) && g_system->getSavefileManager()->exists(slotFileName(slot, false)), "the files of the slot are in the save folder", slot);

		game._stage = stage;
	}

	check.expect(slotFileName(3, true) == ConfMan.getActiveDomainName() + ".s3.var" && slotFileName(19, false) == ConfMan.getActiveDomainName() + ".s19.inv", "the files of the slots carry the target");
	check.expect(slotGameFileName(3, true) == "s3.var" && slotGameFileName(19, false) == "s19.inv", "the files of the game folder keep the original names");
	check.expect(!slotExists(7) || !gameBytes("s7.var").empty(), "a slot without files is not shown", 7);
}

// the menu: the sequence of the messages for the main menu
bool origin(InterfaceMenu *menu, Common::Point &top) {
	if (!menu)
		return false;

	top = menu->origin();

	return true;
}

void send(Game &game, int cmd, int x = 0, int y = 0, int parent = 0, int z = 0) {
	Message message(parent, cmd, x, y, 0, 1, 0, 0, 0);

	message._z = z;
	game._handler(game, &message);
}

void ticks(Game &game, int count) {
	for (int i = 0; i < count && game._active; i++)
		game.tick();
}

// the point of the screen at the middle of an area of the menu
Common::Point middleOf(InterfaceMenu *menu, int index) {
	const Common::Rect rect = InterfaceMenu::rectOf(menu->_exitTables, index);
	const Common::Point top = menu->origin();

	return Common::Point(top.x - g_ngi->_sceneRect.left + (rect.left + rect.right) / 2, top.y - g_ngi->_sceneRect.top + (rect.top + rect.bottom) / 2);
}

void click(Game &game, const Common::Point &point) {
	send(game, 1001, point.x, point.y);
	send(game, 1007, point.x, point.y);
}

void testMenu(Game &game, Check &check) {
	if (!game._scene) {
		check.expect(false, "no scene");

		return;
	}

	const int level = game._difficulty;
	const int music = game._sound._musicVolume;

	game.openMenu(-1);
	check.expect(game._menu && game._menu->_state == InterfaceMenu::kActive, "menu made", game._menu ? game._menu->_state : -9);

	if (!game._menu)
		return;

	InterfaceMenu *menu = game._menu.get();
	AniObject *panel = menu ? aniOf(game, InterfaceMenu::panelId(menu->_type), 0) : nullptr;

	check.expect(panel != nullptr && !menu->_exitTables, "panel and tables", menu->_type);

	// the panel opens: it asks for the message 285 when it starts, 1012 when it stops
	ticks(game, 60);
	menu = game._menu.get();

	check.expect(menu && menu->_state == InterfaceMenu::kActive, "the panel has opened", menu ? menu->_state : -9);

	if (!menu)
		return;

	Common::Point top;

	check.expect(origin(menu, top), "origin");
	debug("DT b2kmenu origin %d %d type %d", top.x, top.y, menu->_type);
	check.expect(menu->_buttons[0] && menu->_buttons[1] && menu->_buttons[2] && menu->_buttons[3], "four buttons");
	check.expect(menu->_music && menu->_sounds, "two sliders");
	check.expect(aniOf(game, InterfaceMenu::sliderId(menu->_type), 2) != nullptr, "three levels");

	// the areas of the buttons hit the buttons
	for (int i = 0; i < 4; i++)
		check.expect(menu->hitTest(middleOf(menu, i).x, middleOf(menu, i).y) == i, "hit test of the button", i, menu->hitTest(middleOf(menu, i).x, middleOf(menu, i).y));

	check.expect(menu->hitTest(1, 1) == -1, "no hit in the corner");

	for (int i = 6; i < 9; i++)
		check.expect(menu->hitTest(middleOf(menu, i).x, middleOf(menu, i).y) == i, "hit test of the level", i, menu->hitTest(middleOf(menu, i).x, middleOf(menu, i).y));

	// the difficulty: a click on the third level
	click(game, middleOf(menu, 8));
	check.expect(game._difficulty == 3, "difficulty 3", game._difficulty);
	click(game, middleOf(menu, 6));
	check.expect(game._difficulty == 1, "difficulty 1", game._difficulty);
	click(game, middleOf(menu, 7));
	check.expect(game._difficulty == 2, "difficulty 2", game._difficulty);

	// a press on a button and a release on another one does not act
	send(game, 1001, middleOf(menu, 0).x, middleOf(menu, 0).y);
	send(game, 1007, middleOf(menu, 1).x, middleOf(menu, 1).y);
	check.expect(menu->_state == InterfaceMenu::kActive && game._difficulty == 2, "release on another button", menu->_state);

	// the music slider: it is held at its middle and pulled to the left end
	const int minimum = game._sound._minVolume;
	const int musicX = static_cast<int>(menu->_music->_x);
	const int musicY = static_cast<int>(menu->_music->_y);
	const Common::Point grab(musicX - g_ngi->_sceneRect.left + 4, musicY - g_ngi->_sceneRect.top + 4);

	send(game, 1001, grab.x, grab.y);
	check.expect(menu->hitTest(grab.x, grab.y) == 5 || menu->_dragged == menu->_music, "the music slider is held", menu->hitTest(grab.x, grab.y));
	send(game, 1006, grab.x - 700, grab.y);
	check.expect(game._sound._musicVolume == minimum, "music at the left end", game._sound._musicVolume, minimum);
	send(game, 1006, grab.x + 700, grab.y);
	check.expect(game._sound._musicVolume == 0, "music at the right end", game._sound._musicVolume);
	send(game, 1007, grab.x, grab.y);
	check.expect(menu->_dragged == nullptr, "the slider is let go");
	game._sound._musicVolume = music;

	// the exit button asks the question: it closes the panel, then the question opens
	click(game, middleOf(menu, 3));
	check.expect(menu->_state == InterfaceMenu::kClosingToExit, "closing to the question", menu->_state);
	ticks(game, 60);
	menu = game._menu.get();
	check.expect(menu && menu->_topic == InterfaceMenu::kTopicExit && menu->_exitTables, "the question is open", menu ? menu->_topic : -9);

	if (menu) {
		ticks(game, 60);
		menu = game._menu.get();
	}

	check.expect(menu && menu->_state == InterfaceMenu::kActive, "state of the question", menu ? menu->_state : -9);

	if (menu) {
		check.expect(menu->hitTest(middleOf(menu, 0).x, middleOf(menu, 0).y) == 0 && menu->hitTest(middleOf(menu, 1).x, middleOf(menu, 1).y) == 1, "yes and no");

		// No closes the question
		click(game, middleOf(menu, 1));
		ticks(game, 60);
		check.expect(!game._menu, "the question went away", game._menu ? game._menu->_state : -9);
	}

	// ESC and F12 close the menu, the key handler of the game opens it again
	game.openMenu(InterfaceMenu::kTopicExit);
	ticks(game, 60);
	menu = game._menu.get();
	check.expect(menu && menu->_state == InterfaceMenu::kActive && menu->_exitTables, "the question opens", menu ? menu->_state : -9);

	if (menu) {
		click(game, middleOf(menu, 0));
		check.expect(menu->_state == InterfaceMenu::kQuit, "yes quits", menu->_state);
	}

	// the quit state is not carried out by the test: the menu goes away without the tick
	game._menu.reset();

	game._difficulty = level;
	game._sound._musicVolume = music;
}

// the help text
void testHelp(Game &game, Check &check) {
	game.openMenu(1);
	ticks(game, 60);

	InterfaceMenu *menu = game._menu.get();

	check.expect(menu && menu->_topic == 1, "help menu", menu ? menu->_topic : -9);

	if (menu) {
		debug("DT b2kmenu help lines %d state %d", static_cast<int>(menu->_helpLines.size()), menu->_state);
		check.expect(!menu->_helpLines.empty(), "the help text is loaded", menu->_helpLines.size());
		check.expect(menu->_state == InterfaceMenu::kActive, "the help is open", menu->_state);
	}

	game._menu.reset();
}

} // End of anonymous namespace

void selfTestB2kMenu() {
	Game *game = activeGame();
	Check check;

	if (!game || !game->_statusBar || !game->_status) {
		debug("DT b2kmenu FAILED: no game");

		return;
	}

	testTables(check);
	testSlots(check);
	testFileLayout(*game, check);
	testBoundRoundTrip(*game, check);
	testRealFiles(*game, check);
	testMenu(*game, check);
	testHelp(*game, check);
	debug("DT b2kmenu checks %u failed %u", check._done, check._failed);
}

} // namespace DT
} // namespace NGI
