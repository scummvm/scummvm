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

#ifndef MM_MM2_VIEWS_SEARCH_H
#define MM_MM2_VIEWS_SEARCH_H

#include "common/array.h"
#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {

class ScriptServices;

namespace Views {

class Search : public ServiceDialog {
public:
	void draw() override;

	Search() : ServiceDialog("Search") {}

	bool doorTrap();

	bool pickLock();

	bool run();

private:
	enum Action { kSearch, kDoorTrap, kPickLock };
	Action _action = kSearch;
	byte _quality = 0;
	enum Phase { kStarting, kReward, kChest, kMember, kTrapFrame, kTrapDamage, kTreasure, kLockpick, kDoorDamage };
	Phase _phase = kChest;
	byte _trap = 0;
	uint16 _member = 0, _variant = 0;
	uint _frame = 0;
	Common::Array<byte> _savedPixels;

	bool closeChest();

	bool collectTreasure();

	bool drawChest();

	bool drawTrapFrame();

	bool handleInput(uint16 key) override;

	bool inspectChest();

	bool rewardItem(uint slot, bool loose);

	bool showRandomTrap();

	bool startDialog() override;

	bool startDoorTrap();

	bool startRewards(bool loose);

	bool trapSounds(uint remaining, Phase next);

	bool tryLock(uint16 selected);
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
