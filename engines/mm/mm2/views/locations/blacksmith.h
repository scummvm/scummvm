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


#ifndef MM_MM2_VIEWS_LOCATIONS_BLACKSMITH_H
#define MM_MM2_VIEWS_LOCATIONS_BLACKSMITH_H

#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
class ScriptServices;

namespace Views {

class Blacksmith : public ServiceDialog {
	enum Phase { kGreeting, kMenu, kStock, kResult, kIdentify };
	Phase _phase = kGreeting;
	uint _selected = 0;
	int _saleSlot = -1;

	bool startDialog() override;
	bool handleInput(uint16 key) override;
	bool drawMember();
	void drawPanel();
	uint _message = 0, _identified = 0;
	bool show(Phase phase);
	void drawMenu();
	void drawStock();
	bool drawIdentity(uint itemIndex);
	bool trade(uint itemIndex);
	bool showResult(uint result);
	bool leave();
public:
	void draw() override;
	Blacksmith() : ServiceDialog("Blacksmith") {}
	using ServiceDialog::beginDialog;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
