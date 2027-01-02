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

#include "backends/keymapper/action.h"
#include "backends/keymapper/keymap.h"
#include "backends/keymapper/standard-actions.h"
#include "common/events.h"
#include "common/translation.h"
#include "hollywood/runaway/engine.h"
#include "hollywood/runaway/graphics.h"

namespace Hollywood {

RunawayEngineBase::RunawayAction RunawayEngineBase::inputAction(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_MOUSEMOVE:
		return kMouseMove;
	case Common::EVENT_LBUTTONDOWN:
		return kLeftClick;
	case Common::EVENT_RBUTTONDOWN:
		return kRightClick;
	case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
		if (event.customType < kMouseMove)
			return (RunawayAction)event.customType;
		break;
	default:
		break;
	}
	return kNoAction;
}

RunawayEngineBase::RunawayAction RunawayEngineBase::handleGameEvent(const Common::Event &event) {
	const RunawayAction action = inputAction(event);
	if (action == kMouseMove || isClick(action))
		_mouse = event.mouse;
	if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START || event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_END) {
		const bool pressed = event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START;
		if (event.customType == kScrollLeft)
			_scrollLeft = pressed;
		else if (event.customType == kScrollRight)
			_scrollRight = pressed;
	}
	return action;
}

bool RunawayEngineBase::pollGameInput(RunawayAction &action) {
	Common::Event event;
	if (!_eventMan->pollEvent(event))
		return false;
	action = handleGameEvent(event);
	return true;
}

int RunawayEngineBase::viewportScrollDirection(Common::Point mouse) const {
	const int direction = (int)_scrollRight - (int)_scrollLeft;
	if (direction || mouse.y < kRunawayViewportTop || mouse.y >= kRunawayViewportTop + kRunawayViewportHeight)
		return direction;
	return mouse.x < 24 ? -1 : mouse.x >= kRunawayScreenWidth - 24 ? 1 : 0;
}

Common::Array<Common::Keymap *> RunawayEngineBase::initKeymaps(const Common::String &id) {
	using namespace Common;
	const bool tnbt = id == "tnbt", guide = tnbt || id == "runaway3";
	const char *title = tnbt ? "The Next BIG Thing" : id == "runaway3" ? "Runaway 3: A Twist of Fate" :
		id == "runaway2" ? "Runaway 2: The Dream of the Turtle" : "Runaway: A Road Adventure";
	Keymap *keymap = new Keymap(Keymap::kKeymapTypeGame, id.c_str(), title);
	keymap->setPartialMatchAllowed(false);

	Action *action = new Action(kStandardActionLeftClick, _("Perform action"));
	action->setLeftClickEvent();
	action->addDefaultInputMapping("MOUSE_LEFT");
	action->addDefaultInputMapping("JOY_A");
	keymap->addAction(action);

	action = new Action(kStandardActionRightClick, _("Next action / Cancel"));
	action->setRightClickEvent();
	action->addDefaultInputMapping("MOUSE_RIGHT");
	action->addDefaultInputMapping("JOY_B");
	keymap->addAction(action);

	if (tnbt) {
		action = new Action(kStandardActionPause, _("Pause"));
		action->setCustomEngineActionEvent(kPauseGame);
		action->addDefaultInputMapping("SPACE");
		keymap->addAction(action);
	} else {
		action = new Action("SCROLL_LEFT", _("Scroll left"));
		action->setCustomEngineActionEvent(kScrollLeft);
		action->addDefaultInputMapping("LEFT");
		keymap->addAction(action);

		action = new Action("SCROLL_RIGHT", _("Scroll right"));
		action->setCustomEngineActionEvent(kScrollRight);
		action->addDefaultInputMapping("RIGHT");
		keymap->addAction(action);

		action = new Action("SCROLL_START", _("Scroll to the left edge"));
		action->setCustomEngineActionEvent(kScrollStart);
		action->addDefaultInputMapping("HOME");
		keymap->addAction(action);

		action = new Action("SCROLL_END", _("Scroll to the right edge"));
		action->setCustomEngineActionEvent(kScrollEnd);
		action->addDefaultInputMapping("END");
		keymap->addAction(action);
	}

	action = new Action(kStandardActionOpenMainMenu, _("Game menu"));
	action->setCustomEngineActionEvent(kPauseMenu);
	action->addDefaultInputMapping("F5");
	if (guide)
		action->addDefaultInputMapping("F4");
	action->addDefaultInputMapping("JOY_START");
	keymap->addAction(action);

	action = new Action("CANCEL_ACTION", _("Skip cutscene / Cancel action / Menu"));
	action->setCustomEngineActionEvent(kCancelAction);
	action->addDefaultInputMapping("ESCAPE");
	keymap->addAction(action);

	action = new Action("INVENTORY", _("Inventory"));
	action->setCustomEngineActionEvent(kToggleInventory);
	action->addDefaultInputMapping("i");
	if (guide)
		action->addDefaultInputMapping("TAB");
	action->addDefaultInputMapping("JOY_Y");
	keymap->addAction(action);

	if (guide) {
		action = new Action("HINTS", _("Show hints"));
		action->setCustomEngineActionEvent(kShowHints);
		action->addDefaultInputMapping("F1");
		keymap->addAction(action);

		action = new Action("ALMANAC", _("Show game progress"));
		action->setCustomEngineActionEvent(kShowAlmanac);
		action->addDefaultInputMapping("F3");
		keymap->addAction(action);

		action = new Action("LOCATE", _("Show/hide hotspots"));
		action->setCustomEngineActionEvent(kToggleHotspots);
		action->addDefaultInputMapping("F2");
	} else {
		action = new Action("CYCLE_ACTION", _("Next action / Cancel"));
		action->setCustomEngineActionEvent(kCycleAction);
		action->addDefaultInputMapping("TAB");
	}
	keymap->addAction(action);

	action = new Action(kStandardActionSkip, _("Skip line"));
	action->setCustomEngineActionEvent(kSkip);
	if (!tnbt)
		action->addDefaultInputMapping("SPACE");
	action->addDefaultInputMapping("RETURN");
	action->addDefaultInputMapping("JOY_X");
	keymap->addAction(action);

	return Keymap::arrayOf(keymap);
}

} // End of namespace Hollywood
