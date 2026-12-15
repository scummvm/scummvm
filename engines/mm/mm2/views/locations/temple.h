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


#ifndef MM_MM2_VIEWS_LOCATIONS_TEMPLE_H
#define MM_MM2_VIEWS_LOCATIONS_TEMPLE_H

#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/game/town_services.h"

namespace MM {
namespace MM2 {
class ScriptServices;

namespace Views {

class Temple : public ServiceDialog {
	enum Phase { kGreeting, kMember, kResult };
	Phase _phase = kGreeting;
	uint _selected = 0;
	bool _guild = false, _membership = false;
	bool _blessing = false, _refreshName = false;
	Game::TempleOffer _offer;
	bool selectCustomer();
	bool startDialog() override;
	bool handleInput(uint16 key) override;
	bool drawMember();
	bool drawGuild();
	uint _message = 0;
	void drawGold(uint32 gold);
	bool showMessage(uint index);
	bool leave();
public:
	void draw() override;
	Temple() : ServiceDialog("Temple") {}
	bool visit(bool guild);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
