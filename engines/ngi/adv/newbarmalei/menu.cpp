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

#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/determinism.h"
#include "ngi/adv/newbarmalei/menu.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/scene.h"

namespace NGI {

namespace Newbarmalei {

// word_4CE278, word_4CE280, word_4CE288, word_4CE290, word_4CE298, word_4CE2A0
const uint16 InterfaceMenu::kQuestionButtons[kPanelKinds] = {0xAA4, 0xAA5, 0xAA6, 0xAA7};
const uint16 InterfaceMenu::kButtonIds[kPanelKinds] = {0x986, 0x987, 0x988, 0x989};
const uint16 InterfaceMenu::kShadowIds[kPanelKinds] = {0xA9F, 0xAA0, 0xAA1, 0xAA2};
const uint16 InterfaceMenu::kPanelIds[kPanelKinds] = {0x90D, 0x90E, 0x90F, 0x910};
const uint16 InterfaceMenu::kSliderIds[kPanelKinds] = {0x918, 0x919, 0x91A, 0x91B};
const uint16 InterfaceMenu::kSliderPictureIds[kPanelKinds] = {0x914, 0x915, 0x916, 0x917};

namespace {

enum {
	kPanelScene = 2316,
	kLevelScene = 2322,
	kCursorPicture = 2353,
	kFirstLevel = 2333,
	kMovementOpen = 866,
	kMovementClose = 291,
	kMainQueue = 2323,
	kQuestionQueue = 2475,
	kMainStatics = 2321,
	kDialogTrack = 50,
	kQuestionPictures = 0x998,
	kSliderLeft = 86,
	kSliderRange = 278
};

// dword_4E7260: the places of the three levels of difficulty from the origin of the panel
const int kDifficultyPlaces[3][2] = {{70, 141}, {192, 141}, {304, 141}};
// dword_4E7290: the buttons of the main menu, dword_4E72A8: the buttons of the question
const int kMainPlaces[3][2] = {{104, 208}, {227, 208}, {340, 208}};
const int kQuestionPlaces[2][2] = {{120, 178}, {304, 178}};

// AniObject_getCurrDimensions (474A00): the size of the picture of the current movement or statics
Common::Point currentSize(AniObject *ani) {
	Texture *texture = nullptr;
	Movement *movement = ani->currMovement();

	if (movement) {
		Phase *phase = movement->getPhase(movement->_curFrame);

		texture = phase ? phase->getTexture() : nullptr;
	} else if (ani->currStatics()) {
		texture = ani->currStatics()->getTexture();
	}

	return texture ? texture->getDimensions() : Common::Point(0, 0);
}

// the top left of the panel: the position of the object minus half of its size
Common::Point panelOrigin(AniObject *ani) {
	if (!ani)
		return Common::Point(0, 0);

	const Common::Point size = currentSize(ani);

	return Common::Point(ani->pivotX() - size.x / 2, ani->pivotY() - size.y / 2);
}

AniObject *aniOf(Game &game, int id, int copy = 0) {
	return game._scene ? game._scene->aniById(id, copy) : nullptr;
}

// Scene_removePicture (469600): the picture goes with the scene
void removePicture(Scene *scene, PictureObject *&picture) {
	if (!picture)
		return;

	scene->removePicture(picture);
	delete picture;
	picture = nullptr;
}

// the level of the sound or of the music from the place of its slider
int sliderVolume(Game &game, int offset) {
	const int minimum = game._sound._minVolume;

	return minimum - minimum * offset / kSliderRange;
}

// MessageQueue_setObjectCopyForId (46E0B0): every command is for the object
void setQueueObject(MessageQueue *queue, int id, int copy) {
	for (uint i = 0; i < queue->getCount(); i++) {
		Command *command = queue->getCommandByIndex(i);

		command->_parentId = id;
		command->_param = copy;
	}
}

}

// InterfaceMenu_ctor (4055D0)
InterfaceMenu::InterfaceMenu(Game &game, int kind, int track) : _game(game), _track(track), _kind(kind) {
	Scene *source = game.sceneById(kPanelScene);
	Scene *scene = game._scene;

	game.showCursor(true);

	AniObject *panel = source->aniById(kPanelIds[kind], 0);

	scene->addStaticAni(panel, true);
	panel->_shadowsOn = 0;

	MessageQueue *queue = nullptr;
	const int originX = 59;
	const int originY = 45;

	// the rectangles that the start of the program leaves (InterfaceMenu_initRects 4035E0)
	_rects[0] = Common::Rect(73, 184, originX + 73, originY + 184);
	_rects[1] = Common::Rect(196, 184, originX + 196, originY + 184);
	_rects[2] = Common::Rect(309, 184, originX + 309, originY + 184);

	if (track <= -1) {
		for (int i = 0; i < 3; i++) {
			AniObject *button = source->aniById(kButtonIds[kind] + 4 * i, 0);

			scene->addStaticAni(button, true);
			_buttons[i] = button;
			button->_shadowsOn = 0;
		}

		_places = kMainPlaces;
		queue = new MessageQueue(source->queueById(kMainQueue), 0, 0);
	} else {
		queue = new MessageQueue(source->queueById(kQuestionQueue), 0, 0);

		if (track > kDialogTrack) {
			for (int i = 0; i < 2; i++) {
				AniObject *button = source->aniById(kQuestionButtons[kind] + 4 * i, 0);

				scene->addStaticAni(button, true);
				_buttons[i] = button;
				button->_shadowsOn = 0;
			}

			const int width = 96;
			const int height = 45;

			_rects[0] = Common::Rect(73, 156, width + 73, height + 156);
			_rects[1] = Common::Rect(257, 156, width + 257, height + 156);
			_rects[2] = Common::Rect(0, 0, 0, 0);
			_places = kQuestionPlaces;
		}
	}

	// the three rectangles of the levels of difficulty (4E7228 to 4E7254)
	_rects[5] = Common::Rect(80, 117, 128, 166);
	_rects[6] = Common::Rect(204, 116, 244, 165);
	_rects[7] = Common::Rect(316, 115, 354, 164);

	setQueueObject(queue, kPanelIds[kind], 0);

	Command *first = queue->getCommandByIndex(0);

	first->_x = g_ngi->_sceneRect.left + 400;
	first->_y = g_ngi->_sceneRect.top + 242;
	queue->next();

	_saved = game._handler;

	if (track <= kDialogTrack)
		game._handler = track <= -1 ? handleMessage : handleMessageDialogA;
	else
		game._handler = handleMessageDialogB;

	_sceneX = scene->_x;
	_sceneY = scene->_y;
	scene->_x = 0;
	scene->_y = 0;
}

// InterfaceMenu_dtor (406060)
InterfaceMenu::~InterfaceMenu() {
	Scene *scene = _game._scene;

	if (_dragged && _dragged != _music && _dragged != _sounds)
		removePicture(scene, _dragged);

	_dragged = nullptr;
	removePicture(scene, _sounds);
	removePicture(scene, _music);

	AniObject *sliders = aniOf(_game, kSliderIds[_kind], 0);

	if (sliders) {
		for (int i = 1; i < 3; i++) {
			AniObject *copy = aniOf(_game, kSliderIds[_kind], i);

			scene->removeAni(copy);
			delete copy;
		}

		scene->removeAni(sliders);
	}

	for (int i = 0; i < 3; i++) {
		if (_buttons[i]) {
			scene->removeAni(_buttons[i]);
			Ani::hide(_buttons[i]);
			_buttons[i] = nullptr;
		}
	}

	AniObject *shadow = aniOf(_game, kShadowIds[_kind], 0);

	if (shadow) {
		shadow->clearFlags();
		scene->removeAni(shadow);
	}

	AniObject *panel = aniOf(_game, kPanelIds[_kind], 0);

	if (panel) {
		panel->clearFlags();
		scene->removeAni(panel);
	}

	scene->_x = _sceneX;
	scene->_y = _sceneY;
	_game._handler = _saved;
	_game.showCursor(false);
}

// InterfaceMenu_closeAnimation (405E50)
void InterfaceMenu::closeAnimation() {
	Scene *scene = _game._scene;
	AniObject *panel = aniOf(_game, kPanelIds[_kind], 0);

	if (!panel || (panel->_flags & 0x40))
		return;

	Ani::setStaticsAt(panel, 0, 0, -1, 0);
	Ani::setFlags40(panel, true);
	panel->_callback2 = staticAniCallback;

	if (_track <= -1) {
		Ani::startAnim(panel, kMovementOpen, 0);
		removePicture(scene, _sounds);
		removePicture(scene, _music);

		AniObject *sliders = aniOf(_game, kSliderIds[_kind], 0);

		if (sliders) {
			for (int i = 1; i < 3; i++) {
				AniObject *copy = aniOf(_game, kSliderIds[_kind], i);

				scene->removeAni(copy);
				delete copy;
			}

			scene->removeAni(sliders);
		}
	} else {
		Ani::startAnim(panel, kMovementClose, 0);
		removePicture(scene, _dragged);

		AniObject *shadow = aniOf(_game, kShadowIds[_kind], 0);

		if (shadow) {
			shadow->clearFlags();
			scene->removeAni(shadow);
		}
	}

	for (int i = 0; i < 3; i++) {
		if (_buttons[i]) {
			scene->removeAni(_buttons[i]);
			Ani::hide(_buttons[i]);
			_buttons[i] = nullptr;
		}
	}
}

// InterfaceMenu_getOrigin (405530)
Common::Point InterfaceMenu::origin() {
	return panelOrigin(aniOf(_game, kPanelIds[_kind], 0));
}

// InterfaceMenu_hitTest (406280)
int InterfaceMenu::hitTest(int x, int y) {
	AniObject *panel = aniOf(_game, kPanelIds[_kind], 0);

	if (!panel || (panel->_flags & 1))
		return -1;

	const Common::Point top = panelOrigin(panel);
	const Common::Rect &view = g_ngi->_sceneRect;
	const int px = x - (top.x - view.left);
	const int py = y - (top.y - view.top);

	for (int i = 0; i < 8; i++) {
		// Windows PtInRect: the right and the bottom edge are outside
		const Common::Rect &rect = _rects[i];

		if (!(px >= rect.left && px < rect.right && py >= rect.top && py < rect.bottom))
			continue;

		if (i > 2)
			return i;

		if (_buttons[i]) {
			AniObject *button = _buttons[i];

			if (button->currStatics() && button->currStatics()->_id == 997)
				Ani::startAnim(button, kMovementOpen, 0);

			return i;
		}
	}

	const int sceneX = top.x + px;
	const int sceneY = top.y + py;

	for (int i = 0; i < 3; i++) {
		AniObject *slider = aniOf(_game, kSliderIds[_kind], i);
		int object = 0;

		if (slider && _game._scene->aniPixelAt(slider, sceneX, sceneY, object))
			return i + 5;
	}

	if (_music && hitPicture(_music, sceneX, sceneY))
		return 4;

	if (_sounds && hitPicture(_sounds, sceneX, sceneY))
		return 3;

	return -1;
}

// InterfaceMenu_drawShadow (4038D0)
void InterfaceMenu::drawShadow() {
	AniObject *panel = aniOf(_game, kPanelIds[_kind], 0);

	if (panel)
		Ani::update(panel);

	AniObject *shadow = aniOf(_game, kShadowIds[_kind], 0);

	if (shadow)
		Ani::update(shadow);
}

// InterfaceMenu_drawSliders (403960)
void InterfaceMenu::drawSliders() {
	Scene *scene = _game._scene;
	AniObject *panel = aniOf(_game, kPanelIds[_kind], 0);

	if (panel)
		scene->drawAni(panel);

	if (_music)
		drawTexture(_game, _music->_picture, _music->_x, _music->_y, (_music->_flags & 1) ? 2 : 0, 0);

	if (_sounds)
		drawTexture(_game, _sounds->_picture, _sounds->_x, _sounds->_y, (_sounds->_flags & 1) ? 2 : 0, 0);

	for (int i = 0; i < 3; i++) {
		AniObject *slider = aniOf(_game, kSliderIds[_kind], i);

		if (slider)
			scene->drawAni(slider);
	}

	for (int i = 0; i < 3; i++) {
		if (_buttons[i])
			scene->drawAni(_buttons[i]);
	}

	AniObject *shadow = aniOf(_game, kShadowIds[_kind], 0);

	if (shadow)
		scene->drawAni(shadow);
}


namespace {

// the slider at the place of the difficulty: the animation of the one that is chosen starts
void placeDifficulty(Game &game, AniObject *slider, int level, bool start) {
	AniObject *panel = aniOf(game, InterfaceMenu::kPanelIds[game._menu->_kind], 0);
	const Common::Point top = panelOrigin(panel);

	Ani::setStaticsAt(slider, top.x + kDifficultyPlaces[level][0], top.y + kDifficultyPlaces[level][1], kMovementOpen, 0);

	if (start)
		Ani::startAnim(slider, kMovementOpen, 0);
}

// the buttons go to their places at the panel
void placeButtons(Game &game, InterfaceMenu *menu) {
	const Common::Point top = menu->origin();

	for (int i = 0; i < 3; i++) {
		if (menu->_buttons[i])
			Ani::setStaticsAt(menu->_buttons[i], top.x + menu->_places[i][0], top.y + menu->_places[i][1], kMovementOpen, 0);
	}
}

// the picture of a slider at the volume of the music or of the sound
PictureObject *addSlider(Game &game, PictureObject *source, int volume, int row) {
	AniObject *panel = aniOf(game, InterfaceMenu::kPanelIds[game._menu->_kind], 0);
	PictureObject *copy = new PictureObject(source);
	const int minimum = game._sound._minVolume;
	const int place = kSliderRange * (minimum - volume) / minimum + kSliderLeft;
	const Common::Point top = panelOrigin(panel);

	game._scene->addPicture(copy);
	copy->setPos(top.x + place, top.y + row);

	return copy;
}

// the panel is set at the middle of the view: what the scrolling moved
bool viewOffset(Game &game, AniObject *panel, int &dx, int &dy) {
	const Common::Rect &view = g_ngi->_sceneRect;

	dx = view.left - panel->pivotX() + 400;
	dy = view.top + 240 - panel->pivotY();

	return dx != -400 || dy;
}

}

// LevelPick_isSlotAvailable (404F60)
bool Game::levelAvailable(int slot) {
	const int index = slot - 1;

	return index >= 15 ? index <= _progress - 2 : index <= _progress;
}

// LevelPick_hitTest (404E90)
int Game::levelHitTest(Scene *scene, int x, int y) {
	for (uint i = 0; i < scene->_pictureObjects.size(); i++) {
		PictureObject *picture = scene->_pictureObjects[i];

		if (picture->_id == kCursorPicture)
			continue;

		const Common::Point size = picture->_picture->getDimensions();
		const int left = static_cast<int>(picture->_x);
		const int top = static_cast<int>(picture->_y);

		if (x >= left + 3 && x <= left + size.x - 3 && y >= top + 3 && y <= top + size.y - 3)
			return picture->_id;
	}

	return 0;
}

// LevelPick_moveCursor (404DC0)
void Game::levelMoveCursor(int id, int x, int y) {
	Scene *scene = sceneById(kLevelScene);
	PictureObject *cursor = scene->pictureById(kCursorPicture, 0);
	PictureObject *target = id ? scene->pictureById(id, 0) : nullptr;

	if (target) {
		cursor->setPos(static_cast<int>(target->_x) - 4, static_cast<int>(target->_y) - 4);
	} else {
		const Common::Point size = cursor->_picture->getDimensions();

		cursor->setPos(x - size.x / 2, y - size.y / 2);
	}
}

// InterfaceMenu_handleMessage (403A80), the choice of the level (the button 0)
int Game::pickLevel() {
	Scene *level = sceneById(kLevelScene);
	Scene *status = _status;
	const Common::Rect view = g_ngi->_sceneRect;
	int result = -1;
	int pressed = 0;

	g_ngi->_sceneRect.moveTo(0, 0);

	for (int i = 0; i < 20; i++) {
		PictureObject *picture = level->pictureById(kFirstLevel + i, 0);

		if (levelAvailable(i))
			picture->resetHome();	// PictureObject_resetPos (467D40)
		else
			picture->setPos(-1000, -1000);
	}

	levelMoveCursor(0, -4000, -4000);
	_status = nullptr;
	drawStatusBar();

	byte saved[1024];

	if (currentPalette())
		memcpy(saved, currentPalette(), sizeof(saved));
	else
		memset(saved, 0, sizeof(saved));

	setScenePalette(level, false, true);

	for (;;) {
		level->render();
		flush(*_play);

		bool down;
		int key;

		if (takeKey(down, key) && down && key == 27)
			break;

		int kind;
		int x;
		int y;

		if (!takeMouse(kind, x, y))
			continue;

		y -= 40;

		if (kind == 0x200) {
			const int hit = levelHitTest(level, x, y);

			if (hit) {
				levelMoveCursor(hit, x, y);
			} else {
				pressed = 0;
				levelMoveCursor(0, x, y);
			}
		} else if (kind == 0x201) {
			pressed = levelHitTest(level, x, y);

			if (pressed < kFirstLevel || pressed > kFirstLevel + 19)
				pressed = 0;
		} else if (kind == 0x202 && pressed && pressed == levelHitTest(level, x, y)) {
			result = pressed - kFirstLevel;
			break;
		}
	}

	g_ngi->_sceneRect = view;

	if (result == -1) {
		setPalette(saved);
		setCurrentPalette(saved);
	}

	_status = status;

	return result;
}

// InterfaceMenu_handleMessage (403A80)
void InterfaceMenu::handleMessage(Game &game, Message *message) {
	InterfaceMenu *menu = game._menu.get();

	if (!menu) {
		Game::globalHandler(game, message);

		return;
	}

	AniObject *panel = aniOf(game, kPanelIds[menu->_kind], 0);

	if (!panel) {
		menu->_saved(game, message);

		return;
	}

	const Common::Rect &view = g_ngi->_sceneRect;
	const Common::Point top = menu->origin();
	const int kind = message->_cmd;
	const int sceneX = view.left + message->_x;
	const int sceneY = view.top + message->_y;
	const int relativeX = sceneX - top.x;

	if (kind == 1001) {
		const int hit = menu->hitTest(message->_x, message->_y);

		menu->_hover = hit;

		if (hit > -1) {
			menu->_click = Common::Point(message->_x, message->_y);
			menu->_dragged = hit == 3 ? menu->_sounds : (hit == 4 ? menu->_music : nullptr);

			if (menu->_dragged)
				menu->_hold = Common::Point(sceneX - static_cast<int>(menu->_dragged->_x), sceneY - static_cast<int>(menu->_dragged->_y));
		}
	} else if (kind == 285 && (message->_parentId & 0xFFFF) >= kPanelFirst && (message->_parentId & 0xFFFF) <= kPanelLast) {
		Scene *source = game.sceneById(kPanelScene);
		AniObject *slider = source->aniById(kSliderIds[menu->_kind], 0);

		game._scene->addStaticAni(slider, true);
		slider->_shadowsOn = 0;
		placeDifficulty(game, slider, 0, game._difficulty == 1);

		for (int level = 1; level < 3; level++) {
			AniObject *copy = new AniObject(slider);

			game._scene->addStaticAni(copy, true);
			placeDifficulty(game, copy, level, level + 1 == game._difficulty);
		}

		PictureObject *picture = source->pictureById(kSliderPictureIds[menu->_kind], 0);

		menu->_music = addSlider(game, picture, game._sound._musicVolume, 34);
		menu->_sounds = addSlider(game, menu->_music, game._sound._fullVolume, 69);
		placeButtons(game, menu);
	} else if (kind == 1012 && (message->_parentId & 0xFFFF) >= kPanelFirst && (message->_parentId & 0xFFFF) <= kPanelLast) {
		AniObject *ani = aniOf(game, message->_parentId & 0xFFFF, 0);

		if (ani && (ani->_flags & 0x40)) {
			ani->_callback2 = nullptr;

			if (menu->_state == -2)
				menu->_state = 4;
			else
				menu->_state = menu->_state != -1 ? 1 : 3;
		}
	} else if (kind == 1007) {
		const int hit = menu->hitTest(message->_x, message->_y);

		if (hit == menu->_hover) {
			if (hit == 0) {
				const int level = game.pickLevel();

				menu = game._menu.get();

				if (level == -1) {
					menu->_state = 1;
				} else {
					game.advance(level);
					menu = game._menu.get();
				}
			} else if (hit == 1) {
				menu->closeAnimation();
				menu->_state = -1;
			} else if (hit == 2) {
				menu->closeAnimation();
				menu->_state = -2;
			} else if (hit > 4 && hit < 8) {
				game._difficulty = hit - 4;

				for (int i = 0; i < 3; i++) {
					AniObject *slider = aniOf(game, kSliderIds[menu->_kind], i);

					placeDifficulty(game, slider, i, i + 1 == game._difficulty);
				}
			}
		} else {
			placeButtons(game, menu);
		}

		if (menu)
			menu->_dragged = nullptr;
	} else if (kind == 1006) {
		PictureObject *dragged = menu->_dragged;

		if (!dragged)
			return;

		const int hold = menu->_hold.x;
		int position = relativeX;
		int shift = sceneX;

		if (position >= hold + kSliderLeft) {
			if (position > hold + 364) {
				shift += hold - position + 364;
				position = hold + 364;
			}
		} else {
			shift += hold - position + kSliderLeft;
			position = hold + kSliderLeft;
		}

		dragged->setPos(shift - hold, static_cast<int>(dragged->_y));
		menu->_click = Common::Point(message->_x, message->_y);

		const int offset = position - menu->_hold.x - kSliderLeft;

		if (dragged == menu->_sounds) {
			game._sound._fullVolume = sliderVolume(game, offset);
			game._sound.resetAllVolumes();
		} else if (dragged == menu->_music) {
			const int volume = sliderVolume(game, offset);

			game._sound._musicVolume = volume;

			Sound *music = game._sound._music;

			if (music && music->buffer()) {
				music->buffer()->setVolume(volume);

				const bool playing = music->buffer()->status() & SoundBuffer::kStatusPlaying;

				if (volume > game._sound._minVolume) {
					if (!playing)
						music->play(1);
				} else if (playing) {
					music->buffer()->stop();
				}
			}
		}
	} else if (kind == 1008 || kind == 2001) {
		int dx;
		int dy;

		if (!(panel->_flags & 1) && panel->currStatics() && panel->currStatics()->_id == kMainStatics && viewOffset(game, panel, dx, dy)) {
			panel->setPos(dx + panel->pivotX(), view.top + 240);

			for (int i = 0; i < 3; i++) {
				AniObject *slider = aniOf(game, kSliderIds[menu->_kind], i);

				if (slider)
					slider->setPos(dx + slider->pivotX(), dy + slider->pivotY());
			}

			for (int i = 0; i < 3; i++) {
				if (menu->_buttons[i])
					menu->_buttons[i]->setPos(dx + menu->_buttons[i]->pivotX(), dy + menu->_buttons[i]->pivotY());
			}

			if (menu->_music)
				menu->_music->setPos(dx + static_cast<int>(menu->_music->_x), dy + static_cast<int>(menu->_music->_y));

			if (menu->_sounds)
				menu->_sounds->setPos(dx + static_cast<int>(menu->_sounds->_x), dy + static_cast<int>(menu->_sounds->_y));
		}

		menu->_saved(game, message);
	} else {
		menu->_saved(game, message);
	}
}

// InterfaceMenu_handleMessageDialogA (405AA0)
void InterfaceMenu::handleMessageDialogA(Game &game, Message *message) {
	InterfaceMenu *menu = game._menu.get();

	if (!menu) {
		Game::globalHandler(game, message);

		return;
	}

	AniObject *panel = aniOf(game, kPanelIds[menu->_kind], 0);

	if (!panel) {
		menu->_saved(game, message);

		return;
	}

	const Common::Rect &view = g_ngi->_sceneRect;
	const int kind = message->_cmd;
	const int parent = message->_parentId & 0xFFFF;

	if (kind == 1001) {
		if (menu->_dragged)
			menu->closeAnimation();
	} else if (kind == 285 && parent >= kPanelFirst && parent <= kPanelLast) {
		Scene *source = game.sceneById(kPanelScene);
		PictureObject *picture = source->pictureById(kQuestionPictures + menu->_track, 0);
		PictureObject *copy = new PictureObject(picture);

		game._scene->addPicture(copy);
		menu->_dragged = copy;

		const Common::Point size = copy->_picture->getDimensions();

		menu->_half = Common::Point(size.x / 2, size.y / 2);
		copy->setPos(view.left - menu->_half.x + 400, view.top + 240 - menu->_half.y);
		Ani::hide(panel);
	} else if (kind == 1012 && parent >= kPanelFirst && parent <= kPanelLast) {
		AniObject *ani = aniOf(game, parent, 0);

		if (ani && (ani->_flags & 0x40)) {
			ani->_callback2 = nullptr;
			menu->_state = 1;
		}
	} else if (kind == 1008 || kind == 2001) {
		PictureObject *picture = menu->_dragged;

		if (picture) {
			const int x = menu->_half.x + static_cast<int>(picture->_x);
			const int dx = view.left - x + 400;
			const int dy = view.top + 240 - (static_cast<int>(picture->_y) + menu->_half.y);

			if (view.left - x != -400 || dy) {
				panel->setPos(dx + panel->pivotX(), dy + panel->pivotY());
				picture->setPos(dx + static_cast<int>(picture->_x), dy + static_cast<int>(picture->_y));
			}
		}

		menu->_saved(game, message);
	} else {
		menu->_saved(game, message);
	}
}

// InterfaceMenu_handleMessageDialogB (404FA0)
void InterfaceMenu::handleMessageDialogB(Game &game, Message *message) {
	InterfaceMenu *menu = game._menu.get();

	if (!menu) {
		Game::globalHandler(game, message);

		return;
	}

	AniObject *panel = aniOf(game, kPanelIds[menu->_kind], 0);

	if (!panel) {
		menu->_saved(game, message);

		return;
	}

	const Common::Rect &view = g_ngi->_sceneRect;
	const int kind = message->_cmd;
	const int parent = message->_parentId & 0xFFFF;

	if (kind == 1001) {
		menu->_hover = menu->hitTest(message->_x, message->_y);
	} else if (kind == 285 && parent >= kPanelFirst && parent <= kPanelLast) {
		Scene *source = game.sceneById(kPanelScene);
		AniObject *shadow = source->aniById(kShadowIds[menu->_kind], 0);

		shadow->_shadowsOn = 0;
		game._scene->addStaticAni(shadow, true);

		int x = panel->pivotX();

		if (menu->_kind < 3)
			x -= 80;

		Ani::setStaticsAt(shadow, x, panel->pivotY() - 46, kMovementOpen, 0);
		Ani::startAnimEx(shadow, kMovementOpen, 0);
		placeButtons(game, menu);
	} else if (kind == 1012 && parent >= kPanelFirst && parent <= kPanelLast) {
		AniObject *ani = aniOf(game, parent, 0);

		if (ani && (ani->_flags & 0x40)) {
			ani->_callback2 = nullptr;
			menu->_state = menu->_state ? 3 : 1;
		}
	} else if (kind == 1007) {
		const int hit = menu->hitTest(message->_x, message->_y);

		if (hit == menu->_hover) {
			if (hit == 0)
				menu->_state = 2;
			else if (hit == 1)
				menu->closeAnimation();
		} else {
			placeButtons(game, menu);
		}
	} else if (kind == 1008 || kind == 2001) {
		AniObject *shadow = aniOf(game, kShadowIds[menu->_kind], 0);

		if (shadow) {
			int dx;
			int dy;

			if (viewOffset(game, panel, dx, dy)) {
				panel->setPos(dx + panel->pivotX(), view.top + 240);
				shadow->setPos(dx + shadow->pivotX(), dy + shadow->pivotY());

				for (int i = 0; i < 2; i++) {
					AniObject *button = aniOf(game, kQuestionButtons[menu->_kind] + 4 * i, 0);

					button->setPos(dx + button->pivotX(), dy + button->pivotY());
				}
			}
		}

		menu->_saved(game, message);
	} else {
		menu->_saved(game, message);
	}
}


// the kind of the panel of the scene (InterfaceMenu_ctor calls in WndProc and Game_tick)
int Game::menuKindOfScene() const {
	const int id = _scene ? _scene->_sceneId : 0;

	if (id == 83 || id == 9)
		return 0;

	if (id == 106)
		return (_menuKind != 0) + 1;

	if (id == 470 || id == 842 || id == 933)
		return 3;

	return 2;
}

// the menu with a track (WndProc 461B20, Game_tick 461460)
void Game::openMenu(int track) {
	_menu.reset(new InterfaceMenu(*this, menuKindOfScene(), track));
}

// InterfaceMenu_closeAnimation (405E50)
void Game::closeMenu() {
	if (_menu)
		_menu->closeAnimation();
}

// InterfaceMenu_dtor (406060) and delete
void Game::dropMenu() {
	_menu.reset();
}

// PeekMessage of the key messages (0x100 to 0x108) with the removal: its virtual key
bool Game::takeKey(bool &down, int &key) {
	if (!peekKey(key))
		return false;

	for (Common::List<Common::Event>::iterator it = _events.begin(); it != _events.end(); ++it) {
		if (it->type == Common::EVENT_KEYDOWN || it->type == Common::EVENT_KEYUP) {
			down = it->type == Common::EVENT_KEYDOWN;
			_events.erase(it);

			return true;
		}
	}

	// the quit request of the program counts as the key ESC
	down = true;

	return true;
}

// PeekMessage of the mouse messages (0x200 to 0x209) with the removal
bool Game::takeMouse(int &kind, int &x, int &y) {
	Common::Event event;
	Common::EventManager *manager = g_system->getEventManager();

	while (manager->pollEvent(event))
		_events.push_back(event);

	for (Common::List<Common::Event>::iterator it = _events.begin(); it != _events.end(); ++it) {
		switch (it->type) {
		case Common::EVENT_MOUSEMOVE:
			kind = 0x200;
			break;

		case Common::EVENT_LBUTTONDOWN:
			kind = 0x201;
			break;

		case Common::EVENT_LBUTTONUP:
			kind = 0x202;
			break;

		case Common::EVENT_RBUTTONDOWN:
			kind = 0x204;
			break;

		case Common::EVENT_RBUTTONUP:
			kind = 0x205;
			break;

		default:
			continue;
		}

		x = it->mouse.x;
		y = it->mouse.y;
		_events.erase(it);

		return true;
	}

	return false;
}

// InterfaceMenu_run (4064B0): the menu over a movie, ESC closes it; 3 ends the game, 0 goes on
int Game::runMenu() {
	for (int i = 0; i < 300; i++) {
		bool down;
		int key;

		while (takeKey(down, key)) {
			if (g_ngi->shouldQuit())
				break;
		}
	}

	// vrtGetCmp, ngiShiftNgbOrigin: the picture of the movie stays behind the menu
	Common::Array<byte> raw;
	Ngb frame;

	_play->getCmp(raw);

	const bool haveFrame = frame.load(raw.data(), raw.size());

	if (haveFrame)
		frame.shiftOrigin(0, -40);

	_menu.reset(new InterfaceMenu(*this, 2, -1));

	uint32 time = g_system->getMillis();

	while (_menu && _menu->_state < 1) {
		if (haveFrame)
			_play->putNgb(frame);

		_menu->drawSliders();
		flush(*_play);
		present();

		AniObject *panel = _scene->aniById(InterfaceMenu::kPanelIds[_menu->_kind], 0);

		Ani::update(panel);

		AniObject *shadow = _scene->aniById(InterfaceMenu::kShadowIds[_menu->_kind], 0);

		if (shadow)
			Ani::update(shadow);

		bool down;
		int key;
		int kind;
		int x;
		int y;

		if (takeKey(down, key)) {
			if (down && key == 27)
				_menu->closeAnimation();
		} else if (takeMouse(kind, x, y)) {
			y -= 40;

			if (kind == 0x200)
				post(new Message(0, 1006, x, y, 0, 1, 0, 0, 0));
			else if (kind == 0x201)
				post(new Message(0, 1001, x, y, 0, 1, 0, 0, 0));
			else if (kind == 0x202)
				post(new Message(0, 1007, x, y, 0, 1, 0, 0, 0));
		}

		if (_menu && _menu->_state == 4)
			_menu.reset(new InterfaceMenu(*this, 2, 60));

		const uint32 elapsed = g_system->getMillis() - time;

		if (!determinismActive() && elapsed < 81)
			g_system->delayMillis(81 - elapsed);

		time = g_system->getMillis();

		if (g_ngi->shouldQuit() && _menu)
			_menu->_state = 2;
	}

	const int state = _menu ? _menu->_state : 0;

	if (state == 1 || state == 3) {
		_menu.reset();

		if (haveFrame)
			_play->putNgb(frame);

		flush(*_play);
	}

	return (!state || state == 2) ? state + 1 : 0;
}

// the menu states of Game_tick (461460): the menu closes, the game ends, or another menu follows
void Game::tickMenu() {
	if (!_menu)
		return;

	switch (_menu->_state) {
	case 1:
		_menu.reset();
		break;

	case 2:
		_menu.reset();
		showCursor(false);
		wipeOut();
		_active = false;
		g_ngi->quitGame();
		break;

	case 3:
		_menu.reset();

		if (_menuAllowed)
			openMenu(musicTrack());

		break;

	case 4:
		_menu.reset();
		openMenu(60);
		break;

	default:
		break;
	}
}

// Game_wipeOut (4611E0): the screen goes black in bands
void Game::wipeOut() {
	if (!_scene || !_play)
		return;

	AniObject *ani = _scene->aniById(593, 0);

	if (ani)
		ani->setPos(g_ngi->_sceneRect.left + 200, g_ngi->_sceneRect.top + 200);

	post(new Message(0, 4229, 0, 0, 0, 1, 0, 0, 0));

	_play->rectangle(0, 0, 0, 799, 479);
	flush(*_play);

	for (int top = 0; top < 480; top += 80) {
		for (int left = 0; left < 800; left += 48) {
			_play->rectangle(0, left, top, left + 47, top + 79);
			flush(*_play);
		}
	}
}

}

}
