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

#include "engines/metaengine.h"
#include "ngi/ngi.h"

#include "ngi/fullpipe/constants.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/motion.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/statics.h"
#include "ngi/pilot7/framework.h"

#include "engines/savestate.h"

#include "graphics/paletteman.h"
#include "graphics/surface.h"

#include "backends/keymapper/keymapper.h"

namespace NGI {

ModalIntro::ModalIntro() {
	_field_8 = 0;
	_countDown = 0;
	_stillRunning = 0;

	if (g_vars->sceneIntro_skipIntro) {
		_introFlags = 4;
	} else {
		_introFlags = 33;
		_countDown = 150;

		PictureObject *pict = g_ngi->findScene(SC_INTRO1)->findPictureObjectById(PIC_IN1_PIPETITLE, 0);
		pict->setFlags(pict->_flags & 0xFFFB);
	}

	g_vars->sceneIntro_skipIntro = false;
	_sfxVolume = g_ngi->_sfxVolume;

	Common::Keymapper *keymapper = g_system->getEventManager()->getKeymapper();
	keymapper->getKeymap("ngi-default")->setEnabled(false);
	keymapper->getKeymap("intro")->setEnabled(true);
}

ModalIntro::~ModalIntro() {
	g_ngi->stopAllSounds();
	g_ngi->_sfxVolume = _sfxVolume;

	Common::Keymapper *keymapper = g_system->getEventManager()->getKeymapper();
	keymapper->getKeymap("intro")->setEnabled(false);
	keymapper->getKeymap("ngi-default")->setEnabled(true);
}

bool ModalIntro::handleMessage(Command *message) {
	if (message->_cmd != kCmdMessage)
		return false;

	if (message->_messageNum != kMsgKeyDown)
		return false;

	if (message->_param != kActionSkipIntro)
		return false;

	if (_stillRunning) {
		if (!(_introFlags & 0x10)) {
			_countDown = 0;
			g_vars->sceneIntro_needBlackout = true;
			return true;
		}
		g_vars->sceneIntro_playing = false;
		g_vars->sceneIntro_needBlackout = true;
	}

	return true;
}

bool ModalIntro::init(int counterdiff) {
	if (!g_vars->sceneIntro_playing) {
		if (!_stillRunning) {
			finish();
			return false;
		}

		if (_introFlags & 0x10)
			g_ngi->_gameLoader->updateContent(42);

		_introFlags |= 2;

		return true;
	}

	if (_introFlags & 4) {
		ModalVideoPlayer *player = new ModalVideoPlayer();

		g_ngi->_modalObject = player;
		player->_parentObj = this;
		player->play("intro.avi");

		_countDown--;

		if (_countDown > 0 )
			return true;

		if (_stillRunning <= 0) {
			_countDown = 0;
			_stillRunning = 0;
			_introFlags = (_introFlags & 0xfb) | 0x40;

			return true;
		}

		_introFlags |= 2;
		return true;
	}

	if (_introFlags & 0x40) {
		ModalVideoPlayer *player = new ModalVideoPlayer();

		g_ngi->_modalObject = player;
		player->_parentObj = this;
		player->play("intro2.avi");

		_countDown--;
		if (_countDown > 0)
			return true;

		if (_stillRunning <= 0) {
			_countDown = 50;
			_stillRunning = 0;
			_introFlags = (_introFlags & 0xbf) | 9;

			return true;
		}

		_introFlags |= 2;
		return true;
	}

	if (_introFlags & 8) {
		_countDown--;

		if (_countDown > 0 )
			return true;

		if (_stillRunning > 0) {
			_introFlags |= 2;
			return true;
		}

		_countDown = 150;
		_introFlags = (_introFlags & 0xf7) | 0x21;
		g_ngi->findScene(SC_INTRO1)->findPictureObjectById(PIC_IN1_PIPETITLE, 0)->_flags &= 0xfffb;
		_stillRunning = 0;

		return true;
	}

	if (!(_introFlags & 0x20)) {
		if (_introFlags & 0x10) {
			if (!_stillRunning) {
				_introFlags |= 1;

				g_ngi->findScene(SC_INTRO1)->findPictureObjectById(PIC_IN1_PIPETITLE, 0)->_flags &= 0xfffb;
				g_ngi->findScene(SC_INTRO1)->findPictureObjectById(PIC_IN1_GAMETITLE, 0)->_flags &= 0xfffb;

				runQueue(QU_INTR_STARTINTRO, 1);
			}
			g_ngi->_gameLoader->updateContent(42);
		}
		return true;
	}

	_countDown--;

	if (_countDown <= 0) {
		if (_stillRunning > 0) {
			_introFlags |= 2;

			return true;
		}

		_introFlags = (_introFlags & 0xdf) | 0x10;

		g_ngi->findScene(SC_INTRO1)->findPictureObjectById(PIC_IN1_GAMETITLE, 0)->_flags &= 0xfffb;

		_stillRunning = 0;
	}

	return true;
}

void ModalIntro::update() {
	if (g_ngi->_currentScene) {
		if (_introFlags & 1) {
			g_ngi->sceneFade(g_ngi->_currentScene, true);
			_stillRunning = 255;
			_introFlags &= 0xfe;

			if (_introFlags & 0x20)
				g_ngi->playSound(SND_INTR_019, 0);
		} else if (_introFlags & 2) {
			if (g_vars->sceneIntro_needBlackout) {
				g_ngi->drawAlphaRectangle(0, 0, 800, 600, 0);
				g_vars->sceneIntro_needBlackout = 0;
				_stillRunning = 0;
				_introFlags &= 0xfd;
			} else {
				g_ngi->sceneFade(g_ngi->_currentScene, false);
				_stillRunning = 0;
				_introFlags &= 0xfd;
			}
		} else if (_stillRunning) {
			g_ngi->_currentScene->render();
		}
	}
}

void ModalIntro::finish() {
	g_ngi->_gameLoader->unloadScene(SC_INTRO2);

	g_ngi->_currentScene = g_ngi->findScene(SC_INTRO1);
	g_ngi->_gameLoader->preloadScene(SC_INTRO1, TrubaDown);

	if (g_ngi->_currentScene)
		g_ngi->_gameLoader->updateContent(42);
}

ModalIntroDemo::ModalIntroDemo() {
	_field_8 = 0;
	_countDown = 50;
	_stillRunning = 0;
	_introFlags = 9;
	g_vars->sceneIntro_skipIntro = false;
	_sfxVolume = g_ngi->_sfxVolume;

	Common::Keymapper *keymapper = g_system->getEventManager()->getKeymapper();
	keymapper->getKeymap("ngi-default")->setEnabled(false);
	keymapper->getKeymap("intro")->setEnabled(true);
}

ModalIntroDemo::~ModalIntroDemo() {
	g_ngi->stopAllSounds();
	g_ngi->_sfxVolume = _sfxVolume;
	Common::Keymapper *keymapper = g_system->getEventManager()->getKeymapper();
	keymapper->getKeymap("intro")->setEnabled(false);
	keymapper->getKeymap("ngi-default")->setEnabled(true);
}

bool ModalIntroDemo::handleMessage(Command *message) {
	if (message->_cmd != kCmdMessage)
		return false;

	if (message->_messageNum != kMsgKeyDown)
		return false;

	if (message->_param != kActionSkipIntro)
		return false;

	if (_introFlags & 0x8) {
		_countDown = 0;
		g_vars->sceneIntro_needBlackout = true;
		return true;
	} else if (_stillRunning) {
		g_vars->sceneIntro_playing = false;
		g_vars->sceneIntro_needBlackout = true;
	}

	return true;
}

bool ModalIntroDemo::init(int counterdiff) {
	if (!g_vars->sceneIntro_playing) {
		if (!_stillRunning) {
			finish();
			return false;
		}

		if (_introFlags & 0x10)
			g_ngi->_gameLoader->updateContent(42);

		_introFlags |= 2;

		return true;
	}

	if (_introFlags & 8) {
		_countDown--;

		if (_countDown > 0)
			return true;

		if (_stillRunning > 0) {
			_introFlags |= 2;
			return true;
		}

		_countDown = 150;
		_introFlags = (_introFlags & 0xf7) | 0x21;
		g_ngi->findScene(SC_INTRO1)->findPictureObjectById(522, 0)->_flags &= 0xfffb;
	} else {
		if (!(_introFlags & 0x20))
			return true;

		_countDown--;

		if (_countDown > 0)
			return true;

		if (_stillRunning > 0) {
			_introFlags |= 2;
			return true;
		}

		_introFlags &= 0xDF;

		g_vars->sceneIntro_playing = false;
		_stillRunning = 0;
	}

	return true;
}

void ModalIntroDemo::update() {
	if (g_ngi->_currentScene) {
		if (_introFlags & 1) {
			if (g_vars->sceneIntro_needBlackout) {
				g_ngi->drawAlphaRectangle(0, 0, 800, 600, 0);
				g_vars->sceneIntro_needBlackout = 0;
			} else {
				g_ngi->sceneFade(g_ngi->_currentScene, true);
			}
			_stillRunning = 255;
			_introFlags &= 0xfe;

			if (_introFlags & 0x20)
				g_ngi->playSound(SND_INTR_019, 0);
		} else if (_introFlags & 2) {
			if (g_vars->sceneIntro_needBlackout) {
				g_ngi->drawAlphaRectangle(0, 0, 800, 600, 0);
				g_vars->sceneIntro_needBlackout = 0;
				_stillRunning = 0;
				_introFlags &= 0xfd;
			} else {
				g_ngi->sceneFade(g_ngi->_currentScene, false);
				_stillRunning = 0;
				_introFlags &= 0xfd;
			}
		} else if (_stillRunning) {
			g_ngi->_currentScene->render();
		}
	}
}

void ModalIntroDemo::finish() {
	g_ngi->_currentScene = g_ngi->findScene(SC_INTRO1);
	g_ngi->_gameLoader->preloadScene(SC_INTRO1, TrubaDown);

	if (g_ngi->_currentScene)
		g_ngi->_gameLoader->updateContent(42);
}

static bool checkSkipVideo(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
		if (event.customType == kActionSkipIntro)
			return true;
		else
			return false;
	case Common::EVENT_QUIT:
	case Common::EVENT_RETURN_TO_LAUNCHER:
		return true;
	case Common::EVENT_KEYDOWN:
		// ModalVideoPlayer_handleMessage (42D980): Enter, ESC and space end the video
		return g_ngi->getGameGID() == GID_PILOT7 && (event.kbd.keycode == Common::KEYCODE_RETURN ||
				event.kbd.keycode == Common::KEYCODE_ESCAPE || event.kbd.keycode == Common::KEYCODE_SPACE);
	default:
		return false;
	}
}

void ModalVideoPlayer::play(const char *filename) {
	// ModalVideoPlayer_init (42D940) hides the cursor while the video plays
	if (g_ngi->getGameGID() == GID_PILOT7)
		g_ngi->setCursor(0);

	if (!_decoder.loadFile(filename))
		return;

	uint16 x = (g_system->getWidth() - _decoder.getWidth()) / 2;
	uint16 y = (g_system->getHeight() - _decoder.getHeight()) / 2;

	_decoder.start();

	while (!g_ngi->shouldQuit() && !_decoder.endOfVideo()) {
		if (_decoder.needsUpdate()) {
			const Graphics::Surface *frame = _decoder.decodeNextFrame();
			if (frame) {
				Common::ScopedPtr<Graphics::Surface, Graphics::SurfaceDeleter> tmpFrame;
				if (frame->format != g_system->getScreenFormat()) {
					tmpFrame.reset(frame->convertTo(g_system->getScreenFormat()));
					frame = tmpFrame.get();
				}
				g_ngi->_system->copyRectToScreen(frame->getPixels(), frame->pitch,
					x, y, frame->w, frame->h);

				if (_decoder.hasDirtyPalette())
					g_ngi->_system->getPaletteManager()->setPalette(_decoder.getPalette(), 0, 256);

				g_ngi->_system->updateScreen();
			}
		}

		Common::Event event;
		while (g_ngi->_system->getEventManager()->pollEvent(event)) {
			if (checkSkipVideo(event)) {
				goto finish;
			}
		}

		g_ngi->_system->delayMillis(_decoder.getTimeToNextFrame());
	}

finish:
	_decoder.close();
}

MapWindow::MapWindow() {
	_mapScene = nullptr;
	_pic = nullptr;
	_picI03 = nullptr;
	_highlightedPic = nullptr;
	_isRunning = false;
	_rect1 = g_ngi->_sceneRect;
	_x = g_ngi->_currentScene->_x;
	_y = g_ngi->_currentScene->_y;
	_flag = 0;
	_mouseX = 0;
	_mouseY = 0;
	_dragX = 0;
	_dragY = 0;
	_hotSpotDelay = 12;
	_rect2.top = 0;
	_rect2.left = 0;
	_rect2.bottom = 600;
	_rect2.right = 800;

	Common::Keymapper *keymapper = g_system->getEventManager()->getKeymapper();
	keymapper->getKeymap("ngi-default")->setEnabled(false);
	keymapper->getKeymap("map")->setEnabled(true);
}

MapWindow::~MapWindow() {
	g_ngi->_gameLoader->unloadScene(SC_MAP);

	g_ngi->_sceneRect = _rect1;

	g_ngi->_currentScene->_x = _x;
	g_ngi->_currentScene->_y = _y;

	Common::Keymapper *keymapper = g_system->getEventManager()->getKeymapper();
	keymapper->getKeymap("map")->setEnabled(false);
	keymapper->getKeymap("ngi-default")->setEnabled(true);
}

bool MapWindow::init(int counterdiff) {
	if (_picI03)
		return init2(counterdiff);

	g_ngi->setCursor(PIC_CSR_ITN);

	if (_flag) {
		_rect2.left = _mouseX + _dragX - g_ngi->_mouseScreenPos.x;
		_rect2.top = _mouseY + _dragY - g_ngi->_mouseScreenPos.y;
		_rect2.right = _rect2.left + 800;
		_rect2.bottom = _rect2.top + 600;

		g_ngi->_sceneRect = _rect2;

		_mapScene->updateScrolling2();

		_rect2 = g_ngi->_sceneRect;
	}

	_hotSpotDelay--;

	if (_hotSpotDelay <= 0) {
		_hotSpotDelay = 12;

		if (_pic)
			_pic->_flags ^= 4;
	}

	return _isRunning;
}

bool MapWindow::init2(int counterdiff) {
	g_ngi->setCursor(PIC_CSR_DEFAULT);

	_dragX = (int)((double)_dragX * 0.6666666666666666);
	_dragY = (int)((double)_dragY * 0.6666666666666666);

	if (800 - g_ngi->_mouseScreenPos.x < 67) {
		g_ngi->setCursor(PIC_CSR_GOR);

		_dragX = g_ngi->_mouseScreenPos.x - 733;
		_dragY = (int)((double)_dragY * 0.6666666666666666);
	}

	if (g_ngi->_mouseScreenPos.x < 67) {
		g_ngi->setCursor(PIC_CSR_GOL);

		this->_dragX = g_ngi->_mouseScreenPos.x - 67;
		this->_dragY = (int)((double)_dragY * 0.6666666666666666);
	}

	if (g_ngi->_mouseScreenPos.y < 67) {
		g_ngi->setCursor(PIC_CSR_GOU);

		_dragX = (int)((double)_dragX * 0.6666666666666666);
		_dragY = g_ngi->_mouseScreenPos.y - 67;
	}

	if (600 - g_ngi->_mouseScreenPos.y < 87) {
		g_ngi->setCursor(PIC_CSR_GOD);

		_dragX = (int)((double)_dragX * 0.6666666666666666);
		_dragY = g_ngi->_mouseScreenPos.y - 513;
	}

	g_ngi->_sceneRect.translate(_dragX, _dragY);
	_mapScene->updateScrolling2();
	_rect2 = g_ngi->_sceneRect;

	PictureObject *hpic = getSceneHPicture(_mapScene->findPictureObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY));

	if (hpic != _highlightedPic) {
		if (_highlightedPic) {
			_highlightedPic->_flags &= 0xFFFB;
			_picI03->_flags &= 0xFFFB;
		}

		_highlightedPic = hpic;

		if (hpic) {
			WinPreloadItem pitem;

			pitem.preloadId1 = g_ngi->_currentScene->_sceneId;
			pitem.sceneId = getSceneId(hpic->_id);

			if (pitem.preloadId1 == pitem.sceneId || checkScenePass(&pitem)) {
				_highlightedPic->_flags |= 4;

				g_ngi->playSound(SND_CMN_070, 0);
			} else {
				const Dims d1 = _picI03->getFullSize();
				const Dims d2 = _highlightedPic->getFullSize();

				_picI03->setPos(_highlightedPic->_x + d2.x / 2 - d1.x / 2, _highlightedPic->_y + d2.y / 2 - d1.y / 2);
				_picI03->_flags |= 4;
			}
		}
	}

	if (this->_highlightedPic) {
		g_ngi->setCursor(PIC_CSR_ITN);

		_hotSpotDelay--;

		if (_hotSpotDelay <= 0) {
			_hotSpotDelay = 12;

			if (_pic)
				_pic->_flags ^= 4;
		}
	}

	return _isRunning;
}

int MapWindow::getSceneId(int picId) {
	for (uint i = 0; i < g_ngi->_gameLoader->_preloadItems.size(); i++) {
		WinPreloadItem &pitem = g_ngi->_gameLoader->_preloadItems[i];

		if (pitem.preloadId1 == SC_MAP && pitem.preloadId2 == picId) {
			return pitem.sceneId;
		}
	}

	return 0;
}


void MapWindow::update() {
	g_ngi->_sceneRect = _rect2;

	_mapScene->render();

	g_ngi->drawArcadeOverlay(1);
}

bool MapWindow::handleMessage(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return false;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if (_picI03) {
			if (_highlightedPic)
				clickButton(_highlightedPic);

			return false;
		}

		_flag = 1;
		_mouseX = g_ngi->_mouseScreenPos.x;
		_mouseY = g_ngi->_mouseScreenPos.y;

		_dragX = _rect2.left;
		_dragY = _rect2.top;

		return false;

	case kMsgLButtonUp:
		if (_picI03)
			return false;

		_flag = 0;
		return false;

	case kMsgKeyDown:
		if (cmd->_param != kActionMapClose)
			return false;

		break;

	case kMsgRButtonDown:
		break;

	default:
		return false;
	}

	_isRunning = 0;

	return true;
}

void MapWindow::initMap() {
	_isRunning = 1;

	_mapScene = g_ngi->findScene(SC_MAP);

	if (!_mapScene)
		error("MapWindow::initMap(): error accessing scene SC_MAP");

	PictureObject *pic;

	for (int i = 0; i < 200; i++) {
		if (!(g_ngi->_mapTable[i] >> 16))
			break;

		pic = _mapScene->findPictureObjectById(g_ngi->_mapTable[i] >> 16, 0);

		if ((g_ngi->_mapTable[i] & 0xffff) == 1)
			pic->_flags |= 4;
		else
			pic->_flags &= 0xfffb;
	}

	pic = getScenePicture(g_ngi->_currentScene->_sceneId);

	if (pic) {
		const Dims dims = pic->getFullSize();
		Dims dims2;

		_rect2.left = dims.x / 2 + pic->_x - 400;
		_rect2.top = dims.y / 2 + pic->_y - 300;
		_rect2.right = _rect2.left + 800;
		_rect2.bottom = _rect2.top + 600;

		g_ngi->_sceneRect = _rect2;

		_mapScene->updateScrolling2();

		_pic = _mapScene->findPictureObjectById(PIC_MAP_I02, 0);
		dims2 = _pic->getFullSize();

		_pic->setPos(pic->_x + dims.x / 2 - dims2.x / 2, dims.y - dims2.y / 2 + pic->_y - 24);
		_pic->_flags |= 4;

		_pic = _mapScene->findPictureObjectById(PIC_MAP_I01, 0);
		dims2 = _pic->getFullSize();

		_pic->setPos(pic->_x + dims.x / 2 - dims2.x / 2, dims.y - dims2.y / 2 + pic->_y - 25);
		_pic->_flags |= 4;
	}

	_picI03 = _mapScene->findPictureObjectById(PIC_MAP_I03, 0);

	if (_picI03) {
		_picI03->_flags &= 0xFFFB;
	}

	g_ngi->setArcadeOverlay(PIC_CSR_MAP);
}

void MapWindow::clickButton(PictureObject *pic) {
	if (g_ngi->_currentScene == g_ngi->_loaderScene) {
		_isRunning = 0;
		return;
	}

	WinPreloadItem *pitem = nullptr;

	for (uint i = 0; i < g_ngi->_gameLoader->_preloadItems.size(); i++)
		if (g_ngi->_gameLoader->_preloadItems[i].preloadId2 == SC_MAP) {
			pitem = &g_ngi->_gameLoader->_preloadItems[i];
			break;
		}

	if (!pitem) {
		WinPreloadItem preload;

		preload.preloadId2 = SC_MAP;
		g_ngi->_gameLoader->addPreloadItem(preload);
		pitem = &g_ngi->_gameLoader->_preloadItems[g_ngi->_gameLoader->_preloadItems.size() - 1];
	}

	WinPreloadItem *pitem2 = nullptr;

	for (uint i = 0; i < g_ngi->_gameLoader->_preloadItems.size(); i++)
		if (g_ngi->_gameLoader->_preloadItems[i].preloadId1 == SC_MAP &&
				g_ngi->_gameLoader->_preloadItems[i].preloadId2 == pic->_id) {
			pitem2 = &g_ngi->_gameLoader->_preloadItems[i];
			break;
		}

	if (pitem && pitem2) {
		pitem->preloadId1 = g_ngi->_currentScene->_sceneId;
		pitem->sceneId = pitem2->sceneId;
		if (pitem->sceneId == SC_30 && pitem->preloadId2 == SC_MAP) {
			pitem->param = TrubaRight;
		} else {
			pitem->param = pitem2->param;
		}


		if (pitem->preloadId1 == pitem2->sceneId) {
			_isRunning = 0;
		} else if (checkScenePass(pitem)) {
			_isRunning = 0;

			if (!g_ngi->isSaveAllowed()) {
				//g_ngi->_gameLoader->loadAndDecryptSave("savetmp.sav");
			}
			g_ngi->_gameLoader->preloadScene(pitem->preloadId1, SC_MAP);
		} else {
			g_ngi->playSound(SND_CMN_056, 0);
		}
	}
}

PictureObject *MapWindow::getScenePicture(int sceneId) {
	int picId = 0;

	switch (sceneId) {
	case SC_1:
		picId = PIC_MAP_S01;
		break;
	case SC_2:
		picId = PIC_MAP_S02;
		break;
	case SC_3:
		picId = PIC_MAP_S03;
		break;
	case SC_4:
		picId = PIC_MAP_S04;
		break;
	case SC_5:
		picId = PIC_MAP_S05;
		break;
	case SC_6:
		picId = PIC_MAP_S06;
		break;
	case SC_7:
		picId = PIC_MAP_S07;
		break;
	case SC_8:
		picId = PIC_MAP_S08;
		break;
	case SC_9:
		picId = PIC_MAP_S09;
		break;
	case SC_10:
		picId = PIC_MAP_S10;
		break;
	case SC_11:
		picId = PIC_MAP_S11;
		break;
	case SC_12:
		picId = PIC_MAP_S12;
		break;
	case SC_13:
		picId = PIC_MAP_S13;
		break;
	case SC_14:
		picId = PIC_MAP_S14;
		break;
	case SC_15:
		picId = PIC_MAP_S15;
		break;
	case SC_16:
		picId = PIC_MAP_S16;
		break;
	case SC_17:
		picId = PIC_MAP_S17;
		break;
	case SC_18:
	case SC_19:
		picId = PIC_MAP_S1819;
		break;
	case SC_20:
		picId = PIC_MAP_S20;
		break;
	case SC_21:
		picId = PIC_MAP_S21;
		break;
	case SC_22:
		picId = PIC_MAP_S22;
		break;
	case SC_23:
		picId = PIC_MAP_S23_1;
		break;
	case SC_24:
		picId = PIC_MAP_S24;
		break;
	case SC_25:
		picId = PIC_MAP_S25;
		break;
	case SC_26:
		picId = PIC_MAP_S26;
		break;
	case SC_27:
		picId = PIC_MAP_S27;
		break;
	case SC_28:
		picId = PIC_MAP_S28;
		break;
	case SC_29:
		picId = PIC_MAP_S29;
		break;
	case SC_30:
		picId = PIC_MAP_S30;
		break;
	case SC_31:
		picId = PIC_MAP_S31_1;
		break;
	case SC_32:
		picId = PIC_MAP_S32_1;
		break;
	case SC_33:
		picId = PIC_MAP_S33;
		break;
	case SC_34:
		picId = PIC_MAP_S34;
		break;
	case SC_35:
		picId = PIC_MAP_S35;
		break;
	case SC_36:
		picId = PIC_MAP_S36;
		break;
	case SC_37:
		picId = PIC_MAP_S37;
		break;
	case SC_38:
		picId = PIC_MAP_S38;
		break;
	case SC_FINAL1:
		picId = PIC_MAP_S38;
		break;
	default:
		break;
	}

	if (picId)
		return _mapScene->findPictureObjectById(picId, 0);

	// MapWindow_getScenePicture (409080): no map picture for the scene
	return nullptr;
}

PictureObject *MapWindow::getSceneHPicture(PictureObject *obj) {
	if (!obj)
		return nullptr;

	switch (obj->_id) {
	case PIC_MAP_S01:
		return _mapScene->findPictureObjectById(PIC_MAP_H01, 0);
	case PIC_MAP_S02:
		return _mapScene->findPictureObjectById(PIC_MAP_H02, 0);
	case PIC_MAP_S03:
		return _mapScene->findPictureObjectById(PIC_MAP_H03, 0);
	case PIC_MAP_S04:
		return _mapScene->findPictureObjectById(PIC_MAP_H04, 0);
	case PIC_MAP_S05:
		return _mapScene->findPictureObjectById(PIC_MAP_H05, 0);
	case PIC_MAP_S06:
		return _mapScene->findPictureObjectById(PIC_MAP_H06, 0);
	case PIC_MAP_S07:
		return _mapScene->findPictureObjectById(PIC_MAP_H07, 0);
	case PIC_MAP_S09:
		return _mapScene->findPictureObjectById(PIC_MAP_H09, 0);
	case PIC_MAP_S08:
		return _mapScene->findPictureObjectById(PIC_MAP_H08, 0);
	case PIC_MAP_S10:
		return _mapScene->findPictureObjectById(PIC_MAP_H10, 0);
	case PIC_MAP_S11:
		return _mapScene->findPictureObjectById(PIC_MAP_H11, 0);
	case PIC_MAP_S12:
		return _mapScene->findPictureObjectById(PIC_MAP_H12, 0);
	case PIC_MAP_S13:
		return _mapScene->findPictureObjectById(PIC_MAP_H13, 0);
	case PIC_MAP_S14:
		return _mapScene->findPictureObjectById(PIC_MAP_H14, 0);
	case PIC_MAP_S15:
		return _mapScene->findPictureObjectById(PIC_MAP_H15, 0);
	case PIC_MAP_S16:
		return _mapScene->findPictureObjectById(PIC_MAP_H16, 0);
	case PIC_MAP_S17:
		return _mapScene->findPictureObjectById(PIC_MAP_H17, 0);
	case PIC_MAP_S1819:
		return _mapScene->findPictureObjectById(PIC_MAP_H18, 0);
	case PIC_MAP_S20:
		return _mapScene->findPictureObjectById(PIC_MAP_H20, 0);
	case PIC_MAP_S21:
		return _mapScene->findPictureObjectById(PIC_MAP_H21, 0);
	case PIC_MAP_S22:
		return _mapScene->findPictureObjectById(PIC_MAP_H22, 0);
	case PIC_MAP_S23_1:
	case PIC_MAP_S23_2:
		return _mapScene->findPictureObjectById(PIC_MAP_H23, 0);
	case PIC_MAP_S24:
		return _mapScene->findPictureObjectById(PIC_MAP_H24, 0);
	case PIC_MAP_S25:
		return _mapScene->findPictureObjectById(PIC_MAP_H25, 0);
	case PIC_MAP_S26:
		return _mapScene->findPictureObjectById(PIC_MAP_H26, 0);
	case PIC_MAP_S27:
		return _mapScene->findPictureObjectById(PIC_MAP_H27, 0);
	case PIC_MAP_S28:
		return _mapScene->findPictureObjectById(PIC_MAP_H28, 0);
	case PIC_MAP_S29:
		return _mapScene->findPictureObjectById(PIC_MAP_H29, 0);
	case PIC_MAP_S30:
		return _mapScene->findPictureObjectById(PIC_MAP_H30, 0);
	case PIC_MAP_S31_1:
	case PIC_MAP_S31_2:
		return _mapScene->findPictureObjectById(PIC_MAP_H31, 0);
	case PIC_MAP_S32_1:
	case PIC_MAP_S32_2:
		return _mapScene->findPictureObjectById(PIC_MAP_H32, 0);
	case PIC_MAP_S33:
		return _mapScene->findPictureObjectById(PIC_MAP_H33, 0);
	case PIC_MAP_S34:
		return _mapScene->findPictureObjectById(PIC_MAP_H34, 0);
	case PIC_MAP_S35:
		return _mapScene->findPictureObjectById(PIC_MAP_H35, 0);
	case PIC_MAP_S36:
		return _mapScene->findPictureObjectById(PIC_MAP_H36, 0);
	case PIC_MAP_S37:
		return _mapScene->findPictureObjectById(PIC_MAP_H37, 0);
	case PIC_MAP_S38:
		return _mapScene->findPictureObjectById(PIC_MAP_H38, 0);
	default:
		return nullptr;
	}
}

bool MapWindow::isSceneEnabled(int sceneId) {
	int id = getScenePicture(sceneId)->_id;

	for (int i = 0; i < 200; i++) {
		int mapPic = g_ngi->_mapTable[i] >> 16;
		if (!mapPic)
			return false;

		if (mapPic == id)
			return (g_ngi->_mapTable[i] & 0xffff) == 1;
	}

	return false;
}

bool MapWindow::checkScenePass(WinPreloadItem *item) {
	bool res = true;

	switch (item->preloadId1) {
	case SC_13:
		if (!isSceneEnabled(SC_14))
			res = false;
		break;

	case SC_27:
		if (item->sceneId == SC_25) {
			item->param = TrubaRight;
		} else {
			res = false;
		}
		break;

	case SC_25:
		if (g_ngi->getStateId(sO_Board_25) != g_ngi->getStateValue(sO_Board_25, sO_NearDudesStairs)) {
			res = false;
		}
		break;

	default:
		break;
	}

	switch (item->sceneId) {
	case SC_13:
		if (isSceneEnabled(SC_14)) {
			item->param = TrubaLeft;
			break;
		}
		item->param = TrubaUp;
		break;

	case SC_27:
		res = false;
		break;

	case SC_25:
		if (g_ngi->getStateId(sO_Pool) != g_ngi->getStateValue(sO_Pool, sO_Empty)) {
			if (g_ngi->getStateId(sO_Pool) != g_ngi->getStateValue(sO_Pool, sO_HalfFull))
				res = false;
		}
		break;

	case SC_29:
		if (isSceneEnabled(SC_30)) {
			item->param = TrubaLeft;
			break;
		}
		item->param = TrubaUp;
		break;

	default:
		break;
	}

	if ((item->sceneId != SC_37 && item->preloadId1 != SC_37)
		|| (g_ngi->getStateId(sO_Jawcrucnher) != g_ngi->getStateValue(sO_Jawcrucnher, sO_WithoutCarpet))) {
			return res;
	} else {
		res = false;
	}
	return res;
}

void NGIEngine::openMap() {
	if (!_modalObject) {
		MapWindow *map = new MapWindow;

		_modalObject = map;

		map->initMap();
	}
}

ModalFinal::ModalFinal() {
	_flags = 0;
	_counter = 255;
	_sfxVolume = g_ngi->_sfxVolume;
}

ModalFinal::~ModalFinal() {
	if (g_vars->sceneFinal_var01) {
		g_ngi->_gameLoader->unloadScene(SC_FINAL2);
		g_ngi->_gameLoader->unloadScene(SC_FINAL3);
		g_ngi->_gameLoader->unloadScene(SC_FINAL4);

		g_ngi->_currentScene = g_ngi->findScene(SC_FINAL1);

		g_ngi->stopAllSounds();

		g_vars->sceneFinal_var01 = 0;
	}

	g_ngi->_sfxVolume = _sfxVolume;
}

bool ModalFinal::init(int counterdiff) {
	if (g_vars->sceneFinal_var01) {
		g_ngi->_gameLoader->updateContent(42);

		return true;
	}

	if (_counter > 0) {
		_flags |= 2u;

		g_ngi->_gameLoader->updateContent(42);

		return true;
	}

	unloadScenes();

	// ModalFinal_init (430A00): the object is deleted, its destructor restores the volume
	delete this;

	g_ngi->_modalObject = new ModalCredits();

	return true;
}

void ModalFinal::unloadScenes() {
	g_ngi->_gameLoader->unloadScene(SC_FINAL2);
	g_ngi->_gameLoader->unloadScene(SC_FINAL3);
	g_ngi->_gameLoader->unloadScene(SC_FINAL4);

	g_ngi->_currentScene = g_ngi->findScene(SC_FINAL1);

	g_ngi->stopAllSounds();
}

bool ModalFinal::handleMessage(Command *cmd) {
	if (cmd->_cmd == kCmdMessage && cmd->_messageNum == kMsgKeyDown && cmd->_param == kActionPause) {
		g_ngi->_modalObject = new MainMenu();
		g_ngi->_modalObject->_parentObj = this;

		return true;
	}

	return false;
}

void ModalFinal::update() {
	if (g_ngi->_currentScene) {
		g_ngi->_currentScene->render();

		if (_flags & 1) {
			g_ngi->drawAlphaRectangle(0, 0, 800, 600, 0xff - _counter);

			_counter += 10;

			if (_counter >= 255) {
				_counter = 255;
				_flags &= 0xfe;
			}
		} else {
			if (!(_flags & 2))
				return;

			g_ngi->drawAlphaRectangle(0, 0, 800, 600, 0xff - _counter);
			_counter -= 10;

			if (_counter <= 0) {
				_counter = 0;
				_flags &= 0xFD;
			}
		}

		g_ngi->_sfxVolume = _counter * (_sfxVolume + 3000) / 255 - 3000;

		g_ngi->updateSoundVolume();
	}
}

ModalCredits::ModalCredits() {
	if (g_ngi->getGameGID() == GID_PILOT7) {
		// credits_ctor (42CCF0)
		_sceneTitles = g_ngi->findScene(3582);
		_creditsPic = _sceneTitles->findPictureObjectById(3583, 0);
		_creditsPic->_flags |= 4;

		_fadeIn = true;
		_fadeOut = false;

		const Dims dims = _creditsPic->getFullSize();

		_countdown = dims.y / 2 + 270;
		_sfxVolume = g_ngi->_sfxVolume;

		_currY = 630;
		_maxY = 600 - dims.y;
		_currX = 400 - dims.x / 2;

		_creditsPic->setPos(_currX, _currY);

		_sceneTitles->findPictureObjectById(3604, 0)->setFlags(4);

		g_ngi->setSceneMusicParameters(Pilot7::project_getSceneVar(3582));

		g_ngi->_sfxVolume = -3000;
		return;
	}

	_sceneTitles = g_ngi->findScene(SC_TITLES);

	_creditsPic = _sceneTitles->findPictureObjectById(PIC_TTL_CREDITS, 0);
	_creditsPic->_flags |= 4;

	_fadeIn = true;
	_fadeOut = false;

	const Dims dims = _creditsPic->getFullSize();

	_countdown = dims.y / 2 + 470;
	_sfxVolume = g_ngi->_sfxVolume;

	_currY = 630;
	_maxY = -1000 - dims.y;

	_currX = 400 - dims.x / 2;

	_creditsPic->setPos(_currX, _currY);

	Common::Keymapper *keymapper = g_system->getEventManager()->getKeymapper();
	keymapper->getKeymap("ngi-default")->setEnabled(false);
	keymapper->getKeymap("credits")->setEnabled(true);
}

ModalCredits::~ModalCredits() {
	if (g_ngi->getGameGID() == GID_PILOT7) {
		// CreditsController_dtor_ (42CE40)
		g_ngi->_gameLoader->unloadScene(3582);
		g_ngi->_sfxVolume = _sfxVolume;
		return;
	}

	g_ngi->_gameLoader->unloadScene(SC_TITLES);

	g_ngi->_sfxVolume = _sfxVolume;

	Common::Keymapper *keymapper = g_system->getEventManager()->getKeymapper();
	keymapper->getKeymap("credits")->setEnabled(false);
	keymapper->getKeymap("ngi-default")->setEnabled(true);
}

bool ModalCredits::handleMessage(Command *cmd) {
	if (g_ngi->getGameGID() == GID_PILOT7) {
		// CreditsController_handleMessage (42CF90)
		if (cmd->_cmd != kCmdMessage || cmd->_messageNum != kMsgKeyDown || cmd->_param != 27)
			return false;

		_fadeIn = false;
		return true;
	}

	if (cmd->_cmd == kCmdMessage && cmd->_messageNum == kMsgKeyDown && cmd->_param == kActionSkipCredits) {
		_fadeIn = false;

		return true;
	}

	return false;
}

bool ModalCredits::init(int counterdiff) {
	if (g_ngi->getGameGID() == GID_PILOT7) {
		// credits_init (42CEB0)
		if (_fadeIn || _fadeOut) {
			_countdown--;

			if (_countdown < 0)
				_fadeIn = false;

			_creditsPic->setPos(_currX, _currY);

			if (_currY > -3240)
				_currY -= 2;

			g_ngi->setCursor(380);
			Pilot7::music_tick();
		} else {
			if (_parentObj)
				return false;

			// pilot7-et (4297B0): the volume of the game comes back before the menu is made
			if (Pilot7::usesEstonianExe())
				g_ngi->_sfxVolume = _sfxVolume;

			Pilot7::credits_openMenu();

			delete this;
		}

		return true;
	}

	if (_fadeIn || _fadeOut) {
		_countdown--;

		if (_countdown < 0)
			_fadeIn = false;

		_creditsPic->setPos(_currX, _currY);

		if (_currY > _maxY)
			_currY -= 2;
	} else {
		if (_parentObj)
			return 0;

		// CreditsController_init (431590): the object is deleted before the menu is made
		delete this;

		MainMenu *menu = new MainMenu;

		g_ngi->_modalObject = menu;

		menu->_restartOnContinue = 1;
	}

	return true;
}

void ModalCredits::update() {
	if (_fadeOut) {
		if (_fadeIn) {
			_sceneTitles->render();

			return;
		}
	} else if (_fadeIn) {
		g_ngi->sceneFade(_sceneTitles, true);
		_fadeOut = 1;

		return;
	}

	if (_fadeOut) {
		g_ngi->sceneFade(_sceneTitles, false);
		_fadeOut = 0;
		return;
	}

	_sceneTitles->render();
}

MainMenu::MainMenu() {
	_lastArea = nullptr;
	_hoverAreaId = 0;
	_restartOnContinue = 0;
	_scene = g_ngi->findScene(SC_MAINMENU);
	_debugKeyCount = 0;
	_sliderOffset = 0;
	_screct.left = g_ngi->_sceneRect.left;
	_screct.top = g_ngi->_sceneRect.top;
	_screct.right = g_ngi->_sceneRect.right;
	_screct.bottom = g_ngi->_sceneRect.bottom;

	if (g_ngi->_currentScene) {
		_bgX = g_ngi->_currentScene->_x;
		_bgY = g_ngi->_currentScene->_y;
	} else {
		_bgX = 0;
		_bgY = 0;
	}

	g_ngi->_sceneRect.top = 0;
	g_ngi->_sceneRect.left = 0;
	g_ngi->_sceneRect.right = 800;
	g_ngi->_sceneRect.bottom = 600;

	MenuArea *area;

	_areas.push_back(MenuArea());
	area = &_areas.back();
	area->picIdL = PIC_MNU_EXIT_L;
	area->picObjD = nullptr;
	area->picObjL = _scene->findPictureObjectById(area->picIdL, 0);
	area->picObjL->_flags &= 0xFFFB;

	_areas.push_back(MenuArea());
	area = &_areas.back();
	area->picIdL = PIC_MNU_CONTINUE_L;
	area->picObjD = nullptr;
	area->picObjL = _scene->findPictureObjectById(area->picIdL, 0);
	area->picObjL->_flags &= 0xFFFB;

	if (isSaveAllowed()) {
		_areas.push_back(MenuArea());
		area = &_areas.back();
		area->picIdL = PIC_MNU_SAVE_L;
		area->picObjD = nullptr;
		area->picObjL = _scene->findPictureObjectById(area->picIdL, 0);
		area->picObjL->_flags &= 0xFFFB;
	}

	_areas.push_back(MenuArea());
	area = &_areas.back();
	area->picIdL = PIC_MNU_LOAD_L;
	area->picObjD = nullptr;
	area->picObjL = _scene->findPictureObjectById(area->picIdL, 0);
	area->picObjL->_flags &= 0xFFFB;

	_areas.push_back(MenuArea());
	area = &_areas.back();
	area->picIdL = PIC_MNU_RESTART_L;
	area->picObjD = nullptr;
	area->picObjL = _scene->findPictureObjectById(area->picIdL, 0);
	area->picObjL->_flags &= 0xFFFB;

	_areas.push_back(MenuArea());
	area = &_areas.back();
	area->picIdL = PIC_MNU_AUTHORS_L;
	area->picObjD = nullptr;
	area->picObjL = _scene->findPictureObjectById(area->picIdL, 0);
	area->picObjL->_flags &= 0xFFFB;

	_areas.push_back(MenuArea());
	area = &_areas.back();
	area->picIdL = PIC_MNU_SLIDER_L;
	area->picObjD = _scene->findPictureObjectById(PIC_MNU_SLIDER_D, 0);
	area->picObjD->_flags |= 4;
	area->picObjL = _scene->findPictureObjectById(area->picIdL, 0);
	area->picObjL->_flags &= 0xFFFB;

	_menuSliderIdx = _areas.size() - 1;

	_areas.push_back(MenuArea());
	area = &_areas.back();
	area->picIdL = PIC_MNU_MUSICSLIDER_L;
	area->picObjD = _scene->findPictureObjectById(PIC_MNU_MUSICSLIDER_D, 0);
	area->picObjD->_flags |= 4;
	area->picObjL = _scene->findPictureObjectById(area->picIdL, 0);
	area->picObjL->_flags &= 0xFFFB;

	_musicSliderIdx = _areas.size() - 1;

	if (g_ngi->_mainMenu_debugEnabled)
		enableDebugMenu();

	setSliderPos();
}

void MainMenu::update() {
	_scene->render();
}

bool MainMenu::handleMessage(Command *message) {
	if (message->_cmd != kCmdMessage)
		return false;

	if (!_scene)
		return false;

	Common::Point point;

	if (message->_messageNum == kMsgLButtonDown) {
		point.x = message->_x;
		point.y = message->_y;

		int numarea = checkHover(point);

		if (numarea >= 0) {
			if (numarea == _menuSliderIdx) {
				_lastArea = &_areas[_menuSliderIdx];
				_sliderOffset = _lastArea->picObjL->_x - point.x;

				return false;
			}

			if (numarea == _musicSliderIdx) {
				_lastArea = &_areas[_musicSliderIdx];
				_sliderOffset = _lastArea->picObjL->_x - point.x;

				return false;
			}

			_hoverAreaId = _areas[numarea].picIdL;
		}

		return false;
	}

	if (message->_messageNum == kMsgLButtonUp) {
		if (_lastArea)
			_lastArea = nullptr;

		return false;
	}

	if (message->_messageNum != kMsgKeyDown)
		return false;

	if (message->_param == kActionPause)
		_hoverAreaId = PIC_MNU_CONTINUE_L;
	else
		enableDebugMenu(message->_param);

	return false;
}

bool MainMenu::init(int counterdiff) {
	switch (_hoverAreaId) {
	case PIC_MNU_RESTART_L:
		g_ngi->restartGame();

		if (this == g_ngi->_modalObject)
			return false;

		delete this;
		break;

	case PIC_MNU_EXIT_L:
		{
			QueryDlg *mq = new QueryDlg();

			g_ngi->_modalObject = mq;

			mq->_parentObj = this;
			mq->create(_scene, _scene, PIC_MEX_BGR);

			_hoverAreaId = 0;

			return true;
		}

	case PIC_MNU_DEBUG_L:
		g_ngi->_gameLoader->unloadScene(SC_MAINMENU);
		_scene = nullptr;
		g_ngi->_sceneRect = _screct;

		if (!g_ngi->_currentScene)
			error("MainMenu::init: Bad state");

		g_ngi->_currentScene->_x = _bgX;
		g_ngi->_currentScene->_y = _bgY;

		g_ngi->_gameLoader->preloadScene(g_ngi->_currentScene->_sceneId, SC_DBGMENU);

		return false;

	case PIC_MNU_CONTINUE_L:
		if (!_restartOnContinue) {
			g_ngi->_gameLoader->unloadScene(SC_MAINMENU);
			_areas.clear();
			_scene = nullptr;
			g_ngi->_sceneRect = _screct;

			if (g_ngi->_currentScene) {
				g_ngi->_currentScene->_x = _bgX;
				g_ngi->_currentScene->_y = _bgY;
			}

			return false;
		}

		g_ngi->restartGame();

		if (this == g_ngi->_modalObject)
			return false;

		delete this;
		break;

	case PIC_MNU_AUTHORS_L:
		g_ngi->_modalObject = new ModalCredits();
		g_ngi->_modalObject->_parentObj = this;

		_hoverAreaId = 0;

		return true;

	case PIC_MNU_SAVE_L:
	case PIC_MNU_LOAD_L:
		{
			SaveGameDlg *sg = new SaveGameDlg();

			g_ngi->_modalObject = sg;
			g_ngi->_modalObject->_parentObj = _parentObj;

			int mode = 0;
			if (_hoverAreaId == PIC_MNU_SAVE_L)
				mode = 1;

			sg->setup(g_ngi->findScene(SC_MAINMENU), mode);
			sg->setScene(g_ngi->findScene(SC_MAINMENU));

			sg->_rect = _screct;
			sg->_oldBgX = _bgX;
			sg->_oldBgY = _bgY;

			delete this;
		}

		break;

	default:
		if (_lastArea) {
			updateSliderPos();
		} else {
			g_ngi->_cursorId = PIC_CSR_DEFAULT;

			int idx = checkHover(g_ngi->_mouseScreenPos);

			if (idx < 0)
				goto LABEL_40;

			g_ngi->_cursorId = PIC_CSR_DEFAULT;

			if (idx != this->_menuSliderIdx && idx != this->_musicSliderIdx )
				goto LABEL_40;
		}

		g_ngi->_cursorId = PIC_CSR_LIFT;

	LABEL_40:
		g_ngi->setCursor(g_ngi->_cursorId);

		updateVolume();

		return true;
	}

	return true;
}

void MainMenu::updateVolume() {
	if (g_ngi->_soundEnabled) {
		for (int s = 0; s < g_ngi->_currSoundListCount; s++)
			for (int i = 0; i < g_ngi->_currSoundList1[s]->getCount(); i++) {
				updateSoundVolume(g_ngi->_currSoundList1[s]->getSoundByIndex(i));
			}
	}
}

void MainMenu::updateSoundVolume(Sound &snd) {
	if (!snd._objectId)
		return;

	AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(snd._objectId);
	if (!ani)
		return;

	int a, b;

	if (ani->pivotX() >= _screct.left) {
		int par, pan;

		if (ani->pivotX() <= _screct.right) {
			int dx;

			if (ani->pivotY() <= _screct.bottom) {
				if (ani->pivotY() >= _screct.top) {
					snd.attenuate(g_ngi->_sfxVolume, 0);

					return;
				}
				dx = _screct.top - ani->pivotY();
			} else {
				dx = ani->pivotY() - _screct.bottom;
			}

			par = 0;

			if (dx > 800) {
				snd.attenuate(-3500, 0);
				return;
			}

			pan = -3500;
			a = g_ngi->_sfxVolume - (-3500);
			b = 800 - dx;
		} else {
			int dx = ani->pivotX() - _screct.right;

			if (dx > 800) {
				snd.attenuate(-3500, 0);
				return;
			}

			pan = -3500;
			par = dx * (-3500) / -800;
			a = g_ngi->_sfxVolume - (-3500);
			b = 800 - dx;
		}

		int32 pp = b * a;

		snd.attenuate(pan + pp / 800, par);

		return;
	}

	int dx = _screct.left - ani->pivotX();
	if (dx <= 800) {
		int32 s = (800 - dx) * (g_ngi->_sfxVolume - (-3500));
		int32 p = -3500 + s / 800;

		if (p > g_ngi->_sfxVolume)
			p = g_ngi->_sfxVolume;

		snd.attenuate(p, dx * (-3500) / 800);
	} else {
		snd.attenuate(-3500, 0);
	}
}

void MainMenu::updateSliderPos() {
	if (_lastArea->picIdL == PIC_MNU_SLIDER_L) {
		int x = g_ngi->_mouseScreenPos.x + _sliderOffset;

		if (x >= 65) {
			if (x > 238)
				x = 238;
		} else {
			x = 65;
		}

		_lastArea->picObjD->setPos(x, _lastArea->picObjD->_y);
		_lastArea->picObjL->setPos(x, _lastArea->picObjD->_y);

		int vol = 1000 * (3 * x - 195);
		g_ngi->_sfxVolume = vol / 173 - 3000;

		if (!(vol / 173))
			g_ngi->_sfxVolume = -10000;

		g_ngi->updateSoundVolume();
	} else if (_lastArea->picIdL == PIC_MNU_MUSICSLIDER_L) {
		int x = g_ngi->_mouseScreenPos.x + _sliderOffset;

		if (x >= 65) {
			if (x > 238)
				x = 238;
		} else {
			x = 65;
		}

		_lastArea->picObjD->setPos(x, _lastArea->picObjD->_y);
		_lastArea->picObjL->setPos(x, _lastArea->picObjD->_y);

		g_ngi->setMusicVolume(255 * (x - 65) / 173);
	}
}

int MainMenu::checkHover(Common::Point &point) {
	// MainMenu_checkHover (433320): every area is updated, the last hit wins
	int hit = -1;

	for (uint i = 0; i < _areas.size(); i++) {
		if (_areas[i].picObjL->hit(point.x, point.y)) {
			_areas[i].picObjL->_flags |= 4;
			hit = i;
		} else {
			_areas[i].picObjL->_flags &= 0xFFFB;
		}
	}

	if (hit >= 0)
		return hit;

	if (isOverArea(_areas[_menuSliderIdx].picObjL, &point)) {
		_areas[_menuSliderIdx].picObjL->_flags |= 4;

		return _menuSliderIdx;
	}

	if (isOverArea(_areas[_musicSliderIdx].picObjL, &point)) {
		_areas[_musicSliderIdx].picObjL->_flags |= 4;

		return _musicSliderIdx;
	}

	return -1;
}

bool MainMenu::isOverArea(PictureObject *obj, Common::Point *point) {
	const Dims dims = obj->getFullSize();

	int left = point->x - 8;
	int right = point->x + 12;
	int down = point->y - 11;
	int up = point->y + 9;

	// MainMenu_isOverArea (433280): the box and the picture overlap
	return left <= obj->_x + dims.x && obj->_x <= right && down <= obj->_y + dims.y && obj->_y <= up;
}

bool MainMenu::isSaveAllowed() {
	if (!g_ngi->_isSaveAllowed)
		return false;

	if (g_ngi->_aniMan->_flags & 0x100)
		return false;

	for (Common::Array<MessageQueue *>::iterator s = g_ngi->_globalMessageQueueList->begin(); s != g_ngi->_globalMessageQueueList->end(); ++s) {
		if (!(*s)->_isFinished && ((*s)->getFlags() & 1))
			return false;
	}

	return true;
}

void MainMenu::enableDebugMenu(char c) {
	const char deb[] = "debuger";

	if (c == deb[_debugKeyCount]) {
		_debugKeyCount++;

		if (deb[_debugKeyCount] )
			return;

		enableDebugMenu();
	}

	_debugKeyCount = 0;
}

void MainMenu::enableDebugMenu() {
	for (uint i = 0; i < _areas.size(); i++)
		if (_areas[i].picIdL == PIC_MNU_DEBUG_L)
			return;

	_areas.push_back(MenuArea());
	MenuArea *area = &_areas.back();
	area->picIdL = PIC_MNU_DEBUG_L;
	area->picObjD = nullptr;
	area->picObjL = _scene->findPictureObjectById(area->picIdL, 0);
	area->picObjL->_flags &= 0xFFFB;

	g_ngi->_mainMenu_debugEnabled = true;
}

void MainMenu::setSliderPos() {
	int x = 173 * (g_ngi->_sfxVolume + 3000) / 3000 + 65;
	PictureObject *obj = _areas[_menuSliderIdx].picObjD;

	if (x >= 65) {
		if (x > 238)
			x = 238;
	} else {
		x = 65;
	}

	obj->setPos(x, obj->_y);
	_areas[_menuSliderIdx].picObjL->setPos(x, obj->_y);

	x = 173 * g_ngi->_musicVolume / 255 + 65;
	obj = _areas[_musicSliderIdx].picObjD;

	if (x >= 65) {
		if (x > 238)
			x = 238;
	} else {
		x = 65;
	}

	obj->setPos(x, obj->_y);
	_areas[_musicSliderIdx].picObjL->setPos(x, obj->_y);
}

ModalHelp::ModalHelp() {
	_mainMenuScene = nullptr;
	_bg = nullptr;
	_isRunning = false;
	_rect = g_ngi->_sceneRect;
	_hx = g_ngi->_currentScene->_x;
	_hy = g_ngi->_currentScene->_y;

	g_ngi->_sceneRect.left = 0;
	g_ngi->_sceneRect.bottom = 600;
	g_ngi->_sceneRect.top = 0;
	g_ngi->_sceneRect.right = 800;
}

ModalHelp::~ModalHelp() {
	g_ngi->_gameLoader->unloadScene(SC_MAINMENU);

	g_ngi->_sceneRect = _rect;

	g_ngi->_currentScene->_x = _hx;
	g_ngi->_currentScene->_y = _hy;
}

bool ModalHelp::handleMessage(Command *cmd) {
	if (cmd->_cmd == kCmdMessage) {
		int msg = cmd->_messageNum;

		if (msg == 29 || msg == 36 || msg == 107) {
			_isRunning = 0;

			return true;
		}
	}

	return false;
}

bool ModalHelp::init(int counterdiff) {
	g_ngi->setCursor(PIC_CSR_DEFAULT);

	return _isRunning;
}

void ModalHelp::update() {
	g_ngi->_sceneRect.left = 0;
	g_ngi->_sceneRect.top = 0;
	g_ngi->_sceneRect.right = 800;
	g_ngi->_sceneRect.bottom = 600;

	_bg->render(0, 0, 0, 0);
}

void ModalHelp::launch() {
	_mainMenuScene = g_ngi->findScene(SC_MAINMENU);

	if (_mainMenuScene) {
		if (g_ngi->isDemo() && g_ngi->getLanguage() == Common::RU_RUS)
			_bg = _mainMenuScene->findPictureObjectById(364, 0)->_picture;
		else
			_bg = _mainMenuScene->findPictureObjectById(PIC_HLP_BGR, 0)->_picture;
		_isRunning = 1;
	}
}

QueryDlg::QueryDlg() {
	_bgScene = nullptr;
	_bg = nullptr;
	_okBtn = nullptr;
	_cancelBtn = nullptr;
	_queryResult = -1;
}

QueryDlg::~QueryDlg() {
	_bg->_flags &= 0xFFFB;
	_cancelBtn->_flags &= 0xFFFB;
	_okBtn->_flags &= 0xFFFB;
}

bool QueryDlg::create(Scene *sc, Scene *bgScene, int id) {
	if (g_ngi->isDemo() && g_ngi->getLanguage() == Common::RU_RUS) {
		Common::Keymapper *keymapper = g_system->getEventManager()->getKeymapper();
		keymapper->getKeymap("ngi-default")->setEnabled(false);
		keymapper->getKeymap("dialog")->setEnabled(true);

		_bg = sc->findPictureObjectById(386, 0);

		if (!_bg)
			return false;

		_okBtn = sc->findPictureObjectById(392, 0);

		if (!_okBtn)
			return false;

		_cancelBtn = sc->findPictureObjectById(396, 0);

		if (!_cancelBtn)
			return 0;

		_queryResult = -1;
		_bgScene = bgScene;

		return true;
	}

	if (id == PIC_MEX_BGR) {
		Common::Keymapper *keymapper = g_system->getEventManager()->getKeymapper();
		keymapper->getKeymap("ngi-default")->setEnabled(false);
		keymapper->getKeymap("dialog")->setEnabled(true);

		_bg = sc->findPictureObjectById(PIC_MEX_BGR, 0);

		if (!_bg)
			return false;

		_okBtn = sc->findPictureObjectById(PIC_MEX_OK, 0);

		if (!_okBtn)
			return false;

		_cancelBtn = sc->findPictureObjectById(PIC_MEX_CANCEL, 0);

		if (!_cancelBtn)
			return false;
	} else {
		if (id != PIC_MOV_BGR)
			return false;

		_bg = sc->findPictureObjectById(PIC_MOV_BGR, 0);

		if (!_bg)
			return false;

		_okBtn = sc->findPictureObjectById(PIC_MOV_OK, 0);

		if (!_okBtn)
			return false;

		_cancelBtn = sc->findPictureObjectById(PIC_MOV_CANCEL, 0);

		if (!_cancelBtn)
			return false;
	}

	_queryResult = -1;
	_bgScene = bgScene;

	return true;
}

void QueryDlg::update() {
	if (_bgScene)
		_bgScene->render();

	_bg->render();

	if (_okBtn->_flags & 4)
		_okBtn->render();

	if (_cancelBtn->_flags & 4)
		_cancelBtn->render();
}

bool QueryDlg::handleMessage(Command *cmd) {
	if (cmd->_cmd == kCmdMessage) {
		if (cmd->_messageNum == kMsgLButtonDown) {
			if (_okBtn->isPointInside(g_ngi->_mouseScreenPos.x, g_ngi->_mouseScreenPos.y)) {
				_queryResult = 1;

				return false;
			}

			if (_cancelBtn->isPointInside(g_ngi->_mouseScreenPos.x, g_ngi->_mouseScreenPos.y))
				_queryResult = 0;
		} else if (cmd->_messageNum == kMsgKeyDown && cmd->_param == kActionCloseDialog) {
			_queryResult = 0;

			return false;
		}
	}

	return false;
}

bool QueryDlg::init(int counterdiff) {
	if (_okBtn->isPointInside(g_ngi->_mouseScreenPos.x, g_ngi->_mouseScreenPos.y))
		_okBtn->_flags |= 4;
	else
		_okBtn->_flags &= 0xFFFB;

	if (_cancelBtn->isPointInside(g_ngi->_mouseScreenPos.x, g_ngi->_mouseScreenPos.y))
		_cancelBtn->_flags |= 4;
	else
		_cancelBtn->_flags &= 0xFFFB;

	if (_queryResult == -1) {
		return true;
	} else {
		if (g_ngi->isDemo() && g_ngi->getLanguage() == Common::RU_RUS) {
			Common::Keymapper *keymapper = g_system->getEventManager()->getKeymapper();
			keymapper->getKeymap("dialog")->setEnabled(false);
			keymapper->getKeymap("ngi-default")->setEnabled(true);

			if (!_queryResult)
				return false;

			ModalDemo *demo = new ModalDemo;
			demo->launch();

			g_ngi->_modalObject = demo;

			return true;
		}

		if (_bg->_id == PIC_MEX_BGR) {
			_cancelBtn->_flags &= 0xFFFB;
			_okBtn->_flags &= 0xFFFB;

			if (_queryResult == 1) {
				if (_bgScene)
					g_ngi->sceneFade(_bgScene, false);

				g_ngi->_gameContinue = false;

				return false;
			} else if (_queryResult == 0) {
				Common::Keymapper *keymapper = g_system->getEventManager()->getKeymapper();
				keymapper->getKeymap("dialog")->setEnabled(false);
				keymapper->getKeymap("ngi-default")->setEnabled(true);
			}
		}
	}

	return false;
}

SaveGameDlg::SaveGameDlg() {
	_oldBgX = 0;
	_oldBgY = 0;

	_bgr = nullptr;
	_okD = nullptr;
	_okL = nullptr;
	_cancelD = nullptr;
	_cancelL = nullptr;
	_emptyD = nullptr;
	_emptyL = nullptr;
	_fullD = nullptr;
	_fullL = nullptr;
	_menuScene = nullptr;
	_queryRes = -1;
	_rect = g_ngi->_sceneRect;
	_queryDlg = nullptr;
	_isSaving = 1;

	_objtype = kObjTypeModalSaveGame;

	Common::Keymapper *keymapper = g_system->getEventManager()->getKeymapper();
	keymapper->getKeymap("ngi-default")->setEnabled(false);
	keymapper->getKeymap("dialog")->setEnabled(true);
}

SaveGameDlg::~SaveGameDlg() {
	g_ngi->_sceneRect = _rect;

	Common::Keymapper *keymapper = g_system->getEventManager()->getKeymapper();
	keymapper->getKeymap("dialog")->setEnabled(false);
	keymapper->getKeymap("ngi-default")->setEnabled(true);
}

void SaveGameDlg::setScene(Scene *sc) {
	_queryRes = -1;
	_menuScene = sc;
}

void SaveGameDlg::processKey(int action) {
	if (action == kActionCloseDialog)
		_queryRes = 0;
}

bool SaveGameDlg::init(int counterdiff) {
	if (_queryDlg) {
		if (!_queryDlg->init(counterdiff)) {
			if (!_queryDlg->getRetVal())
				_queryRes = -1;

			delete _queryDlg;
			_queryDlg = nullptr;
		}

		return true;
	}

	if (_queryRes == -1)
		return true;

	g_ngi->_sceneRect = _rect;

	if (g_ngi->_currentScene) {
		g_ngi->_currentScene->_x = _oldBgX;
		g_ngi->_currentScene->_y = _oldBgY;
	}

	if (!_queryRes) {
		MainMenu *m = new MainMenu;

		g_ngi->_modalObject = m;

		m->_parentObj = _parentObj;
		m->_screct = _rect;
		m->_bgX = _oldBgX;
		m->_bgY = _oldBgY;

		delete this;

		return true;
	}

	return false;
}

void SaveGameDlg::setup(Scene *sc, int mode) {
	_files.clear();
	_arrayL.clear();
	_arrayD.clear();
	_isSaving = mode;

	if (mode) {
		_bgr = sc->findPictureObjectById(PIC_MSV_BGR, 0);
		_cancelD = sc->findPictureObjectById(PIC_MSV_CANCEL_D, 0);
		_cancelL = sc->findPictureObjectById(PIC_MSV_CANCEL_L, 0);
		_okD = sc->findPictureObjectById(PIC_MSV_OK_D, 0);
		_okL = sc->findPictureObjectById(PIC_MSV_OK_L, 0);
		_emptyD = sc->findPictureObjectById(PIC_MSV_EMPTY_D, 0);
		_emptyL = sc->findPictureObjectById(PIC_MSV_EMPTY_L, 0);
	} else {
		_bgr = sc->findPictureObjectById(PIC_MLD_BGR, 0);
		_cancelD = sc->findPictureObjectById(PIC_MLD_CANCEL_D, 0);
		_cancelL = sc->findPictureObjectById(PIC_MLD_CANCEL_L, 0);
		_okD = sc->findPictureObjectById(PIC_MLD_OK_D, 0);
		_okL = sc->findPictureObjectById(PIC_MLD_OK_L, 0);
		_emptyD = sc->findPictureObjectById(PIC_MSV_EMPTY_D, 0);
		_emptyL = sc->findPictureObjectById(PIC_MSV_EMPTY_D, 0);
	}

	_fullD = sc->findPictureObjectById(PIC_MSV_FULL_D, 0);
	_fullL = sc->findPictureObjectById(PIC_MSV_FULL_L, 0);
	_queryRes = -1;

	_arrayL.push_back(sc->findPictureObjectById(PIC_MSV_0_D, 0));
	_arrayD.push_back(sc->findPictureObjectById(PIC_MSV_0_L, 0));
	_arrayL.push_back(sc->findPictureObjectById(PIC_MSV_1_D, 0));
	_arrayD.push_back(sc->findPictureObjectById(PIC_MSV_1_L, 0));
	_arrayL.push_back(sc->findPictureObjectById(PIC_MSV_2_D, 0));
	_arrayD.push_back(sc->findPictureObjectById(PIC_MSV_2_L, 0));
	_arrayL.push_back(sc->findPictureObjectById(PIC_MSV_3_D, 0));
	_arrayD.push_back(sc->findPictureObjectById(PIC_MSV_3_L, 0));
	_arrayL.push_back(sc->findPictureObjectById(PIC_MSV_4_D, 0));
	_arrayD.push_back(sc->findPictureObjectById(PIC_MSV_4_L, 0));
	_arrayL.push_back(sc->findPictureObjectById(PIC_MSV_5_D, 0));
	_arrayD.push_back(sc->findPictureObjectById(PIC_MSV_5_L, 0));
	_arrayL.push_back(sc->findPictureObjectById(PIC_MSV_6_D, 0));
	_arrayD.push_back(sc->findPictureObjectById(PIC_MSV_6_L, 0));
	_arrayL.push_back(sc->findPictureObjectById(PIC_MSV_7_D, 0));
	_arrayD.push_back(sc->findPictureObjectById(PIC_MSV_7_L, 0));
	_arrayL.push_back(sc->findPictureObjectById(PIC_MSV_8_D, 0));
	_arrayD.push_back(sc->findPictureObjectById(PIC_MSV_8_L, 0));
	_arrayL.push_back(sc->findPictureObjectById(PIC_MSV_9_D, 0));
	_arrayD.push_back(sc->findPictureObjectById(PIC_MSV_9_L, 0));
	_arrayL.push_back(sc->findPictureObjectById(PIC_MSV_DOTS_D, 0));
	_arrayD.push_back(sc->findPictureObjectById(PIC_MSV_DOTS_L, 0));
	_arrayL.push_back(sc->findPictureObjectById(PIC_MSV_DOT_D, 0));
	_arrayD.push_back(sc->findPictureObjectById(PIC_MSV_DOT_L, 0));
	_arrayL.push_back(sc->findPictureObjectById(PIC_MSV_SPACE_D, 0));
	_arrayD.push_back(sc->findPictureObjectById(PIC_MSV_SPACE_L, 0));

	int x = _bgr->_x + _bgr->getFullSize().x / 2;
	int y = _bgr->_y + 90;
	int w;

	_files.clear();
	_files.resize(7);
	for (int i = 0; i < 7; i++) {
		SavegameItem &fileinfo = _files[i];

		Common::strlcpy(fileinfo.filename, g_ngi->getMetaEngine()->getSavegameFile(i,fileinfo.filename).c_str(), sizeof(fileinfo.filename));

		if (!getFileInfo(i, &fileinfo)) {
			fileinfo.empty = true;
			w = _emptyD->getFullSize().x;
		} else {
			w = 0;

			// SaveGameDlg_setup (4319A0): the width of the 16 characters of the date
			for (int j = 0; j < 16; j++) {
				w += _arrayL[(byte)fileinfo.date[j]]->getFullSize().x + 2;
			}
		}

		fileinfo.fx1 = x - w / 2;
		fileinfo.fx2 = x + w / 2;
		fileinfo.fy1 = y;
		fileinfo.fy2 = y + _emptyD->getFullSize().y;
		y = fileinfo.fy2 + 3;
	}
}

char *SaveGameDlg::getRetVal() {
	if (_queryRes <= 0)
		return nullptr;

	return _files[_queryRes - 1].filename;
}

bool SaveGameDlg::getFileInfo(int slot, SavegameItem *fileinfo) {
	Common::ScopedPtr<Common::InSaveFile> f(g_system->getSavefileManager()->openForLoading(
		g_ngi->getMetaEngine()->getSavegameFile(slot,fileinfo->filename)));

	if (!f)
		return false;

	ExtendedSavegameHeader header;
	if (!MetaEngine::readSavegameHeader(f.get(), &header))
		return false;

	// Create the return descriptor
	SaveStateDescriptor desc(g_ngi->getMetaEngine(), slot, header.description);
	char res[17];

	MetaEngine::parseSavegameHeader(&header, &desc);

	snprintf(res, sizeof(res), "%s %s", desc.getSaveDate().c_str(), desc.getSaveTime().c_str());

	for (int i = 0; i < 16; i++) {
		switch (res[i]) {
		case '-':
		case '.':
			fileinfo->date[i] = 11;
			break;
		case ' ':
			fileinfo->date[i] = 12;
			break;
		case ':':
			fileinfo->date[i] = 10;
			break;
		case '0':
		case '1':
		case '2':
		case '3':
		case '4':
		case '5':
		case '6':
		case '7':
		case '8':
		case '9':
			fileinfo->date[i] = res[i] - '0';
			break;
		default:
			error("Incorrect date format: %s", res);
		}
	}

	return true;
}

void SaveGameDlg::update() {
	if (_menuScene)
		_menuScene->render();

	_bgr->render();

	// SaveGameDlg_update (432120): the slots are drawn under the query dialog too
	g_ngi->_cursorId = PIC_CSR_DEFAULT;

	for (uint i = 0; i < _files.size(); i++) {
		if (g_ngi->_mouseScreenPos.x < _files[i].fx1 || g_ngi->_mouseScreenPos.x > _files[i].fx2 ||
			g_ngi->_mouseScreenPos.y < _files[i].fy1 || g_ngi->_mouseScreenPos.y > _files[i].fy2 ) {
			if (_files[i].empty) {
				_emptyD->setPos(_files[i].fx1, _files[i].fy1);
				_emptyD->render();
			} else {
				int x = _files[i].fx1;

				for (int j = 0; j < 16; j++) {
					_arrayL[_files[i].date[j]]->setPos(x + 1, _files[i].fy1);
					_arrayL[_files[i].date[j]]->render();

					x += _arrayL[_files[i].date[j]]->getFullSize().x + 2;
				}
			}
		} else {
			if (_files[i].empty) {
				_emptyL->setPos(_files[i].fx1, _files[i].fy1);
				_emptyL->render();
			} else {
				int x = _files[i].fx1;

				for (int j = 0; j < 16; j++) {
					_arrayD[_files[i].date[j]]->setPos(x + 1, _files[i].fy1);
					_arrayD[_files[i].date[j]]->render();

					x += _arrayD[_files[i].date[j]]->getFullSize().x + 2;
				}
			}
		}
	}

	if (_queryDlg) {
		_queryDlg->update();

		return;
	}

	if (_cancelL->hit(g_ngi->_mouseScreenPos.x, g_ngi->_mouseScreenPos.y))
		_cancelL->render();
	else if (_okL->hit(g_ngi->_mouseScreenPos.x, g_ngi->_mouseScreenPos.y))
		_okL->render();

	g_ngi->setCursor(g_ngi->_cursorId);
}

bool SaveGameDlg::handleMessage(Command *cmd) {
	if (_queryDlg)
		return _queryDlg->handleMessage(cmd);

	if (cmd->_messageNum == kMsgLButtonDown)
		processMouse(cmd->_x, cmd->_y);
	else if (cmd->_messageNum == kMsgKeyDown)
		processKey(cmd->_param);

	return false;
}

void SaveGameDlg::processMouse(int x, int y) {
	// SaveGameDlg_processMouse (4325A0): loading takes a slot with a file only
	for (uint i = 0; i < _files.size(); i++) {
		if (!_isSaving && _files[i].empty)
			continue;

		if (x >= _files[i].fx1 && x <= _files[i].fx2 && y >= _files[i].fy1 && y <= _files[i].fy2) {
			_queryRes = i + 1;

			if (_isSaving && !_files[i].empty) {
				_queryDlg = new QueryDlg;

				_queryDlg->create(_menuScene, nullptr, PIC_MOV_BGR);
			}

			break;
		}
	}

	if (_cancelL->hit(x, y))
		_queryRes = 0;
}

void SaveGameDlg::saveload() {
	if (_objtype != kObjTypeModalSaveGame)
		return;

	if (_isSaving) {
		if (getRetVal()) {
			bool allowed = true;

			for (Common::Array<MessageQueue *>::iterator s = g_ngi->_globalMessageQueueList->begin(); s != g_ngi->_globalMessageQueueList->end(); ++s) {
				if (!(*s)->_isFinished && ((*s)->getFlags() & 1))
					allowed = false;
			}

			if (g_ngi->_isSaveAllowed && allowed)
				g_ngi->_gameLoader->writeSavegame(g_ngi->_currentScene, getRetVal(), "");
		}
	} else {
		if (getRetVal()) {
			if (_parentObj) {
				delete _parentObj;

				_parentObj = nullptr;
			}

			g_ngi->stopAllSoundStreams();
			g_ngi->stopSoundStream2();

			g_ngi->_gameLoader->readSavegame(getRetVal());
		}
	}
}

ModalDemo::ModalDemo() {
	_bg = nullptr;
	_button = nullptr;
	_text = nullptr;

	if (g_ngi->getLanguage() == Common::RU_RUS) {
		_clickedQuit = 0;
		_countdown = -10;
	} else {
		_clickedQuit = -1;
		_countdown = 1000;
	}
	_scene = nullptr;
}

ModalDemo::~ModalDemo() {
	if (_bg)
		_bg->_flags &= 0xFFFB;

	_button->_flags &= 0xFFFB;
	_text->_flags &= 0xFFFB;
}

bool ModalDemo::launch() {
	Scene *sc = g_ngi->findScene(SC_MAINMENU);

	if (g_ngi->getLanguage() == Common::RU_RUS) {
		_scene = sc;

		for (uint i = 1; i < sc->_pictureObjects.size(); i++) {
			if (sc->_pictureObjects[i]->_id == 399)
				sc->_pictureObjects[i]->_flags |= 4;
			else
				sc->_pictureObjects[i]->_flags &= 0xFFFB;
		}

		_button = sc->findPictureObjectById(443, 0);
		_text = sc->findPictureObjectById(402, 0);

		_countdown = -10;

		return true;
	}

	_bg = sc->findPictureObjectById(PIC_POST_BGR, 0);

	if (!_bg)
		return false;

	_button = sc->findPictureObjectById(PIC_POST_BUTTON, 0);
	_text = sc->findPictureObjectById(PIC_POST_TEXT, 0);

	_clickedQuit = -1;

	// fadeout
	warning("STUB: ModelDemo: fadeout");
	update();

	g_ngi->stopAllSoundStreams();
	g_ngi->stopAllSounds();
	g_ngi->playSound(SND_CMN_056, 0);
	g_ngi->playSound(SND_CMN_069, 1);

	return true;
}

bool ModalDemo::init(int counterDiff) {
	if (g_ngi->getLanguage() == Common::RU_RUS)
		return init2(counterDiff);

	g_ngi->_cursorId = PIC_CSR_DEFAULT;

	if (_button->isPointInside(g_ngi->_mouseScreenPos.x, g_ngi->_mouseScreenPos.y)) {
		if (!(_button->_flags & 4))
			g_ngi->playSound(SND_CMN_070, 0);

		_button->_flags |= 4;

		g_ngi->_cursorId = PIC_CSR_ITN;
	} else {
		_button->_flags &= 0xFFFB;
	}

	g_ngi->setCursor(g_ngi->_cursorId);

	_countdown -= counterDiff;

	if (_countdown <= 0)
		_countdown = 1000;

	if (_clickedQuit == -1)
		return true;

	g_system->openUrl("http://www.amazon.de/EuroVideo-Bildprogramm-GmbH-Full-Pipe/dp/B003TO51YE/ref=sr_1_1");

	g_ngi->_gameContinue = false;

	return false;
}

bool ModalDemo::init2(int counterDiff) {
	if (_clickedQuit) {
		g_system->openUrl("http://pipestudio.ru/fullpipe/");

		g_ngi->_gameContinue = false;

		return false;
	}

	if (_countdown > 0) {
		_countdown--;
	} else {
		_text->_flags ^= 4;
		_countdown = 24;
	}

	if (_button->isPointInside(g_ngi->_mouseScreenPos.x, g_ngi->_mouseScreenPos.y)) {
		_button->_flags |= 4;

		g_ngi->_cursorId = PIC_CSR_ITN;
	} else {
		_button->_flags &= 0xFFFB;

		g_ngi->_cursorId = PIC_CSR_DEFAULT;
	}

	return true;
}

void ModalDemo::update() {
	if (g_ngi->getLanguage() == Common::RU_RUS) {
		if (_countdown == -10)
			g_ngi->sceneFade(_scene, true);

		_scene->render();

		return;
	}

	_bg->render();

	if (_button->_flags & 4)
		_button->render();

	if (_text->_flags & 4)
		_text->render();
}

bool ModalDemo::handleMessage(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return false;

	if (cmd->_messageNum == kMsgLButtonDown) {
		if (_button->isPointInside(g_ngi->_mouseScreenPos.x, g_ngi->_mouseScreenPos.y))
			_clickedQuit = 1;
	} else if (cmd->_messageNum == kMsgKeyDown && (cmd->_param == kActionPause || g_ngi->getLanguage() == Common::RU_RUS)) {
		_clickedQuit = 1;
	}

	return false;
}

void NGIEngine::openHelp() {
	if (!_modalObject) {
		ModalHelp *help = new ModalHelp;

		_modalObject = help;

		help->launch();
	}
}

void NGIEngine::openMainMenu() {
	/**
	 * This function is only called in global_messageHandler1 to open the main menu.
	 * To reach it, g_ngi->_modalObject is supposed to be null because, else, this object
	 * would catch the message (see Command::handle).
	 * If we hammer kPauseAction, we get several messages in the queue which lead to this method
	 * executed several times leading to use-after-frees when the last main menu is closed.
	 * Instead, ignore messages which come in a row and only handle the first one.
	 */
	if (g_ngi->_modalObject) {
		return;
	}

	if (isDemo() && getLanguage() == Common::RU_RUS) {
		QueryDlg *q = new QueryDlg;

		Scene *sc = findScene(SC_MAINMENU);

		q->create(sc, nullptr, 0);

		g_ngi->_modalObject = q;

		return;
	}
	MainMenu *menu = new MainMenu;

	menu->_parentObj = g_ngi->_modalObject;

	g_ngi->_modalObject = menu;
}

} // End of namespace NGI
