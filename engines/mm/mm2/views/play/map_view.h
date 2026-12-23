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

#ifndef MM_MM2_VIEWS_PLAY_MAP_VIEW_H
#define MM_MM2_VIEWS_PLAY_MAP_VIEW_H

#include "common/array.h"
#include "graphics/views/view.h"
#include "mm/mm2/gfx/images.h"

namespace MM {
namespace MM2 {
namespace Views {

class MapView : public Graphics::Views::UIElement {
public:
	MapView(Graphics::Views::UIElement *parent) : Graphics::Views::UIElement("MapView", parent) {}

	void advanceSprites();

	void clearSceneResources();

	void draw() override;

	void drawAutomapPanel();

	void drawAutomapTile(int image, int x, int y);

	bool drawTerrainImage(byte image, byte frame);

	bool loadOutdoorTerrain();

	bool loadSceneResources(byte type);

	bool loadStartingScene(byte type);

	void prepareScene();

	void redrawView();

	bool reloadResources();

private:
	enum class Paint { none, scene, sprites };
	Paint _paint = Paint::none;
	byte _spriteFrame = 0;
	struct QueuedSprite { int image, x, y; };
	Common::Array<QueuedSprite> _spriteQueue;
	Gfx::ImageResource _sky, _floor, _walls, _animation, _automap, _terrain;
	Gfx::ImageResource _outdoorImages[3];
	const Gfx::ImageFrame *_floorFrame = nullptr;

	void drawDirection();

	void drawFrame(const Gfx::ImageResource &resource, int image, int x, int y);

	bool drawOutdoorScene();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
