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

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/scenes.h"

namespace NGI {

namespace Dobrynya {

namespace {

// The ids of the authors (gameobj.h)
enum {
	PIC_SC27_STONELIGHT = 5301,
	PIC_SC27_TABLE_1 = 5306,
	PIC_SC27_TABLE_2 = 5307,
	PIC_SC27_TABLE_3 = 5308,
	ANI_SC27_RAY0 = 5331,
	ANI_SC27_RAY1 = 5329,
	ANI_SC27_RAY2 = 5330,
	ANI_SC27_RAY3 = 5332,
	ANI_SC27_RAY4 = 5333,
	PIC_SC23_SCULL1_6 = 5359,
	PIC_SC23_SCULL2_2 = 5361,
	PIC_SC23_SCULL3_4 = 5363,
	PIC_SC27_LAMP = 5378,
	MSG_SC27_SHOW_RAY = 5374,
	MSG_SC27_HIDE_RAY = 5375,
	MSG_SC27_START_MIRACLE = 5376,
	QU_SC27_START_MIRACLE = 5377
};

// the logic variable Кусок_угля (piece of coal)
const char kVarKusokUglya[] = "\xCA\xF3\xF1\xEE\xEA_\xF3\xE3\xEB\xFF";

const int kRayCount = 5;

// the animation that has to be shown before the ray i (4829B2: the first entry is 65, no object of
// the scene), the ray (4829B4), the skull that has to be shown with it (4829C0)
const int kRayPrevious[kRayCount] = { 65, ANI_SC27_RAY0, ANI_SC27_RAY1, ANI_SC27_RAY2, ANI_SC27_RAY3 };
const int kRayAni[kRayCount] = { ANI_SC27_RAY0, ANI_SC27_RAY1, ANI_SC27_RAY2, ANI_SC27_RAY3, ANI_SC27_RAY4 };
const int kRaySkull[kRayCount] = { 0, PIC_SC23_SCULL1_6, PIC_SC23_SCULL2_2, PIC_SC23_SCULL3_4, 0 };

// the point of the ray (494BF8, set by the initialiser 40E880)
const int kRayPoint[kRayCount][2] = { { 512, 48 }, { 275, 271 }, { 378, 211 }, { 525, 251 }, { 398, 117 } };

// CSc27RayController (vtable 4829CC): the rays of the light puzzle
class Sc27RayController : public SceneObject {
public:
	// scene27_rayCtrl_handleMessage (40EC70)
	bool handleMessage(Command *cmd) override;

	// scene27_canShowRay (40ED00)
	static bool canShowRay(int index);
	// scene27_showRay (40ED70)
	static bool showRay(int index);
	// scene27_hideRay (40EE20)
	static bool hideRay(int index);
	// scene27_isMiracleReady (40EEE0)
	static bool isMiracleReady();
	// scene27_startMiracle (40EF30)
	static void startMiracle();
};

bool Sc27RayController::handleMessage(Command *cmd) {
	if (SceneObject::handleMessage(cmd) || cmd->_cmd != kCmdMessage)
		return false;

	switch (cmd->_messageNum) {
	case MSG_SC27_SHOW_RAY:
		if (canShowRay(cmd->_auxParam))
			showRay(cmd->_auxParam);

		return true;

	case MSG_SC27_HIDE_RAY:
		hideRay(cmd->_auxParam);

		return true;

	case MSG_SC27_START_MIRACLE:
		if (isMiracleReady())
			startMiracle();

		return true;

	default:
		return false;
	}
}

bool Sc27RayController::canShowRay(int index) {
	// guard: the original reads the tables with the index of the message
	if (index < 0 || index >= kRayCount)
		return false;

	Scene *scene = g_ngi->_currentScene;
	AniObject *ani = scene->findAniObjectByCopy(kRayPrevious[index], -1);

	if (!ani || !(ani->_flags & 4))
		return false;

	if (!kRaySkull[index])
		return true;

	PictureObject *skull = scene->findPictureObjectById(kRaySkull[index], 0);

	return skull && (skull->_flags & 4);
}

bool Sc27RayController::showRay(int index) {
	// guard: the original reads the tables with the index of the message
	if (index < 0 || index >= kRayCount)
		return false;

	Scene *scene = g_ngi->_currentScene;
	AniObject *ani = scene->findAniObjectByCopy(kRayAni[index], -1);

	if (!ani)
		return false;

	// guard: the original reads the id of the first movement without a test
	Movement *movement = ani->getMovementByIndex(1);
	const uint16 movementId = movement ? movement->_id : 0;

	ani->setPos(kRayPoint[index][0], kRayPoint[index][1]);
	ani->setFlags(ani->_flags | 4);
	ani->startMovement(movementId, g_ngi->_globalMessageQueueList->compact(), -1);

	if (index == 4) {
		PictureObject *lamp = scene->findPictureObjectById(PIC_SC27_LAMP, 0);

		if (lamp)
			lamp->_flags |= 4;
	}

	return true;
}

bool Sc27RayController::hideRay(int index) {
	if (index >= kRayCount)
		return false;

	// guard: the original reads the tables with the index of the message
	if (index < 0)
		return false;

	Scene *scene = g_ngi->_currentScene;
	AniObject *ani = scene->findAniObjectByCopy(kRayAni[index], -1);

	if (!ani)
		return false;

	// guard: the original reads the id of the first movement without a test
	Movement *movement = ani->getMovementByIndex(1);
	const uint16 movementId = movement ? movement->_id : 0;

	ani->show1(kRayPoint[index][0], kRayPoint[index][1], movementId, g_ngi->_globalMessageQueueList->compact());
	ani->setFlags(ani->_flags & 0xFFFB);

	if (index == 4) {
		PictureObject *lamp = scene->findPictureObjectById(PIC_SC27_LAMP, 0);

		if (lamp)
			lamp->_flags &= ~4;
	}

	hideRay(index + 1);

	return true;
}

bool Sc27RayController::isMiracleReady() {
	AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(ANI_SC27_RAY4, -1);

	return ani && (ani->_flags & 4) && Popovich::logicVar_get(kVarKusokUglya) == 2;
}

void Sc27RayController::startMiracle() {
	for (int i = 0; i < kRayCount; i++) {
		PictureObject *skull = g_ngi->_currentScene->findPictureObjectById(kRaySkull[i], 0);

		if (skull)
			skull->_objectFlags &= ~0x100;
	}

	runQueueByIdWithAni(nullptr, QU_SC27_START_MIRACLE, 0);
}

}

// scene27_initScene (40E8F0)
void scene27_initScene(Scene *scene) {
	sceneObjects().push_back(new Sc27RayController());
	sceneObjects().push_back(new Blink(PIC_SC27_STONELIGHT));
	sceneObjects().push_back(new Blink(ANI_SC27_RAY0));
	sceneObjects().push_back(new Blink(ANI_SC27_RAY1));
	sceneObjects().push_back(new Blink(ANI_SC27_RAY2));
	sceneObjects().push_back(new Blink(ANI_SC27_RAY3));
	sceneObjects().push_back(new Blink(ANI_SC27_RAY4));

	DepthList *depthList = new DepthList();

	depthList->add(scene->findPictureObjectById(PIC_SC27_TABLE_1, 0), false, 425);
	depthList->add(scene->findPictureObjectById(PIC_SC27_TABLE_2, 0), false, -1);
	depthList->add(scene->findPictureObjectById(PIC_SC27_TABLE_3, 0), false, 420);
	depthList->add(g_dobAni, true, -1);

	sceneObjects().push_back(depthList);
}

} // End of namespace Dobrynya

} // End of namespace NGI
