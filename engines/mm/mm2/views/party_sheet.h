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

#ifndef MM_MM2_VIEWS_PARTY_SHEET_H
#define MM_MM2_VIEWS_PARTY_SHEET_H

#include "mm/mm2/game/party_spells.h"
#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
namespace Views {

class PartySheet : public ServiceDialog {
public:
	void draw() override;

	PartySheet() : ServiceDialog("PartySheet") {}

	bool open(uint16 key);

private:
	uint16 _initialKey = 0;
	byte _spellError = 0;
	bool _refreshDetail = false;
	Common::String _message;
	enum Phase { kQuick, kMember, kBook, kItem, kPool, kTradeType, kTradeMember, kTradeItem, kTradeAmount,
		kMessage, kLevel, kSpell, kConfirm, kSpellItem, kSpellMember, kSpellResult, kCastError, kMap,
		kCharges, kBeacon, kTown, kFlight, kFlightRow, kDistance };
	Phase _phase = kQuick;
	byte _savedMap = 0, _savedX = 0, _savedY = 0;
	uint16 _count = 0, _slot = 0, _partyIndex = 0, _tradeSlot = 0;
	byte _command = 0, _tradeType = 0;
	bool _cursed = false;
	Gfx::TextWindowState _edit;
	byte _castMap = 0, _castX = 0, _castY = 0, _level = 0, _letter = 0;
	uint16 _spell = 0, _healing = 0;
	byte _targetMember = 0, _jumpX = 0, _jumpY = 0;
	int _dx = 0, _dy = 0;
	Game::PartySpellKind _spellKind = Game::kUnsupportedPartySpell;
	bool _accepted = false, _itemCast = false, _jump = false, _success = false;
	Game::PartyCastReply _reply = Game::kApplyPartyCast;

	bool applySpell();

	bool beginCast(uint16 itemSpell);

	bool castInput(uint16 key);

	bool castOnItem(uint16 itemKey);

	bool changeItem(uint16 key);

	bool chooseAction(uint16 key);

	bool confirmSpell(uint16 key);

	void drawCast();

	bool finishCast();

	bool handleInput(uint16 key) override;

	bool leave();

	bool message(const char *label, bool decorated);

	bool paySpellCosts();

	bool pool(uint16 key);

	bool prepareCast(uint16 spellId);

	bool selectMember(uint16 key);

	bool showMember();

	bool showTrade();

	bool spellMessage(bool success);

	bool startDialog() override;

	bool trade(uint16 key);

	bool useItem(uint16 key);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
