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

#ifndef MM_MM2_VIEWS_PLAY_MONSTER_ANIMATION_H
#define MM_MM2_VIEWS_PLAY_MONSTER_ANIMATION_H

#include "mm/mm2/gfx/animation.h"

namespace MM {
namespace MM2 {

class MM2Engine;

class MonsterAnimationServices : public Gfx::PlayAnimationServices {
public:
	MM2Engine &engine;
	Gfx::MonsterAnimationResource &monster;
	MonsterAnimationServices(MM2Engine &owner, Gfx::MonsterAnimationResource &resource);
	bool drawAnimationFrame(uint16 frame, uint16 x, uint16 y) override;
	bool waitAnimationTick(uint16 &key) override;
};

} // namespace MM2
} // namespace MM

#endif
