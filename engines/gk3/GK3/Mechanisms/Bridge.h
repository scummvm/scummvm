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

// The invisible bridge used near the very end of the game.
// Gabe must cross a bridge where the floor keeps vanishing and reappearing.
//
#ifndef GK3_GK3_MECHANISMS_BRIDGE_H
#define GK3_GK3_MECHANISMS_BRIDGE_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include "gk3/GK3/Animation/Animator.h"
#include "Vector2.h"

namespace GK3 {

class GKActor;
class PersistState;

class Bridge : public Actor
{
public:
    Bridge();

    void OnPersist(PersistState& ps);

protected:
    void OnUpdate(float deltaTime) override;

private:
    // Pointer to Gabe/Ego actor.
    GKActor* mGabeActor = nullptr;

    // True after Gabe has approached the bridge one time.
    bool mGabeStartedPuzzle = false;

    // Index of the tile Gabe is currently standing on. -1 if not on any tile.
    int mGabeTileIndex = -1;

    // True if a jump is being performed.
    bool mJumping = false;

    // True if landing from a jump.
    bool mLanding = false;

    // During a jump, index of the tile being jumped to.
    int mJumpTileIndex = -1;

    // The world position being jumped to - used to slightly lerp position when landing.
    Vector3 mJumpToPosition;

    // A tile in the bridge puzzle.
    enum class TileState
    {
        Off,        // Tile is completely off and unused
        Glinting,   // Tile is playing Glint anim, can be jumped to
        Glowing,    // Tile is glowing, Gabe is standing on it
        Sleeping    // Tile was on, but has temporarily disappeared - if standing on it, you die!
    };
    struct Tile
    {
        // The actor associated with this tile.
        Actor* tileActor = nullptr;

        // The tiles are laid out on a 3x11 grid across the chasm.
        // This is the tile's position on that grid, where (0, 0) is at bottom-right (near Gabe's spawn point).
        Vector2 gridPos;

        // Animations for glowing/glinting this tile.
        Animation* glintAnim = nullptr;
        Animation* glowAnim = nullptr;

        // The tile's current state.
        TileState state = TileState::Off;

        // A timer for the current state (and how long the state is expected to last).
        float stateTimer = 0.0f;
        float stateDuration = 0.0f;

        // Tracks anim sampling for glint/glow states.
        int animFrame = -1;
    };
    static const int kTileCount = 9;
    Tile mTiles[kTileCount];

    // Reusable anim params, used for jump anims.
    AnimParams mJumpAnimParams;

    bool AtPuzzleStart() const;

    void Die(bool duringJump);
    void ResetOnDeath();

    void SetTilePosition(int index, int x, int y);
    void GlintTile(int index);
    void GlowTile(int index);
    void SleepTile(int index, float sleepTime);
    void StartTilePattern();
    void JumpToTile(int index);
    void UpdateTiles(float deltaTime);

    void UpdateInteract();
};

} // namespace GK3

#endif
