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

#include "common/file.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/determinism.h"
#include "ngi/ngi32vrt.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/scene.h"
#include "ngi/adv/barmalei2000/menu.h"
#include "ngi/adv/barmalei2000/savegame.h"
#include "ngi/adv/barmalei2000/statusbar.h"
#include "ngi/adv/barmalei2000/stagetools.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kPanelScene = 2316,
	kMainQueue = 2323,
	kHelpQueue = 2475,
	kMovementOpen = 866,
	kMovementClose = 291,
	kMainStatics = 2321,
	kHelpStatics = 450,
	kExitStaticsOpen = 997,
	kEndScene = 4860,
	kEndScenePanelQueue = 4863,
	kEndSceneParent = 4861,
	kSliderLeft = 86,
	kSliderRange = 278,
	kSliderMax = 364,
	kLevels = 3,
	kMessageKept = 2678,
	kHelpTopics = 150,
	kPaceMs = 81,
	kPollMs = 10,
	kClockReads = 16
};

// word_4CD190, word_4CD1A0, word_4CD1B0: the animation of the panel, of the levels and the
// picture of the sliders for each type
const uint16 kPanelIds[InterfaceMenu::kTypes] = { 2317, 2318, 2319, 2320, 4785 };
const uint16 kSliderIds[InterfaceMenu::kTypes] = { 2328, 2329, 2330, 2331, 4786 };
const uint16 kSliderPictureIds[InterfaceMenu::kTypes] = { 2324, 2325, 2326, 2327, 4793 };
// word_4CD148, word_4CD158: the buttons Yes and No of the question
const uint16 kYesIds[InterfaceMenu::kTypes] = { 2724, 2725, 2726, 2727, 4791 };
const uint16 kNoIds[InterfaceMenu::kTypes] = { 2728, 2729, 2730, 2731, 4792 };
// unk_4CD168: the four buttons of the main menu, a row of the types for each
const uint16 kButtonIds[InterfaceMenu::kButtons][InterfaceMenu::kTypes] = {
	{ 2438, 2439, 2440, 2441, 4787 },
	{ 4480, 4481, 4482, 4483, 4790 },
	{ 2442, 2443, 2444, 2445, 4788 },
	{ 2446, 2447, 2448, 2449, 4789 }
};

// dword_4E9788 (the question) and dword_4E9820 (the main menu): left, top, right, bottom of the
// nine areas, as the initializers InterfaceMenu_initRects (40BAC0) and InterfaceMenu_initMenuRects
// (40BC50) leave them with the origins 96, 45 and 59, 45
const int kExitRects[InterfaceMenu::kRects][4] = {
	{ 73, 156, 169, 201 }, { 257, 156, 353, 201 }, { 0, 0, -1, -1 },
	{ 308, 184, 367, 229 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
	{ 80, 117, 128, 166 }, { 204, 116, 244, 165 }, { 316, 115, 354, 164 }
};

const int kMenuRects[InterfaceMenu::kRects][4] = {
	{ 62, 184, 121, 229 }, { 144, 184, 203, 229 }, { 226, 184, 285, 229 },
	{ 308, 184, 367, 229 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
	{ 80, 117, 128, 166 }, { 204, 116, 244, 165 }, { 316, 115, 354, 164 }
};

// dword_4E98E0 (the question), dword_4E9910 (the main menu): where the buttons go from the panel
const int kExitPlaces[2][2] = { { 120, 178 }, { 304, 178 } };
const int kMenuPlaces[InterfaceMenu::kButtons][2] = { { 93, 208 }, { 175, 208 }, { 257, 208 }, { 339, 208 } };
// dword_4E98F8: where the three levels of the difficulty go
const int kLevelPlaces[kLevels][2] = { { 70, 141 }, { 192, 141 }, { 304, 141 } };

AniObject *panelOf(Game &game, int type) {
	return aniOf(game, InterfaceMenu::panelId(type), 0);
}

// the top left of an animation: its place minus half of its size
Common::Point topLeftOf(AniObject *ani) {
	if (!ani)
		return Common::Point(0, 0);

	const Common::Point size = Ani::currentSize(ani);

	return Common::Point(ani->pivotX() - size.x / 2, ani->pivotY() - size.y / 2);
}

// Scene_removePicture (467EA0): the picture that the scene has goes, the others stay as they are
void removePicture(Scene *scene, PictureObject *picture) {
	if (!scene || !picture)
		return;

	for (uint i = 0; i < scene->_pictureObjects.size(); i++) {
		if (scene->_pictureObjects[i] == picture) {
			scene->removePicture(picture);
			delete picture;

			return;
		}
	}
}

// the animations of the levels: the copies go, the first one is only taken out of the scene
void removeLevels(Game &game, int type) {
	Scene *scene = game._scene;
	AniObject *levels = aniOf(game, InterfaceMenu::sliderId(type), 0);

	if (!levels)
		return;

	for (int i = 1; i < 3; i++) {
		AniObject *copy = aniOf(game, InterfaceMenu::sliderId(type), i);

		scene->removeAni(copy);
		delete copy;
	}

	scene->removeAni(levels);
}

// the buttons go to their places at the panel
void placeButtons(Game &game, InterfaceMenu *menu) {
	const Common::Point top = menu->origin();

	for (int i = 0; i < InterfaceMenu::kButtons; i++) {
		if (!menu->_buttons[i])
			continue;

		const Common::Point place = InterfaceMenu::buttonPlace(menu->_exitTables, i);

		Ani::setStaticsAt(menu->_buttons[i], top.x + place.x, top.y + place.y, kMovementOpen, 0);
	}
}

// the level of the sound or of the music from the place of its slider
int sliderVolume(Game &game, int offset) {
	const int minimum = game._sound._minVolume;

	return minimum - minimum * offset / kSliderRange;
}

// the picture of a slider at the volume
PictureObject *addSlider(Game &game, int type, PictureObject *source, int volume, int row) {
	AniObject *panel = panelOf(game, type);
	PictureObject *copy = new PictureObject(source);
	const int minimum = game._sound._minVolume;
	const int place = kSliderRange * (minimum - volume) / minimum + kSliderLeft;
	const Common::Point top = topLeftOf(panel);

	game._scene->addPicture(copy);
	copy->setPos(top.x + place, top.y + row);

	return copy;
}

// the level of the difficulty: the animation of the level goes to its place at the panel
void placeLevel(Game &game, int type, AniObject *ani, int level) {
	const Common::Point top = topLeftOf(panelOf(game, type));
	const Common::Point place = InterfaceMenu::levelPlace(level);

	Ani::setStaticsAt(ani, top.x + place.x, top.y + place.y, kMovementOpen, 0);
}

} // End of anonymous namespace

// A recorded run hands out its input after the clock reads that were recorded before it: the loops
// of the menu read the clock as often as the main loop does
void settleClock() {
	for (int i = 0; i < kClockReads; i++)
		g_system->getMillis();
}

// PeekMessage of the key messages (0x100 to 0x108) with the removal: the key of the first one;
// the request to quit counts as the key ESC
bool takeKey(Game &game, bool &down, int &key) {
	settleClock();

	if (!game.peekKey(key))
		return false;

	for (Common::List<Common::Event>::iterator it = game._events.begin(); it != game._events.end(); ++it) {
		if (it->type == Common::EVENT_KEYDOWN || it->type == Common::EVENT_KEYUP) {
			down = it->type == Common::EVENT_KEYDOWN;
			game._events.erase(it);

			return true;
		}
	}

	down = true;

	return true;
}

// PeekMessage of the mouse messages (0x200 to 0x209) with the removal
bool takeMouse(Game &game, int &kind, int &x, int &y) {
	Common::Event event;

	settleClock();
	Common::EventManager *manager = g_system->getEventManager();

	while (manager->pollEvent(event))
		game._events.push_back(event);

	for (Common::List<Common::Event>::iterator it = game._events.begin(); it != game._events.end(); ++it) {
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
		game._events.erase(it);

		return true;
	}

	return false;
}

namespace {

// the message that moves the panel back to the middle of the view when the view has moved
bool viewOffset(AniObject *panel, int &dx, int &dy) {
	const Common::Rect &view = g_ngi->_sceneRect;

	dx = view.left - panel->pivotX() + 400;
	dy = view.top + 240 - panel->pivotY();

	return view.left - panel->pivotX() != -400 || dy;
}

} // End of anonymous namespace

int InterfaceMenu::panelId(int type) {
	return kPanelIds[CLIP(type, 0, kTypes - 1)];
}

int InterfaceMenu::sliderId(int type) {
	return kSliderIds[CLIP(type, 0, kTypes - 1)];
}

int InterfaceMenu::sliderPictureId(int type) {
	return kSliderPictureIds[CLIP(type, 0, kTypes - 1)];
}

int InterfaceMenu::yesId(int type) {
	return kYesIds[CLIP(type, 0, kTypes - 1)];
}

int InterfaceMenu::noId(int type) {
	return kNoIds[CLIP(type, 0, kTypes - 1)];
}

int InterfaceMenu::buttonId(int type, int button) {
	return kButtonIds[CLIP(button, 0, kButtons - 1)][CLIP(type, 0, kTypes - 1)];
}

bool InterfaceMenu::isPanelId(int id) {
	id &= 0xFFFF;

	return (id >= kPanelFirst && id <= kPanelLast) || id == kPanelExtra;
}

Common::Rect InterfaceMenu::rectOf(bool exitDialog, int index) {
	const int *rect = (exitDialog ? kExitRects : kMenuRects)[CLIP(index, 0, kRects - 1)];

	return Common::Rect(rect[0], rect[1], rect[2], rect[3]);
}

Common::Point InterfaceMenu::buttonPlace(bool exitDialog, int index) {
	if (exitDialog)
		return Common::Point(kExitPlaces[CLIP(index, 0, 1)][0], kExitPlaces[CLIP(index, 0, 1)][1]);

	return Common::Point(kMenuPlaces[CLIP(index, 0, kButtons - 1)][0], kMenuPlaces[CLIP(index, 0, kButtons - 1)][1]);
}

Common::Point InterfaceMenu::levelPlace(int level) {
	return Common::Point(kLevelPlaces[CLIP(level, 0, kLevels - 1)][0], kLevelPlaces[CLIP(level, 0, kLevels - 1)][1]);
}

// InterfaceMenu_ctor (40E8C0)
InterfaceMenu::InterfaceMenu(Game &game, int type, int topic) : _topic(topic), _type(CLIP(type, 0, kTypes - 1)), _game(game) {
	Scene *source = game.sceneById(kPanelScene);
	Scene *scene = game._scene;

	// crash guard: the original takes the scene and the panel without a test
	if (!source || !scene)
		return;

	_oldCursor = game._cursors.current();
	game.setCursor(kCursorPointer);

	AniObject *panel = aniOf(game, panelId(_type), 0);

	if (!panel) {
		panel = source->aniById(panelId(_type), 0);

		if (panel)
			scene->enterAni(panel, true);
	}

	if (panel)
		panel->_shadowsOn = 0;

	int queueId = kHelpQueue;

	if (topic <= kTopicMenu) {
		for (int i = 0; i < kButtons; i++) {
			AniObject *button = source->aniById(buttonId(_type, i), 0);

			if (!button)
				continue;

			scene->enterAni(button, true);
			_buttons[i] = button;
			button->_shadowsOn = 0;
		}

		_exitTables = false;
		_hasTables = true;
		queueId = kMainQueue;
	} else if (topic > kHelpTopics) {
		for (int i = 0; i < 2; i++) {
			AniObject *button = source->aniById(i ? noId(_type) : yesId(_type), 0);

			if (!button)
				continue;

			scene->enterAni(button, true);
			button->_shadowsOn = 0;
			_buttons[i] = button;
		}

		_exitTables = true;
		_hasTables = true;
	}

	panel = aniOf(game, panelId(_type), 0);

	if (scene->_sceneId == kEndScene && panel && (panel->_flags & 4)) {
		MessageQueue *queue = scene->queueById(kEndScenePanelQueue);

		queue = queue ? new MessageQueue(queue, 0, 0) : nullptr;
		appendCommand(queue, kEndSceneParent, 17, 2004, 0, 0, 0, 0);

		if (queue)
			Ani::queueMessageQueue(panel, queue);
	} else {
		MessageQueue *original = source->queueById(queueId);
		MessageQueue *queue = original ? new MessageQueue(original, 0, 0) : nullptr;

		if (queue) {
			Ani::setQueueObject(queue, panelId(_type), 0);
			setCommandPos(queue, 0, g_ngi->_sceneRect.left + 400, g_ngi->_sceneRect.top + 242);
			queue->next();
		}
	}

	game.showCursor(true);

	_saved = game._handler;

	if (topic <= kHelpTopics)
		game._handler = topic <= kTopicMenu ? handleMessage : handleHelp;
	else
		game._handler = handleExit;

	_sceneX = scene->_x;
	_sceneY = scene->_y;
	scene->_x = 0;
	scene->_y = 0;
}

// InterfaceMenu_dtor (40F1E0)
InterfaceMenu::~InterfaceMenu() {
	Scene *scene = _game._scene;

	// crash guard: the original takes the scene and the panel without a test
	if (scene) {
		if (_dragged && _dragged != _music && _dragged != _sounds) {
			removePicture(scene, _dragged);
			_dragged = nullptr;
		}

		if (_sounds) {
			removePicture(scene, _sounds);
			_sounds = nullptr;
		}

		if (_music) {
			removePicture(scene, _music);
			_music = nullptr;
		}

		removeLevels(_game, _type);

		for (int i = 0; i < kButtons; i++) {
			if (_buttons[i]) {
				scene->removeAni(_buttons[i]);
				Ani::hide(_buttons[i]);
				_buttons[i] = nullptr;
			}
		}

		AniObject *panel = panelOf(_game, _type);

		if (panel) {
			panel->clearFlags();
			scene->removeAni(panel);
		}

		scene->_x = _sceneX;
		scene->_y = _sceneY;
	}

	// crash guard: a menu that was made without a scene has no handler to give back
	if (!_saved)
		return;

	_game._handler = _saved;

	Message *message = new Message(kEndSceneParent, 608, 0, 0, 0, 1, 0, 0, 0);

	message->_z = 2;
	_saved(_game, message);
	delete message;

	_game.setCursor(_oldCursor);
	_game.showCursor(false);
}

// InterfaceMenu_drawText (40C130)
void InterfaceMenu::drawText() {
	const Common::Rect &view = g_ngi->_sceneRect;
	AniObject *yes = aniOf(_game, yesId(_type), 0);

	if (yes && (yes->_flags & 4)) {
		const Common::String &question = _game._dialogTexts[0];
		AniObject *panel = panelOf(_game, _type);
		const int questionWidth = ngiStrLength(_game._font, question.c_str(), question.size());

		// crash guard: the original takes the panel without a test
		if (panel)
			_game._play->textOut(_game._font, question.c_str(), question.size(), panel->pivotX() - questionWidth / 2 - view.left, 200);

		const Common::String &yesText = _game._dialogTexts[1];
		const int yesWidth = ngiStrLength(_game._font, yesText.c_str(), yesText.size());

		_game._play->textOut(_game._font, yesText.c_str(), yesText.size(), yes->pivotX() - yesWidth / 2 - view.left, yes->pivotY() - view.top - 13);

		AniObject *no = aniOf(_game, noId(_type), 0);

		// crash guard: the original takes the button without a test
		if (no) {
			const Common::String &noText = _game._dialogTexts[2];
			const int noWidth = ngiStrLength(_game._font, noText.c_str(), noText.size());

			_game._play->textOut(_game._font, noText.c_str(), noText.size(), no->pivotX() - noWidth / 2 - view.left, no->pivotY() - view.top - 13);
		}
	} else if (static_cast<uint>(_topic) <= 0x96) {
		int y = 140;

		for (uint i = 0; i < _helpLines.size(); i++) {
			_game._play->textOut(_game._font, _helpLines[i].c_str(), _helpLines[i].size(), 200, y);
			y += 20;
		}
	}
}

// InterfaceMenu_updateFrame (40C0F0)
void InterfaceMenu::updateFrame() {
	AniObject *panel = panelOf(_game, _type);

	// crash guard: the original takes the panel without a test
	if (panel)
		Ani::update(panel);
}

// InterfaceMenu_draw (40C430)
void InterfaceMenu::draw() {
	Scene *scene = _game._scene;
	AniObject *panel = panelOf(_game, _type);

	// crash guard: the original takes the scene and the panel without a test
	if (!scene || !panel)
		return;

	scene->drawAni(panel);

	if (_music)
		drawTexture(_game, _music->_picture, _music->_x, _music->_y, (_music->_flags & 1) ? 2 : 0, 0);

	if (_sounds)
		drawTexture(_game, _sounds->_picture, _sounds->_x, _sounds->_y, (_sounds->_flags & 1) ? 2 : 0, 0);

	for (int i = 0; i < 3; i++) {
		AniObject *level = aniOf(_game, sliderId(_type), i);

		if (level)
			scene->drawAni(level);
	}

	for (int i = 0; i < kButtons; i++) {
		if (_buttons[i])
			scene->drawAni(_buttons[i]);
	}

	drawText();
}

// InterfaceMenu_closeAnimation (40F010)
void InterfaceMenu::closeAnimation() {
	Scene *scene = _game._scene;
	AniObject *panel = panelOf(_game, _type);

	if (!panel || (panel->_flags & 0x40))
		return;

	Ani::setStaticsAt(panel, 0, 0, -1, 0);
	Ani::setFlags40(panel, true);
	panel->_callback2 = staticAniCallback;

	if (_topic <= kTopicMenu) {
		Ani::startAnim(panel, kMovementOpen, 0);
		removePicture(scene, _sounds);
		_sounds = nullptr;
		removePicture(scene, _music);
		_music = nullptr;
		removeLevels(_game, _type);
	} else {
		Ani::startAnim(panel, kMovementClose, 0);
		removePicture(scene, _dragged);
		_dragged = nullptr;
		_topic = kTopicMenu;
	}

	for (int i = 0; i < kButtons; i++) {
		if (_buttons[i]) {
			scene->removeAni(_buttons[i]);
			Ani::hide(_buttons[i]);
			_buttons[i] = nullptr;
		}
	}
}

// InterfaceMenu_getOrigin (40DBF0)
Common::Point InterfaceMenu::origin() const {
	return topLeftOf(panelOf(_game, _type));
}

// InterfaceMenu_hitTest (40F4A0)
int InterfaceMenu::hitTest(int x, int y) {
	AniObject *panel = panelOf(_game, _type);

	// crash guard: the original takes the panel without a test
	if (!panel || (panel->_flags & 1) || !_hasTables)
		return -1;

	const Common::Rect &view = g_ngi->_sceneRect;
	const Common::Point top = topLeftOf(panel);
	const int px = x - (top.x - view.left);
	const int py = y - (top.y - view.top);

	for (int i = 0; i < kRects; i++) {
		const Common::Rect rect = rectOf(_exitTables, i);

		// PtInRect: the right and the bottom edge are outside
		if (!(px >= rect.left && px < rect.right && py >= rect.top && py < rect.bottom))
			continue;

		if (i > 3)
			return i;

		if (i < kButtons && _buttons[i]) {
			AniObject *button = _buttons[i];

			// crash guard: the original takes the statics without a test
			if (button->currStatics() && button->currStatics()->_id == kExitStaticsOpen)
				Ani::startAnim(button, kMovementOpen, 0);

			return i;
		}
	}

	const int sceneX = top.x + px;
	const int sceneY = top.y + py;

	for (int i = 0; i < 3; i++) {
		AniObject *level = aniOf(_game, sliderId(_type), i);
		int object = 0;

		if (level && _game._scene->aniPixelAt(level, sceneX, sceneY, object))
			return i + 6;
	}

	if (_music && hitPicture(_music, sceneX, sceneY))
		return 5;

	if (_sounds && hitPicture(_sounds, sceneX, sceneY))
		return 4;

	return -1;
}

// the next line of a text file as fgets of the C library reads it in text mode: at most count - 1
// characters, the line end as one newline, the end of the file at the character 26
static bool readTextLine(Common::SeekableReadStream &file, Common::String &line, int count) {
	line.clear();

	while (!file.eos() && static_cast<int>(line.size()) < count - 1) {
		const int c = file.readByte();

		if (file.eos() || c == 26)
			break;

		if (c == '\r') {
			if (file.eos())
				break;

			const int next = file.readByte();

			if (next != '\n') {
				file.seek(-1, SEEK_CUR);
				line += '\r';

				continue;
			}

			line += '\n';
			break;
		}

		line += static_cast<char>(c);

		if (c == '\n')
			break;
	}

	return !line.empty();
}

// HelpText_load (40FBD0)
void InterfaceMenu::loadHelpText() {
	Common::File file;

	if (!file.open(Common::Path(Common::String::format("HELP/%d.st", _topic))))
		return;

	Common::String line;

	_helpLines.clear();

	while (readTextLine(file, line, 100))
		_helpLines.push_back(line);
}

// InterfaceMenu_handleMessage (40C590)
void InterfaceMenu::handleMessage(Game &game, Message *message) {
	InterfaceMenu *menu = game._menu.get();

	if (!menu) {
		Game::globalHandler(game, message);

		return;
	}

	const int type = menu->_type;
	AniObject *panel = panelOf(game, type);

	if (!panel) {
		menu->_saved(game, message);

		return;
	}

	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int kind = message->_cmd;
	const int parent = message->_parentId & 0xFFFF;
	const int sceneX = view.left + message->_x;
	const int sceneY = view.top + message->_y;
	const Common::Point top = menu->origin();
	const int relativeX = sceneX - top.x;

	if (kind == 1001) {
		const int hit = menu->hitTest(message->_x, message->_y);

		menu->_hover = hit;

		if (hit > -1) {
			menu->_click = Common::Point(message->_x, message->_y);

			if (hit == 4)
				menu->_dragged = menu->_sounds;
			else
				menu->_dragged = hit == 5 ? menu->_music : nullptr;

			if (menu->_dragged)
				menu->_hold = Common::Point(sceneX - static_cast<int>(menu->_dragged->_x), sceneY - static_cast<int>(menu->_dragged->_y));
		}
	} else if (kind == 285 && isPanelId(parent)) {
		Scene *source = game.sceneById(kPanelScene);
		AniObject *level = source->aniById(sliderId(type), 0);

		// crash guard: the original takes the animation without a test
		if (!level)
			return;

		scene->enterAni(level, true);
		level->_shadowsOn = 0;
		placeLevel(game, type, level, 0);

		if (game._difficulty == 1)
			Ani::startAnim(level, kMovementOpen, 0);

		for (int i = 1; i < kLevels; i++) {
			AniObject *copy = new AniObject(level);

			scene->enterAni(copy, true);
			placeLevel(game, type, copy, i);

			if (i + 1 == game._difficulty)
				Ani::startAnim(copy, kMovementOpen, 0);
		}

		PictureObject *picture = source->pictureById(sliderPictureId(type), 0);

		// crash guard: the original takes the picture without a test
		if (picture) {
			menu->_music = addSlider(game, type, picture, game._sound._musicVolume, 34);
			menu->_sounds = addSlider(game, type, menu->_music, game._sound._fullVolume, 69);
		}

		placeButtons(game, menu);
	} else if (kind == 1012 && isPanelId(parent)) {
		AniObject *ani = aniOf(game, parent, 0);

		// crash guard: the original takes the animation without a test
		if (ani && (ani->_flags & 0x40) && message->_z != kMessageKept) {
			if (menu->_state == kClosingToExit) {
				menu->_state = kMenu;
				ani->_callback2 = nullptr;
			} else {
				ani->_callback2 = nullptr;
				menu->_state = menu->_state != kClosing ? kClosed : kHelp;
			}
		}
	} else if (kind == 1006) {
		PictureObject *dragged = menu->_dragged;

		if (!dragged)
			return;

		const int hold = menu->_hold.x;
		int position = relativeX;
		int shift = sceneX;

		if (position >= hold + kSliderLeft) {
			if (position > hold + kSliderMax) {
				shift += hold - position + kSliderMax;
				position = hold + kSliderMax;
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
			game._volumeSaved = volume;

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
	} else if (kind == 1007) {
		const int hit = menu->hitTest(message->_x, message->_y);

		if (hit == menu->_hover) {
			switch (hit) {
			case 0:
				if (!loadScreen(game))
					menu->_state = kClosed;

				menu = game._menu.get();
				break;

			case 1:
				// the Polish demo (40C470) has no save screen: the menu closes
				if (!g_ngi->isDemo()) {
					saveScreen(game);
					menu = game._menu.get();
				}

				if (menu)
					menu->_state = kClosed;

				break;

			case 2:
				menu->closeAnimation();
				menu->_state = kClosing;
				break;

			case 3:
				menu->closeAnimation();
				menu->_state = kClosingToExit;
				break;

			default:
				if (hit > 5 && hit < 9) {
					game._difficulty = hit - 5;

					for (int i = 0; i < kLevels; i++) {
						AniObject *level = aniOf(game, sliderId(type), i);

						// crash guard: the original takes the animation without a test
						if (!level)
							continue;

						placeLevel(game, type, level, i);

						if (i + 1 == game._difficulty)
							Ani::startAnim(level, kMovementOpen, 0);
					}
				}

				break;
			}
		} else {
			placeButtons(game, menu);
		}

		if (menu)
			menu->_dragged = nullptr;
	} else if (kind == 1008 || kind == 2001) {
		if (!(panel->_flags & 1) && panel->currStatics() && panel->currStatics()->_id == kMainStatics) {
			int dx;
			int dy;

			if (viewOffset(panel, dx, dy)) {
				panel->setPos(dx + panel->pivotX(), view.top + 240);

				for (int i = 0; i < 3; i++) {
					AniObject *level = aniOf(game, sliderId(type), i);

					if (level)
						level->setPos(dx + level->pivotX(), dy + level->pivotY());
				}

				for (int i = 0; i < kButtons; i++) {
					// crash guard: the original takes the button without a test
					if (menu->_buttons[i])
						menu->_buttons[i]->setPos(dx + menu->_buttons[i]->pivotX(), dy + menu->_buttons[i]->pivotY());
				}

				if (menu->_music)
					menu->_music->setPos(dx + static_cast<int>(menu->_music->_x), dy + static_cast<int>(menu->_music->_y));

				if (menu->_sounds)
					menu->_sounds->setPos(dx + static_cast<int>(menu->_sounds->_x), dy + static_cast<int>(menu->_sounds->_y));
			}
		}

		menu->_saved(game, message);
	} else if (kind == 2004 && parent == kEndSceneParent) {
		Scene *source = game.sceneById(kPanelScene);
		MessageQueue *original = source->queueById(kMainQueue);
		MessageQueue *queue = original ? new MessageQueue(original, 0, 0) : nullptr;

		if (queue) {
			Ani::setQueueObject(queue, panelId(type), 0);
			setCommandPos(queue, 0, view.left + 400, view.top + 242);
			Ani::queueMessageQueue(panel, queue);
		}
	} else {
		menu->_saved(game, message);
	}
}

// ExitDialog_handleMessage (40E2F0)
void InterfaceMenu::handleExit(Game &game, Message *message) {
	InterfaceMenu *menu = game._menu.get();

	if (!menu) {
		Game::globalHandler(game, message);

		return;
	}

	const int type = menu->_type;
	AniObject *panel = panelOf(game, type);

	if (!panel) {
		menu->_saved(game, message);

		return;
	}

	const Common::Rect &view = g_ngi->_sceneRect;
	const int kind = message->_cmd;
	const int parent = message->_parentId & 0xFFFF;

	if (kind == 1001) {
		menu->_hover = menu->hitTest(message->_x, message->_y);
	} else if (kind == 285 && isPanelId(parent)) {
		placeButtons(game, menu);
	} else if (kind == 1012 && isPanelId(parent)) {
		AniObject *ani = aniOf(game, parent, 0);

		// crash guard: the original takes the animation without a test
		if (ani && (ani->_flags & 0x40) && message->_z != kMessageKept) {
			ani->_callback2 = nullptr;
			menu->_state = menu->_state != 0 ? kHelp : kClosed;
		}
	} else if (kind == 1007) {
		const int hit = menu->hitTest(message->_x, message->_y);

		if (hit == menu->_hover) {
			if (hit == 0)
				menu->_state = kQuit;
			else if (hit == 1)
				menu->closeAnimation();
		} else {
			placeButtons(game, menu);
		}
	} else if (kind == 1008 || kind == 2001) {
		AniObject *yes = aniOf(game, yesId(type), 0);

		if (yes) {
			int dx;
			int dy;

			if (viewOffset(panel, dx, dy)) {
				panel->setPos(dx + panel->pivotX(), view.top + 240);
				yes->setPos(dx + yes->pivotX(), dy + yes->pivotY());

				AniObject *no = aniOf(game, noId(type), 0);

				// crash guard: the original takes the button without a test
				if (no)
					no->setPos(no->pivotX() + dx, no->pivotY() + dy);
			}
		}

		menu->_saved(game, message);
	} else {
		menu->_saved(game, message);
	}
}

// HelpDialog_handleMessage (40EDA0)
void InterfaceMenu::handleHelp(Game &game, Message *message) {
	InterfaceMenu *menu = game._menu.get();

	if (!menu) {
		Game::globalHandler(game, message);

		return;
	}

	AniObject *panel = panelOf(game, menu->_type);

	if (!panel) {
		menu->_saved(game, message);

		return;
	}

	const Common::Rect &view = g_ngi->_sceneRect;
	const int kind = message->_cmd;
	const int parent = message->_parentId & 0xFFFF;

	if (kind == 1008 || kind == 2001) {
		if (!(panel->_flags & 1) && panel->currStatics() && panel->currStatics()->_id == kHelpStatics) {
			if (view.left - panel->pivotX() != -400 || view.top + 240 != panel->pivotY())
				panel->setPos(panel->pivotX() + view.left - panel->pivotX() + 400, view.top + 240);
		}

		menu->_saved(game, message);
	} else if (kind == 1012 && isPanelId(parent)) {
		AniObject *ani = aniOf(game, parent, 0);

		// crash guard: the original takes the animation without a test
		if (ani && (ani->_flags & 0x40)) {
			ani->_callback2 = nullptr;
			menu->_state = kClosed;
		}
	} else if (kind == 1001) {
		if (menu->_dragged)
			menu->closeAnimation();
	} else if (kind == 285 && isPanelId(parent)) {
		menu->loadHelpText();
	} else {
		menu->_saved(game, message);
	}
}

// the keys that wait are read and dropped, 100 times three rounds
static void dropWaitingKeys(Game &game) {
	for (int i = 0; i < 300; i++) {
		bool down;
		int key;

		while (takeKey(game, down, key)) {
			if (g_ngi->shouldQuit())
				break;
		}
	}
}

// InterfaceMenu_run (40F6D0): the menu over a movie, ESC closes it; 3 ends the game, 0 goes on
int runInterfaceMenu(Game &game) {
	// crash guard: the original takes the scene without a test
	if (!game._scene)
		return 0;

	dropWaitingKeys(game);

	// vrtGetCmp, ngiShiftNgbOrigin: the picture of the movie stays behind the menu
	Common::Array<byte> raw;
	Ngb frame;

	game._play->getCmp(raw);

	const bool haveFrame = frame.load(raw.data(), raw.size());

	if (haveFrame)
		frame.shiftOrigin(0, -40);

	game._menu.reset(new InterfaceMenu(game, 2, -1));

	uint32 time = g_system->getMillis();

	while (game._menu && game._menu->_state < 1) {
		if (haveFrame)
			game._play->putNgb(frame);

		game._menu->draw();
		game.flush(*game._play);
		game.present();
		game._menu->updateFrame();

		bool down;
		int key;
		int kind;
		int x;
		int y;

		if (takeKey(game, down, key)) {
			if (down && key == 27)
				game._menu->closeAnimation();
		} else if (takeMouse(game, kind, x, y)) {
			y -= 40;

			if (kind == 0x200)
				game.post(new Message(0, 1006, x, y, 0, 1, 0, 0, 0));
			else if (kind == 0x201)
				game.post(new Message(0, 1001, x, y, 0, 1, 0, 0, 0));
			else if (kind == 0x202)
				game.post(new Message(0, 1007, x, y, 0, 1, 0, 0, 0));
		}

		if (game._menu && game._menu->_state == InterfaceMenu::kMenu) {
			game._menu.reset();
			game._menu.reset(new InterfaceMenu(game, 2, InterfaceMenu::kTopicExit));
		}

		// the original has no wait: the frames of the menu go at the pace of the ticks of the game
		const uint32 elapsed = g_system->getMillis() - time;

		if (!determinismActive() && elapsed < kPaceMs)
			g_system->delayMillis(kPaceMs - elapsed);

		time = g_system->getMillis();

		if (g_ngi->shouldQuit() && game._menu)
			game._menu->_state = InterfaceMenu::kQuit;
	}

	const int state = game._menu ? game._menu->_state : 0;

	if (state == InterfaceMenu::kClosed || state == InterfaceMenu::kHelp) {
		game._menu.reset();

		if (haveFrame)
			game._play->putNgb(frame);

		game.flush(*game._play);
	}

	return (!state || state == InterfaceMenu::kQuit) ? state + 1 : 0;
}

// The screen of the scene 2322 with the thumbnails of the saved games (the buttons 0 and 1 of
// InterfaceMenu_handleMessage, 40C590): the slot that is picked, -1 for none; a save is written
int pickSlot(Game &game, bool saving) {
	Scene *screen = game.sceneById(2322);

	// crash guard: the original takes the scene without a test
	if (!screen)
		return -1;

	if (!saving)
		game._statusBar->_inventory->dropHeld(false);

	game._hintCountdown = 0;
	game._hintLine = game._dialogTexts[saving ? 4 : 3];
	game.drawSubtitles();

	Scene *status = game._status;
	const Common::Rect view = g_ngi->_sceneRect;

	g_ngi->_sceneRect.moveTo(0, 0);

	int slot = -1;

	showThumbnails(game);
	moveSlotCursor(game, nullptr, false, -4000, -4000);
	game._status = nullptr;
	game.renderStatusPanel(true);

	byte saved[1024];

	if (game.currentPalette())
		memcpy(saved, game.currentPalette(), sizeof(saved));
	else
		memset(saved, 0, sizeof(saved));

	game.setScenePalette(screen, false, true);

	for (;;) {
		screen->render();
		game.flush(*game._play);
		game.present();

		bool down;
		int key;

		if (takeKey(game, down, key) && down && key == 27)
			break;

		int kind;
		int x;
		int y;

		if (!takeMouse(game, kind, x, y)) {
			g_system->delayMillis(kPollMs);

			continue;
		}

		y -= 40;

		if (kind == 0x200) {
			if (saving) {
				moveSlotCursor(game, nullptr, true, x, y);
			} else {
				PictureObject *picture = thumbnailAt(screen, x, y);

				if (picture) {
					moveSlotCursor(game, picture, false, x, y);
				} else {
					slot = -1;
					moveSlotCursor(game, nullptr, false, x, y);
				}
			}
		} else if (kind == 0x201) {
			// the Polish demo (40C470) looks at the slot and does not keep it: no game is loaded
			if (saving || !g_ngi->isDemo()) {
				slot = slotAt(x, y);

				if (!saving && static_cast<uint>(slot) >= static_cast<uint>(InterfaceMenu::kSlots))
					slot = -1;
			}
		} else if (kind == 0x202) {
			if (saving) {
				if (slot > -1 && slot == slotAt(x, y))
					break;
			} else {
				if (!thumbnailAt(screen, x, y))
					slot = -1;

				break;
			}
		}
	}

	if (saving && slot >= 0 && game._stage != 10)
		writeSlot(game, slot);

	g_ngi->_sceneRect = view;

	if (saving || slot == -1) {
		game.setCurrentPalette(saved);
		game.setPalette(saved);
	}

	game._status = status;
	removeThumbnails(game);

	return slot;
}

// the load screen (the button 0): the saved game that is picked is loaded; false when none is
bool loadScreen(Game &game) {
	const int slot = pickSlot(game, false);

	if (slot == -1)
		return false;

	loadSlot(game, slot);

	return true;
}

// the save screen (the button 1)
void saveScreen(Game &game) {
	pickSlot(game, true);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
