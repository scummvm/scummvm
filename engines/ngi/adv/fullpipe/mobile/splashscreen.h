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

#ifndef NGI_FULLPIPE_SPLASHSCREEN_H
#define NGI_FULLPIPE_SPLASHSCREEN_H

#include "ngi/scene.h"
#include "ngi/scenecontroller.h"

namespace NGI {

class PictureObject;

namespace Fullpipe {


/** CSplashScreen (scene 2, size 0x194): the logos and the progress bar of the start */
class SplashScreen : public Scene {
public:
	/** CSplashScreen::CSplashScreen (128534): CScene::CScene (2, document), the scene owns it */
	explicit SplashScreen(XmlNode *document);

	void onShow() override;
	void onHide() override;
	/** CSplashScreen::RenderFromUpdate: draws the scene at once while the game loads */
	void renderFromUpdate();
	/** CSplashScreen +400 */
	bool isShowing() const { return _showing; }

private:
	bool _showing = false;
};

/** CSplashScreenController: the start sequence, ISceneController +16..+40 as in the original */
class SplashScreenController : public ISceneController {
public:
	explicit SplashScreenController(int sceneId);

	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	bool onMouseRKeyDown(uint32 id, float x, float y) override;
	bool onMouseRKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void onShow() override;
	void onRender(Common::Point scroll) override;
	bool onMouseLKeyUpTop(uint32 id, float x, float y) override;
	void onKeyUp(uint32 key) override;
	void onUpdate(uint32 elapsed) override;

	void incPercent(int count);
	void setInvItemsOffset(float offsetX, float offsetY);
	void trySkipSplash();
	void createControllers();
	void startGame();

	bool isDone() const { return _done; }
	const Common::Error &error() const { return _error; }

private:
	void showPicture(int index, bool show);

	int _field12 = -1; // +12: set to 0 by OnShow, never read
	PictureObject *_pictures[4]; // +16: the dev logo, the publisher logo, the progress bar, the background of the progress
	int _phase = 1; // +32: 1 publisher, 0 dev, 2 progress faded in, 3 loading, 4 faded out
	int _percent = 0; // +36
	int _total; // +40
	// not in the original: end of the sequence, loading error, units received (log)
	bool _done = false;
	Common::Error _error = Common::kNoError;
	int _units = 0;
};

/** CGame::CreateSplashScreen (FD580): the scene from splash.xml, false when the file is missing */
bool createSplashScreen();
/** the same for a parsed document (the document is taken over) */
bool createSplashScreen(XmlNode *document);

/** CGame::Run for the splash: the start sequence, until the game starts (or the engine quits) */
Common::Error runSplash();

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_SPLASHSCREEN_H
