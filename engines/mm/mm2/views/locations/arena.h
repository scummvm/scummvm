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

#ifndef MM_MM2_VIEWS_LOCATIONS_ARENA_H
#define MM_MM2_VIEWS_LOCATIONS_ARENA_H

#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {

class ScriptServices;

namespace Views {

class Arena : public ServiceDialog {
public:
	void draw() override;

	Arena() : ServiceDialog("Arena") {}
	using ServiceDialog::beginDialog;

private:
	enum Phase { kBattle, kMessage };
	Phase _phase = kMessage;
	enum Notice { kNoTicket, kAccepted, kWinner, kNone };
	Notice _notice = kNone;
	uint32 _reward = 0;
	byte _ticket = 0;

	bool finishBattle();

	bool handleInput(uint16 key) override;

	bool leave();

	bool showResult();

	bool startDialog() override;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
