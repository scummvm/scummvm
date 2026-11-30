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

#ifndef NGI_FULLPIPE_WAITSCREEN_H
#define NGI_FULLPIPE_WAITSCREEN_H

#include "ngi/scenecontroller.h"

namespace NGI {

class AniObject;
class Scene;

/** CWaitScreenController: the loading screen (scene SC_LDR); field offsets as in the original */
class WaitScreenController : public ISceneController {
public:
	explicit WaitScreenController(int sceneId);

	/** CWaitScreenController::OnShow */
	void onShow() override;
	/** CWaitScreenController::OnUpdate: the argument is the loading percent in thousandths */
	void onUpdate(uint32 percent) override;

private:
	AniObject *_bar = nullptr; // +12
	int _lastFrame = 0; // +16
};

/** CGame::CallWaitScreen: percent in thousandths */
void callWaitScreen(uint percent);

/**
 * The start of CGame::DoSetScene before a scene is loaded: CPreloadManager::LoadScene(1) loads the PRELOAD item of the wait screen (the phases of MV_PBAR_RUN),
 * then the OnShow of the scene.
 */
void showWaitScreen();

} // End of namespace NGI

#endif // NGI_FULLPIPE_WAITSCREEN_H
