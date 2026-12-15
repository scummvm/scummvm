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


#ifndef MM_MM2_VIEWS_INTERACTIONS_CAVES_H
#define MM_MM2_VIEWS_INTERACTIONS_CAVES_H

#include "mm/mm2/game/cave_rules.h"
#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
class ScriptServices;

namespace Views {

class Caves : public ServiceDialog {
	byte _service = 0;
	uint _notice = 0;
	byte _lord = 0;
	Game::QuestVisit _quest;
	byte _target = 0;
	enum QuestMessage { kVisit, kAssigned, kFinal };
	QuestMessage _questMessage = kVisit;
	void drawQuestResult();
	uint16 _joke = 0;
	Common::String _itemMessage;
	enum Phase { kSpace, kNotice, kQuestOffer, kQuestChoice, kDecline, kCircus,
		kBooth, kPrize, kEra, kX, kY, kSlide, kItem, kTrade };
	Phase _phase = kNotice;
	Gfx::TextWindowState _coordinate;
	byte _x = 0;
	Common::Array<byte> _monsters;
	bool _eligible = false;
	bool startDialog() override;
	bool handleInput(uint16 key) override;
	bool leave();
	bool questChoice(uint16 key);
	bool showQuestResult();
	void drawTextAt(uint column, uint row, const char *text);
	void writeMonsterName(byte id);
	bool showBooths();
	bool playBooth(byte booth);
	bool selectEra(uint16 key);
	bool finishSlide();
	bool tradeMember(uint16 key);
	bool tradeMessage(uint message);

	bool visitQuest(ScriptServices &services, byte lord);
	bool visitJoke(ScriptServices &services);
	bool visitCircus(ScriptServices &services);
	bool visitWayback(ScriptServices &services);
	bool visitTeleport();
	bool visitSlide(ScriptServices &services);
	bool visitItem(ScriptServices &services, byte rack);
	bool visitTrade(byte command);

public:
	Caves() : ServiceDialog("Caves") {}
	bool visit(byte service);
	void draw() override;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
