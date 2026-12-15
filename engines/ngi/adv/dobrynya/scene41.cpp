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

#include "ngi/adv/dobrynya/scenesc.h"

namespace NGI {

namespace Dobrynya {

namespace {

// The ids of the authors (gameobj.h)
enum {
	// consts begin
	SC_41 = 341,
	SC_51 = 351,
	MSG_SHOW_VIDEO = 508,
	ANI_SC41_BABKA = 5823,
	PIC_SC41_BOOK = 5834,
	PIC_SC41_MALINA = 5835,
	ANI_SC41_RAIN = 6153,
	MV_SC41_RAIN = 6154,
	SND_41_013 = 7404,
	QU_SC41_TALK_RAIN = 8423,
	// consts end
	// local begin
	// local end
};

const char kVar_Bereg_pruda[] = "\xC1\xE5\xF0\xE5\xE3_\xEF\xF0\xF3\xE4\xE0"; // Берег_пруда
const char kVar_Razgovor_pro_lyaguhu[] = "\xD0\xE0\xE7\xE3\xEE\xE2\xEE\xF0_\xEF\xF0\xEE_\xEB\xFF\xE3\xF3\xF5\xF3"; // Разговор_про_лягуху

} // End of anonymous namespace

// sceneHandler41 (414A10)
int sceneHandler41(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(cmd);

	if (cmd->_messageNum == MSG_SHOW_VIDEO) {
		SceneVideo *movie07 = new SceneVideo();

		movie07->_nextFile = "movie08.avi";

		SceneVideo *movie08 = new SceneVideo();

		movie08->_nextFile = nullptr;
		movie07->_parentObj = movie08;
		movie08->_endCommand = createVideoEndCommand(SC_41, SC_51);

		playVideo(movie07, "movie07.avi");
		g_ngi->_modalObject = movie07;
	}

	return 0;
}

// scene41_initScene (414B60)
void scene41_initScene(Scene *scene, const Entrance &entrance) {
	AniObject *babka = scene->findAniObjectById(ANI_SC41_BABKA, -1);
	PictureObject *book = scene->findPictureObjectById(PIC_SC41_BOOK, 0);

	if (Popovich::logicVar_get(kVar_Bereg_pruda) == 1) {
		scene->findAniObjectById(ANI_SC41_RAIN, -1)->show1(400, 300, MV_SC41_RAIN, 0);
		scene->findAniObjectById(ANI_SC41_RAIN, -1)->_z = -40;

		Popovich::sound_playById(SND_41_013, 1, 0, -1);

		if (babka)
			babka->hide();

		if (book)
			book->_flags &= ~4;

		if (!Popovich::logicVar_get(kVar_Razgovor_pro_lyaguhu)) {
			MessageQueue *queue = scene->findMessageQueue(entrance._queueId);

			if (queue) {
				Command *cmd = new Command();

				cmd->_cmd = kCmdQueue;
				cmd->_wait = 1;
				cmd->_messageNum = QU_SC41_TALK_RAIN;
				queue->addCommandToEnd(cmd);
			}

			Popovich::logicVar_set(kVar_Razgovor_pro_lyaguhu, 1);
		}
	} else {
		scene->findAniObjectById(ANI_SC41_RAIN, -1)->hide();

		if (babka)
			babka->setFlags(babka->_flags | 4);

		if (book)
			book->_flags |= 4;
	}

	DepthList *depthList = new DepthList();

	depthList->add(scene->findPictureObjectById(PIC_SC41_MALINA, 0), false, 580);
	depthList->add(g_dobAni, true, -1);
	depthList->add(g_eliAni, true, -1);
	sceneObjects().push_back(depthList);

	addElisei(scene);
}

} // End of namespace Dobrynya

} // End of namespace NGI
