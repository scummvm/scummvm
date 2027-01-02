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

#include "gk3/Engine/Input/InputActions.h"

#include "common/translation.h"

namespace GK3 {

namespace {
// Order must match InputAction.
const InputActionInfo kActionInfos[kActionCount] = {
	{KeymapContext::Game, "FWD", _s("Move forward"), Common::KEYCODE_w, {"w", "JOY_LEFT_STICK_Y-", nullptr}},
	{KeymapContext::Game, "BACK", _s("Move backward"), Common::KEYCODE_s, {"s", "JOY_LEFT_STICK_Y+", nullptr}},
	{KeymapContext::Game, "TURNL", _s("Turn left"), Common::KEYCODE_a, {"a", "JOY_LEFT_STICK_X-", nullptr}},
	{KeymapContext::Game, "TURNR", _s("Turn right"), Common::KEYCODE_d, {"d", "JOY_LEFT_STICK_X+", nullptr}},

	// The arrow keys also move the camera, and navigate lists (such as the save/load screen).
	{KeymapContext::Game, "UP", _s("Up (move forward)"), Common::KEYCODE_UP, {"UP", "JOY_UP", nullptr}},
	{KeymapContext::Game, "DOWN", _s("Down (move backward)"), Common::KEYCODE_DOWN, {"DOWN", "JOY_DOWN", nullptr}},
	{KeymapContext::Game, "LEFT", _s("Left (turn left)"), Common::KEYCODE_LEFT, {"LEFT", "JOY_LEFT", nullptr}},
	{KeymapContext::Game, "RIGHT", _s("Right (turn right)"), Common::KEYCODE_RIGHT, {"RIGHT", "JOY_RIGHT", nullptr}},

	{KeymapContext::Game, "PAN", _s("Pan camera (hold with movement)"), Common::KEYCODE_LCTRL, {"LCTRL", "RCTRL", "JOY_LEFT_SHOULDER"}},
	{KeymapContext::Game, "PITCH", _s("Pitch camera (hold with movement)"), Common::KEYCODE_LSHIFT, {"LSHIFT", "RSHIFT", "JOY_RIGHT_SHOULDER"}},
	{KeymapContext::Game, "FAST", _s("Move camera faster (hold)"), Common::KEYCODE_LALT, {"LALT", "RALT", nullptr}},
	{KeymapContext::Game, "RESET", _s("Reset camera pitch (hold to ignore camera bounds)"), Common::KEYCODE_SPACE, {"SPACE", nullptr, nullptr}},

	{KeymapContext::Game, "INV", _s("Inventory"), Common::KEYCODE_i, {"i", "JOY_X", nullptr}},
	{KeymapContext::Game, "PAUSE", _s("Pause"), Common::KEYCODE_p, {"p", "JOY_START", nullptr}},
	{KeymapContext::Game, "SKIP", _s("Skip / cancel"), Common::KEYCODE_ESCAPE, {"ESCAPE", "JOY_Y", nullptr}},
	{KeymapContext::Game, "OK", _s("Confirm"), Common::KEYCODE_RETURN, {"RETURN", nullptr, nullptr}},
	{KeymapContext::Game, "QSAVE", _s("Quick save"), Common::KEYCODE_F5, {"F5", nullptr, nullptr}},
	{KeymapContext::Game, "QLOAD", _s("Quick load"), Common::KEYCODE_F6, {"F6", nullptr, nullptr}},

	{KeymapContext::Timeblock, "TBCONT", _s("Timeblock screen: continue"), Common::KEYCODE_c, {"c", nullptr, nullptr}},
	{KeymapContext::Timeblock, "TBSAVE", _s("Timeblock screen: save"), Common::KEYCODE_s, {"s", nullptr, nullptr}},

	{KeymapContext::Title, "TTINTRO", _s("Title screen: intro"), Common::KEYCODE_i, {"i", nullptr, nullptr}},
	{KeymapContext::Title, "TTPLAY", _s("Title screen: play"), Common::KEYCODE_p, {"p", nullptr, nullptr}},
	{KeymapContext::Title, "TTRESTORE", _s("Title screen: restore"), Common::KEYCODE_r, {"r", nullptr, nullptr}},
	{KeymapContext::Title, "TTQUIT", _s("Title screen: quit"), Common::KEYCODE_q, {"q", nullptr, nullptr}}};
} // namespace

const char *GetKeymapContextId(KeymapContext context) {
	switch (context) {
	case KeymapContext::Title:
		return "gk3-title";
	case KeymapContext::Timeblock:
		return "gk3-timeblock";
	default:
		return "gk3-game";
	}
}

const char *GetKeymapContextName(KeymapContext context) {
	switch (context) {
	case KeymapContext::Title:
		return _s("Title screen");
	case KeymapContext::Timeblock:
		return _s("Timeblock screen");
	default:
		return _s("Game");
	}
}

const InputActionInfo &GetInputActionInfo(int action) {
	assert(action >= 0 && action < kActionCount);
	return kActionInfos[action];
}

} // namespace GK3
