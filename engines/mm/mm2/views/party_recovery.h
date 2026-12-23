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

#ifndef MM_MM2_VIEWS_PARTY_RECOVERY_H
#define MM_MM2_VIEWS_PARTY_RECOVERY_H

#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
namespace Views {

class PartyRecovery : public ServiceDialog {
public:
	void draw() override;

	PartyRecovery() : ServiceDialog("PartyRecovery") {}

	bool died();

	bool isDeath() const { return _phase != kLost; }

	bool lost();

private:
	enum Phase { kLost, kDeath, kInn };
	Phase _phase = kLost;

	bool handleInput(uint16 key) override;

	bool startDialog() override;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
