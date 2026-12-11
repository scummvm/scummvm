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

#include "common/config-manager.h"
#include "common/file.h"
#include "backends/keymapper/keymap.h"
#include "backends/keymapper/keymapper.h"
#include "engines/metaengine.h"
#include "graphics/cursorman.h"

#include "comet/comet.h"
#include "comet/comet_gui.h"
#include "comet/animationmgr.h"
#include "comet/input.h"
#include "comet/music.h"
#include "comet/resource.h"
#include "comet/resourcemgr.h"
#include "comet/screen.h"
#include "comet/console.h"
#include "comet/talktext.h"

namespace Comet {

Gui::Gui(CometEngine *vm) : _vm(vm) {
	_guiInventory = new GuiInventory(_vm);
	_guiCommandBar = new GuiCommandBar(_vm);
	_guiJournal = new GuiJournal(_vm);
	_guiTownMap = new GuiTownMap(_vm);
	_guiMainMenu = new GuiMainMenu(_vm);
	_guiOptionsMenu = new GuiOptionsMenu(_vm);
	_guiPuzzle = new GuiPuzzle(_vm);
	_guiSaveLoadMenu = new GuiSaveLoadMenu(_vm);
	_gameScreen = new byte[64000];
	_currPage = NULL;
}

Gui::~Gui() {
	delete _guiInventory;
	delete _guiCommandBar;
	delete _guiJournal;
	delete _guiTownMap;
	delete _guiMainMenu;
	delete _guiOptionsMenu;
	delete _guiPuzzle;
	delete _guiSaveLoadMenu;
	delete[] _gameScreen;
}

int Gui::run(GuiPageIdent page) {
	int result;
	const bool wasBlocked = _vm->_saveBlocked;
	_vm->_saveBlocked = true;
	if ((page == kGuiSaveMenu || page == kGuiLoadMenu) && !ConfMan.getBool("originalsaveload")) {
		// The release of the button that chose the entry must not go to the dialog
		_vm->_input->waitForKeys();
		_vm->_inGameMenuDialog = true;
		const bool done = page == kGuiSaveMenu ? _vm->saveGameDialog() : _vm->loadGameDialog();
		_vm->_inGameMenuDialog = false;
		_vm->_saveBlocked = wasBlocked;
		return done ? 1 : 0;
	}
	if (_currPage)
		_stack.push_back(_currPage);
	else
		_vm->_screen->copyToScreen(_gameScreen);
	switch (page) {
	case kGuiInventory:
		_currPage = _guiInventory;
		break;
	case kGuiCommandBar:
		_currPage = _guiCommandBar;
		break;
	case kGuiJournal:
		_currPage = _guiJournal;
		break;
	case kGuiTownMap:
		_currPage = _guiTownMap;
		break;
	case kGuiMainMenu:
		_currPage = _guiMainMenu;
		break;
	case kGuiOptionsMenu:
		_currPage = _guiOptionsMenu;
		break;
	case kGuiPuzzle:
		_currPage = _guiPuzzle;
		break;
	case kGuiSaveMenu:
	case kGuiLoadMenu:
		_guiSaveLoadMenu->setAsSaveMenu(page == kGuiSaveMenu);
		_currPage = _guiSaveLoadMenu;
		break;
	}
	result = _currPage->run();
	if (_stack.size() > 0) {
		_currPage = _stack.back();
		_stack.pop_back();
		_vm->_screen->copyFromScreen(_gameScreen);
		for (Common::Array<GuiPage*>::iterator it = _stack.begin(); it != _stack.end(); it++)
			(*it)->draw();
	} else
		_currPage = NULL;
	_vm->_saveBlocked = wasBlocked;
	return result;
}

int Gui::runTitleLoadMenu() {
	if (!ConfMan.getBool("originalsaveload")) {
		// Same results as the original screen: 3 without any save, 0 to be shown again
		if (_vm->getMetaEngine()->listSaves(_vm->getTargetName().c_str()).empty())
			return 3;
		if (run(kGuiLoadMenu) == 1)
			return 1;
		if (!_vm->shouldQuit()) {
			GuiMainMenu quitQuestion(_vm);
			if (quitQuestion.askQuit())
				_vm->exitGame();
		}
		return 0;
	}
	_guiSaveLoadMenu->setTitleMode(true);
	int result = run(kGuiLoadMenu);
	_guiSaveLoadMenu->setTitleMode(false);
	return result;
}

// GuiPage

void GuiPage::drawIcon(int elementIndex, int x, int y) {
	_vm->_screen->drawAnimationElement(_vm->_iconSprite, elementIndex, x, y);
}

void GuiPage::drawAnimatedIcon(uint frameListIndex, int x, int y, uint animFrameCounter) {
	drawAnimatedIconSprite(_vm->_iconSprite, frameListIndex, x, y, animFrameCounter);
}

void GuiPage::drawAnimatedInventoryIcon(uint frameListIndex, int x, int y, uint animFrameCounter) {
	drawAnimatedIconSprite(_vm->_inventoryItemSprites, frameListIndex, x, y, animFrameCounter);
}

void GuiPage::drawAnimatedIconSprite(AnimationResource *animation, uint frameListIndex, int x, int y, uint animFrameCounter) {
	AnimationFrameList *frameList = animation->getFrameList(frameListIndex);
	uint frameIndex = 0;
	if (frameList->getFrameCount() > 1) {
		frameIndex = animFrameCounter % frameList->getFrameCount();
		frameList->accumulateDrawOffset(x, y, frameIndex);
	}
	_vm->_screen->drawAnimationElement(animation, frameList->getFrame(frameIndex)->getElementIndex(), x, y);
}

// GuiInventory

struct MenuColors {
	byte boxLight, boxDark, boxFill;
	byte textShadow, text, selectionFrame;
};

static const MenuColors &menuColors(int gameID) {
	static const MenuColors comet = { 21, 17, 19, 120, 119, 119 };
	static const MenuColors museum = { 237, 237, 226, 64, 95, 31 };
	return gameID == GID_MUSEUM ? museum : comet;
}

static const int kIANone		= -1;
static const int kIAUp			= -2;
static const int kIADown		= -3;
static const int kIAUse			= -4;
static const int kIASelect		= -5;
static const int kIAExit		= -6;
static const int kMaxItemsOnScreen = 10;

static const GuiRectangle inventorySlotRects[] = {
	{160, 182, 170, 190, kIADown},
	{160,  53, 170,  61, kIAUp},
	{ 74,  62, 253,  73,  0},
	{ 74,  74, 253,  85,  1},
	{ 74,  86, 253,  97,  2},
	{ 74,  98, 253, 109,  3},
	{ 74, 110, 253, 121,  4},
	{ 74, 122, 253, 133,  5},
	{ 74, 134, 253, 145,  6},
	{ 74, 146, 253, 157,  7},
	{ 74, 158, 253, 169,  8},
	{ 74, 170, 253, 181,  9},
	{ 93,  62, 232,  73,  0},
	{ 93,  74, 232,  85,  1}
};

static int rectIdAt(const GuiRectangle *rects, int count, int x, int y, int defaultId) {
	for (int i = 0; i < count; i++) {
		if (x >= rects[i].x && x <= rects[i].x2 && y >= rects[i].y && y <= rects[i].y2)
			return rects[i].id;
	}
	return defaultId;
}

bool GuiInventory::canStepSelection(bool down, int selected, int first, int itemCount) {
	return down ? (selected - first + 1 < kMaxItemsOnScreen && selected + 1 < itemCount) : selected > first;
}

bool GuiInventory::arrowPointer(bool down, int selected, int first, int itemCount, int x, int y, int &newX, int &newY) {
	newX = x;
	newY = y;
	if (!canStepSelection(down, selected, first, itemCount))
		return false;
	const int row = rectIdAt(inventorySlotRects, MIN<int>(itemCount - first, kMaxItemsOnScreen) + 2, x, y, kIANone);
	if (row < 0 || first + row != selected)
		return false;
	// Both keys use the distance between the rows after the one the pointer is on, so the pointer jumps from the last slot on the page
	const int rowDistance = inventorySlotRects[row + 3].y - inventorySlotRects[row + 2].y;
	newY = y + (down ? rowDistance : -rowDistance);
	return true;
}

static const uint32 kArrowRepeatDelay = 400, kArrowRepeatInterval = 150;

int GuiInventory::run() {

	Common::Array<uint16> items;
	int firstItem = 0, currentItem = 0;
	uint animFrameCounter = 0;
	int inventoryStatus = 0;
	Common::KeyCode heldArrow = Common::KEYCODE_INVALID;
	uint32 nextRepeat = 0;

	_vm->_input->waitForKeys();
	_vm->setMouseCursor(-1);

	// Build items array and set up variables
	_vm->_inventory.buildItems(items, firstItem, currentItem);

	while (inventoryStatus == 0 && !_vm->shouldQuit()) {
		int inventoryAction = kIANone, mouseSelectedItem, warpX = 0, warpY = 0;
		bool doWarpMouse = false;

		_vm->_input->handleEvents();

		mouseSelectedItem = _vm->findRect(inventorySlotRects, _vm->_input->getMouseX(), _vm->_input->getMouseY(), MIN<int>(items.size() - firstItem, 10) + 2, kIANone);
		if (mouseSelectedItem >= 0)
			currentItem = firstItem + mouseSelectedItem;

		drawInventory(items, firstItem, currentItem, animFrameCounter++);
		_vm->syncUpdate();

		if (_vm->_input->rightButton()) {
			inventoryAction = kIAExit;
		} else if (_vm->_input->leftButton()) {
			if (mouseSelectedItem >= 0)
				inventoryAction = kIAUse;
			else if (mouseSelectedItem != kIANone)
				inventoryAction = mouseSelectedItem;
		}

		const Common::KeyCode key = _vm->_input->getKeyCode();
		const bool arrow = key == Common::KEYCODE_DOWN || key == Common::KEYCODE_UP;
		if (!arrow)
			heldArrow = Common::KEYCODE_INVALID;

		switch (key) {
		case Common::KEYCODE_DOWN:
		case Common::KEYCODE_UP: {
			// A held arrow repeats after a delay. The original's delay and rate depend on the speed of the machine
			const uint32 now = _vm->_system->getMillis();
			if (key != heldArrow || now >= nextRepeat) {
				nextRepeat = now + (key != heldArrow ? kArrowRepeatDelay : kArrowRepeatInterval);
				heldArrow = key;
				inventoryAction = key == Common::KEYCODE_DOWN ? kIADown : kIAUp;
			}
			break;
		}
		case Common::KEYCODE_ESCAPE:
			inventoryAction = kIAExit;
			break;
		case Common::KEYCODE_RETURN:
			inventoryAction = kIASelect;
			break;
		case Common::KEYCODE_u:
			// The early demo's list has no key that uses an item from the inventory
			if (!_vm->isEarlyDemo())
				inventoryAction = kIAUse;
			break;
		default:
			break;
		}

		// With nothing to show, any key closes the empty page
		if (items.empty() && _vm->_input->getKeyCode() != Common::KEYCODE_INVALID)
			inventoryAction = kIAExit;

		int itemsSize = items.size();
		switch (inventoryAction) {
		case kIANone:
			break;
		case kIADown:
			if (canStepSelection(true, currentItem, firstItem, itemsSize)) {
				doWarpMouse = arrowPointer(true, currentItem, firstItem, itemsSize, _vm->_input->getMouseX(), _vm->_input->getMouseY(), warpX, warpY);
				currentItem++;
			} else if (firstItem + kMaxItemsOnScreen < itemsSize) {
				firstItem++;
				currentItem++;
			}
			break;
		case kIAUp:
			if (canStepSelection(false, currentItem, firstItem, itemsSize)) {
				doWarpMouse = arrowPointer(false, currentItem, firstItem, itemsSize, _vm->_input->getMouseX(), _vm->_input->getMouseY(), warpX, warpY);
				currentItem--;
			} else if (firstItem > 0) {
				firstItem--;
				currentItem--;
			}
			break;
		case kIAExit:
			inventoryStatus = 2;
			break;
		case kIASelect:
		case kIAUse:
			_vm->_inventory.resetStatus();
			_vm->_inventory.selectItem(items[currentItem]);
			// Return just selects, U actually uses the item
			if (inventoryAction == kIAUse)
				_vm->_inventory.requestUseSelectedItem();
			inventoryStatus = 1;
			break;
		default:
			break;
		}

		if (doWarpMouse) {
			_vm->warpMouseTo(warpX, warpY);
			doWarpMouse = false;
		}

		// The page goes on being drawn while an arrow is held
		if (!arrow)
			_vm->_input->waitForKeys();
	}

	return 2 - inventoryStatus;
}

void GuiInventory::drawInventory(Common::Array<uint16> &items, uint firstItem, uint currentItem, uint animFrameCounter) {
	const uint maxItemsOnScreen = kMaxItemsOnScreen;
	// The early demo's box is narrower, centred and has no scroll arrows
	const bool early = _vm->isEarlyDemo();
	const uint xadd = early ? 94 : 74, yadd = 64, itemHeight = 12;

	drawIcon(early ? 9 : 16);
	// Inventory arrows. The original draws the down arrow when items are hidden above and the up arrow when more follow; the option swaps them.
	const bool intuitiveArrows = ConfMan.hasKey("invert_inventory_arrows") && ConfMan.getBool("invert_inventory_arrows");
	if (!early && firstItem > 0)
		drawIcon(intuitiveArrows ? 53 : 52);
	if (!early && firstItem + maxItemsOnScreen < items.size())
		drawIcon(intuitiveArrows ? 52 : 53);

	for (uint itemIndex = 0; (itemIndex < maxItemsOnScreen) && (firstItem + itemIndex < items.size()); itemIndex++) {
		byte *itemName = _vm->_inventoryItemNames->getString(items[firstItem + itemIndex]);
		const int itemX = xadd + 21, itemY = yadd + 1 + itemHeight * itemIndex;
		_vm->_screen->setFontColor(120);
		_vm->_screen->drawText(itemX + 1, itemY + 1, itemName);
		_vm->_screen->setFontColor(119);
		_vm->_screen->drawText(itemX, itemY, itemName);
		drawAnimatedInventoryIcon(items[firstItem + itemIndex], xadd, yadd + itemHeight * itemIndex - 3, animFrameCounter);
	}
	if (items.size() > 0) {
		const int selectionY = yadd + (currentItem - firstItem) * itemHeight - 1;
		_vm->_screen->frameRect(xadd + 16, selectionY, early ? 233 : 253, selectionY + itemHeight - 1, _selectionColor);
		_selectionColor++;
		if (_selectionColor >= 96)
			_selectionColor = 80;
	}
}

// GuiCommandBar

int GuiCommandBar::run() {
	return handleCommandBar();
}

void GuiCommandBar::draw() {
	drawCommandBar(_commandBarSelectedItem);
}

void GuiCommandBar::drawCommandBar(int selectedItem) {
	const int x = 196;
	const int y = 14;

	drawIcon(0);
	drawIcon(selectedItem + 1);
	// The floppy shows no item when none is selected, the CD selects the first one
	_vm->_inventory.testSelectFirstItem(!_vm->isFloppy());
	if (_vm->_inventory.getSelectedItem() >= 0)
		drawAnimatedInventoryIcon(_vm->_inventory.getSelectedItem(), x, y, _animFrameCounter);
}

int GuiCommandBar::moveSelection(int selectedItem, int direction) {
	return (selectedItem + direction + 7) % 7;
}

int GuiCommandBar::keyAction(bool floppy, Common::KeyCode keyCode, int &selectedItem) {
	int verb = kCBANone;
	switch (keyCode) {
	case Common::KEYCODE_RETURN:
		return selectedItem;
	case Common::KEYCODE_ESCAPE:
		return kCBAExit;
	case Common::KEYCODE_TAB:
		return floppy ? kCBANone : kCBAExit;
	case Common::KEYCODE_t:
		verb = kCBAVerbTalk;
		break;
	case Common::KEYCODE_g:
		verb = kCBAVerbGet;
		break;
	case Common::KEYCODE_u:
		verb = kCBAUseItem;
		break;
	case Common::KEYCODE_l:
		verb = kCBAVerbLook;
		break;
	case Common::KEYCODE_o:
		verb = kCBAInventory;
		break;
	case Common::KEYCODE_m:
		if (!floppy)
			verb = kCBAMapOrJournal;
		break;
	case Common::KEYCODE_i:
		if (floppy)
			verb = kCBAMapOrJournal;
		break;
	case Common::KEYCODE_d:
		verb = kCBAMenu;
		break;
	default:
		break;
	}
	// A verb key also becomes the highlighted verb the next time the bar opens
	if (verb != kCBANone)
		selectedItem = verb;
	return verb;
}

static const GuiRectangle commandBarRects[] = {
	{  6, 4,  41, 34, GuiCommandBar::kCBAVerbTalk},
	{ 51, 4,  86, 34, GuiCommandBar::kCBAVerbGet},
	{ 96, 4, 131, 34, GuiCommandBar::kCBAUseItem},
	{141, 4, 176, 34, GuiCommandBar::kCBAVerbLook},
	{186, 4, 221, 34, GuiCommandBar::kCBAInventory},
	{231, 4, 266, 34, GuiCommandBar::kCBAMapOrJournal},
	{276, 4, 311, 34, GuiCommandBar::kCBAMenu}};

bool GuiCommandBar::arrowPointer(int selected, int direction, int x, int y, int &newX, int &newY) {
	newX = x;
	newY = y;
	if (rectIdAt(commandBarRects, 7, x, y, kCBANone) != selected)
		return false;
	// The pointer keeps its place on the verb: it moves by the distance between the two verbs, and so jumps across the bar when the selection wraps
	newX = x + commandBarRects[moveSelection(selected, direction)].x - commandBarRects[selected].x;
	return true;
}

int GuiCommandBar::handleCommandBar() {
	const int commandBarItemCount = 6; // Intentionally doesn't match actual count!

	// The Lovecraft Museum that comes with the CD version needs some special handling
	const bool isMuseum = _vm->getGameID() == GID_MUSEUM;

	int commandBarStatus = 0;
	_animFrameCounter = 0;

	_vm->_input->waitForKeys();
	_vm->setMouseCursor(-1);

	if (isMuseum && (_commandBarSelectedItem != kCBAVerbLook && _commandBarSelectedItem != kCBAMenu))
		_commandBarSelectedItem = kCBAVerbLook;

	while (commandBarStatus == 0 && !_vm->shouldQuit()) {
		int mouseSelectedItem, commandBarAction = kCBANone, warpX = 0, warpY = 0;
		bool doWarpMouse = false;

		mouseSelectedItem = _vm->findRect(commandBarRects, _vm->_input->getMouseX(), _vm->_input->getMouseY(), commandBarItemCount + 1, kCBANone);

		if (isMuseum && (mouseSelectedItem != kCBAVerbLook && mouseSelectedItem != kCBAMenu))
			mouseSelectedItem = kCBANone;

		if (mouseSelectedItem != kCBANone)
			_commandBarSelectedItem = mouseSelectedItem;

		drawCommandBar(_commandBarSelectedItem);
		_animFrameCounter++;
		_vm->syncUpdate();
		_vm->_input->handleEvents();

		if (_vm->_input->getKeyCode() == Common::KEYCODE_INVALID && !_vm->_input->leftButton() && !_vm->_input->rightButton())
			continue;

		if (_vm->_input->rightButton())
			commandBarAction = kCBAExit;
		else if (_vm->_input->leftButton() && _commandBarSelectedItem != kCBANone)
			commandBarAction = _commandBarSelectedItem;

		if (isMuseum && (_vm->_input->getKeyCode() == Common::KEYCODE_RIGHT || _vm->_input->getKeyCode() == Common::KEYCODE_LEFT)) {
			if (_commandBarSelectedItem == kCBAVerbLook)
				_commandBarSelectedItem = kCBAMenu;
			else if (_commandBarSelectedItem == kCBAMenu)
				_commandBarSelectedItem = kCBAVerbLook;
			_vm->_input->clearKeyCode();
		}

		switch (_vm->_input->getKeyCode()) {
		case Common::KEYCODE_RIGHT:
			doWarpMouse = arrowPointer(_commandBarSelectedItem, +1, _vm->_input->getMouseX(), _vm->_input->getMouseY(), warpX, warpY);
			_commandBarSelectedItem = moveSelection(_commandBarSelectedItem, +1);
			break;
		case Common::KEYCODE_LEFT:
			doWarpMouse = arrowPointer(_commandBarSelectedItem, -1, _vm->_input->getMouseX(), _vm->_input->getMouseY(), warpX, warpY);
			_commandBarSelectedItem = moveSelection(_commandBarSelectedItem, -1);
			break;
		default: {
			// The museum's popup has no key for the verbs it lacks
			const Common::KeyCode keyCode = _vm->_input->getKeyCode();
			if (isMuseum && keyCode != Common::KEYCODE_RETURN && keyCode != Common::KEYCODE_ESCAPE && keyCode != Common::KEYCODE_TAB &&
				keyCode != Common::KEYCODE_l && keyCode != Common::KEYCODE_d)
				break;
			const int keyAct = keyAction(_vm->isFloppy(), _vm->_input->getKeyCode(), _commandBarSelectedItem);
			if (keyAct != kCBANone)
				commandBarAction = keyAct;
			break;
		}
		}

		if (doWarpMouse) {
			_vm->warpMouseTo(warpX, warpY);
			doWarpMouse = false;
		}

		if (commandBarAction >= 0) {
			drawCommandBar(commandBarAction);
			_vm->_screen->update();
		}

		switch (commandBarAction) {
		case kCBANone:
			break;
		case kCBAExit:
			commandBarStatus = 2;
			break;
		case kCBAVerbTalk:
			_vm->_verbs.requestTalk();
			commandBarStatus = 1;
			break;
		case kCBAVerbGet:
			_vm->_verbs.requestGet();
			commandBarStatus = 1;
			break;
		case kCBAVerbLook:
			_vm->_verbs.requestLook();
			commandBarStatus = 1;
			break;
		case kCBAUseItem:
			_vm->useCurrentInventoryItem();
			commandBarStatus = 1;
			break;
		case kCBAInventory:
			commandBarStatus = _vm->_gui->run(kGuiInventory);
			break;
		case kCBAMapOrJournal:
			commandBarStatus = _vm->isFloppy() ? _vm->_gui->run(kGuiJournal) : _vm->handleMap();
			break;
		case kCBAMenu:
			commandBarStatus = _vm->_gui->run(kGuiMainMenu);
			break;
		}

		_vm->_input->waitForKeys();
	}

	_vm->_input->waitForKeys();

	return 0;
}

// GuiMainMenu

static const GuiRectangle mainMenuRects[] = {
	{136,  64, 184,  80, 0},
	{136,  87, 184, 103, 1},
	{136, 110, 184, 126, 2},
	{136, 133, 184, 149, 3}};

bool GuiMainMenu::arrowPointer(int selected, bool down, int x, int y, int &newX, int &newY) {
	newX = x;
	newY = y;
	if (rectIdAt(mainMenuRects, 4, x, y, -1) != selected)
		return false;
	// The pointer keeps its place on the entry; the wrap from the last entry to the first (and back) moves it across the whole menu
	const int next = down ? (selected + 1) % 4 : (selected + 3) % 4;
	newY = y + mainMenuRects[next].y - mainMenuRects[selected].y;
	return true;
}

int GuiMainMenu::run() {
	const int kMMANone		= -1;
	const int kMMAExit		= -2;
	const int kMMASave		= 0;
	const int kMMALoad		= 1;
	const int kMMAOptions	= 2;
	const int kMMAQuit		= 3;

	int mainMenuStatus = 0;

	_vm->_input->waitForKeys();
	_vm->setMouseCursor(-1);

	while (mainMenuStatus == 0 && !_vm->shouldQuit()) {
		int mouseSelectedItem, mainMenuAction = kMMANone, warpX = 0, warpY = 0;
		bool doWarpMouse = false;

		mouseSelectedItem = _vm->findRect(mainMenuRects, _vm->_input->getMouseX(), _vm->_input->getMouseY(), 4, kMMANone);
		if (mouseSelectedItem != kMMANone)
			_mainMenuSelectedItem = mouseSelectedItem;

		drawMainMenu(_mainMenuSelectedItem);

		_vm->syncUpdate();

		_vm->_input->handleEvents();

		if (_vm->_input->getKeyCode() == Common::KEYCODE_INVALID && !_vm->_input->leftButton() && !_vm->_input->rightButton())
			continue;

		if (_vm->_input->rightButton()) {
			mainMenuAction = kMMAExit;
		} else if (_vm->_input->leftButton() && _mainMenuSelectedItem != kMMANone) {
			mainMenuAction = _mainMenuSelectedItem;
		}

		switch (_vm->_input->getKeyCode()) {
		case Common::KEYCODE_DOWN:
			doWarpMouse = arrowPointer(_mainMenuSelectedItem, true, _vm->_input->getMouseX(), _vm->_input->getMouseY(), warpX, warpY);
			if (_mainMenuSelectedItem == 3) {
				_mainMenuSelectedItem = 0;
			} else {
				_mainMenuSelectedItem++;
			}
			break;
		case Common::KEYCODE_UP:
			doWarpMouse = arrowPointer(_mainMenuSelectedItem, false, _vm->_input->getMouseX(), _vm->_input->getMouseY(), warpX, warpY);
			if (_mainMenuSelectedItem == 0) {
				_mainMenuSelectedItem = 3;
			} else {
				_mainMenuSelectedItem--;
			}
			break;
		case Common::KEYCODE_ESCAPE:
			mainMenuAction = kMMAExit;
			break;
		case Common::KEYCODE_RETURN:
			mainMenuAction = _mainMenuSelectedItem;
			break;
		case Common::KEYCODE_s:
			mainMenuAction = _mainMenuSelectedItem = kMMASave;
			break;
		case Common::KEYCODE_l:
			mainMenuAction = _mainMenuSelectedItem = kMMALoad;
			break;
		case Common::KEYCODE_t:
			mainMenuAction = _mainMenuSelectedItem = kMMAOptions;
			break;
		case Common::KEYCODE_x:
			mainMenuAction = _mainMenuSelectedItem = kMMAQuit;
			break;
		default:
			break;
		}

		if (doWarpMouse) {
			_vm->warpMouseTo(warpX, warpY);
			doWarpMouse = false;
		}

		if (mainMenuAction >= 0) {
			drawMainMenu(_mainMenuSelectedItem);
			_vm->_screen->update();
		}

		switch (mainMenuAction) {
		case kMMANone:
			break;
		case kMMAExit:
			mainMenuStatus = 2;
			break;
		case kMMASave:
			// The demo's menu stays up: it cannot save or load
			if (!_vm->isDemo())
				mainMenuStatus = _vm->_gui->run(kGuiSaveMenu);
			break;
		case kMMALoad:
			if (!_vm->isDemo())
				mainMenuStatus = _vm->_gui->run(kGuiLoadMenu);
			break;
		case kMMAOptions:
			mainMenuStatus = _vm->_gui->run(kGuiOptionsMenu);
			break;
		case kMMAQuit:
			if (askQuit())
				_vm->exitGame();
			else
				drawMainMenu(_mainMenuSelectedItem);
			mainMenuStatus = 0;
			break;
		}

		_vm->_input->waitForKeys();

	}

	_vm->_input->waitForKeys();

	// 1 when a sub-screen finished (the verb popup that opened the menu closes), 0 on Esc
	return 2 - mainMenuStatus;
}

void GuiMainMenu::draw() {
	drawMainMenu(_mainMenuSelectedItem);
}

bool GuiMainMenu::isQuitYesKey(Common::Language language, Common::KeyCode keyCode) {
	switch (language) {
	case Common::FR_FRA:
		return keyCode == Common::KEYCODE_o;
	case Common::EN_ANY:
		return keyCode == Common::KEYCODE_y;
	case Common::ES_ESP:
		return keyCode == Common::KEYCODE_s;
	case Common::DE_DEU:
		return keyCode == Common::KEYCODE_j;
	case Common::IT_ITA:
		return keyCode == Common::KEYCODE_o;
	default:
		return false;
	}
}

// GuiQuitQuestion

static const GuiRectangle quitButtons[] = {
	{ 68, 132, 114, 145, 0},
	{201,  63, 247,  76, 1}
};

int GuiQuitQuestion::run() {
	return ask() ? 1 : 0;
}

bool GuiQuitQuestion::isYesKey(Common::Language language, Common::KeyCode keyCode) {
	switch (language) {
	case Common::FR_FRA:
		return keyCode == Common::KEYCODE_o;
	case Common::EN_ANY:
		return keyCode == Common::KEYCODE_y;
	case Common::ES_ESP:
	case Common::IT_ITA:
		return keyCode == Common::KEYCODE_s;
	case Common::DE_DEU:
		return keyCode == Common::KEYCODE_j;
	default:
		return false;
	}
}

int GuiQuitQuestion::buttonAt(int x, int y) {
	for (int i = 0; i < 2; i++) {
		if (x >= quitButtons[i].x && x <= quitButtons[i].x2 && y >= quitButtons[i].y && y <= quitButtons[i].y2)
			return quitButtons[i].id;
	}
	return -1;
}

GuiQuitQuestion::Answer GuiQuitQuestion::answer(Common::Language language, int &selected, Common::KeyCode keyCode,
		bool leftButton, bool rightButton, int directionBits, bool &toggled) {
	toggled = false;
	Common::KeyCode key = Common::KEYCODE_INVALID;
	if (rightButton) {
		key = Common::KEYCODE_ESCAPE;
	} else if (leftButton) {
		if (selected == 0) {
			// Every language has its own yes key; a language without one gets no key from the click
			static const Common::Language languages[] = { Common::FR_FRA, Common::EN_ANY, Common::ES_ESP, Common::DE_DEU, Common::IT_ITA };
			static const Common::KeyCode yesKeys[] = { Common::KEYCODE_o, Common::KEYCODE_y, Common::KEYCODE_s, Common::KEYCODE_j, Common::KEYCODE_s };
			for (int i = 0; i < 5; i++) {
				if (languages[i] == language)
					key = yesKeys[i];
			}
		} else if (selected == 1) {
			key = Common::KEYCODE_n;
		}
	}
	if (key == Common::KEYCODE_INVALID)
		key = keyCode;

	if (isYesKey(language, key) || (key == Common::KEYCODE_RETURN && selected == 0))
		return kYes;
	if (key == Common::KEYCODE_n || key == Common::KEYCODE_ESCAPE || (key == Common::KEYCODE_RETURN && selected == 1))
		return kNo;
	if (directionBits == 0 && key != Common::KEYCODE_TAB)
		return kStay;
	selected = selected == 0 ? 1 : 0;
	toggled = true;
	return kStay;
}

bool GuiQuitQuestion::ask() {
	const MenuColors &colors = menuColors(_vm->getGameID());
	const int boxX = 0x57, boxY = 0x52, boxX2 = 0xE5, boxY2 = 0x7E;
	const bool pointer = !_vm->isFloppy();
	const Common::Language language = _vm->getLanguage();
	byte *text = _vm->_globalStrings->getString(0);
	const int textX = boxX + ((boxX2 - boxX - _vm->_screen->getTextWidth(text)) >> 1);
	const int textY = boxY + ((boxY2 - boxY - 8) >> 1);

	byte *savedScreen = new byte[64000];
	_vm->_screen->copyToScreen(savedScreen);
	_vm->_input->waitForKeys();
	_vm->setMouseCursor(-1);

	int selected = 1, hit = -1;
	bool waitRelease = false, yes = false, done = false;
	while (!done && !_vm->shouldQuit()) {
		_vm->_input->handleEvents();
		_vm->_screen->copyFromScreen(savedScreen);
		drawIcon(0x5E + GuiOptionsMenu::languageIndexOf(language));
		_vm->_screen->setFontColor(colors.textShadow);
		_vm->_screen->drawText(textX + 1, textY + 1, text);
		_vm->_screen->setFontColor(colors.text);
		_vm->_screen->drawText(textX, textY, text);
		if (pointer)
			hit = buttonAt(_vm->_input->getMouseX(), _vm->_input->getMouseY());
		if (hit != -1)
			selected = hit;
		_vm->_screen->frameRect(quitButtons[selected].x, quitButtons[selected].y, quitButtons[selected].x2, quitButtons[selected].y2, colors.selectionFrame);
		_vm->syncUpdate();
		if (waitRelease) {
			_vm->_input->waitForKeys();
			waitRelease = false;
		}
		const bool left = pointer && _vm->_input->leftButton(), right = pointer && _vm->_input->rightButton();
		const Common::KeyCode key = _vm->_input->getKeyCode();
		const int direction = _vm->_input->getKeyDirection();
		if (!left && !right && key == Common::KEYCODE_INVALID && direction == 0)
			continue;
		bool toggled;
		switch (answer(language, selected, key, left, right, direction, toggled)) {
		case kYes:
			yes = done = true;
			break;
		case kNo:
			done = true;
			break;
		default:
			if (toggled) {
				waitRelease = true;
				if (pointer && hit != -1)
					_vm->warpMouseToRect(quitButtons[selected]);
			}
			break;
		}
	}

	_vm->_screen->copyFromScreen(savedScreen);
	delete[] savedScreen;
	return yes;
}

// GuiMainMenu

bool GuiMainMenu::askQuit() {
	const bool wasBlocked = _vm->_saveBlocked;
	_vm->_saveBlocked = true;
	if (!_vm->isFloppy()) {
		const bool quit = GuiQuitQuestion(_vm).ask();
		_vm->_saveBlocked = wasBlocked;
		return quit;
	}
	// The demos have a narrower box, with the text at a fixed place
	const int x1 = _vm->isDemo() ? 100 : 80, y1 = 90, x2 = _vm->isDemo() ? 220 : 240, y2 = 110;
	byte *text = _vm->_globalStrings->getString(0);
	const int textX = _vm->isDemo() ? 103 : x1 + (160 - _vm->_screen->getTextWidth(text)) / 2;
	const int textY = _vm->isDemo() ? 97 : y1 + 8;
	const bool early = _vm->isEarlyDemo();

	_vm->_input->waitForKeys();
	const byte light = early ? 159 : 21, dark = early ? 152 : 17;
	_vm->_screen->drawLine(x1, y1, x2, y1, light);
	_vm->_screen->drawLine(x1, y1, x1, y2, light);
	_vm->_screen->drawLine(x2, y1, x2, y2, dark);
	_vm->_screen->drawLine(x1, y2, x2, y2, dark);
	_vm->_screen->fillRect(x1 + 1, y1 + 1, x2 - 1, y2 - 1, early ? 156 : 19);
	if (early) {
		_vm->_screen->setFontColor(0);
	} else {
		_vm->_screen->setFontColor(120);
		_vm->_screen->drawText(textX + 1, textY + 1, text);
		_vm->_screen->setFontColor(119);
	}
	_vm->_screen->drawText(textX, textY, text);
	_vm->_screen->update();

	_vm->_input->waitForKeyPress();
	bool yes = isQuitYesKey(_vm->getLanguage(), _vm->_input->getKeyCode());
	// The demos take the French and the English answer in both languages
	if (_vm->isDemo())
		yes = _vm->_input->getKeyCode() == Common::KEYCODE_o || _vm->_input->getKeyCode() == Common::KEYCODE_y;
	_vm->_input->waitForKeys();
	_vm->_saveBlocked = wasBlocked;
	return yes;
}

void GuiMainMenu::drawMainMenu(int selectedItem) {
	const int x = 137;
	const int y = 65;
	const int itemHeight = 23;
	drawIcon(10);
	drawIcon(11, x, y + selectedItem * itemHeight);
}

// GuiOptionsMenu

int GuiOptionsMenu::_driveLetter = 2;

int GuiOptionsMenu::textSpeedOfPosition(int position) {
	return 2 - position;
}

int GuiOptionsMenu::languageIndexOf(Common::Language language) {
	switch (language) {
	case Common::FR_FRA: return 0;
	case Common::ES_ESP: return 2;
	case Common::DE_DEU: return 3;
	case Common::IT_ITA: return 4;
	default: return 1;
	}
}

void GuiOptionsMenu::applyFloppyKeys(FloppyOptions &o, int bits, const bool languageAvailable[5]) {
	if (bits & 2) {
		if (o.row < 5)
			o.row++;
		else
			o.row = 0;
	}
	if (bits & 1) {
		if (o.row > 0)
			o.row--;
		else
			o.row = 5;
	}
	if (bits & 8) {
		switch (o.row) {
		case 0: if (o.music < 15) o.music++; break;
		case 1: if (o.sample < 15) o.sample++; break;
		case 2: if (o.textPosition < 2) o.textPosition++; break;
		case 3: if (o.speed < 15) o.speed++; break;
		case 4: if (o.drive < 25) o.drive++; break;
		case 5:
			if (o.language < 4) {
				o.language++;
				if (o.language == 5)
					o.language = 0;
				while (!languageAvailable[o.language]) {
					o.language++;
					if (o.language == 5)
						o.language = 0;
				}
			}
			break;
		}
	}
	if (bits & 4) {
		switch (o.row) {
		case 0: if (o.music > 0) o.music--; break;
		case 1: if (o.sample > 0) o.sample--; break;
		case 2: if (o.textPosition > 0) o.textPosition--; break;
		case 3: if (o.speed > 0) o.speed--; break;
		case 4: if (o.drive > 0) o.drive--; break;
		case 5:
			if (o.language > 0) {
				do {
					if (o.language == 0)
						o.language = 5;
					o.language--;
				} while (!languageAvailable[o.language]);
			}
			break;
		}
	}
}

int GuiOptionsMenu::runFloppy() {
	const int kVolumeConversionFactor = 17;
	FloppyOptions o;
	o.row = _optionsMenuSelectedItem;
	o.music = ConfMan.getInt("music_volume") / kVolumeConversionFactor;
	o.sample = ConfMan.getInt("sfx_volume") / kVolumeConversionFactor;
	o.textPosition = CLIP(2 - ConfMan.getInt("text_speed"), 0, 2);
	o.speed = CLIP(ConfMan.getInt("game_speed"), 0, 15);
	o.drive = _driveLetter;
	o.language = languageIndexOf(_vm->getLanguage());
	// Only the language of the installed game can be chosen
	bool languageAvailable[5] = { false, false, false, false, false };
	languageAvailable[o.language] = true;

	int currMusicVolumeDiv = o.music;
	uint animFrameCounter = 0;
	bool done = false, accepted = false;

	_vm->_input->waitForKeys();

	while (!done && !_vm->shouldQuit()) {
		// The early demo changes the volume only when the screen is accepted
		if (o.music != currMusicVolumeDiv && !_vm->isEarlyDemo()) {
			if (_vm->_music)
				_vm->_music->setVolume(o.music * kVolumeConversionFactor);
			currMusicVolumeDiv = o.music;
		}
		animFrameCounter++;
		if (animFrameCounter == 32)
			animFrameCounter = 0;

		_shownDrive = o.drive;
		drawOptionsMenu(o.row, o.music, o.sample, o.textPosition, o.speed, o.language, animFrameCounter, nullptr);
		_vm->syncUpdate();
		_vm->_input->handleEvents();

		if (_vm->_input->getLastKey() == Common::KEYCODE_RETURN) {
			done = true;
			accepted = true;
		}
		if (_vm->_input->getLastKey() == Common::KEYCODE_ESCAPE) {
			done = true;
			accepted = false;
		}
		const int bits = _vm->_input->getKeyDirection();
		const bool upFromTop = (bits & 1) && o.row == 0;
		applyFloppyKeys(o, bits, languageAvailable);
		// The early demo goes from the first row up to the third
		if (_vm->isEarlyDemo() && upFromTop)
			o.row = 2;
		// One step per key press: the original waits for every key to be released after each frame
		_vm->_input->waitForKeys();
	}

	_optionsMenuSelectedItem = o.row;

	if (accepted) {
		_vm->_talkText->setTextSpeed(textSpeedOfPosition(o.textPosition));
		_vm->_gameSpeed = o.speed;
		_driveLetter = o.drive;
		ConfMan.setInt("text_speed", textSpeedOfPosition(o.textPosition));
		ConfMan.setInt("game_speed", o.speed);
		ConfMan.setInt("music_volume", o.music * kVolumeConversionFactor);
		ConfMan.setInt("sfx_volume", o.sample * kVolumeConversionFactor);
		ConfMan.flushToDisk();
		_vm->syncSoundSettings();
	}
	return 0;
}

int GuiOptionsMenu::nextLanguage(int index, int action, const bool available[5]) {
	if (action == kLanguageRight && index >= 4)
		return index;
	if (action == kLanguageLeft && index <= 0)
		return index;
	int next = index;
	for (int tries = 0; tries < 5; tries++) {
		if (action == kLanguageLeft)
			next = next == 0 ? 4 : next - 1;
		else
			next = next == 4 ? 0 : next + 1;
		if (available[next])
			return next;
	}
	return index;
}

void GuiOptionsMenu::languagesAvailable(const CometEngine *vm, bool available[5]) {
	for (int i = 0; i < 5; i++) {
		Common::String file;
		file += vm->textFileLetter(languageOfIndex(i));
		file += ".cc4";
		available[i] = Common::File::exists(Common::Path(file));
	}
}

Common::Language GuiOptionsMenu::languageOfIndex(int index) {
	static const Common::Language languages[] = { Common::FR_FRA, Common::EN_ANY, Common::ES_ESP, Common::DE_DEU, Common::IT_ITA };
	return languages[CLIP(index, 0, 4)];
}

int GuiOptionsMenu::nextVoiceMode(int mode) {
	return mode + 1 > 2 ? 0 : mode + 1;
}

// The rows of the CD's options screen are numbered as the original numbers them (0 music volume, 1 sample volume, 2 voice mode, 3 game speed, 4 language,
// 5 the OK row, 6 the OK button); every row has a rectangle for its control and one (id 30 + row) for the button that puts the value back to its default
static const GuiRectangle cdOptionsRects[] = {
	{127,  64, 189,  79,  0},
	{127,  84, 189,  99,  1},
	{127, 104, 164, 119,  2},
	{127, 124, 189, 139,  3},
	{127, 144, 142, 159,  4},
	{127, 164, 142, 179,  5},
	{172, 165, 199, 178,  6},
	{106,  64, 121,  79, 30},
	{106,  84, 121,  99, 31},
	{106, 104, 121, 119, 32},
	{106, 124, 121, 139, 33},
	{106, 144, 121, 159, 34},
	{106, 164, 121, 179, 35}};

static const int kCdOptionsLastRow = 5;

/* What position the pointer should move to after an arrow key press on the CD options screen */
static bool cdOptionsPointerAfterArrow(int row, bool down, int hit, int x, int y, int &newX, int &newY) {
	const GuiRectangle *r = cdOptionsRects;
	newX = x;
	newY = y;
	if (hit != row && hit != row + 30)
		return false;
	if (down) {
		if (row < kCdOptionsLastRow) {
			newY = y + r[row + 1].y - r[row].y;
			if (r[row + 1].x2 < newX) newX = r[row + 1].x2;
			if (r[row + kCdOptionsLastRow + 2].x > newX) newX = r[row + kCdOptionsLastRow + 2].x;
		} else {
			newY = y - (r[kCdOptionsLastRow].y - r[0].y);
			if (r[0].x2 < newX) newX = r[0].x2;
			if (r[kCdOptionsLastRow + 1].x > newX) newX = r[kCdOptionsLastRow + 1].x;
		}
	} else {
		if (row > 0) {
			newY = y - (r[row].y - r[row - 1].y);
			if (r[row - 1].x2 < newX) newX = r[row - 1].x2;
			if (r[row + kCdOptionsLastRow].x > newX) newX = r[row + kCdOptionsLastRow].x;
		} else {
			newY = y + (r[kCdOptionsLastRow].y - r[0].y);
			if (r[kCdOptionsLastRow].x2 < newX) newX = r[kCdOptionsLastRow].x2;
			if (r[2 * kCdOptionsLastRow + 1].x > newX) newX = r[2 * kCdOptionsLastRow + 1].x;
		}
	}
	return true;
}

int GuiOptionsMenu::applyCdInput(CdOptions &o, Common::KeyCode key, bool leftButton, bool rightButton, int mouseX, int mouseY,
	const bool languageAvailable[5], int &pointerX, int &pointerY, bool &pointerMoved, bool &keepHeld) {

	const int slider = (CLIP(mouseX, 127, 189) - 127) / 4;
	int status = 0;
	pointerMoved = false;
	keepHeld = false;
	pointerX = mouseX;
	pointerY = mouseY;

	int hit = -1;
	for (int i = 0; i < 13; i++) {
		if (mouseX >= cdOptionsRects[i].x && mouseX <= cdOptionsRects[i].x2 && mouseY >= cdOptionsRects[i].y && mouseY <= cdOptionsRects[i].y2) {
			hit = cdOptionsRects[i].id;
			break;
		}
	}
	if (hit != -1)
		o.row = hit >= 30 ? hit - 30 : hit;

	if (rightButton) {
		status = 2;
	} else if (leftButton && hit != -1) {
		const int control = hit >= 30 ? hit - 30 : hit;
		const bool defaultButton = hit >= 30;
		if (hit == 6) {
			status = 1;
		} else if (control <= 4) {
			switch (control) {
			case 0:
				if (defaultButton) o.music = 8; else { o.music = slider; keepHeld = true; }
				break;
			case 1:
				if (defaultButton) o.sample = 8; else { o.sample = slider; keepHeld = true; }
				break;
			case 2:
				o.voice = nextVoiceMode(o.voice);
				break;
			case 3:
				if (defaultButton) o.speed = 8; else { o.speed = slider; keepHeld = true; }
				break;
			default:
				o.language = nextLanguage(o.language, kLanguageClick, languageAvailable);
				break;
			}
		}
	}

	if (key == Common::KEYCODE_RETURN && o.row >= kCdOptionsLastRow)
		status = 1;
	if (key == Common::KEYCODE_ESCAPE)
		status = 2;

	if (key == Common::KEYCODE_DOWN) {
		pointerMoved = cdOptionsPointerAfterArrow(o.row, true, hit, mouseX, mouseY, pointerX, pointerY);
		o.row = o.row < kCdOptionsLastRow ? o.row + 1 : 0;
	} else if (key == Common::KEYCODE_UP) {
		pointerMoved = cdOptionsPointerAfterArrow(o.row, false, hit, mouseX, mouseY, pointerX, pointerY);
		o.row = o.row > 0 ? o.row - 1 : kCdOptionsLastRow;
	}

	const int step = key == Common::KEYCODE_RIGHT ? +1 : key == Common::KEYCODE_LEFT ? -1 : 0;
	if (step != 0) {
		switch (o.row) {
		case 0: o.music = CLIP(o.music + step, 0, 15); keepHeld = true; break;
		case 1: o.sample = CLIP(o.sample + step, 0, 15); keepHeld = true; break;
		case 2: o.voice = nextVoiceMode(o.voice); break;
		case 3: o.speed = CLIP(o.speed + step, 0, 15); keepHeld = true; break;
		case 4: o.language = nextLanguage(o.language, step > 0 ? kLanguageRight : kLanguageLeft, languageAvailable); break;
		default: break;
		}
	}
	return status;
}

int GuiOptionsMenu::run() {
	if (_vm->isFloppy())
		return runFloppy();

	const int kVolumeConversionFactor = 17;

	int optionsMenuStatus = 0;
	int currMusicVolumeDiv, textSpeed;
	uint animFrameCounter = 0;

	// NOTE There are no separate volume controls for speech and effects.
	// Because we know if a sample is speech or an effect we use the proper sound types
	// when playing. This means that the speech volume can only be changed in the ScummVM options.

	CdOptions options;
	options.row = _optionsMenuSelectedItem;
	options.music = ConfMan.getInt("music_volume") / kVolumeConversionFactor;
	options.sample = ConfMan.getInt("sfx_volume") / kVolumeConversionFactor;
	options.speed = ConfMan.getInt("game_speed");
	options.voice = _vm->_talkText->getTalkieMode();
	options.language = languageIndexOf(_vm->getLanguage());
	currMusicVolumeDiv = options.music;
	textSpeed = ConfMan.getInt("text_speed");
	bool languageAvailable[5];
	languagesAvailable(_vm, languageAvailable);

	_vm->_input->waitForKeys();

	while (optionsMenuStatus == 0 && !_vm->shouldQuit()) {
		if (options.music != currMusicVolumeDiv) {
			if (_vm->_music)
				_vm->_music->setVolume(options.music * kVolumeConversionFactor);
			currMusicVolumeDiv = options.music;
		}

		animFrameCounter++;
		if (animFrameCounter == 32)
			animFrameCounter = 0;

		drawOptionsMenu(options.row, options.music, options.sample, textSpeed,
			options.speed, options.language, animFrameCounter, cdOptionsRects);

		_vm->syncUpdate();
		_vm->_input->handleEvents();

		if (_vm->_input->getKeyCode() == Common::KEYCODE_INVALID && !_vm->_input->leftButton() && !_vm->_input->rightButton())
			continue;

		int pointerX, pointerY;
		bool pointerMoved, keepHeld;
		optionsMenuStatus = applyCdInput(options, _vm->_input->getKeyCode(), _vm->_input->leftButton(), _vm->_input->rightButton(),
			_vm->_input->getMouseX(), _vm->_input->getMouseY(), languageAvailable, pointerX, pointerY, pointerMoved, keepHeld);
		_vm->_talkText->setTalkieMode(options.voice);
		_optionsMenuSelectedItem = options.row;

		if (pointerMoved)
			_vm->warpMouseTo(pointerX, pointerY);

		if (!keepHeld)
			_vm->_input->waitForKeys();
	}

	_vm->_input->waitForKeys();

	if (optionsMenuStatus == 1) {
		_vm->_talkText->setTextSpeed(textSpeed);
		_vm->_gameSpeed = options.speed;
		ConfMan.setInt("text_speed", textSpeed);
		ConfMan.setInt("game_speed", options.speed);
		ConfMan.setInt("music_volume", options.music * kVolumeConversionFactor);
		ConfMan.setInt("sfx_volume", options.sample * kVolumeConversionFactor);
		ConfMan.flushToDisk();
		_vm->syncSoundSettings();
		if (languageOfIndex(options.language) != _vm->getLanguage())
			_vm->setLanguage(languageOfIndex(options.language));
	}

	return optionsMenuStatus == 1 ? 1 : 0;
}

void GuiOptionsMenu::draw() {
}

void GuiOptionsMenu::drawOptionsMenu(int selectedItem, int musicVolumeDiv, int digiVolumeDiv, int textSpeed,
	int gameSpeed, int language, uint animFrameCounter, const GuiRectangle *guiRectangles) {

	const int itemLeftX = 107;
	const int itemTopY = 65;
	const int itemHeight = 20;
	const int gaugeX = 128;
	const int gaugeY = 70;

	drawIcon(25);

	if (_vm->isEarlyDemo()) {
		drawIcon(28, 133, 60 + selectedItem * 16);
		drawIcon(27, 150 + musicVolumeDiv * 2, 65);
		drawIcon(27, 150 + digiVolumeDiv * 2, 81);
		drawIcon(27, 150 + textSpeed * 15, 97);
		drawIcon(27, 150 + gameSpeed * 2, 113);
		const byte driveText[2] = { (byte)('A' + _shownDrive), 0 };
		_vm->_screen->setFontColor(120);
		_vm->_screen->drawText(164, 127, driveText);
		_vm->_screen->setFontColor(119);
		_vm->_screen->drawText(163, 126, driveText);
		drawIcon(language + 32, 161, 149);
		return;
	}

	if (!_vm->isFloppy() && selectedItem >= 5)
		_vm->_screen->frameRect(guiRectangles[6].x, guiRectangles[6].y, guiRectangles[6].x2, guiRectangles[6].y2, menuColors(_vm->getGameID()).selectionFrame);
	else
		drawIcon(28, itemLeftX, selectedItem * itemHeight + itemTopY);

	drawIcon(27, gaugeX + musicVolumeDiv * 4, gaugeY);
	drawIcon(27, gaugeX + digiVolumeDiv * 4, gaugeY + itemHeight);
	drawIcon(27, gaugeX + gameSpeed * 4, gaugeY + itemHeight * 3);
	drawIcon(language + 32, 129, _vm->isFloppy() ? 177 : 157);

	if (_vm->isFloppy()) {
		drawIcon(27, gaugeX + textSpeed * 30, gaugeY + itemHeight * 2);
		const byte driveText[2] = { (byte)('A' + _shownDrive), 0 };
		_vm->_screen->setFontColor(120);
		_vm->_screen->drawText(133, 149, driveText);
		_vm->_screen->setFontColor(119);
		_vm->_screen->drawText(132, 148, driveText);
	}


	if (musicVolumeDiv == 0) {
		drawIcon(55);
	} else if (musicVolumeDiv > 0 && musicVolumeDiv < 8) {
		if (animFrameCounter < 16) {
			drawIcon(71);
		} else {
			drawIcon(72);
		}
	} else if (musicVolumeDiv >= 8) {
		if (animFrameCounter < 16) {
			drawIcon(73);
		} else {
			drawIcon(74);
		}
	}

	if (digiVolumeDiv == 0)
		drawAnimatedIcon(1, 0, 0, animFrameCounter);
	else if (digiVolumeDiv < 7)
		drawAnimatedIcon(2, 0, 0, animFrameCounter);
	else
		drawAnimatedIcon(3, 0, 0, animFrameCounter);

	if (_vm->isFloppy()) {
		if ((textSpeed == 0 && animFrameCounter > 6) ||
			(textSpeed == 1 && animFrameCounter > 16) ||
			(textSpeed == 2 && animFrameCounter > 24))
			drawIcon(70);
	} else
		drawIcon(_vm->_talkText->getTalkieMode() + 79);

	if (gameSpeed < 5)
		drawIcon(75);
	else if (gameSpeed >= 5 && gameSpeed < 10)
		drawIcon(76);
	else if (gameSpeed >= 10)
		drawIcon(77);

}

// GuiTownMap

static const struct MapPoint { int16 x, y; } kMapPoints[] = {
	{248, 126}, {226, 126}, {224, 150}, {204, 156},
	{178, 154}, {176, 138}, {152, 136}, {124, 134},
	{112, 148}, { 96, 132}, { 92, 114}, {146, 116},
	{176, 106}, {138, 100}, {104,  94}, { 82,  96},
	{172,  94}, {116,  80}, {134,  80}, {148,  86},
	{202, 118}, {178, 120}, {190,  92}
};

static const struct MapRect { int16 x1, y1, x2, y2; } kMapRects[] = {
	{240, 116, 264, 134}, {192, 102, 216, 127}, {164,  82, 189,  96},
	{165,  98, 189, 113}, {108, 108, 162, 124}, {140, 128, 166, 144},
	{ 85,  99, 104, 122}, { 84, 124, 106, 142}, {125,  92, 154, 106},
	{104,  70, 128,  87}
};

static const struct MapExit { int16 moduleNumber, sceneNumber; } kMapExits[] = {
	{0,  0}, {0, 20}, {0, 16}, {0, 12}, {0, 11},
	{0,  6}, {0, 10}, {0,  9}, {0, 13}, {0, 17}
};

void GuiTownMap::startCursor(int location, int &x, int &y) {
	if (location < 23) {
		x = kMapPoints[location].x;
		y = kMapPoints[location].y;
	} else {
		// The original's table of points is followed in memory by the table of rectangles
		const int16 *words = &kMapRects[0].x1;
		x = words[(location - 23) * 2];
		y = words[(location - 23) * 2 + 1];
	}
}

void GuiTownMap::moveCursorFloppy(int &x, int &y, int bits) {
	if ((bits & 8) && x < 268)
		x += 8;
	if ((bits & 4) && x > 82)
		x -= 8;
	if ((bits & 1) && y > 68)
		y -= 8;
	if ((bits & 2) && y < 186)
		y += 8;
}

int GuiTownMap::findPlace(int x, int y, uint16 unlockMask) {
	int place = -1;
	for (int i = 0; i < 10; i++) {
		const MapRect &r = kMapRects[i];
		if ((unlockMask & (1 << i)) && x > r.x1 && x < r.x2 && y > r.y1 && y < r.y2)
			place = i;
	}
	return place;
}

void GuiTownMap::readStatuses(const int16 *scriptVars, uint16 &unlockMask, uint16 &status3, uint16 &status4, uint16 &status5, uint16 &status6) {
	unlockMask = scriptVars[2];
	status3 = scriptVars[3];
	status4 = scriptVars[4];
	status5 = scriptVars[5];
	status6 = scriptVars[6];
}

void GuiTownMap::destination(int place, int location, uint16 status3, uint16 status4, uint16 status5, uint16 status6, int16 &moduleNumber, int16 &sceneNumber) {
	moduleNumber = kMapExits[place].moduleNumber;
	sceneNumber = kMapExits[place].sceneNumber;
	if (status3 == 1) {
		moduleNumber += 6;
	} else if (status4 >= 2) {
		sceneNumber += (status4 - 1) * 30;
	}
	if ((location == 7 || location == 8) && status5 == 2 && status6 == 0 && place != 6 && place != 7 && place != 4)
		sceneNumber = 36;
}

int GuiTownMap::run() {

	const int16 kCursorAddX = 8, kCursorAddY = 8;

	int mapRectX1, mapRectX2, mapRectY1, mapRectY2;
	int mapStatus = 0;
	uint16 sceneBitMaskStatus;
	uint16 sceneStatus1, sceneStatus2, sceneStatus3, sceneStatus4;
	int cursorX, cursorY;
	int16 prevCursorX = -1, prevCursorY = -1;
	int16 locationNumber = _vm->_sceneNumber % 30;

	// The same story variables on both versions: 2 unlocked places, 3 chapter change, 4 scene shift, 5 and 6 the special scene
	mapRectX1 = _vm->isFloppy() ? 82 : 65;
	mapRectX2 = 268;
	mapRectY1 = _vm->isFloppy() ? 68 : 66;
	mapRectY2 = 186;
	readStatuses(_vm->_scriptVars, sceneBitMaskStatus, sceneStatus1, sceneStatus2, sceneStatus3, sceneStatus4);

	startCursor(locationNumber, cursorX, cursorY);

	_vm->_input->waitForKeys();

	if (!_vm->isFloppy()) {
		CursorMan.showMouse(false);
		_vm->_system->warpMouse(cursorX, cursorY);
	}

	while (mapStatus == 0 && !_vm->shouldQuit()) {

		int16 currMapLocation = 0, selectedMapLocation = 0;
		bool cursorChanged = false;

		_vm->_input->handleEvents();

		if (_vm->isFloppy()) {
			// Floppy: every frame redraws everything; the held direction bits move the cursor, Esc leaves, Enter over an unlocked place goes there
			moveCursorFloppy(cursorX, cursorY, _vm->_input->getKeyDirection());
			drawIcon(50);
			currMapLocation = findPlace(cursorX, cursorY, sceneBitMaskStatus);
			if (currMapLocation != -1) {
				byte *locationName = _vm->_textReader->getString(2, 40 + currMapLocation);
				_vm->_screen->drawTextOutlined(MIN(cursorX - 2, 283 - _vm->_screen->getTextWidth(locationName)),
					cursorY - 6, locationName, 119, 120);
			} else {
				drawIcon(51, cursorX, cursorY);
			}
			if (_vm->_input->getLastKey() == Common::KEYCODE_ESCAPE) {
				mapStatus = 1;
			} else if (currMapLocation != -1 && _vm->_input->getLastKey() == Common::KEYCODE_RETURN) {
				destination(currMapLocation, locationNumber, sceneStatus1, sceneStatus2, sceneStatus3, sceneStatus4, _vm->_moduleNumber, _vm->_sceneNumber);
				mapStatus = 2;
			}
			_vm->syncUpdate();
			continue;
		}

		cursorX = CLIP((int)_vm->_input->getMouseX(), mapRectX1, mapRectX2);
		cursorY = CLIP((int)_vm->_input->getMouseY(), mapRectY1, mapRectY2);

		switch (_vm->_input->getKeyCode()) {
		case Common::KEYCODE_UP:
			cursorY = MAX(cursorY - kCursorAddY, mapRectY1);
			break;
		case Common::KEYCODE_DOWN:
			cursorY = MIN(cursorY + kCursorAddY, mapRectY2);
			break;
		case Common::KEYCODE_LEFT:
			cursorX = MAX(cursorX - kCursorAddX, mapRectX1);
			break;
		case Common::KEYCODE_RIGHT:
			cursorX = MIN(cursorX + kCursorAddX, mapRectX2);
			break;
		default:
			break;
		}

		cursorChanged = prevCursorX != cursorX || prevCursorY != cursorY;

		prevCursorX = cursorX;
		prevCursorY = cursorY;

		if (_vm->_input->getMouseX() != cursorX || _vm->_input->getMouseY() != cursorY)
			_vm->_system->warpMouse(cursorX, cursorY);

		if (_vm->_input->getKeyCode() == Common::KEYCODE_ESCAPE || _vm->_input->rightButton()) {
			mapStatus = 1;
			cursorChanged = false;
			currMapLocation = -1;
		}

		// The place under the cursor is found every frame (the engine used to find it only when the cursor had moved, so Enter or a click without
		// a move went to place 0)
		if (mapStatus == 0)
			currMapLocation = findPlace(cursorX, cursorY, sceneBitMaskStatus);

		if (cursorChanged) {
			selectedMapLocation = -1;
			drawIcon(50);
			if (currMapLocation != -1) {
				byte *locationName = _vm->_textReader->getString(2, 40 + currMapLocation);
				_vm->_screen->drawTextOutlined(MIN(cursorX - 2, 283 - _vm->_screen->getTextWidth(locationName)),
					cursorY - 6, locationName, 119, 120);
			} else {
				drawIcon(51, cursorX, cursorY);
			}
		}

		if (currMapLocation != -1 && (_vm->_input->getKeyCode() == Common::KEYCODE_RETURN || _vm->_input->leftButton())) {
			selectedMapLocation = currMapLocation;
			destination(selectedMapLocation, locationNumber, sceneStatus1, sceneStatus2, sceneStatus3, sceneStatus4, _vm->_moduleNumber, _vm->_sceneNumber);
			mapStatus = 2;
		}

		_vm->syncUpdate();

	}

	_vm->_input->waitForKeys();

	CursorMan.showMouse(!_vm->isFloppy());

	return 1;
}

void GuiTownMap::draw() {
}

// GuiJournal

int GuiJournal::run() {
	return _vm->isEarlyDemo() ? handleEarlyDemoBook() : handleReadBook();
}

int GuiJournal::handleEarlyDemoBook() {
	const int pageCount = _vm->_scriptVars[1];
	int pageNumber = pageCount;

	_vm->_input->waitForKeys();

	while (!_vm->shouldQuit()) {
		const byte *pageText = _vm->_textReader->getString(2, pageNumber);
		int x = 58, y = 52, lineNumber = 0;

		drawIcon(30);
		_vm->_screen->setFontColor(120);
		while (*pageText != 0 && *pageText != '*') {
			_vm->_screen->drawText(x, y + lineNumber * 10, pageText);
			if (++lineNumber == 13) {
				x += 115;
				y -= 130;
			}
			while (*pageText != 0 && *pageText != '*')
				pageText++;
			pageText++;
		}

		_vm->syncUpdate();
		_vm->_input->handleEvents();

		const Common::KeyCode lastKey = _vm->_input->getLastKey();
		const int bits = _vm->_input->getKeyDirection();
		if (lastKey == Common::KEYCODE_ESCAPE || lastKey == Common::KEYCODE_RETURN) {
			_vm->_input->waitForKeys();
			return lastKey == Common::KEYCODE_RETURN ? 1 : 0;
		}
		if ((bits & 8) && pageNumber < pageCount)
			pageNumber++;
		if ((bits & 4) && pageNumber > 0)
			pageNumber--;
		_vm->_input->waitForKeys();
	}

	return 0;
}

void GuiJournal::draw() {
}

static const int kBAPrevPage = 0;
static const int kBANextPage = 1;

static const GuiRectangle bookRects[] = {
	{ 54, 46, 166, 189, kBAPrevPage},
	{167, 46, 279, 189, kBANextPage}
};

int GuiJournal::arrowPointerShift(bool nextPage, int mouseX, int mouseY) {
	int page = -1;
	for (int i = 0; i < 2; i++)
		if (mouseX >= bookRects[i].x && mouseX <= bookRects[i].x2 && mouseY >= bookRects[i].y && mouseY <= bookRects[i].y2)
			page = bookRects[i].id;
	if (nextPage && page == kBAPrevPage)
		return 0x72;
	if (!nextPage && page == kBANextPage)
		return -0x72;
	return 0;
}

void GuiJournal::warpMouseByArrow(bool nextPage) {
	int x = _vm->_input->getMouseX(), y = _vm->_input->getMouseY();
	int shift = arrowPointerShift(nextPage, x, y);
	if (shift != 0)
		g_system->warpMouse(x + shift, y);
}

int GuiJournal::handleReadBook() {

	const int kBANone			= -1;
	const int kBAExit			= -2;
	const int kBAConfirm		= -3;

	int currPageNumber = -1, pageNumber, pageCount, talkPageNumber = -1;
	int bookStatus = 0;

	// Use values from script; this is the most recent diary entry
	pageNumber = _vm->_scriptVars[1];
	pageCount = _vm->_scriptVars[1];

	_vm->setMouseCursor(-1);

	bookTurnPageTextEffect(false, pageNumber, pageCount);

	// Set speech file
	_vm->_talkText->setVoiceFileIndex(7);

	while (bookStatus == 0) {

		int bookAction = kBANone, mouseSelectedRect = kBANone;

		if (currPageNumber != pageNumber) {
			drawBookPage(pageNumber, pageCount, 64);
			currPageNumber = pageNumber;
		}

		do {
			// Play page speech
			if (talkPageNumber != pageNumber) {
				if (pageNumber > 0 && _vm->_talkText->getTalkieMode() != 0)
					_vm->_talkText->playVoice(pageNumber);
				else
					_vm->_talkText->stopVoice();
				talkPageNumber = pageNumber;
			}
			_vm->_input->handleEvents();
			if (!_vm->isFloppy()) {
				mouseSelectedRect = _vm->findRect(bookRects, _vm->_input->getMouseX(), _vm->_input->getMouseY(), 2, kBANone);
				if (mouseSelectedRect == -1)
					_vm->setMouseCursor(-1);
				else if (mouseSelectedRect == 0)
					_vm->setMouseCursor(3);
				else if (mouseSelectedRect == 1)
					_vm->setMouseCursor(2);
			}
			_vm->syncUpdate();
			if (_vm->_input->getKeyCode() == Common::KEYCODE_RETURN)
				bookAction = kBAConfirm;
			else if (_vm->shouldQuit() || _vm->_input->rightButton() || _vm->_input->getKeyCode() == Common::KEYCODE_ESCAPE)
				bookAction = kBAExit;
			else if (_vm->_input->getKeyCode() == Common::KEYCODE_LEFT || (_vm->_input->leftButton() && mouseSelectedRect == 0)) {
				bookAction = kBAPrevPage;
				if (_vm->_input->getKeyCode() == Common::KEYCODE_LEFT && !_vm->isFloppy())
					warpMouseByArrow(false);
			} else if (_vm->_input->getKeyCode() == Common::KEYCODE_RIGHT || (_vm->_input->leftButton() && mouseSelectedRect == 1)) {
				bookAction = kBANextPage;
				if (_vm->_input->getKeyCode() == Common::KEYCODE_RIGHT && !_vm->isFloppy())
					warpMouseByArrow(true);
			}
		} while (bookAction == kBANone);

		switch (bookAction) {
		case kBAExit:
			bookStatus = 2;
			break;
		case kBAConfirm:
			// Enter closes with a different result than Esc: opened from the command bar, it leaves the bar too
			bookStatus = 1;
			break;
		case kBAPrevPage:
			if (pageNumber > 0) {
				bookTurnPageTextEffect(true, pageNumber, pageCount);
				bookTurnPage(false);
				pageNumber--;
				bookTurnPageTextEffect(false, pageNumber, pageCount);
			}
			break;
		case kBANextPage:
			if (pageNumber < pageCount) {
				bookTurnPageTextEffect(true, pageNumber, pageCount);
				bookTurnPage(true);
				pageNumber++;
				bookTurnPageTextEffect(false, pageNumber, pageCount);
			}
			break;
		}

		_vm->_input->waitForKeys();

	}

	_vm->_input->waitForKeys();
	_vm->_talkText->leaveJournal();

	return 2 - bookStatus;
}

void GuiJournal::drawBookPage(int pageTextIndex, int pageTextMaxIndex, byte fontColor) {
	int xadd = 58, yadd = 48, x = 0, lineNumber = 0;
	Common::String pageNumberString;
	int pageNumberStringWidth;

	byte *pageText = _vm->_textReader->getString(2, pageTextIndex);

	drawIcon(30);
	if (pageTextIndex < pageTextMaxIndex)
		drawIcon(37);

	_vm->_screen->setFontColor(58);

	pageNumberString = Common::String::format("- %d -", pageTextIndex * 2 + 1);
	pageNumberStringWidth = _vm->_screen->getTextWidth((const byte*)pageNumberString.c_str());
	_vm->_screen->drawText(xadd + (106 - pageNumberStringWidth) / 2, 180, (const byte*)pageNumberString.c_str());

	pageNumberString = Common::String::format("- %d -", pageTextIndex * 2 + 2);
	pageNumberStringWidth = _vm->_screen->getTextWidth((const byte*)pageNumberString.c_str());
	_vm->_screen->drawText(xadd + 115 + (106 - pageNumberStringWidth) / 2, 180, (const byte*)pageNumberString.c_str());

	_vm->_screen->setFontColor(fontColor);

	while (*pageText != 0 && *pageText != '*') {
		x = MAX(xadd + (106 - _vm->_screen->getTextWidth(pageText)) / 2, 0);
		_vm->_screen->drawText(x, yadd + lineNumber * 10, pageText);
		if (++lineNumber == 13) {
			xadd += 115;
			yadd -= 130;
		}
		while (*pageText != 0 && *pageText != '*')
			pageText++;
		pageText++;
	}
}

void GuiJournal::bookTurnPage(bool turnDirection) {
	const uint first = turnDirection ? 38 : 49;
	const uint last = turnDirection ? 49 : 38;
	const int incr = turnDirection ? +1 : -1;
	for (uint i = first; i != last; i += incr) {
		drawIcon(30);
		drawIcon(i);
		_vm->syncUpdate();
	}
}

void GuiJournal::bookTurnPageTextEffect(bool turnDirection, int pageTextIndex, int pageTextMaxIndex) {
	const byte firstColor = turnDirection ? 64 : 72;
	const byte lastColor = turnDirection ? 72 : 64;
	const int incr = turnDirection ? +2 : -2;
	for (byte fontColor = firstColor; fontColor != lastColor; fontColor += incr) {
		drawBookPage(pageTextIndex, pageTextMaxIndex, fontColor);
		_vm->syncUpdate();
	}
}

// GuiPuzzle

static uint32 protectionRandom(void *context) {
	return ((CometEngine *)context)->_rnd->getRandomNumber(32767);
}

static int protectionDraw(GuiProtection::RandomFn next, void *context, int count) {
	return count < 2 ? 0 : (int)(next(context) % (uint32)count);
}

void GuiProtection::makeGrid(RandomFn next, void *context, Grid &grid) {
	grid.letter = protectionDraw(next, context, kLetters);
	grid.number = protectionDraw(next, context, kNumbers);
	grid.answerColumn = protectionDraw(next, context, 3);
	grid.answerRow = protectionDraw(next, context, 3);
	for (int column = 0; column < 3; column++) {
		for (int row = 0; row < 3; row++) {
			int letter, number;
			do {
				letter = protectionDraw(next, context, kLetters);
				number = protectionDraw(next, context, kNumbers);
			} while (letter == grid.letter && number == grid.number);
			if (column == grid.answerColumn && row == grid.answerRow) {
				letter = grid.letter;
				number = grid.number;
			}
			grid.cellLetter[column][row] = letter;
			grid.cellNumber[column][row] = number;
		}
	}
}

void GuiProtection::applyDirectionBits(int &row, int &column, int bits) {
	if ((bits & 1) && row > 0)
		row--;
	if ((bits & 2) && row < 2)
		row++;
	if ((bits & 4) && column > 0)
		column--;
	if ((bits & 8) && column < 2)
		column++;
}

void GuiProtection::answered(bool right, int &round, int &wrong) {
	if (right) {
		wrong = 0; // a right answer clears the wrong count
		round++;
	} else {
		wrong++;
	}
}

bool GuiProtection::run() {
	uint32 sheetSize = 0;
	byte *sheetRaw = _vm->_res->loadRawFromPak("A05.PAK", 18, &sheetSize);
	Common::Array<uint16> sheet;
	for (uint32 i = 0; i + 1 < sheetSize; i += 2)
		sheet.push_back(READ_LE_UINT16(sheetRaw + i));
	free(sheetRaw);
	if (sheet.size() < (uint)(kLetters * kNumbers * kCellWords))
		return true;
	const bool wasBlocked = _vm->_saveBlocked;
	_vm->_saveBlocked = true;

	AnimationResource *sprite = _vm->_animationMan->loadAnimationResource("A05.PAK", 19);
	Screen *screen = _vm->_screen;
	int round = 0, wrong = 0;
	int frameColor = 0;
	bool firstFrame = true;

	CursorMan.showMouse(false);

	while (playing(round, wrong) && !_vm->shouldQuit()) {
		Grid grid;
		makeGrid(protectionRandom, _vm, grid);
		int row = 0, column = 0;
		bool confirmed = false;

		while (!confirmed && !_vm->shouldQuit()) {
			_vm->_input->handleEvents();

			screen->clear();
			screen->drawAnimationElement(sprite, 0, 0, 0);

			byte *title = _vm->_textReader->getString(2, 37 + round);
			screen->drawTextOutlined((320 - screen->getTextWidth(title)) / 2, 160, title, 0xC1, 0x5D);

			byte *prompt = _vm->_textReader->getString(2, 39);
			const int promptWidth = screen->getTextWidth(prompt);
			const int promptX = (320 - promptWidth - 20) / 2;
			char letterText[2] = {(char)('A' + grid.letter), 0};
			char numberText[8];
			snprintf(numberText, sizeof(numberText), "%d", grid.number + 1);
			screen->drawTextOutlined(promptX, 180, prompt, 0xC1, 0x5D);
			screen->drawTextOutlined(promptX + promptWidth + 10, 180, (const byte *)letterText, 0xC1, 0x5D);
			screen->drawTextOutlined(promptX + promptWidth + 20, 180, (const byte *)numberText, 0xC1, 0x5D);

			for (int c = 0; c < 3; c++) {
				for (int r = 0; r < 3; r++) {
					screen->setClipRect(0x58 + 48 * c, 0x0C + 48 * r, 0x80 + 48 * c, 0x34 + 48 * r);
					const uint16 *cell = &sheet[(grid.cellNumber[c][r] * kLetters + grid.cellLetter[c][r]) * kCellWords];
					for (int i = 0; i < cell[0] && i < 7; i++)
						screen->drawAnimationElement(sprite, cell[3 + 3 * i], cell[1 + 3 * i] + 0x58 + 48 * c, cell[2 + 3 * i] + 0x0C + 48 * r);
					screen->setClipRect(0, 0, 319, 199);
				}
			}

			const int phase = frameColor % 14;
			screen->frameRect(0x56 + 48 * column, 0x0A + 48 * row, 0x82 + 48 * column, 0x36 + 48 * row, 0x38 + (phase < 8 ? phase : 14 - phase));
			frameColor++;

			if (firstFrame) {
				screen->setFadeType(kFadeIn);
				screen->setFadeStep(10);
				firstFrame = false;
			}
			_vm->syncUpdate();

			const int bits = _vm->_input->getKeyDirection();
			applyDirectionBits(row, column, bits);
			if (bits)
				_vm->_input->waitForKeys();
			if (_vm->_input->getLastKey() == Common::KEYCODE_RETURN) {
				confirmed = true;
				_vm->_input->waitForButtonRelease();
			}
		}
		if (confirmed)
			answered(column == grid.answerColumn && row == grid.answerRow, round, wrong);
	}

	delete sprite;
	_vm->_saveBlocked = wasBlocked;
	return wrong == 0 && round >= kRounds;
}

static const GuiRectangle puzzleTileRects[21] = {
	{118,  44, 142,  59,  0},
	{143,  44, 167,  59,  1},
	{168,  44, 192,  59,  2},
	{193,  44, 217,  59,  3},
	{217,  59, 231,  83,  4},
	{217,  84, 231, 108,  5},
	{217, 109, 231, 133,  6},
	{217, 134, 231, 158,  7},
	{118, 158, 142, 171,  8},
	{143, 158, 167, 171,  9},
	{168, 158, 192, 171, 10},
	{193, 158, 217, 171, 11},
	{103,  59, 118,  83, 12},
	{103,  84, 118, 108, 13},
	{103, 109, 118, 133, 14},
	{103, 134, 118, 158, 15},
	{103,  44, 118,  59, 16},
	{217,  44, 231,  59, 17},
	{217, 158, 231, 171, 18},
	{103, 158, 118, 171, 19},
	{119,  60, 216, 157, 20}
};

static const struct { int col, row; } puzzleRectToColRow[] = {
	{1, 0}, {2, 0}, {3, 0}, {4, 0},
	{5, 1}, {5, 2}, {5, 3}, {5, 4},
	{1, 5}, {2, 5}, {3, 5}, {4, 5},
	{0, 1}, {0, 2}, {0, 3}, {0, 4},
	{0, 0}, {5, 0}, {5, 5}, {0, 5}
};

int GuiPuzzle::run() {
	return runPuzzle();
}

void GuiPuzzle::draw() {
}

int GuiPuzzle::runPuzzle() {
	static const uint16 puzzleCheatInitialTiles[6][6] = {
		{0, 0, 0, 0, 0, 0},
		{0, 0, 4, 8,13, 0},
		{0, 1, 5, 9,14, 0},
		{0, 2, 6,10,15, 0},
		{0, 3, 7,11,12, 0},
		{0, 0, 0, 0, 0, 0}};

	static const uint16 puzzleInitialTiles[6][6] = {
		{0, 0, 0, 0, 0, 0},
		{0, 0, 4,10,15, 0},
		{0, 5,11,13,12, 0},
		{0, 8, 1, 2, 6, 0},
		{0, 3, 7, 9,14, 0},
		{0, 0, 0, 0, 0, 0}};

	int puzzleStatus = 0;
	int puzzleCursorX = 0, puzzleCursorY = 0;

	_puzzleSprite = _vm->_animationMan->loadAnimationResource("A07.PAK", 24);

	// Initialize the puzzle state
	for (int i = 0; i < 6; i++) {
		for (int j = 0; j < 6; j++) {
			if (debugPuzzleCheat)
				_puzzleTiles[i][j] = puzzleCheatInitialTiles[i][j];
			else
				_puzzleTiles[i][j] = puzzleInitialTiles[i][j];
		}
	}

	_fingerBackground = NULL;
	_puzzleTableRow = 0;
	_puzzleTableColumn = 0;

	loadFingerCursor();

	while (puzzleStatus == 0 && !_vm->shouldQuit()) {

		_vm->_input->handleEvents();

		int hit = -1;
		if (!_vm->isFloppy()) {
			// Comet CD: the pointer is kept inside the board and picks the selected cell
			hit = cdPuzzleSelectAtPointer(_vm->_input->getMouseX(), _vm->_input->getMouseY(), puzzleCursorX, puzzleCursorY, _puzzleTableRow, _puzzleTableColumn);
			if (_vm->_input->getMouseX() != puzzleCursorX || _vm->_input->getMouseY() != puzzleCursorY)
				_vm->_system->warpMouse(puzzleCursorX, puzzleCursorY);
		}

		drawField();
		_vm->syncUpdate();

		if (_vm->isFloppy()) {
			// Floppy: the solved test, then every held direction bit, then the last key (Esc quits, Enter slides and waits for the release)
			int kind, index, direction;
			floppyFrameStep(_puzzleTiles, _puzzleTableRow, _puzzleTableColumn, _vm->_input->getKeyDirection(), _vm->_input->getLastKey(), puzzleStatus, kind, index, direction);
			if (kind == 1)
				moveTileRow(index, direction);
			else if (kind == 2)
				moveTileColumn(index, direction);
			if (_vm->_input->getLastKey() == Common::KEYCODE_RETURN)
				_vm->_input->waitForButtonRelease();
			continue;
		}

		int kind, index, direction;
		bool waitRelease, pointerMoved;
		if (cdPuzzleApplyInput(_puzzleTiles, hit, _vm->_input->leftButton(), _vm->_input->rightButton(), _vm->_input->getLastKey(), _vm->_input->getKeyDirection(),
			_puzzleTableRow, _puzzleTableColumn, puzzleStatus, kind, index, direction, waitRelease, pointerMoved, puzzleCursorX, puzzleCursorY)) {
			if (pointerMoved)
				_vm->_system->warpMouse(puzzleCursorX, puzzleCursorY);
			if (kind != 0) {
				playTileSound();
				if (kind == 1)
					moveTileRow(index, direction);
				else
					moveTileColumn(index, direction);
			}
			if (waitRelease)
				_vm->_input->waitForKeys();
		}
	}

	if (_fingerBackground)
		_fingerBackground->free();
	delete _fingerBackground;
	_fingerBackground = nullptr;
	delete _puzzleSprite;
	_puzzleSprite = nullptr;
	// The finger cursor was part of the sprite, a later cursor may get the same address
	_vm->_currCursorSprite = nullptr;

	return puzzleStatus == 2 ? 2 : 0;
}

void GuiPuzzle::loadFingerCursor() {
	if (!_vm->isFloppy()) {
		AnimationCel *cel = _puzzleSprite->getCelByElementCommand(18, 0);
		_vm->setMouseCursorSprite(cel);
	}
}

void GuiPuzzle::drawFinger() {
	if (_vm->isFloppy()) {
		int16 fingerX = 108 + _puzzleTableColumn * 24;
		int16 fingerY = 48 + _puzzleTableRow * 24;
		if (!_fingerBackground) {
			AnimationCel *cel = _puzzleSprite->getCelByElementCommand(18, 0);
			_fingerBackground = new Graphics::Surface();
			_fingerBackground->create(cel->getWidth(), cel->getHeight(), Graphics::PixelFormat::createFormatCLUT8());
			_prevFingerX = 0;
			_prevFingerY = 0;
		} else if ((_prevFingerX == 228 || _prevFingerY == 168) && (fingerX != _prevFingerX || fingerY != _prevFingerY))
			_vm->_screen->putRect(_fingerBackground, _prevFingerX, _prevFingerY);
		if ((fingerX == 228 || fingerY == 168) && (fingerX != _prevFingerX || fingerY != _prevFingerY))
			_vm->_screen->grabRect(_fingerBackground, fingerX, fingerY);
		_vm->_screen->drawAnimationElement(_puzzleSprite, 18, fingerX, fingerY);
		_prevFingerX = fingerX;
		_prevFingerY = fingerY;
	}
}

void GuiPuzzle::drawField() {
	_vm->_screen->drawAnimationElement(_puzzleSprite, 17, 0, 0);
	for (int columnIndex = 1; columnIndex <= 4; columnIndex++)
		for (int rowIndex = 1; rowIndex <= 4; rowIndex++)
			drawTile(columnIndex, rowIndex, 0, 0);
	drawFinger();
}

void GuiPuzzle::drawTile(int columnIndex, int rowIndex, int xOffs, int yOffs) {
	_vm->_screen->drawAnimationElement(_puzzleSprite, _puzzleTiles[columnIndex][rowIndex],
		119 + (columnIndex - 1) * 24 + xOffs, 60 + (rowIndex - 1) * 24 + yOffs);
}

void GuiPuzzle::slideColumnTiles(uint16 tiles[6][6], int columnIndex, int direction) {
	if (direction < 0) {
		tiles[columnIndex][5] = tiles[columnIndex][1];
		for (int rowIndex = 0; rowIndex <= 4; rowIndex++)
			tiles[columnIndex][rowIndex] = tiles[columnIndex][rowIndex + 1];
		tiles[columnIndex][5] = tiles[columnIndex][1];
	} else {
		tiles[columnIndex][0] = tiles[columnIndex][4];
		for (int rowIndex = 5; rowIndex >= 1; rowIndex--)
			tiles[columnIndex][rowIndex] = tiles[columnIndex][rowIndex - 1];
		tiles[columnIndex][0] = tiles[columnIndex][4];
	}
}

void GuiPuzzle::slideRowTiles(uint16 tiles[6][6], int rowIndex, int direction) {
	if (direction < 0) {
		tiles[5][rowIndex] = tiles[1][rowIndex];
		for (int columnIndex = 0; columnIndex <= 4; columnIndex++)
			tiles[columnIndex][rowIndex] = tiles[columnIndex + 1][rowIndex];
		tiles[5][rowIndex] = tiles[1][rowIndex];
	} else {
		tiles[0][rowIndex] = tiles[4][rowIndex];
		for (int columnIndex = 5; columnIndex >= 1; columnIndex--)
			tiles[columnIndex][rowIndex] = tiles[columnIndex - 1][rowIndex];
		tiles[0][rowIndex] = tiles[4][rowIndex];
	}
}

void GuiPuzzle::floppyFrameStep(const uint16 tiles[6][6], int &row, int &column, int bits, Common::KeyCode lastKey, int &status, int &kind, int &index, int &direction) {
	kind = 0;
	index = 0;
	direction = 0;
	if (isSolvedBoard(tiles))
		status = 2;
	applyDirectionBits(row, column, bits);
	if (lastKey == Common::KEYCODE_ESCAPE)
		status = 1;
	else if (lastKey == Common::KEYCODE_RETURN)
		enterAction(row, column, kind, index, direction);
}

int GuiPuzzle::cdPuzzleSelectAtPointer(int mouseX, int mouseY, int &pointerX, int &pointerY, int &row, int &column) {
	pointerX = CLIP(mouseX, 103, 231);
	pointerY = CLIP(mouseY, 44, 171);
	const int hit = rectIdAt(puzzleTileRects, 21, pointerX, pointerY, -1);
	if (hit >= 0 && hit < 20) {
		column = puzzleRectToColRow[hit].col;
		row = puzzleRectToColRow[hit].row;
	} else if (hit == 20) {
		column = (pointerX - 119) / 24 + 1;
		row = (pointerY - 60) / 24 + 1;
	} else if (hit > 20) {
		column = 0;
		row = 0;
	}
	return hit;
}

bool GuiPuzzle::cdPuzzleApplyInput(const uint16 tiles[6][6], int hit, bool left, bool right, Common::KeyCode lastKey, int bits,
	int &row, int &column, int &status, int &kind, int &index, int &direction, bool &waitRelease, bool &pointerMoved, int &pointerX, int &pointerY) {
	kind = 0;
	index = 0;
	direction = 0;
	waitRelease = false;
	pointerMoved = false;
	if (!left && !right && lastKey == Common::KEYCODE_INVALID && bits == 0)
		return false;
	// The win is noticed here, at the first input after the board was solved, before that input's own action
	if (isSolvedBoard(tiles))
		status = 2;
	int key = 0;
	if (right)
		key = 1;
	else if (left && hit >= 0 && hit < 16)
		key = 0x1C;
	if (key == 0)
		key = lastKey == Common::KEYCODE_ESCAPE ? 1 : lastKey == Common::KEYCODE_RETURN ? 0x1C : 0;
	// Every direction bit held moves the selection in turn; when any moved, the pointer goes to the new cell
	if ((bits & 1) && row > 0) {
		row--;
		pointerMoved = true;
	}
	if ((bits & 2) && row < 5) {
		row++;
		pointerMoved = true;
	}
	if ((bits & 4) && column > 0) {
		column--;
		pointerMoved = true;
	}
	if ((bits & 8) && column < 5) {
		column++;
		pointerMoved = true;
	}
	if (pointerMoved) {
		int id = 20;
		if (column == 0 && row == 0)
			id = 16;
		else if (column == 5 && row == 0)
			id = 17;
		else if (column == 5 && row == 5)
			id = 18;
		else if (column == 0 && row == 5)
			id = 19;
		else if (column > 0 && column < 5 && row == 0)
			id = column - 1;
		else if (column > 0 && column < 5 && row == 5)
			id = column + 7;
		else if (row > 0 && row < 5 && column == 0)
			id = row + 11;
		else if (row > 0 && row < 5 && column == 5)
			id = row + 3;
		if (id != 20) {
			pointerX = (puzzleTileRects[id].x + puzzleTileRects[id].x2) / 2;
			pointerY = (puzzleTileRects[id].y + puzzleTileRects[id].y2) / 2;
		} else {
			pointerX = (column - 1) * 24 + 130;
			pointerY = (row - 1) * 24 + 71;
		}
	}
	// Esc or the right button gives up, even over a win just noticed
	if (key == 1)
		status = 1;
	// A slide (Enter, or the left button over an arrow) goes straight to the next frame; every other action waits for the release
	if (key == 0x1C)
		enterAction(row, column, kind, index, direction);
	else
		waitRelease = true;
	return true;
}

bool GuiPuzzle::isSolvedBoard(const uint16 tiles[6][6]) {
	int matchingTiles = 0;
	for (int columnIndex = 1; columnIndex <= 4; columnIndex++)
		for (int rowIndex = 1; rowIndex <= 4; rowIndex++)
			if (tiles[columnIndex][rowIndex] == (rowIndex - 1) * 4 + (columnIndex - 1))
				matchingTiles++;
	return matchingTiles == 16;
}

void GuiPuzzle::applyDirectionBits(int &row, int &column, int bits) {
	if ((bits & 1) && row > 0)
		row--;
	if ((bits & 2) && row < 5)
		row++;
	if ((bits & 4) && column > 0)
		column--;
	if ((bits & 8) && column < 5)
		column++;
}

void GuiPuzzle::enterAction(int row, int column, int &kind, int &index, int &direction) {
	kind = 0;
	index = 0;
	direction = 0;
	if (column == 0 && row >= 1 && row <= 4) {
		kind = 1; index = row; direction = -1;
	} else if (column == 5 && row >= 1 && row <= 4) {
		kind = 1; index = row; direction = 1;
	} else if (row == 0 && column >= 1 && column <= 4) {
		kind = 2; index = column; direction = -1;
	} else if (row == 5 && column >= 1 && column <= 4) {
		kind = 2; index = column; direction = 1;
	}
}

void GuiPuzzle::slideClip(bool rowSlide, bool tilesMoving, int &first, int &last) {
	if (rowSlide) {
		first = tilesMoving ? 120 : 0;
		last = tilesMoving ? 216 : 320;
	} else {
		first = tilesMoving ? 60 : 0;
		last = tilesMoving ? 157 : 200;
	}
}

void GuiPuzzle::moveTileColumn(int columnIndex, int direction) {
	int clipFirst, clipLast, clipRestFirst, clipRestLast;
	slideClip(false, true, clipFirst, clipLast);
	slideClip(false, false, clipRestFirst, clipRestLast);
	if (direction < 0) {
		_puzzleTiles[columnIndex][5] = _puzzleTiles[columnIndex][1];
		for (int yOffs = 0; yOffs < 24; yOffs += 2) {
			_vm->_screen->setClipY(clipFirst, clipLast);
			for (int rowIndex = 1; rowIndex <= 5; rowIndex++)
				drawTile(columnIndex, rowIndex, 0, -yOffs);
			_vm->_screen->setClipY(clipRestFirst, clipRestLast);
			drawFinger();
			_vm->syncUpdate();
		}
	} else {
		_puzzleTiles[columnIndex][0] = _puzzleTiles[columnIndex][4];
		for (int yOffs = 0; yOffs < 24; yOffs += 2) {
			_vm->_screen->setClipY(clipFirst, clipLast);
			for (int rowIndex = 0; rowIndex <= 4; rowIndex++)
				drawTile(columnIndex, rowIndex, 0, yOffs);
			_vm->_screen->setClipY(clipRestFirst, clipRestLast);
			drawFinger();
			_vm->syncUpdate();
		}
	}
	slideColumnTiles(_puzzleTiles, columnIndex, direction);
}

void GuiPuzzle::moveTileRow(int rowIndex, int direction) {
	int clipFirst, clipLast, clipRestFirst, clipRestLast;
	slideClip(true, true, clipFirst, clipLast);
	slideClip(true, false, clipRestFirst, clipRestLast);
	if (direction < 0) {
		_puzzleTiles[5][rowIndex] = _puzzleTiles[1][rowIndex];
		for (int xOffs = 0; xOffs < 24; xOffs += 2) {
			_vm->_screen->setClipX(clipFirst, clipLast);
			for (int columnIndex = 1; columnIndex <= 5; columnIndex++)
				drawTile(columnIndex, rowIndex, -xOffs, 0);
			_vm->_screen->setClipX(clipRestFirst, clipRestLast);
			drawFinger();
			_vm->syncUpdate();
		}
	} else {
		_puzzleTiles[0][rowIndex] = _puzzleTiles[4][rowIndex];
		for (int xOffs = 0; xOffs < 24; xOffs += 2) {
			_vm->_screen->setClipX(clipFirst, clipLast);
			for (int columnIndex = 0; columnIndex <= 4; columnIndex++)
				drawTile(columnIndex, rowIndex, xOffs, 0);
			_vm->_screen->setClipX(clipRestFirst, clipRestLast);
			drawFinger();
			_vm->syncUpdate();
		}
	}
	slideRowTiles(_puzzleTiles, rowIndex, direction);
}

void GuiPuzzle::playTileSound() {
	if (!_vm->isFloppy())
		_vm->playSample(75, 1);
}

// GuiSaveLoadMenu

// Off while the player can type a save name, so that the letters arrive as letters
static void enableGameKeymap(bool enable) {
	Common::Keymapper *keymapper = g_system->getEventManager()->getKeymapper();
	Common::Keymap *keymap = keymapper ? keymapper->getKeymap("comet-default") : nullptr;
	if (keymap)
		keymap->setEnabled(enable);
}

int GuiSaveLoadMenu::run() {

	static const GuiRectangle saveLoadMenuRects[] = {
		{93,  62, 232,  73, 0},
		{93,  74, 232,  85, 1},
		{93,  86, 232,  97, 2},
		{93,  98, 232, 109, 3},
		{93, 110, 232, 121, 4},
		{93, 122, 232, 133, 5},
		{93, 134, 232, 145, 6},
		{93, 146, 232, 157, 7},
		{93, 158, 232, 169, 8},
		{93, 170, 232, 181, 9}};

	int saveLoadMenuStatus = 0, selectedItem = 0;

	loadSavegamesList();

	// Title mode without any save: the original loads its start state directly
	if (_titleMode && !_asSaveMenu) {
		bool any = false;
		for (int i = 0; i < 10; i++)
			any = any || _savegames[i].description.size() > 0;
		if (!any)
			return 3;
	}

	_vm->_input->waitForKeys();

	if (_asSaveMenu)
		enableGameKeymap(false);

	while (saveLoadMenuStatus == 0 && !_vm->shouldQuit()) {
		int mouseSelectedItem;

		const int pointerRow = _vm->findRect(saveLoadMenuRects, _vm->_input->getMouseX(), _vm->_input->getMouseY(), 10, -1);
		// The load screen ignores the pointer over an empty row
		mouseSelectedItem = (pointerRow != -1 && (_asSaveMenu || _savegames[pointerRow].description.size() > 0)) ? pointerRow : -1;
		if (mouseSelectedItem != -1)
			selectedItem = mouseSelectedItem;

		drawSaveLoadMenu(selectedItem);

		_vm->syncUpdate();

		_vm->_input->handleEvents();

		if (mouseSelectedItem != -1 && _vm->_input->leftButton()) {
			saveLoadMenuStatus = 1;
		} else if (_vm->_input->rightButton()) {
			saveLoadMenuStatus = 2;
		}

		switch (_vm->_input->getKeyCode()) {
		case Common::KEYCODE_RETURN:
			saveLoadMenuStatus = 1;
			break;
		case Common::KEYCODE_ESCAPE:
			if (_titleMode && !_asSaveMenu) {
				GuiMainMenu quitQuestion(_vm);
				if (quitQuestion.askQuit())
					_vm->exitGame();
			} else {
				saveLoadMenuStatus = 2;
			}
			break;
		case Common::KEYCODE_DOWN:
		case Common::KEYCODE_UP: {
			// The load screen skips the empty rows.
			bool anySaved = false;
			for (int i = 0; i < 10; i++)
				anySaved = anySaved || _savegames[i].description.size() > 0;
			int hitRow = pointerRow, pointerDeltaY = 0;
			do {
				const int oldItem = selectedItem;
				if (_vm->_input->getKeyCode() == Common::KEYCODE_DOWN)
					selectedItem = selectedItem < 9 ? selectedItem + 1 : 0;
				else
					selectedItem = selectedItem > 0 ? selectedItem - 1 : 9;
				if (oldItem == hitRow)
					pointerDeltaY += (selectedItem - oldItem) * 12;
				hitRow = selectedItem;
			} while (!_asSaveMenu && anySaved && _savegames[selectedItem].description.size() == 0);
			if (pointerDeltaY != 0)
				_vm->warpMouseTo(_vm->_input->getMouseX(), _vm->_input->getMouseY() + pointerDeltaY);
			break;
		}
		default:
			// Only a letter starts the name editor
			if (_asSaveMenu && _vm->_input->getKeyCode() >= Common::KEYCODE_a && _vm->_input->getKeyCode() <= Common::KEYCODE_z) {
				if (handleEditSavegameDescription(selectedItem, _vm->_input->getKeyCode()) == 1)
					saveLoadMenuStatus = 1;
			}
			break;
		}

		// An empty slot cannot be loaded and a save needs a name (the original beeps)
		if (saveLoadMenuStatus == 1 && _savegames[selectedItem].description.size() == 0) {
			saveLoadMenuStatus = 0;
			if (_asSaveMenu)
				_vm->beep();
		}

		_vm->_input->waitForKeys();

	}

	enableGameKeymap(true);

	if (saveLoadMenuStatus == 1) {
		if (_asSaveMenu) {
			debugC(kDebugSaveLoad, "Save: %d", selectedItem);
			_savegames[selectedItem].filename = Common::String::format("%s.%03d", _vm->getTargetName().c_str(), selectedItem);
			// Saving from this screen ends a zoom
			_vm->_screen->resetZoom();
			if (!_vm->savegame(_savegames[selectedItem].filename.c_str(), _savegames[selectedItem].description.c_str()))
				showMessage(_vm->_textReader->getString(0, 8), true);
			else if (!_vm->isFloppy()) // The floppy says nothing after saving
				showMessage(_vm->_textReader->getString(0, 19));
		} else {
			debugC(kDebugSaveLoad, "Load: %d", selectedItem);
			if (!_vm->loadgame(_savegames[selectedItem].filename.c_str())) {
				// The floppy has no message for a load that fails
				if (!_vm->isFloppy())
					showMessage(_vm->_textReader->getString(0, 1), true);
				return 0;
			}
		}
	}

	return 2 - saveLoadMenuStatus;
}

// The message box of the save and load screens, centred on the width of the text. It is left there for a second,
// an error until a key is pressed
void GuiSaveLoadMenu::showMessage(const byte *text, bool waitForKey) {
	const MenuColors &colors = menuColors(_vm->getGameID());
	const int width = _vm->_screen->getTextWidth(text);
	const int x1 = (320 - width) / 2 - 10, x2 = x1 + width + 20, y1 = 85, y2 = 115;
	_vm->_screen->drawLine(x1, y1, x2, y1, colors.boxLight);
	_vm->_screen->drawLine(x1, y1, x1, y2, colors.boxLight);
	_vm->_screen->drawLine(x2, y1, x2, y2, colors.boxDark);
	_vm->_screen->drawLine(x1, y2, x2, y2, colors.boxDark);
	_vm->_screen->fillRect(x1 + 1, y1 + 1, x2 - 1, y2 - 1, colors.boxFill);
	_vm->_screen->setFontColor(colors.textShadow);
	_vm->_screen->drawText(x1 + 11, y1 + 11, text);
	_vm->_screen->setFontColor(colors.text);
	_vm->_screen->drawText(x1 + 10, y1 + 10, text);
	_vm->syncUpdate();

	if (waitForKey) {
		_vm->_input->waitForKeyPress();
		_vm->_input->waitForKeys();
		return;
	}

	const uint32 end = _vm->_system->getMillis() + 1000;
	while (_vm->_system->getMillis() < end && !_vm->shouldQuit()) {
		_vm->_input->handleEvents();
		_vm->_system->updateScreen();
		_vm->_system->delayMillis(10);
	}
}

void GuiSaveLoadMenu::draw() {
}

void GuiSaveLoadMenu::drawSaveLoadMenu(int selectedItem) {
	const int x = 95;
	const int y = 64;
	const int itemHeight = 12;
	drawIcon(_asSaveMenu ? 14 : 15);
	for (int itemIndex = 0; itemIndex < 10; itemIndex++)
		drawSavegameDescription(_savegames[itemIndex].description, itemIndex);
	_vm->_screen->frameRect(x - 2, y + selectedItem * itemHeight - 2, x + 138, y + selectedItem * itemHeight + 9, menuColors(_vm->getGameID()).selectionFrame);
}

void GuiSaveLoadMenu::loadSavegamesList() {
	// Row n is file number n: an empty row is a file that does not exist
	for (int i = 0; i < 10; i++) {
		_savegames[i].description.clear();
		_savegames[i].filename.clear();
	}
	const SaveStateList saves = _vm->getMetaEngine()->listSaves(_vm->getTargetName().c_str());
	for (const SaveStateDescriptor &save : saves) {
		const int slot = save.getSaveSlot();
		if (slot < 10) {
			_savegames[slot].description = save.getDescription();
			_savegames[slot].filename = CometEngine::getSavegameFilename(_vm->getTargetName(), slot);
		}
	}
}

int GuiSaveLoadMenu::handleEditSavegameDescription(int savegameIndex, Common::KeyCode firstKey) {
	int editSavegameDescriptionStatus = 0;
	Common::String description;
	Common::KeyCode key = firstKey;

	while (editSavegameDescriptionStatus == 0 && !_vm->shouldQuit()) {
		const int width = _vm->_screen->getTextWidth((const byte*)description.c_str());
		bool edited = true;

		if (key == Common::KEYCODE_RETURN || _vm->_input->leftButton()) {
			editSavegameDescriptionStatus = 1;
		} else if (key == Common::KEYCODE_ESCAPE || _vm->_input->rightButton()) {
			editSavegameDescriptionStatus = 2;
		} else if (key == Common::KEYCODE_BACKSPACE) {
			description.deleteLastChar();
		} else if (key == Common::KEYCODE_SPACE) {
			if (width < 130 && description.size() < 29)
				description += ' ';
		} else if (key >= Common::KEYCODE_a && key <= Common::KEYCODE_z) {
			if (description.size() < 29 && width < 128)
				description += (char)('A' + key - Common::KEYCODE_a);
		} else if (key >= Common::KEYCODE_0 && key <= Common::KEYCODE_9) {
			if (description.size() < 29 && width < 128)
				description += (char)('0' + key - Common::KEYCODE_0);
		} else {
			edited = false;
		}

		if (editSavegameDescriptionStatus != 0)
			break;

		_vm->_screen->fillRect(94, 63 + savegameIndex * 12, 231, 71 + savegameIndex * 12, _vm->getGameID() == GID_MUSEUM ? 76 : 19);
		drawSavegameDescription(description, savegameIndex);

		// Every edit waits until the key is released
		if (edited)
			_vm->_input->waitForKeys();

		_vm->syncUpdate();
		key = _vm->_input->getKeyCode();
	}

	if (editSavegameDescriptionStatus == 1)
		_savegames[savegameIndex].description = description;

	return editSavegameDescriptionStatus;
}

void GuiSaveLoadMenu::drawSavegameDescription(Common::String &description, int savegameIndex) {
	const int x = 95;
	const int y = 64;
	const int itemHeight = 12;
	int textX = (135 - _vm->_screen->getTextWidth((const byte*)description.c_str())) / 2;
	if (_vm->getGameID() == GID_MUSEUM) {
		// no drop shadow in the museum
		_vm->_screen->setFontColor(31);
	} else {
		_vm->_screen->setFontColor(120);
		_vm->_screen->drawText(x + textX + 1, y + savegameIndex * itemHeight + 1, (const byte*)description.c_str());
		_vm->_screen->setFontColor(119);
	}
	_vm->_screen->drawText(x + textX, y + savegameIndex * itemHeight, (const byte*)description.c_str());
}

} // End of namespace Comet
