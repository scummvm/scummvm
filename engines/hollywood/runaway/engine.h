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

#ifndef HOLLYWOOD_RUNAWAY_ENGINE_H
#define HOLLYWOOD_RUNAWAY_ENGINE_H

#include "engines/engine.h"
#include "hollywood/runaway/menu.h"

namespace Common {
struct Event;
class Keymap;
}

namespace Hollywood {

class RunawayEngineBase : public Engine {
public:
	static Common::Array<Common::Keymap *> initKeymaps(const Common::String &id);
	void initializePath(const Common::FSNode &path) override;
	void syncSoundSettings() override;
	virtual bool copySaveThumbnail(Graphics::Surface &thumbnail) = 0;
	enum RunawayAction {
		kScrollLeft,
		kScrollRight,
		kScrollStart,
		kScrollEnd,
		kCancelAction,
		kSkip,
		kToggleInventory,
		kCycleAction,
		kPauseMenu,
		kToggleHotspots,
		kShowHints,
		kShowAlmanac,
		kPauseGame,

		// Mouse events are delivered directly, outside the custom keymap.
		kMouseMove,
		kLeftClick,
		kRightClick,
		kNoAction
	};

	static RunawayAction inputAction(const Common::Event &event);
	static bool isClick(RunawayAction action) { return action == kLeftClick || action == kRightClick; }
	static bool isSkipInput(RunawayAction action) { return isClick(action) || action == kSkip || action == kCancelAction; }

protected:
	RunawayEngineBase(OSystem *system, const char *keymapId, byte maxChapter) :
		Engine(system), _keymapId(keymapId), _maxChapter(maxChapter) {}
	int pauseMenu(RunawayMenu &menu, Graphics::ManagedSurface &screen, byte chapters = 0);
	virtual RunawayMenu::Settings readSettings() const;
	virtual void applySettings(const RunawayMenu::Settings &settings, bool restoreDefaults);
	void present(const Graphics::ManagedSurface &screen);
	virtual bool menuInventoryOpen() const = 0;
	virtual void toggleMenuInventory() = 0;
	byte unlockedChapter() const;
	void unlockChapter(byte chapter);
	virtual bool changeLanguage(Common::Language) { return false; }
	virtual bool playMenuPresentation(RunawayMenu::Command) { return false; }
	bool _loadedGame = false;

	RunawayAction handleGameEvent(const Common::Event &event);
	bool pollGameInput(RunawayAction &action);
	void resetScroll() { _scrollLeft = _scrollRight = false; }
	int viewportScrollDirection(Common::Point mouse) const;
	Common::Point _mouse;
	bool _scrollLeft = false, _scrollRight = false;

private:
	const char *_keymapId;
	const byte _maxChapter;
};

} // End of namespace Hollywood

#endif
