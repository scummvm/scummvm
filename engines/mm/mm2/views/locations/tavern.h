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

class TilePrompt;

class Tavern : public CommandDialog {
	enum Phase { kClosed, kGreeting, kMenu, kDrinks, kSpecialties, kMessage };
	Phase _phase = kClosed;
	Phase _returnMenu = kMenu;
	TilePrompt *_caller = nullptr;
	uint _selected = 0;
	SceneKeyWait _sceneKey;

	bool initialize();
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
	bool leave();
	bool advance(uint32 now);
	void queueInput(const Common::Event &event) override;

public:
	Tavern() : CommandDialog("Tavern") {}
	bool open(TilePrompt &caller);
	bool isAnimating() const { return _phase != kClosed && _sceneKey.animation.isWaiting(); }
	bool tick() override;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
