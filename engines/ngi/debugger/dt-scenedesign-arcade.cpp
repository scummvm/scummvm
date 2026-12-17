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

// The provider of the arcade scenes (CScene of lostpilots and vladimir): objects with a
// region, ODE bodies

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/gfx.h"
#include "ngi/statics.h"
#include "ngi/aw/lostpilots/classes.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/lostpilots/physics.h"
#include "ngi/aw/vladimir/framework.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-scenedesign-data.h"

namespace NGI {
namespace DT {

namespace {

using namespace Lostpilots;

const double kMeterToPixel = kPixelsPerMeter;

CScene *currentScene() {
	CProject *project = getProject();

	if (!project)
		return nullptr;

	return dynamic_cast<CScene *>(project->getCurrentSceneEntry());
}

Common::String className(const CSerializable *object) {
	const ClassInfo *info = object->getRuntimeClass();

	return info && info->name ? info->name : "?";
}

SceneShape regionRect(const CGameObject *object) {
	const WinRect rect = object->_region.getBoundsRect();

	return SceneShape::rect(rect.left, rect.top, rect.right, rect.bottom);
}

SceneLayer layerOf(CGameObject *object) {
	if (dynamic_cast<CLadder *>(object))
		return kSdLadder;

	if (dynamic_cast<CScrollBinder *>(object) || dynamic_cast<CScrollBindingZone *>(object) || dynamic_cast<CScrollBindingController *>(object))
		return kSdScroll;

	if (dynamic_cast<CAwPicture *>(object))
		return kSdPicture;

	if (dynamic_cast<CVisibleObject *>(object))
		return kSdAnimation;

	return kSdTrigger;
}

void describeObject(SceneElement &element, CGameObject *object) {
	element._id = object->_id;
	element._name = toUtf8(object->_name);
	element._shape = regionRect(object);
	element._z = object->_region.getZ();
	element._hasZ = true;
	element._flags = object->_flags;
	element._flagsText = Common::String::format("0x%x", object->_flags);

	const CFloatPoint origin = object->_region.getOrigin();

	element.detail("origin %g, %g, %g  local rectangle %g, %g, %g, %g", origin._x, origin._y, origin._z, object->_region._data._left, object->_region._data._top,
		object->_region._data._right, object->_region._data._bottom);

	if (CVisibleObject *visible = dynamic_cast<CVisibleObject *>(object))
		element.detail("picture id %d, shown %d", visible->_idVis, visible->_visibleFlag);

	if (CAwPicture *picture = dynamic_cast<CAwPicture *>(object)) {
		// the region of a picture may be empty: the place is then that of its tiles or texture
		if (element._shape._kind == SceneShape::kRect && element._shape._points[1].x <= element._shape._points[0].x) {
			if (picture->_useDirectX && !picture->_tiles.empty()) {
				float left = 1e9f;
				float top = 1e9f;
				float right = -1e9f;
				float bottom = -1e9f;

				for (uint i = 0; i < picture->_tiles.size(); i++) {
					const DxTile &tile = picture->_tiles[i];

					left = MIN<float>(left, origin._x + tile._x);
					top = MIN<float>(top, origin._y + tile._y);
					right = MAX<float>(right, origin._x + tile._x + tile._width);
					bottom = MAX<float>(bottom, origin._y + tile._y + tile._height);
				}

				element._shape = SceneShape::rect(left, top, right, bottom);
			} else if (picture->_texture) {
				const WinPoint topLeft = picture->_region.getTopLeft();
				const Dims size = picture->_texture->getDimensions();

				element._shape = SceneShape::rect(topLeft.x, topLeft.y, topLeft.x + size.x, topLeft.y + size.y);
			}
		}

		element.detail("file \"%s\", %s, %u tiles%s", picture->_file.c_str(), picture->_useDirectX ? "tiles" : "texture", picture->_tiles.size(), picture->_texture ? ", loaded" : "");
	}

	if (CAnimatedObject *animated = dynamic_cast<CAnimatedObject *>(object)) {
		element.detail("movement %d, frame %d, statics %d%s, queue %d", animated->_curMoveId, animated->_curFrame, animated->_curStaticsId, animated->_cycled ? ", cycled" : "", animated->_queueId);
		element.detail("offset %d, %d, ani %s", animated->_offX, animated->_offY, animated->_ani ? "yes" : "none");
	}
}

void describePhysics(SceneDesign &design, CPhysicalObject *object) {
	PhysGeom *geom = object->_geom;

	if (!geom)
		return;

	// a transform geom (class 6) holds the real one, as the character code reads it
	const bool wrapped = odeGeomGetClass(geom) == 6;

	if (wrapped)
		geom = odeGeomTransformGetGeom(geom);

	const double *position = geom ? odeGeomGetPosition(geom) : nullptr;

	if (!position)
		return;

	SceneElement &element = design.add(kSdPhysics, "ODE geom");

	element._id = object->_id;
	element._name = toUtf8(object->_name);
	element._flags = object->_flags;

	const double px = position[0] * kMeterToPixel;
	const double py = position[1] * kMeterToPixel;
	const int geomClass = odeGeomGetClass(geom);

	if (dynamic_cast<CLine *>(object)) {
		double line[3] = { 0, 0, 0 };

		dxLine_get(geom, line);
		element._kind = "ODE line (dxLine)";
		element._shape = SceneShape::line(px, py, px + line[0] * kMeterToPixel, py + line[1] * kMeterToPixel);
		element.detail("one way line from %g, %g, size %g, %g, thickness %g px", px, py, line[0] * kMeterToPixel, line[1] * kMeterToPixel, dxLine_getThickness(geom) * kMeterToPixel);
	} else if (geomClass == kGeomBox) {
		double lengths[3] = { 0, 0, 0 };

		odeGeomBoxGetLengths(geom, lengths);
		element._kind = wrapped ? "ODE box (transform)" : "ODE box";
		element._shape = SceneShape::rect(px - lengths[0] * kMeterToPixel * 0.5, py - lengths[1] * kMeterToPixel * 0.5, px + lengths[0] * kMeterToPixel * 0.5, py + lengths[1] * kMeterToPixel * 0.5);
		element.detail("box centre %g, %g, size %g x %g px (%g x %g m)", px, py, lengths[0] * kMeterToPixel, lengths[1] * kMeterToPixel, lengths[0], lengths[1]);
	} else if (geomClass == kGeomSphere) {
		const double radius = odeGeomSphereGetRadius(geom) * kMeterToPixel;

		element._kind = wrapped ? "ODE sphere (transform)" : "ODE sphere";
		element._shape = SceneShape::circle(px, py, radius);
		element.detail("sphere centre %g, %g, radius %g px", px, py, radius);
	} else {
		element._kind = "ODE geom (class)";
		element._shape = SceneShape::point(px, py);
		element.detail("geom class %d at %g, %g (no shape reader for this class)", geomClass, px, py);
	}

	element.detail("category bits 0x%x, collide bits 0x%x%s", object->_categoryBits, object->_collideBits, object->_gravityOff ? ", no gravity" : "");

	if (object->_body) {
		const double *velocity = odeBodyGetLinearVel(object->_body);

		element.detail("body %s, velocity %g, %g m/s", odeBodyIsEnabled(object->_body) ? "enabled" : "disabled", velocity[0], velocity[1]);
	} else {
		element.detail("no body");
	}
}

} // End of anonymous namespace

uint64 sceneFamilyArcadeKey() {
	CScene *scene = currentScene();

	if (!scene)
		return 0;

	return (static_cast<uint64>(static_cast<uint16>(scene->_id)) << 48) ^ static_cast<uint64>(reinterpret_cast<uintptr_t>(scene) & 0xFFFFFFFFFFFFULL);
}

bool sceneFamilyArcadeCamera(Common::Rect &screen, Common::Point &toScreen) {
	CScene *scene = currentScene();

	if (!scene)
		return false;

	toScreen = Common::Point();
	screen = Common::Rect(scene->_scroll.left, scene->_scroll.top, scene->_scroll.right, scene->_scroll.bottom);

	return true;
}

bool sceneFamilyArcadeCollect(SceneDesign &design) {
	CScene *scene = currentScene();

	if (!scene)
		return false;

	design._key = sceneFamilyArcadeKey();
	design._gid = g_ngi->getGameGID();
	design._sceneId = scene->_id;
	design._sceneName = toUtf8(scene->_name);
	design._family = "Arcade";
	design._width = scene->_sceneWidth;
	design._height = scene->_sceneHeight;
	sceneFamilyArcadeCamera(design._screen, design._toScreen);

	if (design._width <= 0)
		design._width = design._screen.right;

	if (design._height <= 0)
		design._height = design._screen.bottom;

	for (uint i = 0; i < scene->_children.size(); i++) {
		CGameObject *object = scene->_children[i];

		if (!object)
			continue;

		SceneElement &element = design.add(layerOf(object), "");

		describeObject(element, object);
		element._kind = className(object);

		CPhysicalObject *physical = dynamic_cast<CPhysicalObject *>(object);

		if (physical)
			describePhysics(design, physical);
	}

	CPhysicalObject *hero = scene->_hero;

	if (hero) {
		const WinRect rect = hero->_region.getBoundsRect();
		SceneElement &element = design.add(kSdHero, "Hero");

		element._id = hero->_id;
		element._name = toUtf8(hero->_name);
		element._kind = "Hero (" + className(hero) + ")";
		element._shape = SceneShape::point((rect.left + rect.right) * 0.5, (rect.top + rect.bottom) * 0.5);
		element.detail("hero %d, region %d, %d - %d, %d", hero->_id, rect.left, rect.top, rect.right, rect.bottom);

		design._hasHero = true;
		design._hero = SdPoint((rect.left + rect.right) * 0.5, (rect.top + rect.bottom) * 0.5);
	}

	SceneElement &screen = design.add(kSdCamera, "Screen");

	screen._name = "screen";
	screen._shape = SceneShape::rect(design._screen.left, design._screen.top, design._screen.right, design._screen.bottom);
	screen.detail("what the game shows: %d, %d, %d x %d", design._screen.left, design._screen.top, design._screen.width(), design._screen.height());

	design._notes.push_back(Common::String::format("scene class %s, repository %d, hero id %d", className(scene).c_str(), scene->_idRepo, scene->_heroId));
	design._notes.push_back(Common::String::format("children %u, visible %u, physical %u, grid %d x %d cells of %d x %d", scene->_children.size(), scene->_visible.size(),
		scene->_physObjects.size(), scene->_gridColumns, scene->_gridRows, scene->_cellWidth, scene->_cellHeight));

	Vladimir::CVladimirScene *level = dynamic_cast<Vladimir::CVladimirScene *>(scene);

	if (level)
		design._notes.push_back(Common::String::format("vladimir level: visible x %d, ground y %d, enemies left %d, attack descriptions %u", level->_topLeftX, level->_topLeftY,
			level->_enemiesLeft, level->_data.size()));

	return true;
}

namespace {

// the picture as the game draws it: the tiles of a DirectX picture, else the texture
void drawPicture(Graphics::ManagedSurface &target, CAwPicture *picture) {
	const CFloatPoint origin = picture->_region.getOrigin();

	if (picture->_useDirectX) {
		for (uint i = 0; i < picture->_tiles.size(); i++) {
			const DxTile &tile = picture->_tiles[i];

			if (!tile._texture || tile._texture->_pixels.empty())
				continue;

			Graphics::Surface view;

			view.init(tile._texture->_width, tile._texture->_height, tile._texture->_width * 4, const_cast<uint32 *>(tile._texture->_pixels.data()), dxFormat());
			target.blitFrom(view, Common::Rect(0, 0, MIN<int>(tile._texture->_width, tile._width), MIN<int>(tile._texture->_height, tile._height)),
				Common::Point(static_cast<int>(origin._x + tile._x), static_cast<int>(origin._y + tile._y)));
		}

		return;
	}

	if (!picture->_texture || !picture->_visibleFlag)
		return;

	const Bitmap *bitmap = picture->_texture->getPixelData();
	const WinPoint topLeft = picture->_region.getTopLeft();

	if (bitmap)
		sdBlitBitmap(target, *bitmap, topLeft.x, topLeft.y);
}

void drawAni(Graphics::ManagedSurface &target, AniObject *ani) {
	StaticPhase *phase = ani->currMovement() && ani->currMovement()->_curPhase ? static_cast<StaticPhase *>(ani->currMovement()->_curPhase) : static_cast<StaticPhase *>(ani->currStatics());

	if (!phase)
		return;

	const Bitmap *bitmap = phase->getTexture()->getPixelData();
	const Common::Point topLeft = ani->topLeft();

	if (bitmap)
		sdBlitBitmap(target, *bitmap, topLeft.x, topLeft.y);
}

} // End of anonymous namespace

bool sceneFamilyArcadeBackground(const SceneDesign &design, const SceneBackgroundOptions &options, Graphics::ManagedSurface &surface) {
	CScene *scene = currentScene();

	if (!scene || sceneFamilyArcadeKey() != design._key)
		return false;

	surface.create(design._width, design._height, Graphics::PixelFormat::createFormatRGBA32());
	surface.clear(0);

	// the order of the last draw of the game (the depth sort keeps it in the list)
	for (uint i = 0; i < scene->_visible.size(); i++) {
		CVisibleObject *visible = scene->_visible[i];

		if (!visible || ((visible->_flags & 0x1000000) && !options._hiddenPictures))
			continue;

		if (CAwPicture *picture = dynamic_cast<CAwPicture *>(visible))
			drawPicture(surface, picture);
		else if (options._animations) {
			if (CAnimatedObject *animated = dynamic_cast<CAnimatedObject *>(visible)) {
				if (animated->_ani)
					drawAni(surface, animated->_ani);
			}
		}
	}

	return true;
}

} // namespace DT
} // namespace NGI
