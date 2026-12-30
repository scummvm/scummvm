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

#ifndef AWE_MENU_H
#define AWE_MENU_H

#include "common/array.h"
#include "common/hash-str.h"
#include "common/rect.h"
#include "common/ustr.h"
#include "graphics/font.h"
#include "graphics/managed_surface.h"

namespace Awe {

struct Engine;

/**
 * The menus of the 20th anniversary edition
 */
class Menu {
public:
	explicit Menu(Engine *engine);
	~Menu();

	// The pictures of the menus are missing if only the game data has been copied
	static bool isAvailable();

	/**
	 * Returns the checkpoint to start the game from, or -1 when quitting.
	 */
	int runMainMenu();

	/**
	 * Returns false if the player wants to go back to the main menu.
	 */
	bool runPauseMenu();

	// Makes a checkpoint available in the level selection
	void setReachedCheckpoint(int checkpoint);

private:
	enum {
		SCREEN_W = 1280,
		SCREEN_H = 800
	};

	enum Action {
		kActionNone,
		kActionQuit,
		kActionBack,
		kActionPrevious,
		kActionNext,
		kActionPlay,
		kActionSettings,
		kActionResume,
		kActionGraphics,
		kActionSound,
		kActionDifficulty,
		kActionReset,
		kActionYes,
		kActionNo
	};

	struct Item {
		Action action;
		Common::Rect rect;
		Common::String sprite;
		Common::U32String text;
	};

	Engine *_engine;
	const Graphics::Font *_font = nullptr;
	bool _ownsFont = false;
	Graphics::ManagedSurface _background;
	Graphics::ManagedSurface _page; // the current menu, without its items
	Graphics::ManagedSurface _screen;
	Graphics::ManagedSurface _output; // the screen, in the pixel format used by OpenGL
	Common::HashMap<Common::String, Graphics::ManagedSurface *> _sprites;
	Common::Array<Item> _items;
	int _selected = 0;
	Common::String _reachedCheckpoints; // one character per checkpoint, '1' if it has been reached
	int _checkpoint = 0;

	void loadFont();
	bool loadImage(const Common::String &name, Graphics::ManagedSurface &dst, int w = 0, int h = 0) const;
	Graphics::ManagedSurface *getSprite(const Common::String &name, int w, int h);
	Common::U32String getText(const char *name) const;
	void drawText(Graphics::ManagedSurface &dst, const Common::U32String &text, int x, int y, uint32 color);

	void setBackground(const char *name);
	// The positions are the ones of the center of the item
	void addItem(Action action, const char *sprite, const char *text, int x, int y, int w, int h);
	int getItemAt(float x, float y) const;
	void drawItems();
	void selectItem(int item);
	Action waitForAction(bool scrollSideways = false);

	int runLevelSelection();
	void runSettings();
	bool confirmReset();

	bool isReached(int checkpoint) const { return _reachedCheckpoints[checkpoint] == '1'; }
	int findCheckpoint(int start, int step) const;
	Common::U32String getCheckpointName(int checkpoint) const;
	void drawCheckpoint(int checkpoint);
	void resetProgress();
};

} // namespace Awe

#endif
