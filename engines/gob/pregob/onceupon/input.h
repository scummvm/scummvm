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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 */

#ifndef GOB_PREGOB_ONCEUPON_INPUT_H
#define GOB_PREGOB_ONCEUPON_INPUT_H

#include "backends/keymapper/keymap.h"

#include "common/events.h"

namespace Gob {

namespace OnceUpon {

enum InputContext { kPointerInput, kForestInput, kTextInput };
const Common::CustomEventType kSkipLevel = 1;

// Keep the forest's directional combinations in the native bit positions.
enum GameAction {
	kActionUp          = 1 << 0,
	kActionDown        = 1 << 1,
	kActionRight       = 1 << 2,
	kActionLeft        = 1 << 3,
	kActionConfirm     = 1 << 4,
	kActionCast        = 1 << 5,
	kActionMenu        = 1 << 6,
	kActionStop        = 1 << 7,
	kActionContinue    = 1 << 8,
	kActionSkipLevel   = 1 << 9,
	kActionJumpLeft    = 1 << 15,
	kActionJumpRight   = 1 << 16,
	kActionCrouchLeft  = 1 << 17,
	kActionCrouchRight = 1 << 18,
	kActionDirections  = kActionUp | kActionDown | kActionRight | kActionLeft
};

Common::KeymapArray createKeymaps();

/** Held controls and literal text input for Abracadabra and Baba Yaga. */
class KeyboardInput : public Common::EventObserver {
public:
	KeyboardInput();
	~KeyboardInput() override;
	void begin();
	void end();
	void setContext(InputContext context);
	static void clampActionPointer(int16 &x, int16 &y);
	static void moveActionPointer(int16 &x, int16 &y, uint32 heldKeys);
	void releaseActions();
	bool notifyEvent(const Common::Event &event) override;
	uint32 heldKeys() const;
	bool takeSkipLevel();
	void clearForestInput();
	uint8 confirmationKeys() const { return _confirmation; }

private:
	struct Binding {
		Common::KeyCode key;
		uint32 mask;
		bool control;
	};
	enum { kBindingCount = 27 };
	static const Binding kBindings[kBindingCount];
	bool _pressed[kBindingCount];
	uint _mapped[kBindingCount];
	uint8 _confirmation;
	bool _registered;
	InputContext _context;
	bool _skipLevel;
	void applyContext();
	bool mappedControlsActive() const;
};

} // End of namespace OnceUpon

} // End of namespace Gob

#endif // GOB_PREGOB_ONCEUPON_INPUT_H
