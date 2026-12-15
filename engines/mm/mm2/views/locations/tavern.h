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


#ifndef MM_MM2_VIEWS_LOCATIONS_TAVERN_H
#define MM_MM2_VIEWS_LOCATIONS_TAVERN_H

#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
namespace Views {

class Tavern : public ServiceDialog {
	enum Phase { kClosed, kGreeting, kMenu, kDrinks, kSpecialties, kMessage };
	Phase _phase = kClosed;
	Phase _returnMenu = kMenu;
	uint _selected = 0;

	bool startDialog() override;
	uint16 _messageAddress = 0;
	byte _messageColumn = 0;
	byte *member() const;
	void drawCharacter();
	void drawChoices();
	void clearDrinks();
	void selectMember(uint16 key);
	bool spendGold(uint32 cost);
	void showPair(uint16 address, byte column);
	void showResult(uint index);
	bool feedParty();
	bool buyItem(uint index);
	bool showNews(bool rumor);
	bool handleKey(uint16 key);
	bool handleInput(uint16 key) override;
	bool leave();

public:
	void draw() override;
	Tavern() : ServiceDialog("Tavern") {}
	using ServiceDialog::beginDialog;
	bool nextInputPoll(uint32 &deadline) const override { return false; }
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
