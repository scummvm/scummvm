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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY2_GRAPHICS_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY2_GRAPHICS_H

#include "hollywood/runaway/actor.h"

namespace Hollywood {
namespace Runaway2 {

class TurtleActor final : public RunawayActor {
public:
	bool load(uint set, uint base);
	bool loadReach(byte facing, uint action);
	void buildActionFrames(uint action, uint trim, Common::RandomSource &random, Common::Array<byte> &frames) const;
	bool prepareIdle(byte facing, RunawayIdleBody::Kind kind, Common::RandomSource &random, Common::Array<byte> &frames) override;

private:
	bool loadAction(byte facing, uint action, Common::Array<byte> &descriptors, Common::Array<byte> &bank);
	uint _set = 0, _base = 0;
};

} // End of namespace Runaway2
} // End of namespace Hollywood

#endif
