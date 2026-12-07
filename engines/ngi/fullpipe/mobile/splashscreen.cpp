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

#include "backends/keymapper/keymapper.h"

#include "common/archive.h"
#include "common/debug.h"
#include "common/events.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/determinism.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/inventory.h"
#include "ngi/pathmanager.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/splashscreen.h"
#include "ngi/debugger/testmode.h"

namespace NGI {

// Progress units of the loading: the original has 3407 (en, de) and 4835 (others), this loader
// sends 3387 and 4829 (counted from the fonts and the call sites, checked in runs): D63
static const int kTotalEnDe = 3387;
static const int kTotalOther = 4829;

// CSplashScreen::CSplashScreen (128534)
SplashScreen::SplashScreen() {
	_waitscreen = false; // waitscreen="false" in splash.xml
}

// CSplashScreen::OnShow (1284EC)
void SplashScreen::onShow() {
	Scene::onShow();
	_showing = true;
}

// CSplashScreen::OnHide (1284FE)
void SplashScreen::onHide() {
	Scene::onHide();
	_showing = false;
}

// CSplashScreen::RenderFromUpdate (1285D0): +101 is set around the render, then cleared
void SplashScreen::renderFromUpdate() {
	g_ngi->_renderLock = true;
	render(true);
	g_ngi->_system->copyRectToScreen(g_ngi->_backgroundSurface.getPixels(), g_ngi->_backgroundSurface.pitch, 0, 0, g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h);
	g_ngi->_system->updateScreen();
	// services the event queue, or macOS shows the wait cursor and does not paint
	Common::Event event;
	while (g_ngi->getEventManager()->pollEvent(event)) {
	}
	g_ngi->_renderLock = false;
}

// CSplashScreenController::CSplashScreenController (1A6810); +12 is set and never read
SplashScreenController::SplashScreenController(int sceneId) : ISceneController(sceneId) {
	for (PictureObject *&picture : _pictures)
		picture = nullptr;
	const Common::String locale = g_ngi->getResourceLocale();
	_total = locale == "en" || locale == "de" ? kTotalEnDe : kTotalOther;
}

// CSplashScreenController::OnMouseLKeyDown (1A6730) ... OnMouseRKeyUp (1A673C)
bool SplashScreenController::onMouseLKeyDown(uint32 id, float x, float y) {
	return true;
}

bool SplashScreenController::onMouseLKeyUp(uint32 id, float x, float y) {
	return true;
}

bool SplashScreenController::onMouseRKeyDown(uint32 id, float x, float y) {
	return true;
}

bool SplashScreenController::onMouseRKeyUp(uint32 id, float x, float y) {
	return true;
}

// CSplashScreenController::IncPercent (1A68C0): the message goes through the virtual OnMessage
void SplashScreenController::incPercent(int count) {
	for (int i = 0; i < count; i++)
		onMessage("MSG_INC_LOAD_PERCENT", Common::String(), nullptr);
}

// CSplashScreenController::OnMessage (1A69B0)
void SplashScreenController::onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) {
	if (message != "MSG_INC_LOAD_PERCENT")
		return;
	_units++;
	_percent++;
	if (_percent >= _total)
		_percent = _total;
	PictureObject *bar = _pictures[2];
	if (!bar)
		return;
	bar->_windowLeft = 0;
	bar->_windowTop = 0;
	bar->_windowRight = (float)_percent / (float)_total;
	bar->_windowBottom = 1.0f;
	if (_percent % 10 == 0 && g_ngi->_splashScreen)
		g_ngi->_splashScreen->renderFromUpdate();
}

// CSplashScreenController::SetInvItemsOffset (1A6A14): phones double the y offsets of the items
void SplashScreenController::setInvItemsOffset(float offsetX, float offsetY) {
	if (!g_ngi->_inventory)
		return;
	for (InventoryItem *item : g_ngi->_inventory->_items) {
		const float y = offsetY * item->_cursorOfsY;
		item->_cursorOfsX = item->_cursorOfsX * offsetX;
		item->_cursorOfsY = y;
	}
}

void SplashScreenController::showPicture(int index, bool show) {
	if (show)
		_pictures[index]->_flags |= 4;
	else
		_pictures[index]->_flags &= ~4;
}

// CSplashScreenController::OnShow (1A6A5E): the four pictures are the first of the scene
void SplashScreenController::onShow() {
	for (int i = 0; i < 4; i++) {
		_pictures[i] = _scene->_pictureObjects[i];
		showPicture(i, false);
	}
	_pictures[2]->_windowLeft = 0;
	_pictures[2]->_windowTop = 0;
	_pictures[2]->_windowRight = 0;
	_pictures[2]->_windowBottom = 1.0f;
	if (_phase == 1)
		showPicture(1, true);
	else if (_phase == 0)
		showPicture(0, true);
	g_ngi->_fader.startFade(1000, 1000, 1000);
	debugC(1, kDebugInfo, "INFO t %u SPLASH phase %d percent %d/%d", g_system->getMillis(), _phase, _percent, _total);
}

// CSplashScreenController::OnRender (1A6AE4): the fader covers the logos and the fade out
void SplashScreenController::onRender(Common::Point scroll) {
	if (_phase <= 2 || _phase == 4)
		g_ngi->_fader.onRender();
}

// CSplashScreenController::TrySkipSplash (1A6B04)
void SplashScreenController::trySkipSplash() {
	if (_phase == 0) {
		g_ngi->_fader.startFade(1000, 0, 0);
		showPicture(0, false);
		showPicture(3, true);
		showPicture(2, true);
		_phase = 2;
	} else if (_phase == 1) {
		g_ngi->_fader.startFade(1000, 1000, 1000);
		showPicture(1, false);
		showPicture(0, true);
		_phase = 0;
	} else {
		return;
	}
	debugC(1, kDebugInfo, "INFO t %u SPLASH phase %d percent %d/%d skipped", g_system->getMillis(), _phase, _percent, _total);
}

// CSplashScreenController::OnMouseLKeyUpTop (1A6B66)
bool SplashScreenController::onMouseLKeyUpTop(uint32 id, float x, float y) {
	if (_phase <= 1) {
		trySkipSplash();
		return true;
	}
	return false;
}

// CSplashScreenController::OnKeyUp (1A6B7A): the back key, 4 or 0x84
void SplashScreenController::onKeyUp(uint32 key) {
	if ((key & 0xFFFFFF7F) == 4)
		trySkipSplash();
}

// CSplashScreenController::CreateControllers (1A6B8C): the loader sends its progress units
void SplashScreenController::createControllers() {
	_error = g_ngi->_gameLoader->createControllers(this);
	if (_error.getCode() == Common::kNoError)
		g_ngi->initXmlSettings();
}

// CSplashScreenController::StartGame (1A7588): SetScene of the start scene, cursors, preloads
void SplashScreenController::startGame() {
	// Dropped: Game Center, notifications, store restore, InitSplit. The CSettings +13 branch (resume)
	// is not used: a save is loaded from the launcher. SetInvItemsOffset(1.0, 2.0) is for screens of
	// at most 7 inches, never called. CTaskManager::OnShow runs in createControllers (D64).
	_error = g_ngi->startXmlGame();
	_done = true;
	debugC(1, kDebugInfo, "INFO t %u SPLASH done, %d units of %d", g_system->getMillis(), _units, _total);
}

// CSplashScreenController::OnUpdate (1A7738): the Flurry event "1st_run_loadscreen" is dropped
void SplashScreenController::onUpdate(uint32 elapsed) {
	Fader &fader = g_ngi->_fader;
	fader.onUpdate(elapsed);
	if (fader.getState() != Fader::kIdle)
		return;
	const int phase = _phase;
	switch (_phase) {
	case 0:
		fader.startFade(1000, 0, 0);
		showPicture(0, false);
		showPicture(3, true);
		showPicture(2, true);
		_phase = 2;
		break;
	case 1:
		fader.startFade(1000, 1000, 1000);
		showPicture(1, false);
		showPicture(0, true);
		_phase = 0;
		break;
	case 2:
		_phase = 3;
		break;
	case 3:
		onMessage("MSG_INC_LOAD_PERCENT", Common::String(), nullptr);
		_error = g_ngi->_gameLoader->createContent();
		if (_error.getCode() == Common::kNoError)
			createControllers();
		_phase = 4;
		fader.startFade(0, 0, 1000);
		fader.setAlpha(0.0f);
		fader.setState(Fader::kFadeIn);
		break;
	case 4:
		startGame();
		break;
	default:
		break;
	}
	if (phase != _phase)
		debugC(1, kDebugInfo, "INFO t %u SPLASH phase %d percent %d/%d", g_system->getMillis(), _phase, _percent, _total);
}

static Common::String attribute(const Common::String &tag, const char *name, const char *defaultValue) {
	const Common::String key = Common::String::format(" %s=\"", name);
	const uint pos = tag.find(key);
	if (pos == Common::String::npos)
		return defaultValue;
	const uint begin = pos + key.size();
	const uint end = tag.find('"', begin);
	if (end == Common::String::npos)
		return defaultValue;
	return Common::String(tag.c_str() + begin, tag.c_str() + end);
}

// CGame::CreateSplashScreen (FD580): splash.xml has the four pictures (found by order, ids not in
// obj.h) and a SPLASH node with the texture files
bool createSplashScreen() {
	Common::ScopedPtr<Common::SeekableReadStream> stream(SearchMan.createReadStreamForMember("data/splash.xml"));
	if (!stream)
		return false;
	Common::String xml;
	while (!stream->eos()) {
		char buffer[512];
		const uint32 count = stream->read(buffer, sizeof(buffer));
		xml += Common::String(buffer, count);
		if (!count)
			break;
	}

	Common::ScopedPtr<SplashScreen> scene(new SplashScreen());
	scene->_sceneId = SC_SPLASH;
	int index = 0;
	for (uint pos = xml.find("<PICTURE "); pos != Common::String::npos; pos = xml.find("<PICTURE ", pos + 1)) {
		const uint end = xml.find("/>", pos);
		if (end == Common::String::npos)
			break;
		const Common::String tag(xml.c_str() + pos, xml.c_str() + end);
		Common::ScopedPtr<PictureObject> picture(new PictureObject());
		picture->_id = ++index;
		picture->_x = atof(attribute(tag, "x", "0").c_str());
		picture->_y = atof(attribute(tag, "y", "0").c_str());
		picture->_z = atof(attribute(tag, "z", "0").c_str());
		picture->_objectFlags = atoi(attribute(tag, "flags", "0").c_str());
		picture->_flags = (picture->_objectFlags & 1) ? 4 : 0;
		picture->_cnum = index - 1;
		scene->addPicture(picture.release());
	}
	if (index < 4)
		return false;

	// the SPLASH node: CRender::CreateTexture of each file, set in the order of the pictures
	const uint node = xml.find("<SPLASH ");
	const Common::String splash = node == Common::String::npos ? Common::String() : Common::String(xml.c_str() + node);
	const Common::Path data("data");
	const Common::Path resources = Common::Path("data/res_").appendInPlace(g_ngi->getResourceLocale());
	const Common::Path paths[4] = {
		data.join(attribute(splash, "pathDevLogo", "logo.png")),
		data.join(attribute(splash, "pathPublishLogo", "logoPublish.png")),
		data.join(attribute(splash, "pathProgress", "progress.png")),
		resources.join(attribute(splash, "pathProgressBGR", "logoGame.png"))
	};
	for (int i = 0; i < 4; i++) {
		PictureObject *picture = scene->_pictureObjects[i];
		picture->_picture = createTexture(paths[i]); // CPictureObject::SetTexture (119E46), then Load
		picture->load();
		picture->setOXY2();
	}
	scene->repopulateRenderables(); // CScene::Init
	g_ngi->_splashScreen.reset(scene.release());
	new SplashScreenController(SC_SPLASH);
	return true;
}

// CGame::Run for the splash scene: events, the update steps of the main loop, the scene
Common::Error runSplash() {
	if (!createSplashScreen()) {
		// no splash.xml: CGame::Create goes to CreateContent at once
		Common::Error result = g_ngi->_gameLoader->createContent();
		if (result.getCode() == Common::kNoError)
			result = g_ngi->_gameLoader->createControllers(nullptr);
		if (result.getCode() == Common::kNoError) {
			g_ngi->initXmlSettings();
			result = g_ngi->startXmlGame();
		}
		return result;
	}

	SplashScreen *scene = g_ngi->_splashScreen.get();
	SplashScreenController &controller = *static_cast<SplashScreenController *>(scene->_controller.get());
	// the back key is kActionCloseDialog with the dialog keymap (as in pushScene)
	Common::Keymapper *mapper = g_ngi->_system->getEventManager()->getKeymapper();
	mapper->setGameKeymapState("ngi-default", false);
	mapper->setGameKeymapState("dialog", true);
	scene->onShow();
	uint32 lastUpdate = g_system->getMillis();
	while (!g_ngi->shouldQuit() && !controller.isDone() && controller.error().getCode() == Common::kNoError) {
		Common::Event event;
		while (g_ngi->getEventManager()->pollEvent(event)) {
			if (event.type == Common::EVENT_LBUTTONUP)
				controller.onMouseLKeyUpTop(0, event.mouse.x - g_ngi->_wideOfs, event.mouse.y);
			else if ((event.type == Common::EVENT_KEYUP && (event.kbd.keycode == Common::KEYCODE_ESCAPE || event.kbd.keycode == Common::KEYCODE_AC_BACK)) ||
					(event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_END && event.customType == kActionCloseDialog))
				controller.onKeyUp(4);
		}
		// CGame::Update discounts long stalls (the loading is one update); fast mode steps six times
		const uint32 now = g_system->getMillis();
		const uint32 elapsed = now - lastUpdate;
		lastUpdate = now;
		const int updates = testmode_updatesPerFrame();
		for (int i = 0; i < updates && !controller.isDone(); i++)
			controller.onUpdate(i ? 42 : (elapsed > 350 ? 15 : elapsed));
		if (controller.isDone() || controller.error().getCode() != Common::kNoError)
			break;
		scene->render(true);
		g_system->copyRectToScreen(g_ngi->_backgroundSurface.getPixels(), g_ngi->_backgroundSurface.pitch, 0, 0, g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h);
		g_system->updateScreen();
		g_system->delayMillis(updates > 1 ? 1 : 10);
	}
	const Common::Error result = controller.error();
	mapper->setGameKeymapState("ngi-default", true);
	mapper->setGameKeymapState("dialog", false);
	scene->onHide();
	g_ngi->_splashScreen.reset();
	return result;
}

} // End of namespace NGI
