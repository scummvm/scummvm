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

// The map screen is quite complex, so this class tracks map state as it changes throughout the game.
// This class also handles the complexity of maintaining two synchronized map views (one zoomed in, one zoomed out).
//
#ifndef GK3_GK3_UI_SIDNEY_ANALYZE_MAPSTATE_H
#define GK3_GK3_UI_SIDNEY_ANALYZE_MAPSTATE_H

#include <cstdint>
#include <string>

#include "gk3/GK3/UI/Sidney/Analyze/MapView.h"
#include "Vector2.h"

namespace GK3 {

class Actor;
class PersistState;

struct MapState
{
    // The zoomed out and in map views.
    MapView zoomedOut;
    MapView zoomedIn;

    // Index of selected shapes (in the UICircles/UIRectangles components).
    int selectedCircleIndex = -1;
    int selectedRectangleIndex = -1;
    int selectedHexagramIndex = -1;

    // Are we currently entering points?
    bool enteringPoints = false;

    // Tracks what action the current click is doing.
    enum class ClickAction
    {
        None,
        FocusMap,
        SelectShape,
        MoveShape,
        ResizeShape,
        RotateShape
    };
    ClickAction zoomedOutClickAction = ClickAction::None;

    // For move/resize/rotate shapes, it's helpful to store some extra state data between frames.
    Vector2 zoomedOutClickActionPos;
    Vector2 zoomedOutClickShapeCenter;

    // Points/Distances
    float ToZoomedInDistance(float distance);
    float ToZoomedOutDistance(float distance);
    Vector2 ToZoomedInPoint(const Vector2& pos);
    Vector2 ToZoomedOutPoint(const Vector2& pos);
    std::string GetPointLatLongText(const Vector2& zoomedInPos);

    // Shapes
    void AddShape(const std::string& shapeName);
    void EraseSelectedShape();
    bool IsAnyShapeSelected();
    void ClearShapeSelection();

    // Grids
    void DrawGrid(uint8_t size, bool fillShape);
    void LockGrid();
    void ClearGrid();

    // Images
    void RefreshImages();

    void Init(Actor* parent);
    void UpdateZoomedOutShapeManipulation();
    void OnPersist(PersistState& ps);
};

} // namespace GK3

#endif
