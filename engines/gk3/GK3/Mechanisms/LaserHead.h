/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// The "Laser Heads" are 5 busts/statues in the CS2 location.
// They are used for a puzzle where the player needs to make the shape of a pentagram.
//
// This component encompasses the logic for positioning the heads, toggling their lasers,
// and turning the heads left or right to create the shape.
//
#ifndef GK3_GK3_MECHANISMS_LASERHEAD_H
#define GK3_GK3_MECHANISMS_LASERHEAD_H

#include "gk3/Engine/ObjectModel/Component.h"

#include "gk3/Engine/Util/Function.h"

namespace GK3 {

class GKObject;
class PersistState;

class LaserHead : public Component {
	TYPEINFO_SUB(LaserHead, Component);

public:
	// Forgets all known laser objects (call after all actors have been deleted).
	static void ResetState();

	LaserHead(Actor *owner, int index);

	void SetLaserEnabled(bool enabled);
	bool IsLaserEnabled() const;

	void TurnLeft(const Function<void()> &callback);
	void TurnRight(const Function<void()> &callback);

	void OnPersist(PersistState &ps);

protected:
	void OnUpdate(float deltaTime) override;

private:
	// The child laser object attached to the head.
	GKObject *mLaser = nullptr;

	// This head's index. Each head in the room has an index 0-4.
	int mIndex = 0;

	// This head's turn index. Each head can turn to 5 different angles.
	// This lets us determine the angle the head should currently be at.
	int mTurnIndex = 2;

	// Tracks the turn of the head via a lerp. Longer durations means slower turn speed.
	const float kTurnDuration = 2.0f;
	float mTurnTimer = 0.0f;

	void Turn(int dir, const Function<void()> &callback);
};

} // namespace GK3

#endif
