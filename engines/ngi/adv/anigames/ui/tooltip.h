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


#ifndef NGI_ANIGAMES_UI_TOOLTIP_H
#define NGI_ANIGAMES_UI_TOOLTIP_H

#include "ngi/adv/anigames/ui/control.h"
#include "ngi/adv/anigames/ui/text.h"

namespace NGI {

namespace AniGames {

// The tip under the pointer (Tooltip_ctor 40E220, dword_482C6C): font 4, shown after a delay
class Tooltip : public Control, public TooltipTarget {
public:
	Tooltip();

	// Tooltip_tick (40E5F0)
	void tick() override;
	// Tooltip_paint (40E4F0)
	void paint() override;
	// slot 6, Tooltip_stub (40E5D0): the main screen draws over the tip
	void onHide() override;

	// Tooltip_setTarget (40E3D0)
	void setTarget(Control *target);
	Control *target() const { return _target; }
	// Tooltip_onMouse (40E3F0)
	void clearTarget() override;

	const TextLines &lines() const { return _lines; }

private:
	// Tooltip_layout (40E410)
	void layout();

	Control *_target = nullptr;
	TextLines _lines;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
