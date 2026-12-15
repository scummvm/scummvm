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


#ifndef MM_MM2_VIEWS_INTERACTIONS_CONTROL_ROOM_H
#define MM_MM2_VIEWS_INTERACTIONS_CONTROL_ROOM_H

#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/gfx/images.h"

namespace MM {
namespace MM2 {
class ScriptServices;

namespace Views {

class ControlRoom : public ServiceDialog {
	enum Phase { kEntrance, kBattle, kArrive, kPassword, kAccepted, kOverride, kCode, kEnding, kRejected };
	Phase _phase = kEntrance;
	Gfx::ImageResource _image;
	byte _answer[11] = {};
	uint32 _score = 0;
	uint32 _timeLeft = 0;
	byte _cursor = ' ';
	void drawScore();
	void drawCipher();
	uint _length = 0, _frame = 0;
	bool startDialog() override;
	bool handleInput(uint16 key) override;
	bool visit(ScriptServices &services);
	bool checkPassword();
	bool beginCipher();
	bool pollCipher();
	bool showScore();
	bool showFrame();
	bool leave();

public:
	void draw() override;
	ControlRoom() : ServiceDialog("ControlRoom") {}
	using ServiceDialog::beginDialog;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
