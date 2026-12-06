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

#include "gk3/GK3/UI/Sidney/Analyze/MapView.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/Engine/Persistence/PersistState.h"
#include "gk3/Engine/UI/UIButton.h"
#include "gk3/Engine/UI/UICanvas.h"
#include "gk3/Engine/UI/Shapes/UICircles.h"
#include "gk3/Engine/UI/Shapes/UIGrids.h"
#include "gk3/Engine/UI/Shapes/UIHexagrams.h"
#include "gk3/Engine/UI/UIImage.h"
#include "gk3/Engine/UI/Shapes/UILines.h"
#include "gk3/Engine/UI/Shapes/UIPoints.h"
#include "gk3/Engine/UI/Shapes/UIRectangles.h"
#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Math/MatrixUtil.h"
#include "gk3/Engine/UI/UIUtil.h"

namespace GK3 {

namespace {
// The distance from a placed point to a solution point that is considered "close enough" to trigger the solution.
// For example, you must place 2 points to solve Aquarius, but the placed points don't need to be exact - just close enough.
const float kCloseToPointDist = 20.0f;
const float kCloseToPointDistSq = kCloseToPointDist * kCloseToPointDist;

// The colors of unselected shapes in both views.
Color32 kZoomedOutShapeColor() {
	return Color32(0, 255, 0, 255);
}
Color32 kZoomedInShapeColor() {
	return Color32(0, 255, 0, 192);
}

// The colors of locked grids in both views.
Color32 kZoomedInLockedGridColor() {
	return Color32(128, 128, 128, 192);
}
Color32 kZoomedOutLockedGridColor() {
	return Color32(128, 128, 128, 255);
}

// The colors of locked shapes in both views.
Color32 kZoomedInLockedShapeColor() {
	return Color32(0, 0, 255, 192);
}
Color32 kZoomedOutLockedShapeColor() {
	return Color32(0, 0, 255, 255);
}

// The colors of lines in both views.
Color32 kZoomedInLineColor() {
	return Color32(0, 0, 0, 192);
}
Color32 kZoomedOutLineColor() {
	return Color32(0, 0, 0, 255);
}
} // namespace

void MapView::Init(Actor *parent, bool zoomedIn) {
	// Create a root Actor that will contain the map (whether zoomed in or not).
	// This always has a button on it, which we use to detect mouse hover/click on the map.
	button = UI::CreateWidgetActor<UIButton>(zoomedIn ? "Zoomed In Map" : "Zoomed Out Map", parent);

	// Whether zoomed or not, both maps need a masked canvas, though for different reasons.
	// Zoomed in: needs a masked canvas so that only a portion of the large map image shows at one time.
	// Zoomed out: needs a mask image so shapes added to map don't render outside map image.
	UICanvas *mapCanvas = button->GetOwner()->AddComponent<UICanvas>(1);
	mapCanvas->SetMasked(true);

	if (zoomedIn) {
		// Set the size/position of the root actor within the analyze map screen.
		mapCanvas->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
		mapCanvas->GetRectTransform()->SetAnchoredPosition(9.0f, 73.0f);
		mapCanvas->GetRectTransform()->SetSizeDelta(kZoomedInMapViewWidth, kZoomedInMapViewHeight);

		// Create big background image at full size.
		// Note that only a portion is visible due to the parent's canvas masking.
		mapImage = UI::CreateWidgetActor<UIImage>("MapImage", mapCanvas);
		mapImage->SetTexture(gAssetManager->LoadAsset<Texture>("SIDNEYBIGMAP.BMP"), true);
		mapImage->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);

		// Add "the site" text.
		// Do this before shapes/grids, since it should draw under those things.
		{
			siteText[0] = UI::CreateWidgetActor<UIImage>("SiteText1", mapImage);
			siteText[0]->SetTexture(gAssetManager->LoadAsset<Texture>("MAPLG_THE.BMP"), true);
			siteText[0]->SetColor(Color32(255, 255, 255, 128));
			siteText[0]->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
			siteText[0]->GetRectTransform()->SetAnchoredPosition(804.0f, 1045.0f);
			siteText[0]->SetEnabled(false);

			siteText[1] = UI::CreateWidgetActor<UIImage>("SiteText2", mapImage);
			siteText[1]->SetTexture(gAssetManager->LoadAsset<Texture>("MAPLG_SITE.BMP"), true);
			siteText[1]->SetColor(Color32(255, 255, 255, 128));
			siteText[1]->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
			siteText[1]->GetRectTransform()->SetAnchoredPosition(777.0f, 989.0f);
			siteText[1]->SetEnabled(false);
		}

		// Add serpent images.
		// Again, before shapes/grids so they appear above it.
		{
			serpentImage = UI::CreateWidgetActor<UIImage>("Serpent", mapImage);
			serpentImage->SetTexture(gAssetManager->LoadAsset<Texture>("SERPENT.BMP"), true);
			serpentImage->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
			serpentImage->GetRectTransform()->SetAnchoredPosition(724.0f, 1159.0f);
			serpentImage->SetEnabled(false);
		}
	} else {
		// Position correctly in the analyze map screen.
		mapCanvas->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
		mapCanvas->GetRectTransform()->SetAnchoredPosition(289.0f, 55.0f);

		// For the zoomed out map, the whole map image is visible at all times.
		// So rather than making the map a child of the canvas, it can just be a component on the same actor.
		mapImage = button->GetOwner()->AddComponent<UIImage>();
		mapImage->SetTexture(gAssetManager->LoadAsset<Texture>("SIDNEYLITTLEMAP.BMP"), true);

		// Add "the site" text.
		// Do this before shapes/grids, since it should draw under those things.
		{
			siteText[0] = UI::CreateWidgetActor<UIImage>("SiteText1", mapImage);
			siteText[0]->SetTexture(gAssetManager->LoadAsset<Texture>("MAPSM_THE.BMP"), true);
			siteText[0]->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
			siteText[0]->GetRectTransform()->SetAnchoredPosition(198.0f, 257.0f);
			siteText[0]->SetEnabled(false);

			siteText[1] = UI::CreateWidgetActor<UIImage>("SiteText2", mapImage);
			siteText[1]->SetTexture(gAssetManager->LoadAsset<Texture>("MAPSM_SITE.BMP"), true);
			siteText[1]->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
			siteText[1]->GetRectTransform()->SetAnchoredPosition(191.0f, 242.0f);
			siteText[1]->SetEnabled(false);
		}

		// Add serpent images.
		// Again, before shapes/grids so they appear above it.
		{
			serpentImage = UI::CreateWidgetActor<UIImage>("Serpent", mapImage);
			serpentImage->SetTexture(gAssetManager->LoadAsset<Texture>("SERPLITMAP.BMP"), true);
			serpentImage->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
			serpentImage->GetRectTransform()->SetAnchoredPosition(178.0f, 290.0f);
			serpentImage->SetEnabled(false);
		}
	}

	// Create various shape renderers.
	// The main difference between the zoomed in and zoomed out maps are the colors used to render in some cases.

	// The render order here is based on the original game. From lowest to highest:
	// - Grids have lowest render priority.
	// - Then rectangles
	// - Then circles
	// - Then hexagrams
	// - Then lines
	// - Points render above everything else.

	// Create locked grids renderer.
	{
		lockedGrids = UI::CreateWidgetActor<UIGrids>("LockedGrids", mapImage);
		lockedGrids->SetColor(zoomedIn ? kZoomedInLockedGridColor() : kZoomedOutLockedGridColor());
		lockedGrids->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
	}

	// Create grids renderer.
	{
		grids = UI::CreateWidgetActor<UIGrids>("Grids", mapImage);
		grids->SetColor(zoomedIn ? kZoomedInShapeColor() : kZoomedOutShapeColor());
		grids->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
	}

	// Create locked rectangles renderer.
	{
		lockedRectangles = UI::CreateWidgetActor<UIRectangles>("LockedRectangles", mapImage);
		lockedRectangles->SetColor(zoomedIn ? kZoomedInLockedShapeColor() : kZoomedOutLockedShapeColor());
		lockedRectangles->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
	}

	// Create rectangles renderer.
	{
		rectangles = UI::CreateWidgetActor<UIRectangles>("Rectangles", mapImage);
		rectangles->SetColor(zoomedIn ? kZoomedInShapeColor() : kZoomedOutShapeColor());
		rectangles->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
	}

	// Create locked circles renderer.
	{
		lockedCircles = UI::CreateWidgetActor<UICircles>("LockedCircles", mapImage);
		lockedCircles->SetColor(zoomedIn ? kZoomedInLockedShapeColor() : kZoomedOutLockedShapeColor());
		lockedCircles->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
	}

	// Create circles renderer.
	{
		circles = UI::CreateWidgetActor<UICircles>("Circles", mapImage);
		circles->SetColor(zoomedIn ? kZoomedInShapeColor() : kZoomedOutShapeColor());
		circles->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
	}

	// Create locked hexagrams renderer.
	{
		lockedHexagrams = UI::CreateWidgetActor<UIHexagrams>("LockedHexagrams", mapImage);
		lockedHexagrams->SetColor(zoomedIn ? kZoomedInLockedShapeColor() : kZoomedOutLockedShapeColor());
		lockedHexagrams->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
	}

	// Create hexagrams renderer.
	{
		hexagrams = UI::CreateWidgetActor<UIHexagrams>("Hexagrams", mapImage);
		hexagrams->SetColor(zoomedIn ? kZoomedInShapeColor() : kZoomedOutShapeColor());
		hexagrams->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
	}

	// Create lines renderer.
	{
		lines = UI::CreateWidgetActor<UILines>("Lines", mapImage);
		lines->SetColor(zoomedIn ? kZoomedInLineColor() : kZoomedOutLineColor());
		lines->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
	}

	// Create locked points renderer.
	{
		lockedPoints = UI::CreateWidgetActor<UIPoints>("LockedPoints", mapImage);
		lockedPoints->SetColor(zoomedIn ? kZoomedInLockedShapeColor() : kZoomedOutLockedShapeColor());
		lockedPoints->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
	}

	// Create points renderer.
	{
		points = UI::CreateWidgetActor<UIPoints>("Points", mapImage);
		points->SetColor(zoomedIn ? kZoomedInShapeColor() : kZoomedOutShapeColor());
		points->GetRectTransform()->SetAnchor(AnchorPreset::BottomLeft);
	}
}

Math::Vector2d MapView::GetLocalMousePos() {
	// The mouse position is relative to the bottom-left corner of the screen. And it's in "world space."
	// First, convert mouse pos to the map's local space. This is necessary due to potential parent RectTransform scaling.
	Math::Vector2d localMousePos = MathUtil::ToVector2(MatrixUtil::TransformPoint(mapImage->GetRectTransform()->GetWorldToLocalMatrix(), gInputManager->GetMousePosition().toVector3d()));

	// Subtract min from mouse pos to get point relative to lower left corner of this rect.
	return localMousePos - mapImage->GetRectTransform()->GetRect().GetMin();
}

Math::Vector2d MapView::GetPlacedPointNearPoint(const Math::Vector2d &point, bool useLockedPoints) {
	// Iterate through points placed by the user.
	// Find one that is close enough to the desired point and return it.
	UIPoints *pts = useLockedPoints ? lockedPoints : points;
	for (size_t i = 0; i < pts->GetCount(); ++i) {
		const Math::Vector2d &placedPoint = pts->Get(i);
		if ((placedPoint - point).getSquareMagnitude() < kCloseToPointDistSq) {
			return placedPoint;
		}
	}

	// No point placed by user is near the passed in point - return Zero as a placeholder/default.
	return Math::Vector2d();
}

void MapView::ClearShapeSelection() {
	circles->SetColor(kZoomedOutShapeColor());
	rectangles->SetColor(kZoomedOutShapeColor());
	hexagrams->SetColor(kZoomedOutShapeColor());
}

void MapView::OnPersist(PersistState &ps) {
	// We *could* add OnPersist methods to the various UI classes, so we can save points/lines/etc.
	// However, I'm unsure if I want UI code to be closely coupled to the persistence code.
	// For now, I'll just manually save/load these UI classes here.

	// Points
	{
		Common::Array<Math::Vector2d> xferPoints;
		if (ps.isSaving()) {
			for (int i = 0; i < static_cast<int>(points->GetCount()); ++i) {
				xferPoints.push_back(points->Get(i));
			}
		}
		ps.Xfer(xferPoints);
		if (ps.isLoading()) {
			points->Clear();
			for (Math::Vector2d &p : xferPoints) {
				points->Add(p);
			}
		}
	}

	// Locked Points
	{
		Common::Array<Math::Vector2d> xferPoints;
		if (ps.isSaving()) {
			for (int i = 0; i < static_cast<int>(lockedPoints->GetCount()); ++i) {
				xferPoints.push_back(lockedPoints->Get(i));
			}
		}
		ps.Xfer(xferPoints);
		if (ps.isLoading()) {
			lockedPoints->Clear();
			for (Math::Vector2d &p : xferPoints) {
				lockedPoints->Add(p);
			}
		}
	}

	// Lines
	{
		Common::Array<Math::Line3d> xferLines;
		if (ps.isSaving()) {
			for (int i = 0; i < static_cast<int>(lines->GetCount()); ++i) {
				xferLines.push_back(lines->Get(i));
			}
		}
		ps.Xfer(xferLines);
		if (ps.isLoading()) {
			lines->Clear();
			for (Math::Line3d &ls : xferLines) {
				lines->Add(MathUtil::ToVector2(ls.begin()), MathUtil::ToVector2(ls.end()));
			}
		}
	}

	// Circles
	{
		Common::Array<Circle> xfer;
		if (ps.isSaving()) {
			for (int i = 0; i < static_cast<int>(circles->GetCount()); ++i) {
				xfer.push_back(circles->Get(i));
			}
		}
		ps.Xfer(xfer);
		if (ps.isLoading()) {
			circles->Clear();
			for (Circle &circle : xfer) {
				circles->Add(circle.center, circle.radius);
			}
		}
	}

	// Locked Circles
	{
		Common::Array<Circle> xfer;
		if (ps.isSaving()) {
			for (int i = 0; i < static_cast<int>(lockedCircles->GetCount()); ++i) {
				xfer.push_back(lockedCircles->Get(i));
			}
		}
		ps.Xfer(xfer);
		if (ps.isLoading()) {
			lockedCircles->Clear();
			for (Circle &circle : xfer) {
				lockedCircles->Add(circle.center, circle.radius);
			}
		}
	}

	// Rectangles
	{
		Common::Array<UIRectangle> xfer;
		if (ps.isSaving()) {
			for (int i = 0; i < static_cast<int>(rectangles->GetCount()); ++i) {
				xfer.push_back(rectangles->Get(i));
			}
		}
		ps.Xfer(xfer);
		if (ps.isLoading()) {
			rectangles->Clear();
			for (UIRectangle &rect : xfer) {
				rectangles->Add(rect.center, rect.size, rect.angle);
			}
		}
	}

	// Locked Rectangles
	{
		Common::Array<UIRectangle> xfer;
		if (ps.isSaving()) {
			for (int i = 0; i < static_cast<int>(lockedRectangles->GetCount()); ++i) {
				xfer.push_back(lockedRectangles->Get(i));
			}
		}
		ps.Xfer(xfer);
		if (ps.isLoading()) {
			lockedRectangles->Clear();
			for (UIRectangle &rect : xfer) {
				lockedRectangles->Add(rect.center, rect.size, rect.angle);
			}
		}
	}

	// Grids
	{
		Common::Array<UIGrid> xfer;
		if (ps.isSaving()) {
			for (int i = 0; i < static_cast<int>(grids->GetCount()); ++i) {
				xfer.push_back(grids->Get(i));
			}
		}
		ps.Xfer(xfer);
		if (ps.isLoading()) {
			grids->Clear();
			for (UIGrid &grid : xfer) {
				grids->Add(grid.center, grid.size, grid.angle, grid.divisions, grid.drawBorder);
			}
		}
	}

	// Locked Grids
	{
		Common::Array<UIGrid> xfer;
		if (ps.isSaving()) {
			for (int i = 0; i < static_cast<int>(lockedGrids->GetCount()); ++i) {
				xfer.push_back(lockedGrids->Get(i));
			}
		}
		ps.Xfer(xfer);
		if (ps.isLoading()) {
			lockedGrids->Clear();
			for (UIGrid &grid : xfer) {
				lockedGrids->Add(grid.center, grid.size, grid.angle, grid.divisions, grid.drawBorder);
			}
		}
	}

	// Hexagrams weren't added until version 2 of the save file.
	if (ps.getVersion() >= 2) {
		// Hexagrams
		{
			Common::Array<UIHexagram> xfer;
			if (ps.isSaving()) {
				for (int i = 0; i < static_cast<int>(hexagrams->GetCount()); ++i) {
					xfer.push_back(hexagrams->Get(i));
				}
			}
			ps.Xfer(xfer);
			if (ps.isLoading()) {
				hexagrams->Clear();
				for (UIHexagram &hexagram : xfer) {
					hexagrams->Add(hexagram.center, hexagram.radius, hexagram.angle);
				}
			}
		}

		// Locked Hexagrams
		{
			Common::Array<UIHexagram> xfer;
			if (ps.isSaving()) {
				for (int i = 0; i < static_cast<int>(lockedHexagrams->GetCount()); ++i) {
					xfer.push_back(lockedHexagrams->Get(i));
				}
			}
			ps.Xfer(xfer);
			if (ps.isLoading()) {
				lockedHexagrams->Clear();
				for (UIHexagram &hexagram : xfer) {
					lockedHexagrams->Add(hexagram.center, hexagram.radius, hexagram.angle);
				}
			}
		}
	}
}

} // namespace GK3
