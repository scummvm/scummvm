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


#include "common/debug.h"

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-animations-data.h"

namespace NGI {
namespace DT {

namespace {

// a movement of the object with more than three phases, null when there is none
Movement *longMovement(AniObject *ani) {
	for (uint i = 0; i < ani->_movements.size(); i++) {
		if (ani->_movements[i]->_phases.size() > 3 && !ani->_movements[i]->_currMovement)
			return ani->_movements[i];
	}

	return nullptr;
}

// AniObject_update (41C5A0): the step point is taken only up to the current frame
void testStepPoint(AniObject *ani, Movement *movement) {
	const int savedFlags = ani->_flags;
	const int savedCounter = ani->_counter;
	const int savedQueue = ani->_messageQueueId;

	for (int variant = 0; variant < 2; variant++) {
		ani->setCurMovement(movement);
		movement->gotoFirstFrame();
		movement->_counter = movement->_loopDelay;
		ani->_flags = (ani->_flags & ~0x22) | 1;
		ani->_counter = 0;
		ani->_messageQueueId = 0;
		ani->_stepArray.clear();

		PointList points;

		for (int i = 0; i < 8; i++)
			points.push_back(Common::Point(i, 0));

		ani->_stepArray.insertPoints(points);

		// variant 0: three points are taken before the first phase, variant 1: one
		const int taken = variant == 0 ? 3 : 1;

		for (int i = 0; i < taken; i++)
			ani->_stepArray.gotoNextPoint();

		const int before = ani->_stepArray.getCurrPointIndex();

		ani->updateAnimation(1000);

		const int after = ani->_stepArray.getCurrPointIndex();
		const int frame = ani->currMovement() ? ani->currMovement()->_curFrame : -1;

		debug("DT lostpilots step-point variant %d index %d frame %d after %d", variant, before, frame, after);
		debug("DT lostpilots step-point variant %d %s", variant, after == (variant == 0 ? before : before + 1) ? "ok" : "FAIL");

		ani->stopMovement();
		ani->setCurMovement(nullptr);
	}

	ani->_flags = savedFlags;
	ani->_counter = savedCounter;
	ani->_messageQueueId = savedQueue;
	ani->_stepArray.clear();
}

uint32 drawSum(AniObject *ani, double scale) {
	Graphics::ManagedSurface &screen = g_ngi->_backgroundSurface;

	screen.fillRect(Common::Rect(0, 0, screen.w, screen.h), 0);
	ani->_scale = scale;
	ani->renderScaled(0);

	return AnimData::checksum(screen);
}

// AniObject_render (41C8E0): the object is drawn without the scale
void testRenderScale(AniObject *ani) {
	Statics *statics = ani->getStatic(ani->getStaticsId());

	if (!statics) {
		debug("DT lostpilots render-scale no statics");

		return;
	}

	ani->setCurMovement(nullptr);
	ani->setPos(200, 200);

	const double saved = ani->_scale;
	Graphics::ManagedSurface &screen = g_ngi->_backgroundSurface;

	screen.fillRect(Common::Rect(0, 0, screen.w, screen.h), 0);

	const uint32 blank = AnimData::checksum(screen);
	const uint32 plain = drawSum(ani, 1.0);
	const uint32 scaled = drawSum(ani, 0.5);

	debug("DT lostpilots render-scale drawn %s same %s", plain != blank ? "yes" : "no", plain == scaled ? "ok" : "FAIL");

	ani->_scale = saved;
	screen.fillRect(Common::Rect(0, 0, screen.w, screen.h), 0);
}

// GridObject_loadFromXml (423680): the comment is the name of the object
void testGridName() {
	GameVar *node = Popovich::GameVar_createInt("GRIDOBJECT", 0);

	node->setAttrAsInt("id", 77);
	node->setAttrAsString("szComment", "grid comment");
	node->setAttrAsInt("ptPosX", 10);
	node->setAttrAsInt("ptPosY", 20);
	node->setAttrAsInt("csCellX", 5);
	node->setAttrAsInt("csCellY", 5);
	node->setAttrAsInt("nXCells", 2);
	node->setAttrAsInt("nDataSize", 4);

	Popovich::GridObject grid;

	grid.loadFromVar(node);

	debug("DT lostpilots grid-name id %d name '%s' %s", grid._id, grid._title.c_str(), grid._title == "grid comment" ? "ok" : "FAIL");

	delete node;
}

// a picture that counts how often it is drawn
class CountingPicture : public PictureObject {
public:
	int _drawn = 0;

	void render(Common::Point) override {
		_drawn++;
	}
};

// Scene_draw (426070, 42DA20): after an ani of the priority -1 the last layer is drawn up to -2
void testAniPriority() {
	Scene scene;
	CountingPicture *picture = new CountingPicture;

	picture->_picture = new Texture(new Bitmap);
	picture->_flags = 4;
	picture->_z = 5;
	scene._pictureObjects.push_back(picture);

	AniObject *ani = new AniObject;

	ani->_flags = 0;
	ani->_z = -1;
	scene._renderableAnis.push_back(ani);
	scene._aniObjects.push_back(ani);

	scene.drawObjects();

	debug("DT engine2005 priority picture drawn %d %s", picture->_drawn, picture->_drawn == 1 ? "ok" : "FAIL");
}

// Texture_render (42AA20, 422C20): the style 1 (flip) draws nothing
void testFlipStyle(Scene *scene) {
	Graphics::ManagedSurface &screen = g_ngi->_backgroundSurface;
	Texture *texture = nullptr;

	for (uint i = 0; i < scene->_pictureObjects.size() && !texture; i++) {
		PictureObject *picture = scene->_pictureObjects[i];

		if (picture->_picture && picture->_picture->getDimensions().x > 0 && picture->_picture->getDimensions().y > 0 && picture->_picture->getDimensions().y < 200)
			texture = picture->_picture;
	}

	if (!texture) {
		debug("DT engine2005 flip no texture");

		return;
	}

	const int x = g_ngi->_sceneRect.left;
	const int y = g_ngi->_sceneRect.top;

	screen.fillRect(Common::Rect(0, 0, screen.w, screen.h), 0);

	const uint32 blank = AnimData::checksum(screen);

	texture->render(x, y + 30 + texture->getDimensions().y, 0, 0);

	const uint32 plain = AnimData::checksum(screen);

	screen.fillRect(Common::Rect(0, 0, screen.w, screen.h), 0);

	texture->render(x, y, 1, 0);

	const uint32 flipped = AnimData::checksum(screen);

	debug("DT engine2005 flip picture drawn %s style 1 %s", plain != blank ? "yes" : "no", flipped == blank ? "ok" : "FAIL");

	screen.fillRect(Common::Rect(0, 0, screen.w, screen.h), 0);
}

} // End of anonymous namespace

// the 200502 and 200601 engine pieces (popovich, lostpilots)
void selfTestEngine2005() {
	if (!g_ngi->usesEngine2005())
		return;

	testAniPriority();

	Scene *scene = g_ngi->_currentScene;

	if (!scene) {
		debug("DT engine2005 no scene");

		return;
	}

	testFlipStyle(scene);

	debug("DT engine2005 done");
}

void selfTestLostpilots() {
	if (!g_ngi->_game->hasRepositoryScenes() || !g_ngi->usesEngine2006())
		return;

	Scene *scene = awRepositoryScene(300);
	AniObject *ani = nullptr;
	Movement *movement = nullptr;

	if (scene) {
		for (uint i = 0; i < scene->_aniObjects.size() && !movement; i++) {
			ani = scene->_aniObjects[i];
			movement = longMovement(ani);
		}
	}

	if (!ani || !movement) {
		debug("DT lostpilots no animation with a long movement");

		return;
	}

	debug("DT lostpilots object %d movement %d phases %u", ani->_id, movement->_id, movement->_phases.size());

	testStepPoint(ani, movement);
	testRenderScale(ani);
	testGridName();

	debug("DT lostpilots done");
}

} // End of namespace DT
} // End of namespace NGI
