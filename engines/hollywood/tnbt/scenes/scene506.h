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

#ifndef HOLLYWOOD_TNBT_SCENES_SCENE506_H
#define HOLLYWOOD_TNBT_SCENES_SCENE506_H

#include "hollywood/tnbt/engine.h"

namespace Hollywood {
namespace NextBigThing {

class Scene506 final : public NextBigThingScene {
public:
	void init(NextBigThingEngine &vm) const override;
	void enter(NextBigThingEngine &vm, uint way, bool atOnce) const override;
	void advance(NextBigThingEngine &vm) const override;
	void draw(NextBigThingEngine &vm) const override;
	uint isBehind(const NextBigThingEngine &, Common::Point position, byte) const override { return position.y < 879; }
	bool isCovered(byte cover, Common::Point position, byte) const override { return cover != 6 || position.y < 907; }
	uint musicChannel() const override { return kJungleMusic; }
	bool canSave() const override { return false; }

	// Tobby is in the jungle of the second part of the dream too.
	static void setUpTobby(NextBigThingEngine &vm);
	static void advanceTobby(NextBigThingEngine &vm);

private:
	static void talkToWish(NextBigThingEngine &vm);
};

} // End of namespace NextBigThing
} // End of namespace Hollywood

#endif
