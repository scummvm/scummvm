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
#include "common/events.h"
#include "common/system.h"

#include "hollywood/monsters/hollywood.h"
#include "hollywood/debug.h"
#include "hollywood/monsters/game_strings.h"
#include "hollywood/monsters/gameplay/game_loop.h"
#include "hollywood/monsters/gameplay/game_state.h"
#include "hollywood/monsters/gameplay/options_menu.h"

namespace Hollywood {

const byte kGameplayDefaultStrip = 1;
const byte kGameplayFirstPanelStrip = 2;
const byte kGameplayLastStrip = 8;
const uint32 kGameplayLoopTickMillis = 10;
const uint32 kGameplayMaxFrameDeltaMillis = 250;
const uint32 kGameplayPanelHoverMillis = 75;
const int kGameplayPanelCursorStep = 10;
const uint16 kGameplayInventoryOpenY = 0x1df;
const uint16 kGameplayInventoryCloseY = 0x122;
const uint16 kGameplayVerbPanelStripWidth = 0x58;
const uint16 kGameplayVerbPanelStripHeight = 0x1b;
const uint16 kGameplayInventoryPanelStripTopY = 0x12b;
const uint16 kGameplayInventoryGridLeft = 0x32;
const uint16 kGameplayInventoryGridTop = 0x152;
const uint16 kGameplayInventoryTileSize = 0x40;
const uint16 kGameplayInventoryTileStride = 0x44;
const uint16 kGameplayInventoryNextVisualOverlapX = 0x36;
const uint16 kGameplayInventoryPageArrowLeft = 0x25a;
const uint16 kGameplayInventoryPageArrowRight = 0x277;
const uint16 kGameplayInventoryOptionsButtonLeft = 7;
const uint16 kGameplayInventoryOptionsButtonRight = 0x26;
const uint16 kGameplayInventoryOptionsButtonTop = 0x178;
const uint16 kGameplayInventoryOptionsButtonBottom = 0x1b0;
const uint16 kGameplayInventoryPreviousPageArrowTop = 0x178;
const uint16 kGameplayInventoryPreviousPageArrowBottom = 0x192;
const uint16 kGameplayInventoryNextPageArrowTop = 0x195;
const uint16 kGameplayInventoryNextPageArrowBottom = 0x1af;
const byte kGameplayUseStrip = 5;
const byte kGameplayGiveStrip = 8;
const uint16 kGameplayVerbPanelStripXOffsets[9] = {
	0xff, 0, 8, 97, 186, 276, 366, 456, 545
};

GameplayPanelState::GameplayPanelState() :
		verbPanelVisible(false),
		inventoryPanelVisible(false),
		currentStrip(kGameplayDefaultStrip),
		requestedStrip(0),
		resolvedItem(0),
		pressedInventoryArrow(kNoInventoryArrow) {
}

GameplayLoopDelegate::~GameplayLoopDelegate() {
}

uint16 GameplayLoopDelegate::viewportYOffset() const {
	return 0;
}

void GameplayLoopDelegate::prepareGameplayLoop() {
}

void GameplayLoopDelegate::invalidatePresentationPalette() {
}

void GameplayLoopDelegate::prepareOptionsMenuPalette(Common::Array<byte> &palette) const {
	palette.clear();
}

Common::Path GameplayLoopDelegate::optionsMenuSoundBank0ArchiveName() const {
	return Common::Path();
}

bool GameplayLoopDelegate::optionsMenuSpeechPreviewSampleId(uint16 &sampleId) const {
	sampleId = 0;
	return false;
}

void GameplayLoopDelegate::suspendAudioForOptionsMenu() {
}

void GameplayLoopDelegate::refreshTranslatedText() {
}

bool GameplayLoopDelegate::shouldExitGameplayLoop() const {
	return false;
}

bool GameplayLoopDelegate::isInventoryPanelAvailable() const {
	return true;
}

Common::String GameplayLoopDelegate::inventoryItemName(byte owner, byte itemId) const {
	(void)owner;
	(void)itemId;
	return Common::String();
}

void GameplayLoopDelegate::handleLeftClick(const GameplayLoopCursorState &state) {
	(void)state;
}

void GameplayLoopDelegate::handleInventoryItemClick(const GameplayLoopCursorState &state) {
	(void)state;
}

void GameplayLoopDelegate::handleRightClick(const GameplayLoopCursorState &state) {
	(void)state;
}

GameplayLoop::GameplayLoop(HollywoodEngine *vm, GameplayLoopDelegate *delegate) :
		_vm(vm),
		_delegate(delegate),
		_hoverCaption(vm ? vm->gameStrings() : getGameStrings(Common::UNK_LANG)),
		_currentStrip(kGameplayDefaultStrip),
		_leftButtonDown(false),
		_rightButtonDown(false),
		_keyboardStripMode(false),
		_restoreDefaultStripOnInventoryClose(false),
		_relationMode(0),
		_primaryInventoryItem(0),
		_panelHoverTimer(0),
		_panelCursorX(0),
		_lastMouseX(0) {
}

bool GameplayLoop::run() {
	if (!_vm || !_delegate)
		return false;

	_delegate->prepareGameplayLoop();
	_currentStrip = kGameplayDefaultStrip;
	_leftButtonDown = false;
	_rightButtonDown = false;
	_keyboardStripMode = false;
	_restoreDefaultStripOnInventoryClose = false;
	_relationMode = 0;
	_primaryInventoryItem = 0;
	_panelState = GameplayPanelState();
	_panelHoverTimer = 0;
	_hoverCaption.reset();
	_hoverCaption.setCurrentStrip(_currentStrip);

	_vm->cursor()->enterInteractiveMode();
	_vm->cursor()->updatePosition(g_system->getEventManager()->getMousePos());
	syncHoverCaptionRelationContext();
	refreshHoverCaption();
	syncPanelState();

	_delegate->drawGameplayFrame();
	_delegate->presentGameplayFrame(_hoverCaption, _panelState);

	uint32 lastMillis = g_system->getMillis();
	while (!Engine::shouldQuit() && !_delegate->shouldExitGameplayLoop()) {
		if (pollEvents() || _delegate->shouldExitGameplayLoop())
			break;

		g_system->delayMillis(kGameplayLoopTickMillis);

		const uint32 now = g_system->getMillis();
		uint32 delta = now - lastMillis;
		lastMillis = now;
		if (delta > kGameplayMaxFrameDeltaMillis)
			delta = kGameplayMaxFrameDeltaMillis;

		const uint16 previousViewportX = _delegate->viewportXOffset();
		const uint16 previousViewportY = _delegate->viewportYOffset();
		_delegate->advanceGameplayLoop(delta);
		if (Engine::shouldQuit() || _delegate->shouldExitGameplayLoop())
			break;
		const bool viewportChanged =
			previousViewportX != _delegate->viewportXOffset() ||
			previousViewportY != _delegate->viewportYOffset();
		_vm->cursor()->advance(delta);
		syncHoverCaptionRelationContext();
		_hoverCaption.setCurrentStrip(_currentStrip);
		if (_panelState.visible())
			updatePanelHover(delta);
		else if (viewportChanged)
			refreshHoverCaption();
		else
			_hoverCaption.advance(delta, _delegate->hotspots(), _delegate->savedFramebuffer(),
				_vm->cursor()->surfaceX(), _vm->cursor()->surfaceY(),
				_delegate->viewportXOffset(), _delegate->viewportYOffset());
		syncPanelState();

		// Scene hooks do not expose complete visual invalidation, so rebuild the
		// composite here and let the presenter discard an unchanged final frame.
		_delegate->drawGameplayFrame();
		_delegate->presentGameplayFrame(_hoverCaption, _panelState);
	}

	closeVerbPanel();
	_vm->drawSceneHotspots();
	_vm->cursor()->leaveInteractiveMode();
	return true;
}

void GameplayLoop::setCurrentStrip(byte stripIndex) {
	_currentStrip = stripIndex;
	_hoverCaption.setCurrentStrip(_currentStrip);
	refreshHoverCaption();
}

bool GameplayLoop::pollEvents() {
	bool restoreMouse = false;
	Common::Event event;
	while (g_system->getEventManager()->pollEvent(event)) {
		switch (event.type) {
		case Common::EVENT_QUIT:
		case Common::EVENT_RETURN_TO_LAUNCHER:
			Engine::quitGame();
			return true;
		case Common::EVENT_MAINMENU:
			{
				closeVerbPanel();
				_vm->drawSceneHotspots();
				const bool previousCanSave = _vm->canSave();
				_vm->setCanSave(true);
				_vm->openMainMenuDialog();
				_vm->setCanSave(previousCanSave);
			}
			if (_vm->isSceneRestartRequested())
				return true;
			_delegate->invalidatePresentationPalette();
			_vm->cursor()->updatePosition(g_system->getEventManager()->getMousePos());
			updatePanelFromMousePosition();
			break;
		case Common::EVENT_MOUSEMOVE:
			if (_rightButtonDown) {
				// Some backends only provide absolute mouse coordinates.
				const int dx = event.relMouse == Common::Point() ? event.mouse.x - _lastMouseX : event.relMouse.x;
				_lastMouseX = event.mouse.x;
				_panelCursorX = CLIP(_panelCursorX + dx, kGameplayFirstPanelStrip * kGameplayPanelCursorStep,
					(kGameplayLastStrip + 1) * kGameplayPanelCursorStep - 1);
			} else if (!restoreMouse) {
				_vm->cursor()->updatePosition(event.mouse);
				updatePanelFromMousePosition();
			}
			break;
		case Common::EVENT_KEYDOWN:
			handleKeyDown(event.kbd);
			break;
		case Common::EVENT_KEYUP:
			handleKeyUp(event.kbd);
			break;
		case Common::EVENT_LBUTTONDOWN:
			if (!_leftButtonDown) {
				_leftButtonDown = true;
				handleLeftClick();
			}
			break;
		case Common::EVENT_LBUTTONUP:
			_leftButtonDown = false;
			break;
		case Common::EVENT_RBUTTONDOWN:
			if (!_rightButtonDown) {
				_rightButtonDown = true;
				if (!restoreMouse)
					_vm->cursor()->updatePosition(event.mouse);
				if (!_keyboardStripMode)
					openVerbPanel();
				centerPanelCursor();
				_lastMouseX = event.mouse.x;
				_vm->cursor()->leaveInteractiveMode();
				g_system->lockMouse(true);
			}
			break;
		case Common::EVENT_RBUTTONUP:
			if (_rightButtonDown) {
				releasePanelMouse();
				restoreMouse = true;
				if (!_keyboardStripMode)
					closeVerbPanel();
			}
			break;
		default:
			break;
		}

		if (_vm->isSceneRestartRequested())
			return true;
	}

	// Warping purges pending mouse events, including a follow-up left click.
	if (restoreMouse && !_rightButtonDown)
		g_system->warpMouse(_vm->cursor()->surfaceX(), _vm->cursor()->surfaceY());
	return false;
}

void GameplayLoop::handleKeyDown(const Common::KeyState &keyState) {
	switch (keyState.keycode) {
	case Common::KEYCODE_LSHIFT:
	case Common::KEYCODE_RSHIFT:
		enterKeyboardStripMode();
		break;
	case Common::KEYCODE_LEFT:
		if (_keyboardStripMode || (keyState.flags & Common::KBD_SHIFT)) {
			enterKeyboardStripMode();
			selectPreviousKeyboardStrip();
		}
		break;
	case Common::KEYCODE_RIGHT:
		if (_keyboardStripMode || (keyState.flags & Common::KBD_SHIFT)) {
			enterKeyboardStripMode();
			selectNextKeyboardStrip();
		}
		break;
	case Common::KEYCODE_ESCAPE:
		openOptionsMenu();
		break;
	default:
		break;
	}
}

void GameplayLoop::handleKeyUp(const Common::KeyState &keyState) {
	switch (keyState.keycode) {
	case Common::KEYCODE_LSHIFT:
	case Common::KEYCODE_RSHIFT:
		leaveKeyboardStripMode();
		break;
	default:
		break;
	}
}

void GameplayLoop::handleLeftClick() {
	_vm->drawSceneHotspots();
	if (_panelState.inventoryPanelVisible) {
		const uint16 cursorX = _vm->cursor()->surfaceX();
		const uint16 cursorY = _vm->cursor()->surfaceY();
		if (isInventoryPanelOptionsButton(cursorX, cursorY)) {
			openOptionsMenu();
			return;
		}

		const byte stripIndex = inventoryPanelStripAt(cursorX, cursorY);
		if (stripIndex != 0) {
			_restoreDefaultStripOnInventoryClose = false;
			selectPanelStrip(stripIndex);
			updateInventoryPanelCaption();
			syncPanelState();
			return;
		}
		if (isInventoryPanelPreviousPageArrow(cursorX, cursorY)) {
			if (scrollInventoryPanelPreviousPage())
				updateInventoryPanelCaption();
			syncPanelState();
			return;
		}
		if (isInventoryPanelNextPageArrow(cursorX, cursorY)) {
			if (scrollInventoryPanelNextPage())
				updateInventoryPanelCaption();
			syncPanelState();
			return;
		}

		const byte itemId = inventoryItemAtPanelPosition(cursorX, cursorY);
		const uint inventorySlot = inventoryPanelSlotAtPosition(cursorX, cursorY);
		if (itemId == 0) {
			debugC(2, kDebugScene,
				"Inventory click ignored: no item at cursor (%u,%u), slot=%u, strip=%u, relationMode=%u, primary=0x%02x",
				cursorX, cursorY, inventorySlot, _currentStrip, _relationMode, _primaryInventoryItem);
			return;
		}

		const byte owner = currentInventoryOwner();
		const Common::String clickedItemName = _delegate->inventoryItemName(owner, itemId);
		updateInventoryPanelCaption();
		if (_relationMode != 0 && _primaryInventoryItem != 0) {
			const uint16 actionHandlerId =
				dialogueInventoryRelationHandler(_primaryInventoryItem, itemId, _relationMode);
			if (actionHandlerId != 0) {
				debugC(2, kDebugScene,
					"Inventory relation accepted: mode=%u primary=0x%02x secondary=0x%02x '%s' slot=%u handler=%u",
					_relationMode, _primaryInventoryItem, itemId, clickedItemName.c_str(),
					inventorySlot, actionHandlerId);
				GameplayLoopCursorState state = makeInventoryItemState(owner, itemId, actionHandlerId);
				closeInventoryPanel();
				_delegate->handleInventoryItemClick(state);
				clearButtonLatches();
				_relationMode = 0;
				_primaryInventoryItem = 0;
				_currentStrip = kGameplayDefaultStrip;
				_hoverCaption.setCurrentStrip(_currentStrip);
				refreshHoverCaption();
				syncPanelState();
			} else {
				debugC(1, kDebugScene,
					"Inventory relation rejected: no handler for mode=%u primary=0x%02x secondary=0x%02x '%s' slot=%u",
					_relationMode, _primaryInventoryItem, itemId, clickedItemName.c_str(),
					inventorySlot);
				updateInventoryPanelCaption();
				syncPanelState();
			}
			return;
		}

		const uint16 actionHandlerId = fixedInventoryActionHandler(owner, itemId, _currentStrip);
		debugC(2, kDebugScene,
			"Inventory item click: owner=%u item=0x%02x '%s' slot=%u cursor=(%u,%u) strip=%u handler=%u",
			owner, itemId, clickedItemName.c_str(), inventorySlot, cursorX, cursorY,
			_currentStrip, actionHandlerId);
		if ((_currentStrip == kGameplayUseStrip || _currentStrip == kGameplayGiveStrip) &&
				actionHandlerId == 1) {
			_relationMode = _currentStrip == kGameplayUseStrip ? 1 : 2;
			_primaryInventoryItem = itemId;
			updateInventoryPanelCaption();
			debugC(2, kDebugScene, "Inventory relation started: mode=%u primary=0x%02x caption='%s'",
				_relationMode, _primaryInventoryItem, _panelState.captionText.c_str());
			refreshHoverCaption();
			syncPanelState();
			return;
		}

		if (actionHandlerId != 0) {
			GameplayLoopCursorState state = makeInventoryItemState(owner, itemId, actionHandlerId);
			closeInventoryPanel();
			_delegate->handleInventoryItemClick(state);
			clearButtonLatches();
			_relationMode = 0;
			_primaryInventoryItem = 0;
			_currentStrip = kGameplayDefaultStrip;
			_hoverCaption.setCurrentStrip(_currentStrip);
			refreshHoverCaption();
			syncPanelState();
		} else {
			debugC(1, kDebugScene,
				"Inventory item click rejected: no fixed handler for owner=%u item=0x%02x '%s' slot=%u strip=%u",
				owner, itemId, clickedItemName.c_str(), inventorySlot, _currentStrip);
			updateInventoryPanelCaption();
			syncPanelState();
		}
		return;
	}

	if (_panelState.verbPanelVisible)
		return;

	refreshHoverCaption();
	_delegate->handleLeftClick(makeCursorState());
	clearButtonLatches();
	_relationMode = 0;
	_primaryInventoryItem = 0;
	_currentStrip = kGameplayDefaultStrip;
	_hoverCaption.setCurrentStrip(_currentStrip);
	refreshHoverCaption();
}

void GameplayLoop::handleRightClick() {
	const byte requestedStrip = _hoverCaption.requestedStrip();
	if (requestedStrip >= kGameplayFirstPanelStrip && requestedStrip <= kGameplayLastStrip &&
			requestedStrip != _currentStrip) {
		_currentStrip = requestedStrip;
		_hoverCaption.setCurrentStrip(_currentStrip);
	} else {
		selectNextStrip();
	}
	_delegate->handleRightClick(makeCursorState());
	refreshHoverCaption();
}

void GameplayLoop::enterKeyboardStripMode() {
	if (_keyboardStripMode)
		return;

	_keyboardStripMode = true;
	if (_panelState.verbPanelVisible)
		return;

	openVerbPanel();
	selectPanelStrip(kGameplayUseStrip);
}

void GameplayLoop::leaveKeyboardStripMode() {
	_keyboardStripMode = false;
	if (!_rightButtonDown)
		closeVerbPanel();
	else
		centerPanelCursor();
}

void GameplayLoop::centerPanelCursor() {
	// The original centers a hidden cursor in a ten-pixel column per verb.
	_panelCursorX = _currentStrip * kGameplayPanelCursorStep + kGameplayPanelCursorStep / 2;
}

void GameplayLoop::releasePanelMouse() {
	_rightButtonDown = false;
	g_system->lockMouse(false);
	_vm->cursor()->enterInteractiveMode();
}

void GameplayLoop::selectPreviousKeyboardStrip() {
	selectPanelStrip(_currentStrip > kGameplayFirstPanelStrip ? (byte)(_currentStrip - 1) : _currentStrip);
}

void GameplayLoop::selectNextKeyboardStrip() {
	if (_currentStrip < kGameplayLastStrip)
		selectPanelStrip((byte)(_currentStrip + 1));
}

void GameplayLoop::selectNextStrip() {
	if (_currentStrip < kGameplayFirstPanelStrip || _currentStrip >= kGameplayLastStrip)
		_currentStrip = kGameplayFirstPanelStrip;
	else
		++_currentStrip;

	_hoverCaption.setCurrentStrip(_currentStrip);
}

void GameplayLoop::openVerbPanel() {
	closeInventoryPanel();
	refreshHoverCaption();

	byte requestedStrip = _hoverCaption.requestedStrip();
	if (requestedStrip < kGameplayFirstPanelStrip) {
		if (_currentStrip == kGameplayDefaultStrip)
			requestedStrip = kGameplayUseStrip;
		else
			requestedStrip = 0;
	}
	if (requestedStrip >= kGameplayFirstPanelStrip)
		_currentStrip = requestedStrip;
	if (_currentStrip > kGameplayLastStrip)
		_currentStrip = kGameplayLastStrip;

	_panelState.verbPanelVisible = true;
	_panelState.inventoryPanelVisible = false;
	_panelState.requestedStrip = requestedStrip;
	_panelState.resolvedItem = _hoverCaption.resolvedItem();
	_panelState.itemName = _delegate->hotspots().itemName(_panelState.resolvedItem);
	_panelHoverTimer = 0;
	_hoverCaption.setCurrentStrip(_currentStrip);
	updatePanelCaption();
}

void GameplayLoop::closeVerbPanel() {
	if (!_panelState.verbPanelVisible)
		return;

	if (_rightButtonDown) {
		releasePanelMouse();
		g_system->warpMouse(_vm->cursor()->surfaceX(), _vm->cursor()->surfaceY());
	}
	_keyboardStripMode = false;
	_panelState.verbPanelVisible = false;
	_panelState.captionText.clear();
	_panelState.itemName.clear();
	_panelState.resolvedItem = 0;
	refreshHoverCaption();
}

void GameplayLoop::openInventoryPanel() {
	if (!_delegate->isInventoryPanelAvailable() ||
			_panelState.inventoryPanelVisible || _panelState.verbPanelVisible)
		return;

	_restoreDefaultStripOnInventoryClose = _currentStrip == kGameplayDefaultStrip;
	if (_restoreDefaultStripOnInventoryClose) {
		_currentStrip = kGameplayUseStrip;
		_hoverCaption.setCurrentStrip(_currentStrip);
	}
	_panelState.inventoryPanelVisible = true;
	_panelState.captionText = _vm->gameStrings().inventoryCaption;
	_panelState.resolvedItem = 0;
	_panelState.itemName.clear();
	updateInventoryPanelCaption();
}

void GameplayLoop::closeInventoryPanel() {
	if (!_panelState.inventoryPanelVisible)
		return;

	_panelState.inventoryPanelVisible = false;
	_panelState.captionText.clear();
	if (_restoreDefaultStripOnInventoryClose &&
			_currentStrip == kGameplayUseStrip && _relationMode == 0) {
		_currentStrip = kGameplayDefaultStrip;
		_hoverCaption.setCurrentStrip(_currentStrip);
	}
	_restoreDefaultStripOnInventoryClose = false;
	refreshHoverCaption();
}

void GameplayLoop::openOptionsMenu() {
	closeVerbPanel();
	_vm->drawSceneHotspots();
	const Common::String previousLanguage = _vm->textTranslation()->language();
	const bool restoreInventoryPanel = _panelState.inventoryPanelVisible;

	_vm->captureLastGameplayThumbnail();
	_vm->cursor()->leaveInteractiveMode();
	_delegate->suspendAudioForOptionsMenu();

	Common::Array<byte> palette;
	_delegate->prepareOptionsMenuPalette(palette);
	GameplayOptionsMenu menu(_vm);
	uint16 speechPreviewSampleId = 0;
	const bool hasSpeechPreviewSample =
		_delegate->optionsMenuSpeechPreviewSampleId(speechPreviewSampleId);
	menu.setAudioContext(_delegate->optionsMenuSoundBank0ArchiveName(),
		hasSpeechPreviewSample, speechPreviewSampleId);
	{
		const bool previousCanSave = _vm->canSave();
		_vm->setCanSave(true);
		menu.run(palette);
		_vm->setCanSave(previousCanSave);
	}
	if (Engine::shouldQuit())
		return;
	if (_vm->isSceneRestartRequested())
		return;
	if (previousLanguage != _vm->textTranslation()->language())
		_delegate->refreshTranslatedText();
	_delegate->invalidatePresentationPalette();

	_leftButtonDown = false;
	_rightButtonDown = false;
	_keyboardStripMode = false;
	_vm->cursor()->enterInteractiveMode();
	_vm->cursor()->updatePosition(g_system->getEventManager()->getMousePos());

	if (restoreInventoryPanel) {
		_panelState.inventoryPanelVisible = true;
		_panelState.verbPanelVisible = false;
		updateInventoryPanelCaption();
	} else {
		_panelState.verbPanelVisible = false;
		_panelState.inventoryPanelVisible = false;
		_panelState.captionText.clear();
		_panelState.itemName.clear();
	}

	refreshHoverCaption();
	syncPanelState();
	_delegate->drawGameplayFrame();
	_delegate->presentGameplayFrame(_hoverCaption, _panelState);
}

void GameplayLoop::updatePanelHover(uint32 deltaMillis) {
	if (!_panelState.verbPanelVisible || _keyboardStripMode)
		return;

	_panelHoverTimer += deltaMillis;
	const int targetStrip = _panelCursorX / kGameplayPanelCursorStep;
	while (_panelHoverTimer >= kGameplayPanelHoverMillis) {
		_panelHoverTimer -= kGameplayPanelHoverMillis;
		if (_currentStrip < targetStrip)
			selectPanelStrip(_currentStrip + 1);
		else if (_currentStrip > targetStrip)
			selectPanelStrip(_currentStrip - 1);
	}
}

void GameplayLoop::updatePanelFromMousePosition() {
	if (_panelState.verbPanelVisible)
		return;

	const uint16 cursorY = _vm->cursor()->surfaceY();
	if (_panelState.inventoryPanelVisible) {
		if (cursorY <= kGameplayInventoryCloseY) {
			closeInventoryPanel();
		} else {
			updateInventoryPanelCaption();
		}
		return;
	}

	if (cursorY >= kGameplayInventoryOpenY)
		openInventoryPanel();
}

void GameplayLoop::selectPanelStrip(byte stripIndex) {
	if (stripIndex < kGameplayFirstPanelStrip || stripIndex > kGameplayLastStrip)
		return;

	const bool relationModeWasActive = _relationMode != 0 || _primaryInventoryItem != 0;
	_relationMode = 0;
	_primaryInventoryItem = 0;
	if (relationModeWasActive)
		syncHoverCaptionRelationContext();

	if (_currentStrip == stripIndex) {
		if (relationModeWasActive) {
			if (_panelState.inventoryPanelVisible)
				updateInventoryPanelCaption();
			else
				updatePanelCaption();
		}
		return;
	}

	_currentStrip = stripIndex;
	_hoverCaption.setCurrentStrip(_currentStrip);
	if (_panelState.inventoryPanelVisible)
		updateInventoryPanelCaption();
	else
		updatePanelCaption();
}

byte GameplayLoop::inventoryPanelStripAt(uint16 cursorX, uint16 cursorY) const {
	if (cursorY < kGameplayInventoryPanelStripTopY ||
			cursorY >= kGameplayInventoryPanelStripTopY + kGameplayVerbPanelStripHeight)
		return 0;

	for (byte stripIndex = kGameplayFirstPanelStrip; stripIndex <= kGameplayLastStrip; ++stripIndex) {
		const uint16 stripX = kGameplayVerbPanelStripXOffsets[stripIndex];
		if (cursorX >= stripX && cursorX < stripX + kGameplayVerbPanelStripWidth)
			return stripIndex;
	}

	return 0;
}

uint GameplayLoop::inventoryPanelSlotAtPosition(uint16 cursorX, uint16 cursorY) const {
	if (cursorX < kGameplayInventoryGridLeft || cursorY < kGameplayInventoryGridTop)
		return 0;

	const uint16 gridX = cursorX - kGameplayInventoryGridLeft;
	const uint16 gridY = cursorY - kGameplayInventoryGridTop;
	const byte column = gridX / kGameplayInventoryTileStride;
	const byte row = gridY / kGameplayInventoryTileStride;
	if (column >= 8 || row >= 2 ||
			gridX % kGameplayInventoryTileStride >= kGameplayInventoryTileSize ||
			gridY % kGameplayInventoryTileStride >= kGameplayInventoryTileSize)
		return 0;

	const GameplayState &gameState = _vm->gameState();
	const byte owner = gameState.currentInventoryOwnerIndex;
	if (owner >= GameplayState::kInventoryOwnerCount)
		return 0;

	byte firstVisibleSlot = gameState.inventoryFirstVisibleSlotByOwner[owner];
	if (firstVisibleSlot == 0)
		firstVisibleSlot = GameplayState::kInventoryFirstSlot;

	const uint slot = firstVisibleSlot + row * 8 + column;
	if (column < 7 && gridX % kGameplayInventoryTileStride >= kGameplayInventoryNextVisualOverlapX) {
		const uint nextSlot = slot + 1;
		if (nextSlot < GameplayState::kInventoryOwnerSlotStride &&
				nextSlot <= gameState.inventoryItemCountByOwner[owner] &&
				gameState.inventorySlotItemIdByOwner[owner][nextSlot] != 0)
			return nextSlot;
	}

	return slot;
}

byte GameplayLoop::inventoryItemAtPanelPosition(uint16 cursorX, uint16 cursorY) const {
	const uint slot = inventoryPanelSlotAtPosition(cursorX, cursorY);
	if (slot == 0)
		return 0;

	const GameplayState &gameState = _vm->gameState();
	const byte owner = gameState.currentInventoryOwnerIndex;
	if (owner >= GameplayState::kInventoryOwnerCount)
		return 0;

	if (slot >= GameplayState::kInventoryOwnerSlotStride ||
			slot > gameState.inventoryItemCountByOwner[owner])
		return 0;

	return gameState.inventorySlotItemIdByOwner[owner][slot];
}

byte GameplayLoop::currentInventoryOwner() const {
	const GameplayState &gameState = _vm->gameState();
	if (gameState.currentInventoryOwnerIndex >= GameplayState::kInventoryOwnerCount)
		return 0;

	return gameState.currentInventoryOwnerIndex;
}

uint16 GameplayLoop::fixedInventoryActionHandler(byte owner, byte itemId, byte stripIndex) const {
	const GameplayState &gameState = _vm->gameState();
	// Let every item reach the restored chick refusal through Give relation mode.
	if (_vm->restoredContentEnabled() && owner == 0 && itemId != 0 &&
			gameState.mainFlowStateId == 8020 && stripIndex == kGameplayGiveStrip)
		return 1;

	// Restore the fueled lamp's standalone Use callback; unfueled Use must still select oil.
	if (_vm->restoredContentEnabled() && owner == 0 && itemId == 0x3c &&
			stripIndex == kGameplayUseStrip && gameState.ronLampFueled)
		return 222;

	return gameState.fixedInventoryVerbHandler(owner, itemId, stripIndex);
}

uint16 GameplayLoop::dialogueInventoryRelationHandler(byte primaryItemId, byte secondaryItemId, byte relationMode) const {
	const GameplayState &gameState = _vm->gameState();
	const uint16 handlerId = gameState.dialogueInventoryRelationHandler(
		primaryItemId, secondaryItemId, relationMode);
	if (handlerId != 0)
		return handlerId;

	// Restore the dormant saw refusal for the omitted saw-with-wood relation.
	if (_vm->restoredContentEnabled() && currentInventoryOwner() == 0 &&
			relationMode == 1 && primaryItemId == 0x13 && secondaryItemId == 0x47)
		return 31;

	return 0;
}

bool GameplayLoop::scrollInventoryPanelPreviousPage() {
	GameplayState &gameState = _vm->gameState();
	const byte owner = currentInventoryOwner();
	byte &firstVisibleSlot = gameState.inventoryFirstVisibleSlotByOwner[owner];
	if (firstVisibleSlot <= GameplayState::kInventoryFirstSlot)
		return false;

	showPressedInventoryArrow(GameplayPanelState::kPreviousInventoryArrow);
	firstVisibleSlot = firstVisibleSlot > 8 ? (byte)(firstVisibleSlot - 8) : (byte)GameplayState::kInventoryFirstSlot;
	gameState.inventoryPanelDirty = true;
	return true;
}

bool GameplayLoop::scrollInventoryPanelNextPage() {
	GameplayState &gameState = _vm->gameState();
	const byte owner = currentInventoryOwner();
	byte &firstVisibleSlot = gameState.inventoryFirstVisibleSlotByOwner[owner];
	const byte itemCount = gameState.inventoryItemCountByOwner[owner];
	if (firstVisibleSlot == 0)
		firstVisibleSlot = GameplayState::kInventoryFirstSlot;
	if (firstVisibleSlot + GameplayState::kInventoryVisibleSlotCount - 1 >= itemCount)
		return false;

	showPressedInventoryArrow(GameplayPanelState::kNextInventoryArrow);
	firstVisibleSlot = (byte)(firstVisibleSlot + 8);
	gameState.inventoryPanelDirty = true;
	return true;
}

void GameplayLoop::showPressedInventoryArrow(GameplayPanelState::InventoryArrow arrow) {
	_panelState.pressedInventoryArrow = arrow;
	_delegate->drawGameplayFrame();
	_delegate->presentGameplayFrame(_hoverCaption, _panelState);
	_panelState.pressedInventoryArrow = GameplayPanelState::kNoInventoryArrow;
}

bool GameplayLoop::isInventoryPanelOptionsButton(uint16 cursorX, uint16 cursorY) const {
	return cursorX > kGameplayInventoryOptionsButtonLeft &&
		cursorX < kGameplayInventoryOptionsButtonRight &&
		cursorY >= kGameplayInventoryOptionsButtonTop &&
		cursorY < kGameplayInventoryOptionsButtonBottom;
}

bool GameplayLoop::isInventoryPanelPreviousPageArrow(uint16 cursorX, uint16 cursorY) const {
	return cursorX >= kGameplayInventoryPageArrowLeft &&
		cursorX <= kGameplayInventoryPageArrowRight &&
		cursorY >= kGameplayInventoryPreviousPageArrowTop &&
		cursorY <= kGameplayInventoryPreviousPageArrowBottom;
}

bool GameplayLoop::isInventoryPanelNextPageArrow(uint16 cursorX, uint16 cursorY) const {
	return cursorX >= kGameplayInventoryPageArrowLeft &&
		cursorX <= kGameplayInventoryPageArrowRight &&
		cursorY >= kGameplayInventoryNextPageArrowTop &&
		cursorY <= kGameplayInventoryNextPageArrowBottom;
}

void GameplayLoop::updatePanelCaption() {
	_panelState.currentStrip = _currentStrip;
	_panelState.captionText = inventoryActionCaption(_vm->gameStrings(), _currentStrip);
	if (_panelState.resolvedItem != 0 &&
			_delegate->hotspots().hasVerbAction(_panelState.resolvedItem, _currentStrip))
		_panelState.captionText += _panelState.itemName;
}

void GameplayLoop::updateInventoryPanelCaption() {
	const byte owner = currentInventoryOwner();
	const byte itemId = inventoryItemAtPanelPosition(_vm->cursor()->surfaceX(), _vm->cursor()->surfaceY());

	_panelState.currentStrip = _currentStrip;
	_panelState.resolvedItem = itemId;
	_panelState.itemName = itemId == 0 ? Common::String() : _delegate->inventoryItemName(owner, itemId);
	if (_relationMode != 0 && _primaryInventoryItem != 0) {
		_panelState.captionText = inventoryActionCaption(_vm->gameStrings(),
			_relationMode == 2 ? kGameplayGiveStrip : kGameplayUseStrip);
		_panelState.captionText += _delegate->inventoryItemName(owner, _primaryInventoryItem);
		const HollywoodGameStrings &strings = _vm->gameStrings();
		_panelState.captionText += _relationMode == 2 ? strings.relationTo : strings.relationWith;
		if (itemId != 0 &&
				dialogueInventoryRelationHandler(_primaryInventoryItem, itemId, _relationMode) != 0)
			_panelState.captionText += _panelState.itemName;
		return;
	}

	const uint16 actionHandlerId = fixedInventoryActionHandler(owner, itemId, _currentStrip);
	_panelState.captionText = inventoryActionCaption(_vm->gameStrings(), _currentStrip);
	if (itemId != 0 && actionHandlerId != 0)
		_panelState.captionText += _panelState.itemName;
}

void GameplayLoop::syncPanelState() {
	_panelState.currentStrip = _currentStrip;
	_panelState.requestedStrip = _hoverCaption.requestedStrip();
	if (!_panelState.verbPanelVisible && !_panelState.inventoryPanelVisible)
		_panelState.resolvedItem = _hoverCaption.resolvedItem();
}

GameplayLoopCursorState GameplayLoop::makeCursorState() const {
	GameplayLoopCursorState state;
	state.cursorX = _vm->cursor()->surfaceX();
	state.cursorY = _vm->cursor()->surfaceY();
	state.sceneX = state.cursorX + _delegate->viewportXOffset();
	state.sceneY = state.cursorY + _delegate->viewportYOffset();
	state.currentStrip = _currentStrip;
	state.requestedStrip = _hoverCaption.requestedStrip();
	state.resolvedItem = _hoverCaption.resolvedItem();
	state.inventoryOwner = 0;
	state.inventoryActionHandlerId = 0;
	state.relationMode = _relationMode;
	state.primaryInventoryItem = _primaryInventoryItem;
	state.relationModeActive = _relationMode != 0 && _primaryInventoryItem != 0;
	state.inventoryItemSelected = false;
	state.captionText = _hoverCaption.text();
	return state;
}

GameplayLoopCursorState GameplayLoop::makeInventoryItemState(byte owner, byte itemId, uint16 actionHandlerId) const {
	GameplayLoopCursorState state = makeCursorState();
	state.resolvedItem = itemId;
	state.inventoryOwner = owner;
	state.inventoryActionHandlerId = actionHandlerId;
	state.inventoryItemSelected = true;
	state.captionText = _panelState.captionText;
	return state;
}

void GameplayLoop::clearButtonLatches() {
	_leftButtonDown = false;
	_rightButtonDown = false;
}

void GameplayLoop::syncHoverCaptionRelationContext() {
	if (_relationMode == 0 || _primaryInventoryItem == 0) {
		_hoverCaption.setRelationContext(0, 0, Common::String());
		return;
	}

	_hoverCaption.setRelationContext(_relationMode, _primaryInventoryItem,
		_delegate->inventoryItemName(currentInventoryOwner(), _primaryInventoryItem));
}

void GameplayLoop::refreshHoverCaption() {
	syncHoverCaptionRelationContext();
	_hoverCaption.refreshNow(_delegate->hotspots(), _delegate->savedFramebuffer(),
		_vm->cursor()->surfaceX(), _vm->cursor()->surfaceY(),
		_delegate->viewportXOffset(), _delegate->viewportYOffset());
}

} // End of namespace Hollywood
