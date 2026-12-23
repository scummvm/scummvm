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
public:
	void draw() override;

	Tavern() : ServiceDialog("Tavern") {}
	using ServiceDialog::beginDialog;

	bool nextInputPoll(uint32 &deadline) const override { return false; }

private:
	enum Phase { kClosed, kGreeting, kMenu, kDrinks, kSpecialties, kMessage };
	Phase _phase = kClosed;
	Phase _returnMenu = kMenu;
	uint _selected = 0;
	uint16 _messageAddress = 0;
	byte _messageColumn = 0;

	bool startDialog() override;

	bool buyItem(uint index);

	void clearDrinks();

	void drawCharacter();

	void drawChoices();

	bool feedParty();

	bool handleInput(uint16 key) override;

	bool handleKey(uint16 key);

	bool leave();

	byte *member() const;

	void selectMember(uint16 key);

	bool showNews(bool rumor);

	void showPair(uint16 address, byte column);

	void showResult(uint index);

	bool spendGold(uint32 cost);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
