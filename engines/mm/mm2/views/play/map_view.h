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

/**
 * Draws the first-person scene and automap from the party's current view of the map.
 */
class MapView : public Graphics::Views::UIElement {
public:
	/**
	 * Attach the first-person scene to the supplied parent in the view tree.
	 */
	MapView(Graphics::Views::UIElement *parent) : Graphics::Views::UIElement("MapView", parent) {}

	/**
	 * Paint the queued sprites with the current animation frame, cycle frames one through three
	 * and present the display.
	 */
	void advanceSprites();

	/**
	 * Release map-specific images and discard queued sprites and the cached floor frame, retaining
	 * the shared sky.
	 */
	void clearSceneResources();

	/**
	 * Consume the pending paint request. A sprite pass reuses the queue; a scene pass rebuilds it
	 * or displays darkness instead.
	 */
	void draw() override;

	/**
	 * Draw five by five cells around the party, revealing terrain with Eagle Eye outdoors or
	 * Wizard Eye indoors.
	 */
	void drawAutomapPanel();

	/**
	 * Draw an indexed frame from the current automap resource at the given pixel position.
	 */
	void drawAutomapTile(int image, int x, int y);

	/**
	 * Release the previous monster display and show the script's picture and frame at pixel (64,
	 * 32). Report load or drawing failure.
	 */
	bool drawTerrainImage(byte image, byte frame);

	/**
	 * Reuse matching terrain or load the map's outdoor image and update the resident resource
	 * handle. Return false if the required image cannot be read.
	 */
	bool loadOutdoorTerrain();

	/**
	 * Load indoor or outdoor image sets for the given map type. Require a usable floor frame
	 * before reporting success.
	 */
	bool loadSceneResources(byte type);

	/**
	 * Load the shared sky before acquiring the starting map's scene resources.
	 */
	bool loadStartingScene(byte type);

	/**
	 * Refresh the view state, select the back page and request a full scene pass.
	 */
	void prepareScene();

	/**
	 * Prepare and draw the first-person scene immediately on the back page.
	 */
	void redrawView();

	/**
	 * Reload the current map type's graphics and, for an outdoor map, its terrain set.
	 */
	bool reloadResources();

private:
	/**
	 * Amount of the first-person scene to repaint on the next draw.
	 */
	enum class Paint {
		none,   ///< No scene repaint requested.
		scene,  ///< Rebuild the first-person scene.
		sprites ///< Update only the queued animated sprites.
	};
	Paint _paint = Paint::none; ///< Whether the next draw rebuilds the scene or just its sprites.
	byte _spriteFrame = 0;      ///< Frame offset added to each queued animation image.

	/**
	 * One sprite awaiting the next paint of the first-person scene.
	 */
	struct QueuedSprite {
		int image; ///< Sprite identifier.
		int x;     ///< Horizontal drawing position.
		int y;     ///< Vertical drawing position.
	};
	Common::Array<QueuedSprite> _spriteQueue;     ///< Sprites to repaint at their saved scene positions.
	Gfx::ImageResource _sky;                      ///< Sky images for the current scene.
	Gfx::ImageResource _floor;                    ///< Floor images for the current scene.
	Gfx::ImageResource _walls;                    ///< Wall images selected from the visible cells.
	Gfx::ImageResource _animation;                ///< Animated scene sprites.
	Gfx::ImageResource _automap;                  ///< Tile and direction images used by the map displays.
	Gfx::ImageResource _terrain;                  ///< Terrain graphics for the current outdoor area.
	Gfx::ImageResource _outdoorImages[3];         ///< Additional outdoor image sets used when composing the view.
	const Gfx::ImageFrame *_floorFrame = nullptr; ///< Borrowed floor image for the current scene, cleared when resources change.

	/**
	 * Clear the upper sky area and plot the facing-dependent pattern in alternating text colors.
	 */
	void drawDirection();

	/**
	 * Draw the requested frame at window-relative pixel coordinates. A missing first-person sprite
	 * is fatal.
	 */
	void drawFrame(const Gfx::ImageResource &resource, int image, int x, int y);

	/**
	 * Compose outdoor sky, ground, terrain and overlapping objects by distance. Return false for
	 * missing required frames or invalid object resources.
	 */
	bool drawOutdoorScene();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
