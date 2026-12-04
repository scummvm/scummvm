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

// Handles the logic and operation of the chessboard puzzle in TE1 location.
//
#ifndef GK3_GK3_MECHANISMS_CHESSBOARD_H
#define GK3_GK3_MECHANISMS_CHESSBOARD_H

#include "gk3/Engine/ObjectModel/Actor.h"

namespace GK3 {

class PersistState;
class Texture;

class Chessboard : public Actor
{
public:
    Chessboard();

    void Reset(bool swordsGlow);

    void Takeoff();
    void Landed();
    void HideCurrentTile();
    void CenterEgo();
    void BadLand();

    void OnPersist(PersistState& ps);

protected:
    void OnUpdate(float deltaTime) override;

private:
    // Tracks how many times Gabe has landed on each tile.
    int mLandedCounts[8][8] = { 0 };

    // Tracks how many sword tiles Gabe has landed on.
    // The goal of this puzzle is to land on all 16 tiles.
    static const int kSwordTileCount = 16;
    int mSwordCount = 0;

    // Textures for swapping the white/black swords either lit or unlit.
    Texture* unlitSwordWhite = nullptr;
    Texture* unlitSwordBlack = nullptr;
    Texture* litSwordWhite = nullptr;
    Texture* litSwordBlack = nullptr;

    bool IsWhiteSwordTile(int row, int col);
    bool IsBlackSwordTile(int row, int col);

    bool SetSwordGlow(int row, int col, bool glow);

    void OpenTrapdoor(int row, int col);

    const std::string& GetTileModelName(int row, int col);
    void SetTileVisible(int row, int col, bool visible);
};

} // namespace GK3

#endif
