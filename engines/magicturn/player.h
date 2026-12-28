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

#ifndef MAGICTURN_PLAYER_H
#define MAGICTURN_PLAYER_H

#include "common/random.h"

#include "magicturn/flight.h"
#include "magicturn/world.h"

namespace MagicTurn {

/** The flight of Magic Turn, where the objects push the player away */
class Player : public Flight {
public:
	Player(World &world, Common::RandomSource &rnd);
	void syncGame(Common::Serializer &s);

	void update(const Controls &controls);

	/** Add a velocity, in the space of the player */
	void push(const Math::Vector3d &velocity) { _velocity += velocity; }

	float _maxSpeed;
	float _mouseSensitivity;

protected:
	Collision checkCollision(Object &player) const override;

private:
	void applyControls(const Controls &controls);
	void escapeFromObject(Object &player);
	void move(Object &player, const Math::Vector3d &movement);
	void slideAroundObject(Object &player, const Math::Vector3d &movement);

	World &_world;
	Common::RandomSource &_rnd;
	World::CollisionMode _collisionMode;
};

} // End of namespace MagicTurn

#endif // MAGICTURN_PLAYER_H
