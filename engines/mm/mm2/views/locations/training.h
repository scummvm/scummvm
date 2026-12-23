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

#ifndef MM_MM2_VIEWS_LOCATIONS_TRAINING_H
#define MM_MM2_VIEWS_LOCATIONS_TRAINING_H

#include "mm/mm2/game/advancement.h"
#include "mm/mm2/game/advancement.h"
#include "mm/mm2/views/play/modal.h"

namespace MM {
namespace MM2 {
namespace Views {

class Training : public ServiceDialog {
public:
	void draw() override;

	Training() : ServiceDialog("Training") {}
	using ServiceDialog::beginDialog;

private:
	enum Phase { kGreeting, kMember, kResult };
	Phase _phase = kGreeting;
	uint16 _selected = 0, _record = 0;
	Game::TrainingResult _result;
	uint32 _cost = 0;
	uint32 _needed = 0;
	bool _hireling = false;
	bool _enoughExperience = false;

	bool handleInput(uint16 key) override;

	bool showMember();

	bool startDialog() override;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
