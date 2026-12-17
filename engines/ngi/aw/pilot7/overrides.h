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

#ifndef NGI_PILOT7_OVERRIDES_H
#define NGI_PILOT7_OVERRIDES_H

#include "ngi/behavior.h"
#include "ngi/modal.h"

namespace NGI {

namespace Pilot7 {

// The classes of the engine with the code of Pilot7 in place of the common one

class Behavior : public BehaviorController {
public:
	void initBehavior(Scene *scene, GameVar *var) override;
	void updateBehavior(BehaviorAni &behaviorInfo, BehaviorAnim &entry) override;
	void updateStaticAniBehavior(AniObject &ani, int delay, const BehaviorAnim &beh) override;
};

// CreditsController (42CCF0)
class Credits : public ModalCredits {
public:
	Credits();
	~Credits() override;

	bool handleMessage(Command *cmd) override;
	bool init(int counterdiff) override;
};

} // End of namespace Pilot7

} // End of namespace NGI

#endif
