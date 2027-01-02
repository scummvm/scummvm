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

#include "gk3/GK3/UI/Sidney/Analyze/MapState.h"

#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/UI/Cursor.h"
#include "gk3/Engine/UI/CursorManager.h"
#include "gk3/GK3/GameProgress.h"
#include "gk3/Engine/Input/InputManager.h"
#include "math/line3d.h"
#include "gk3/GK3/UI/Sidney/Components/SidneyUtil.h"
#include "gk3/Engine/UI/Shapes/UICircles.h"
#include "gk3/Engine/UI/Shapes/UIGrids.h"
#include "gk3/Engine/UI/Shapes/UIHexagrams.h"
#include "gk3/Engine/UI/UIImage.h"
#include "gk3/Engine/UI/Shapes/UIRectangles.h"
#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Primitives/PrimitiveUtil.h"

namespace GK3 {

namespace {
// Map sizes, in pixels.
const float kZoomedOutMapSize = 342.0f;
const float kZoomedInMapSize = 1368.0f;

// The color of selected shapes changes in the zoomed out view only.
Color32 kZoomedOutSelectedShapeColor() {
	return Color32(0, 0, 0, 255);
}

bool IsPointOnEdgeOfRectangle(const UIRectangle &rect, const Math::Vector2d &point) {
	// Convert point to local space of the rectangle.
	// After doing this, we can just worry about solving as though the rectangle has no rotation.
	Math::Vector2d localPoint = point - rect.center;
	localPoint.rotateAround(Math::Vector2d(), Math::Angle::fromRadians(-rect.angle));

	// Calculate half width/height of the rect.
	float halfWidth = rect.size.getX() * 0.5f;
	float halfHeight = rect.size.getY() * 0.5f;

	// Get how far the point is from the center on both axes.
	float distFromCenterX = ABS(localPoint.getX());
	float distFromCenterY = ABS(localPoint.getY());

	// Determine whether the point was near any of the edges of the rectangle.
	const float kCloseToEdgeDist = 2.5f;
	bool nearLeftRightSides = ABS(halfWidth - distFromCenterX) < kCloseToEdgeDist;
	bool nearTopBottomSides = ABS(halfHeight - distFromCenterY) < kCloseToEdgeDist;

	// To actually be on the edge, one of those two bools must be true...
	// ...AND the distance on the opposite axis must be within the half-size of the shape.
	return (nearLeftRightSides && distFromCenterY <= halfHeight) || (nearTopBottomSides && distFromCenterX <= halfWidth);
}

bool IsPointInsideRectangle(const UIRectangle &rect, const Math::Vector2d &point) {
	// Convert point to local space of the rectangle.
	// After doing this, we can just worry about solving as though the rectangle has no rotation.
	Math::Vector2d localPoint = point - rect.center;
	localPoint.rotateAround(Math::Vector2d(), Math::Angle::fromRadians(-rect.angle));

	// Calculate half width/height of the rect.
	float halfWidth = rect.size.getX() * 0.5f;
	float halfHeight = rect.size.getY() * 0.5f;

	// Get how far the point is from the center on both axes.
	float distFromCenterX = ABS(localPoint.getX());
	float distFromCenterY = ABS(localPoint.getY());

	// Inside the rectangle if within half sizes on both axes.
	return distFromCenterX < halfWidth && distFromCenterY < halfHeight;
}

bool IsPointOnEdgeOfHexagram(const UIHexagram &hexagram, const Math::Vector2d &point) {
	// Convert point to local space of the hexagram.
	// After doing this, we can just worry about solving as though the hexagram has no rotation.
	Math::Vector2d localPoint2d = point - hexagram.center;
	localPoint2d.rotateAround(Math::Vector2d(), Math::Angle::fromRadians(-hexagram.angle));
	const Math::Vector3d localPoint = localPoint2d.toVector3d();

	// Get six hexagram points.
	const float kAngleInterval = MathUtil::k2Pi / 6;
	Math::Vector3d points[6];
	for (int j = 0; j < 6; ++j) {
		float angle = j * kAngleInterval;
		points[j].x() = hexagram.radius * sinf(angle);
		points[j].y() = hexagram.radius * cosf(angle);
	}

	// Generate line segments for each one.
	Math::Line3d segments[6] = {
		Math::Line3d(points[0], points[2]),
		Math::Line3d(points[2], points[4]),
		Math::Line3d(points[4], points[0]),
		Math::Line3d(points[1], points[3]),
		Math::Line3d(points[3], points[5]),
		Math::Line3d(points[5], points[1])};
	for (int i = 0; i < 6; ++i) {
		Math::Vector3d closestPoint = PrimitiveUtil::GetClosestPoint(segments[i], localPoint);
		float length = (closestPoint - localPoint).getSquareMagnitude();
		if (length < 16) {
			return true;
		}
	}
	return false;
}
} // namespace

float MapState::ToZoomedInDistance(float distance) {
	return (distance / kZoomedOutMapSize) * kZoomedInMapSize;
}

float MapState::ToZoomedOutDistance(float distance) {
	return (distance / kZoomedInMapSize) * kZoomedOutMapSize;
}

Math::Vector2d MapState::ToZoomedInPoint(const Math::Vector2d &pos) {
	// Transform point from zoomed out map coordinate to zoomed in map coordinate.
	return (pos / kZoomedOutMapSize) * kZoomedInMapSize;
}

Math::Vector2d MapState::ToZoomedOutPoint(const Math::Vector2d &pos) {
	// Transform point from zoomed in map coordinate to zoomed out map coordinate.
	return (pos / kZoomedInMapSize) * kZoomedOutMapSize;
}

Common::String MapState::GetPointLatLongText(const Math::Vector2d &zoomedInPos) {
	// Get normalized position on map.
	Math::Vector2d normPos = zoomedInPos / (kZoomedInMapSize - 1);

	// Convert to long/lat "points".
	// This is number of individual degrees between the min/max displayed on the map.
	const int kMaxLongitude = 521;
	const int kMaxLatitude = 281;
	const int kUnitsPerDegree = 60;
	int longValue = static_cast<int>(roundf(normPos.getX() * kMaxLongitude));
	int latValue = static_cast<int>(roundf(normPos.getY() * kMaxLatitude));

	// Convert to format of X'Y". Goes between 14'30" and 23'11".
	int longMajorValue = 0;
	int longMinorValue = 0;
	if (longValue < 30) {
		longMajorValue = 14;
		longMinorValue = longValue + 30;
	} else {
		longMajorValue = 15 + (longValue - 30) / kUnitsPerDegree;
		longMinorValue = (longValue - 30) % kUnitsPerDegree;
	}

	// Convert to format of X'Y". Goes between 52'33" and 57'14".
	int latMajorValue = 0;
	int latMinorValue = 0;
	if (latValue < 27) {
		latMajorValue = 52;
		latMinorValue = latValue + 33;
	} else {
		latMajorValue = 53 + (latValue - 27) / kUnitsPerDegree;
		latMinorValue = (latValue - 27) % kUnitsPerDegree;
	}

	// Format as a string and display as status text.
	Common::String formatStr = SidneyUtil::GetAnalyzeLocalizer().GetText("MapLatLongText");
	return Common::String::format(formatStr.c_str(), 2, longMajorValue, longMinorValue, 42, latMajorValue, latMinorValue);
}

void MapState::AddShape(const Common::String &shapeName) {
	if (shapeName.equalsIgnoreCase("Triangle")) {
		// I don't think the game ever actually lets you place the triangle shape...
		// Grace says "I'm not ready for that shape yet."
		gActionManager->ExecuteSheepAction("wait StartDialogue(\"02O0I27NG1\", 1)");
	} else if (shapeName.equalsIgnoreCase("Circle")) {
		if (!gGameProgress->GetFlag("Aquarius")) {
			// If you try to place a Circle before Aquarius is done, Grace won't let you.
			gActionManager->ExecuteSheepAction("wait StartDialogue(\"02O0I27NG1\", 1)");
		} else if (gGameProgress->GetFlag("Pisces")) {
			// If you try to place after Pisces, Grace says another one isn't needed.
			gActionManager->ExecuteSheepAction("wait StartDialogue(\"02O0I27731\", 1)");
		} else {
			// During Pisces is the only time you can place a circle!
			const Math::Vector2d kDefaultCirclePos(599.0f, 770.0f);
			const float kDefaultCircleRadius = 200.0f;
			zoomedIn.circles->Add(kDefaultCirclePos, kDefaultCircleRadius);
			zoomedOut.circles->Add(ToZoomedOutPoint(kDefaultCirclePos), (kDefaultCircleRadius / kZoomedInMapSize) * kZoomedOutMapSize);
		}
	} else if (shapeName.equalsIgnoreCase("Rectangle")) {
		if (!gGameProgress->GetFlag("Pisces")) {
			// If you haven't finished Pisces, Grace will say she's not ready for this shape.
			gActionManager->ExecuteSheepAction("wait StartDialogue(\"02O0I27NG1\", 1)");
		} else if (gGameProgress->GetFlag("Aries")) {
			// If you try to place after Aries, Grace says another one isn't needed.
			gActionManager->ExecuteSheepAction("wait StartDialogue(\"02O0I27731\", 1)");
		} else {
			// You can only place a Rectangle during Aries!
			const Math::Vector2d kDefaultRectanglePos(599.0f, 770.0f);
			const Math::Vector2d kDefaultRectangleSize(400.0f, 400.0f);
			zoomedIn.rectangles->Add(kDefaultRectanglePos, kDefaultRectangleSize, 0.0f);
			zoomedOut.rectangles->Add(ToZoomedOutPoint(kDefaultRectanglePos), ToZoomedOutPoint(kDefaultRectangleSize), 0.0f);
		}
	} else if (shapeName.equalsIgnoreCase("Hexagram")) {
		if (!gGameProgress->GetFlag("Leo") || !gGameProgress->GetFlag("Virgo")) {
			// If you haven't finished Leo and Virgo, Grace will say she's not ready for this shape.
			gActionManager->ExecuteSheepAction("wait StartDialogue(\"02O0I27NG1\", 1)");
		} else if (gGameProgress->GetFlag("Libra")) {
			// If you try to place after Libra, Grace says another one isn't needed.
			gActionManager->ExecuteSheepAction("wait StartDialogue(\"02O0I27731\", 1)");
		} else {
			// You can only place a hexagram during Libra!
			const Math::Vector2d kDefaultHexagramPos(599.0f, 770.0f);
			const float kDefaultHexagramRadius = 400.0f;
			zoomedIn.hexagrams->Add(kDefaultHexagramPos, kDefaultHexagramRadius, 0.0f);
			zoomedOut.hexagrams->Add(ToZoomedOutPoint(kDefaultHexagramPos), (kDefaultHexagramRadius / kZoomedInMapSize) * kZoomedOutMapSize, 0.0f);
		}
	}
}

void MapState::EraseSelectedShape() {
	if (selectedCircleIndex >= 0) {
		selectedCircleIndex = -1;
		zoomedIn.circles->Clear();
		zoomedOut.circles->Clear();
	}
	if (selectedRectangleIndex >= 0) {
		selectedRectangleIndex = -1;
		zoomedIn.rectangles->Clear();
		zoomedOut.rectangles->Clear();
	}
	if (selectedHexagramIndex >= 0) {
		selectedHexagramIndex = -1;
		zoomedIn.hexagrams->Clear();
		zoomedOut.hexagrams->Clear();
	}
}

bool MapState::IsAnyShapeSelected() {
	return selectedCircleIndex >= 0 || selectedRectangleIndex >= 0 || selectedHexagramIndex >= 0;
}

void MapState::ClearShapeSelection() {
	if (selectedCircleIndex >= 0) {
		selectedCircleIndex = -1;
	}
	if (selectedRectangleIndex >= 0) {
		selectedRectangleIndex = -1;
	}
	if (selectedHexagramIndex >= 0) {
		selectedHexagramIndex = -1;
	}
	zoomedOut.ClearShapeSelection();
}

void MapState::DrawGrid(uint8_t size, bool fillShape) {
	if (fillShape) {
		// The game acts like you can do this whenever you want, but it's actually only possible to fill a Rectangle in one specific scenario.
		if (zoomedOut.lockedRectangles->GetCount() > 0) {
			const UIRectangle &rect = zoomedOut.lockedRectangles->Get(0);
			zoomedOut.grids->Add(rect.center, rect.size, rect.angle, size, false);
			zoomedIn.grids->Add(ToZoomedInPoint(rect.center), ToZoomedInPoint(rect.size), rect.angle, size, false);
		}
	} else {
		// Not filling a shape, so just draw one grid that fills the entire map.
		Math::Vector2d gridRectSize = MathUtil::Vector2One() * kZoomedInMapSize;
		Math::Vector2d gridRectCenter = gridRectSize * 0.5f;
		zoomedIn.grids->Add(gridRectCenter, gridRectSize, 0.0f, size, true);

		gridRectSize = MathUtil::Vector2One() * kZoomedOutMapSize;
		gridRectCenter = gridRectSize * 0.5f;
		zoomedOut.grids->Add(gridRectCenter, gridRectSize, 0.0f, size, true);
	}
}

void MapState::LockGrid() {
	if (zoomedOut.grids->GetCount() > 0) {
		const UIGrid &grid = zoomedOut.grids->Get(0);

		// Recreate grid in locked grids.
		zoomedOut.lockedGrids->Add(grid.center, grid.size, grid.angle, grid.divisions, grid.drawBorder);
		zoomedIn.lockedGrids->Add(ToZoomedInPoint(grid.center), ToZoomedInPoint(grid.size),
								  grid.angle, grid.divisions, grid.drawBorder);

		// Clear non-locked grids.
		zoomedOut.grids->Clear();
		zoomedIn.grids->Clear();
	}
}

void MapState::ClearGrid() {
	// Clear any placed grids.
	zoomedIn.grids->Clear();
	zoomedOut.grids->Clear();
}

void MapState::RefreshImages() {
	bool siteVisible = gGameProgress->GetFlag("MarkedTheSite");
	zoomedIn.siteText[0]->SetEnabled(siteVisible);
	zoomedIn.siteText[1]->SetEnabled(siteVisible);
	zoomedOut.siteText[0]->SetEnabled(siteVisible);
	zoomedOut.siteText[1]->SetEnabled(siteVisible);

	bool serpentVisible = gGameProgress->GetFlag("PlacedSerpent");
	zoomedIn.serpentImage->SetEnabled(serpentVisible);
	zoomedOut.serpentImage->SetEnabled(serpentVisible);
}

void MapState::Init(Actor *parent) {
	zoomedIn.Init(parent, true);
	zoomedOut.Init(parent, false);
}

void MapState::UpdateZoomedOutShapeManipulation() {
	Math::Vector2d zoomedOutMapPos = zoomedOut.GetLocalMousePos();

	// See if we clicked on a selectable shape. If so, it causes us to select it.
	if (gInputManager->IsMouseButtonLeadingEdge(InputManager::MouseButton::Left)) {
		// Check for selecting a circle.
		for (size_t i = 0; i < zoomedOut.circles->GetCount(); ++i) {
			// The click pos must be along the edge of the circle, not in the center.
			const Circle &circle = zoomedOut.circles->Get(i);
			Math::Vector2d edgePoint = circle.GetClosestSurfacePoint(zoomedOutMapPos);
			if ((edgePoint - zoomedOutMapPos).getSquareMagnitude() < 2.5f * 2.5f) {
				if (selectedCircleIndex != static_cast<int>(i)) {
					ClearShapeSelection();
					selectedCircleIndex = i;
					zoomedOut.circles->SetColor(kZoomedOutSelectedShapeColor());
					zoomedOutClickAction = MapState::ClickAction::SelectShape;
					break;
				}
			}
		}

		// Check for selecting a rectangle.
		for (size_t i = 0; i < zoomedOut.rectangles->GetCount(); ++i) {
			const UIRectangle &rectangle = zoomedOut.rectangles->Get(i);
			if (IsPointOnEdgeOfRectangle(rectangle, zoomedOutMapPos)) {
				if (selectedRectangleIndex != static_cast<int>(i)) {
					ClearShapeSelection();
					selectedRectangleIndex = i;
					zoomedOut.rectangles->SetColor(kZoomedOutSelectedShapeColor());
					zoomedOutClickAction = MapState::ClickAction::SelectShape;
					break;
				}
			}
		}

		// Check for selecting a hexagram.
		for (size_t i = 0; i < zoomedOut.hexagrams->GetCount(); ++i) {
			const UIHexagram &hexagram = zoomedOut.hexagrams->Get(i);
			if (IsPointOnEdgeOfHexagram(hexagram, zoomedOutMapPos)) {
				if (selectedHexagramIndex != static_cast<int>(i)) {
					ClearShapeSelection();
					selectedHexagramIndex = i;
					zoomedOut.hexagrams->SetColor(kZoomedOutSelectedShapeColor());
					zoomedOutClickAction = MapState::ClickAction::SelectShape;
					break;
				}
			}
		}
	}

	// This isn't frequently used, but right-clicking actually de-selects the current shape.
	if (gInputManager->IsMouseButtonLeadingEdge(InputManager::MouseButton::Right)) {
		ClearShapeSelection();
	}

	// We have a selected shape. See if we're hovering it and change the cursor if so.
	bool moveShapeCursor = false;
	bool resizeShapeCursor = false;
	bool rotateShapeCursor = false;
	if (IsAnyShapeSelected()) {
		if (selectedCircleIndex >= 0) {
			const Circle &circle = zoomedOut.circles->Get(selectedCircleIndex);
			Math::Vector2d edgePoint = circle.GetClosestSurfacePoint(zoomedOutMapPos);
			if ((edgePoint - zoomedOutMapPos).getSquareMagnitude() < 2.5f * 2.5f || zoomedOutClickAction == MapState::ClickAction::ResizeShape) {
				resizeShapeCursor = true;

			} else if (circle.ContainsPoint(zoomedOutMapPos) || zoomedOutClickAction == MapState::ClickAction::MoveShape) {
				moveShapeCursor = true;
			}
		} else if (selectedRectangleIndex >= 0) {
			const UIRectangle &rectangle = zoomedOut.rectangles->Get(selectedRectangleIndex);
			if (IsPointOnEdgeOfRectangle(rectangle, zoomedOutMapPos)) {
				resizeShapeCursor = true;

				// You are only allowed to resize the rectangle before Aries is complete.
				if (gGameProgress->GetFlag("Aries")) {
					resizeShapeCursor = false;
				}
			} else if (IsPointInsideRectangle(rectangle, zoomedOutMapPos)) {
				moveShapeCursor = true;

				// You are only allowed to move the rectangle before Aries is complete.
				if (gGameProgress->GetFlag("Aries")) {
					moveShapeCursor = false;
				}
			} else {
				rotateShapeCursor = true;
			}
		} else if (selectedHexagramIndex >= 0) {
			const UIHexagram &hexagram = zoomedOut.hexagrams->Get(selectedHexagramIndex);
			if (IsPointOnEdgeOfHexagram(hexagram, zoomedOutMapPos)) {
				resizeShapeCursor = true;
			} else if ((zoomedOutMapPos - hexagram.center).getSquareMagnitude() < hexagram.radius * hexagram.radius) {
				moveShapeCursor = true;
			} else {
				rotateShapeCursor = true;
			}
		}
	}

	if (resizeShapeCursor || zoomedOutClickAction == MapState::ClickAction::ResizeShape) {
		gCursorManager->UseCustomCursor(gAssetManager->LoadAsset<Cursor>("C_DRAGRESIZED1.CUR"), 1);
	} else if (moveShapeCursor || zoomedOutClickAction == MapState::ClickAction::MoveShape) {
		gCursorManager->UseCustomCursor(gAssetManager->LoadAsset<Cursor>("C_DRAGMOVE.CUR"), 1);
	} else if (rotateShapeCursor || zoomedOutClickAction == MapState::ClickAction::RotateShape) {
		gCursorManager->UseCustomCursor(gAssetManager->LoadAsset<Cursor>("C_TURNRIGHT.CUR"), 1);
	} else {
		gCursorManager->UseDefaultCursor();
	}

	// Upon clicking the left mouse button, we commit to a certain action until the mouse button is later released.
	if (gInputManager->IsMouseButtonLeadingEdge(InputManager::MouseButton::Left) && zoomedOutClickAction == MapState::ClickAction::None) {
		if (moveShapeCursor) {
			zoomedOutClickAction = MapState::ClickAction::MoveShape;
		} else if (resizeShapeCursor) {
			zoomedOutClickAction = MapState::ClickAction::ResizeShape;
		} else if (rotateShapeCursor) {
			zoomedOutClickAction = MapState::ClickAction::RotateShape;
		} else {
			zoomedOutClickAction = MapState::ClickAction::FocusMap;
		}

		zoomedOutClickActionPos = zoomedOutMapPos;
		if (selectedCircleIndex >= 0) {
			zoomedOutClickShapeCenter = zoomedOut.circles->Get(selectedCircleIndex).center;
		}
		if (selectedRectangleIndex >= 0) {
			zoomedOutClickShapeCenter = zoomedOut.rectangles->Get(selectedRectangleIndex).center;
		}
		if (selectedHexagramIndex >= 0) {
			zoomedOutClickShapeCenter = zoomedOut.hexagrams->Get(selectedHexagramIndex).center;
		}
	}

	if (gInputManager->IsMouseButtonPressed(InputManager::MouseButton::Left)) {
		if (zoomedOutClickAction == MapState::ClickAction::MoveShape) {
			if (selectedCircleIndex >= 0) {
				Circle zoomedOutCircle = zoomedOut.circles->Get(selectedCircleIndex);

				Math::Vector2d expectedOffset = zoomedOutClickShapeCenter - zoomedOutClickActionPos;
				zoomedOutCircle.center = zoomedOutMapPos + expectedOffset;

				zoomedOut.circles->Clear();
				zoomedOut.circles->Add(zoomedOutCircle.center, zoomedOutCircle.radius);

				zoomedIn.circles->Clear();
				zoomedIn.circles->Add(ToZoomedInPoint(zoomedOutCircle.center), ToZoomedInDistance(zoomedOutCircle.radius));
			}
			if (selectedRectangleIndex >= 0) {
				UIRectangle zoomedOutRectangle = zoomedOut.rectangles->Get(selectedRectangleIndex);

				Math::Vector2d expectedOffset = zoomedOutClickShapeCenter - zoomedOutClickActionPos;
				zoomedOutRectangle.center = zoomedOutMapPos + expectedOffset;

				zoomedOut.rectangles->Clear();
				zoomedOut.rectangles->Add(zoomedOutRectangle.center, zoomedOutRectangle.size, zoomedOutRectangle.angle);

				zoomedIn.rectangles->Clear();
				zoomedIn.rectangles->Add(ToZoomedInPoint(zoomedOutRectangle.center),
										 ToZoomedInPoint(zoomedOutRectangle.size),
										 zoomedOutRectangle.angle);
			}
			if (selectedHexagramIndex >= 0) {
				UIHexagram zoomedOutHexagram = zoomedOut.hexagrams->Get(selectedHexagramIndex);

				Math::Vector2d expectedOffset = zoomedOutClickShapeCenter - zoomedOutClickActionPos;
				zoomedOutHexagram.center = zoomedOutMapPos + expectedOffset;

				zoomedOut.hexagrams->Clear();
				zoomedOut.hexagrams->Add(zoomedOutHexagram.center, zoomedOutHexagram.radius, zoomedOutHexagram.angle);

				zoomedIn.hexagrams->Clear();
				zoomedIn.hexagrams->Add(ToZoomedInPoint(zoomedOutHexagram.center), ToZoomedInDistance(zoomedOutHexagram.radius), zoomedOutHexagram.angle);
			}
		} else if (zoomedOutClickAction == MapState::ClickAction::ResizeShape) {
			if (selectedCircleIndex >= 0) {
				Circle zoomedOutCircle = zoomedOut.circles->Get(selectedCircleIndex);
				zoomedOutCircle.radius = (zoomedOutCircle.center - zoomedOutMapPos).getMagnitude();
				zoomedOut.circles->Clear();
				zoomedOut.circles->Add(zoomedOutCircle.center, zoomedOutCircle.radius);

				zoomedIn.circles->Clear();
				zoomedIn.circles->Add(ToZoomedInPoint(zoomedOutCircle.center), ToZoomedInDistance(zoomedOutCircle.radius));
			}
			if (selectedRectangleIndex >= 0) {
				UIRectangle zoomedOutRectangle = zoomedOut.rectangles->Get(selectedRectangleIndex);

				Math::Vector2d mouseMoveOffset = zoomedOutMapPos - zoomedOutClickActionPos;
				Math::Vector2d centerToPos = zoomedOutMapPos - zoomedOutRectangle.center;

				float distChange = mouseMoveOffset.getMagnitude();
				if (Math::Vector2d::dotProduct(mouseMoveOffset, centerToPos) < 0) {
					distChange *= -1.0f;
				}
				zoomedOutClickActionPos = zoomedOutMapPos;

				zoomedOutRectangle.size.setX(zoomedOutRectangle.size.getX() + distChange);
				zoomedOutRectangle.size.setY(zoomedOutRectangle.size.getY() + distChange);

				zoomedOut.rectangles->Clear();
				zoomedOut.rectangles->Add(zoomedOutRectangle.center, zoomedOutRectangle.size, zoomedOutRectangle.angle);

				zoomedIn.rectangles->Clear();
				zoomedIn.rectangles->Add(ToZoomedInPoint(zoomedOutRectangle.center),
										 ToZoomedInPoint(zoomedOutRectangle.size),
										 zoomedOutRectangle.angle);
			}
			if (selectedHexagramIndex >= 0) {
				UIHexagram zoomedOutHexagram = zoomedOut.hexagrams->Get(selectedHexagramIndex);

				Math::Vector2d mouseMoveOffset = zoomedOutMapPos - zoomedOutClickActionPos;
				Math::Vector2d centerToPos = zoomedOutMapPos - zoomedOutHexagram.center;

				float distChange = mouseMoveOffset.getMagnitude();
				if (Math::Vector2d::dotProduct(mouseMoveOffset, centerToPos) < 0) {
					distChange *= -1.0f;
				}
				zoomedOutClickActionPos = zoomedOutMapPos;

				zoomedOutHexagram.radius += distChange;

				zoomedOut.hexagrams->Clear();
				zoomedOut.hexagrams->Add(zoomedOutHexagram.center, zoomedOutHexagram.radius, zoomedOutHexagram.angle);

				zoomedIn.hexagrams->Clear();
				zoomedIn.hexagrams->Add(ToZoomedInPoint(zoomedOutHexagram.center), ToZoomedInDistance(zoomedOutHexagram.radius), zoomedOutHexagram.angle);
			}
		} else if (zoomedOutClickAction == MapState::ClickAction::RotateShape) {
			if (selectedRectangleIndex >= 0) {
				UIRectangle zoomedOutRectangle = zoomedOut.rectangles->Get(selectedRectangleIndex);

				Math::Vector2d prevCenterToMouse = MathUtil::Normalized(zoomedOutClickActionPos - zoomedOutClickShapeCenter);
				Math::Vector2d centerToMouse = MathUtil::Normalized(zoomedOutMapPos - zoomedOutClickShapeCenter);
				zoomedOutClickActionPos = zoomedOutMapPos;

				float angle = MathUtil::Acos(Math::Vector2d::dotProduct(prevCenterToMouse, centerToMouse));
				Math::Vector3d cross = Math::Vector3d::crossProduct(prevCenterToMouse.toVector3d(), centerToMouse.toVector3d());
				if (cross.z() < 0) {
					angle *= -1.0f;
				}
				zoomedOutRectangle.angle += angle;

				zoomedOut.rectangles->Clear();
				zoomedOut.rectangles->Add(zoomedOutRectangle.center, zoomedOutRectangle.size, zoomedOutRectangle.angle);

				zoomedIn.rectangles->Clear();
				zoomedIn.rectangles->Add(ToZoomedInPoint(zoomedOutRectangle.center),
										 ToZoomedInPoint(zoomedOutRectangle.size),
										 zoomedOutRectangle.angle);
			}
			if (selectedHexagramIndex >= 0) {
				UIHexagram zoomedOutHexagram = zoomedOut.hexagrams->Get(selectedHexagramIndex);

				Math::Vector2d prevCenterToMouse = MathUtil::Normalized(zoomedOutClickActionPos - zoomedOutClickShapeCenter);
				Math::Vector2d centerToMouse = MathUtil::Normalized(zoomedOutMapPos - zoomedOutClickShapeCenter);
				zoomedOutClickActionPos = zoomedOutMapPos;

				float angle = MathUtil::Acos(Math::Vector2d::dotProduct(prevCenterToMouse, centerToMouse));
				Math::Vector3d cross = Math::Vector3d::crossProduct(prevCenterToMouse.toVector3d(), centerToMouse.toVector3d());
				if (cross.z() < 0) {
					angle *= -1.0f;
				}
				zoomedOutHexagram.angle += angle;

				zoomedOut.hexagrams->Clear();
				zoomedOut.hexagrams->Add(zoomedOutHexagram.center, zoomedOutHexagram.radius, zoomedOutHexagram.angle);

				zoomedIn.hexagrams->Clear();
				zoomedIn.hexagrams->Add(ToZoomedInPoint(zoomedOutHexagram.center), ToZoomedInDistance(zoomedOutHexagram.radius), zoomedOutHexagram.angle);
			}
		} else if (zoomedOutClickAction == MapState::ClickAction::FocusMap) {
			Math::Vector2d zoomedInMapPos = ToZoomedInPoint(zoomedOutMapPos);

			// The zoomed in view should center on the zoomed in pos.
			Math::Vector2d halfViewSize(MapView::kZoomedInMapViewWidth * 0.5f, MapView::kZoomedInMapViewHeight * 0.5f);
			Rect zoomedInRect(zoomedInMapPos - halfViewSize, zoomedInMapPos + halfViewSize);

			// Make sure the zoomed in rect is within the bounds of the map.
			Math::Vector2d zoomedInRectMin = zoomedInRect.GetMin();
			Math::Vector2d zoomedInRectMax = zoomedInRect.GetMax();
			if (zoomedInRectMin.getX() < 0) {
				zoomedInRect.x += ABS(zoomedInRectMin.getX());
			}
			if (zoomedInRectMin.getY() < 0) {
				zoomedInRect.y += ABS(zoomedInRectMin.getY());
			}
			if (zoomedInRectMax.getX() >= kZoomedInMapSize) {
				zoomedInRect.x -= (zoomedInRectMax.getX() - kZoomedInMapSize);
			}
			if (zoomedInRectMax.getY() >= kZoomedInMapSize) {
				zoomedInRect.y -= (zoomedInRectMax.getY() - kZoomedInMapSize);
			}

			// Position the map based on the zoomed in rect.
			zoomedIn.mapImage->GetRectTransform()->SetAnchoredPosition(-zoomedInRect.GetMin());
		}
	}
}

void MapState::OnPersist(PersistState &ps) {
	ps.Xfer(zoomedOut);
	ps.Xfer(zoomedIn);
}

} // namespace GK3
