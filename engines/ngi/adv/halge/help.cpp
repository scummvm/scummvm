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
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/adv/halge/help.h"

namespace NGI {

namespace Halge {

namespace {

enum {
	kHelpScene = 284,
	kYesPicture = 1001,
	kNoPicture = 1140,
	/** The page of the help button and of the escape key */
	kEscapePage = 37,
	kEscapeType = 6,
	kLineHeight = 20,
	/** fgets (Buffer, 100): the longest part of a line */
	kLineLimit = 99
};

// off_4FADA4: the text file of every page
const char *const kPageFiles[] = {
	"text/test.lft", "text/test.rht", "text/center.hlp", "text/1a.hlp", "text/1b.hlp", "text/2a.hlp",
	"text/2b.hlp", "text/3a.hlp", "text/3b.hlp", "text/4a.hlp", "text/4b.hlp", "text/5a.hlp", "text/5b.hlp",
	"text/6a.hlp", "text/6b.hlp", "text/7a.hlp", "text/7b.hlp", "text/center.ahl", "text/1a.ahl",
	"text/1b.ahl", "text/2a.ahl", "text/2b.ahl", "text/3a.ahl", "text/3b.ahl", "text/4a.ahl", "text/4b.ahl",
	"text/5a.ahl", "text/5b.ahl", "text/6a.ahl", "text/6b.ahl", "text/7a.ahl", "text/7b.ahl", "text/sound.hlp",
	"text/load.hlp", "text/exit.hlp", "text/game.hlp", "text/internet.hlp", "text/exit.dlg", "text/load.dlg",
	"text/3c.hlp", "text/3c.ahl", "text/7c.hlp", "text/7c.ahl", "text/new.hlp", "text/new.dlg"
};

// word_4E66F0: the picture of the bubble of every type, in the scene 284
const int16 kBubblePictures[HelpManager::kPages] = {977, 978, 979, 980, 264, 1007, 1355};

// gameGlobals[6884] (HelpPage_initTableA): where the lines start in the bubble of a type
const int kTextPlace[HelpManager::kPages][2] = {
	{107, 22}, {23, 56}, {105, 22}, {23, 23}, {104, 14}, {148, 84}, {128, 21}
};

// gameGlobals[6940] (HelpPage_initTableB): where the bubble of a type is drawn first
const int kDefaultPlace[HelpManager::kPages][2] = {
	{56, 14}, {224, 141}, {54, 13}, {151, 38}, {201, 37}, {173, 245}, {56, 10}
};

// the lines of a text file as fgets (100) gives them: the line feed stays, a long line is cut
Common::Array<Common::String> readLines(const char *name) {
	Common::Array<Common::String> lines;
	Common::File file;

	if (!file.open(Common::Path(name)))
		return lines;

	Common::String line;

	while (!file.eos()) {
		const byte c = file.readByte();

		if (file.eos())
			break;

		// text mode: a carriage return before a line feed is not read
		if (c == '\r') {
			const int64 pos = file.pos();

			if (file.readByte() == '\n' && !file.err())
				line += '\n';
			else
				file.seek(pos);
		} else {
			line += static_cast<char>(c);
		}

		if (c == '\n' || line.size() >= kLineLimit) {
			lines.push_back(line);
			line.clear();
		}
	}

	if (!line.empty())
		lines.push_back(line);

	return lines;
}

}

// HelpPage_ctor (432CC0)
HelpPage::HelpPage(Game &game, int page, int type) : _game(game), _type(type) {
	if (page < 0 || page >= static_cast<int>(ARRAYSIZE(kPageFiles)) || type < 0 || type >= HelpManager::kPages)
		return;

	if (!Common::File::exists(Common::Path(kPageFiles[page]))) {
		warning("HelpPage: cannot open %s", kPageFiles[page]);

		return;
	}

	_lines = readLines(kPageFiles[page]);

	Scene *source = _game.sceneById(kHelpScene);

	if (!source || !_game._scene)
		return;

	PictureObject *model = source->pictureById(kBubblePictures[type], 0);

	// crash guard: the original copies the picture without a test
	if (model) {
		_picture = new PictureObject(model);
		_game._scene->addPicture(_picture);
	}

	if (type == 5 || type == 6) {
		model = source->pictureById(kNoPicture, 0);

		if (model) {
			_cancel = new PictureObject(model);
			_game._scene->addPicture(_cancel);
		}

		model = source->pictureById(kYesPicture, 0);

		if (model) {
			_ok = new PictureObject(model);
			_game._scene->addPicture(_ok);
		}
	}
}

// HelpPage_removePictures (432F30): the pictures go out of the current scene
void HelpPage::removePictures() {
	if (!_game._scene)
		return;

	if (_picture)
		_game._scene->removePicture(_picture);

	if (_cancel)
		_game._scene->removePicture(_cancel);

	if (_ok)
		_game._scene->removePicture(_ok);
}

// HelpPage_draw (432F70)
void HelpPage::draw(int x, int y) {
	const Common::Rect &view = g_ngi->_sceneRect;

	// crash guard: the original takes the picture without a test
	if (!_picture)
		return;

	_picture->setPos(x + view.left, view.top + y);
	_picture->_z = 2;

	for (uint i = 0; i < _lines.size(); i++) {
		const Common::String &line = _lines[i];

		_game._play->textOut(_game._font, line.c_str(), line.size(), x + kTextPlace[_type][0], y + i * kLineHeight + kTextPlace[_type][1]);
	}

	if (_type == 5 && _cancel && _ok) {
		_cancel->setPos(view.left + 372, view.top + 440);
		_ok->setPos(view.left + 464, view.top + 439);
	}

	if (_type == 6 && _cancel && _ok) {
		_cancel->setPos(view.left + 219, view.top + 97);
		_ok->setPos(view.left + 311, view.top + 96);
	}

	_x = x;
	_y = y;
}

// HelpPage_drawDefault (4330C0)
void HelpPage::drawDefault() {
	draw(kDefaultPlace[_type][0], kDefaultPlace[_type][1]);
}

// HelpPage_redraw (4330E0)
void HelpPage::redraw() {
	draw(_x, _y);
}

// HelpPage_isExpired (4330F0)
bool HelpPage::isExpired(uint ticks) const {
	return _type != 5 && _type != 4 && _type != 6 && _type >= 4 && ticks > 72;
}

// HelpPage_hitTest (433130)
int HelpPage::hitTest(int id) const {
	if (_type < 4)
		return 1;

	if (_type != 5 && _type != 6)
		return 0;

	if (id == kYesPicture)
		return 1;

	return id != kNoPicture ? 0 : 2;
}

// HelpManager_ctor (433300)
HelpManager::HelpManager(Game &game) : _game(game) {
	for (int i = 0; i < kPages; i++) {
		_pages[i] = nullptr;
		_ticks[i] = 0;
	}
}

// HelpManager_dtor (433330)
HelpManager::~HelpManager() {
	removeAll();
}

// HelpManager_openPage (433360)
void HelpManager::openPage(int page, int type) {
	if (type < 0 || type >= kPages)
		return;

	if (_pages[type]) {
		_pages[type]->removePictures();
		delete _pages[type];
	}

	_pages[type] = new HelpPage(_game, page, type);
	_pages[type]->drawDefault();
}

// HelpManager_update (4333F0)
void HelpManager::update() {
	for (int i = 0; i < kPages; i++) {
		if (!_pages[i])
			continue;

		_pages[i]->redraw();

		if (_pages[i]->isExpired(++_ticks[i])) {
			_pages[i]->removePictures();
			delete _pages[i];
			_ticks[i] = 0;
			_pages[i] = nullptr;
		}
	}
}

// HelpManager_close (433450)
void HelpManager::close(int type) {
	if (type < 0 || type >= kPages || !_pages[type])
		return;

	_pages[type]->removePictures();
	delete _pages[type];
	_ticks[type] = 0;
	_pages[type] = nullptr;
}

// HelpManager_closeWithMessage (433490)
void HelpManager::closeWithMessage(int kind) {
	Message message(0, kind, 0, 0, 0, 1, 0, 0, 0);

	if (_game._handler)
		_game._handler(_game, &message);

	close(0);
	close(1);
}

// HelpManager_hitAndClose (433550)
int HelpManager::hitAndClose(int id) {
	for (int i = 0; i < kPages; i++) {
		if (!_pages[i])
			continue;

		const int hit = _pages[i]->hitTest(id);

		if (hit) {
			close(i);

			return hit;
		}
	}

	return 0;
}

// HelpManager_open (433920)
void HelpManager::open(Message *first, Message *second) {
	if (_saved)
		return;

	_saved = _game._handler;
	_game._handler = handler;
	_first = first;
	_second = second;
	_game._ticksOn = false;
	_game.showCursor(true);
	_game.setCursor(Barmalei::kCursorPointer);
}

// HelpManager_closeRestore (433980)
void HelpManager::closeRestore(int answer) {
	if (!answer || !_saved)
		return;

	_game._handler = _saved;
	_saved = nullptr;

	if (answer == 1) {
		delete _first;
		_first = nullptr;

		Message *second = _second;

		if (_game._handler && second)
			_game._handler(_game, second);

		delete second;
		_second = nullptr;
		_game._ticksOn = true;
	} else {
		if (answer == 2) {
			delete _second;
			_second = nullptr;

			Message *first = _first;

			if (_game._handler && first)
				_game._handler(_game, first);

			delete first;
			_first = nullptr;
		}

		_game._ticksOn = true;
	}
}

// HelpManager_removeAll (433A10)
void HelpManager::removeAll() {
	for (int i = 0; i < kPages; i++)
		close(i);
}

// the page that the answer hits goes, the handler of the stage comes back and gets the message
void HelpManager::answer(int type, int answer) {
	close(type);
	closeRestore(answer);
}

// HelpDialog_handleMessage (4335C0)
void HelpManager::handler(Game &game, Message *message) {
	HelpManager &help = *game._help;
	const Common::Rect &view = g_ngi->_sceneRect;

	Game::globalHandler(game, message);

	switch (message->_cmd) {
	case 1001: {
		const int id = game._scene ? game._scene->clickHit(help._mouseX, help._mouseY) : 0;

		for (int i = 0; i < kPages; i++) {
			if (!help._pages[i])
				continue;

			const int hit = help._pages[i]->hitTest(id);

			if (hit) {
				help.answer(i, hit);

				break;
			}
		}

		break;
	}

	case 1006:
		help._mouseX = view.left + message->_x;
		help._mouseY = view.top + message->_y;
		break;

	case 111122:
		for (int i = 0; i < kPages; i++) {
			if (!help._pages[i])
				continue;

			const int hit = help._pages[i]->hitTest(kNoPicture);

			if (hit) {
				help.answer(i, hit);

				return;
			}
		}

		help.closeRestore(0);
		break;

	case 111123:
	case 111127:
		for (int i = 0; i < kPages; i++) {
			if (!help._pages[i])
				continue;

			const int hit = help._pages[i]->hitTest(kYesPicture);

			if (hit) {
				help.answer(i, hit);

				return;
			}
		}

		break;

	case 1008:
	case 2001: {
		const int id = game._scene ? game._scene->hitTest(game._mouse.x + view.left, game._mouse.y + view.top, nullptr) : 0;

		game.showCursor(true);
		game.setCursor(id == kYesPicture || id == kNoPicture ? Barmalei::kCursorHand : Barmalei::kCursorPointer);
		break;
	}

	default:
		break;
	}
}

// the key escape (App_WndProc 40D520): the page 37 asks and the handler of the stage answers
void Game::openHelp() {
	_help->openPage(kEscapePage, kEscapeType);
	_help->open(new Message(0, 111112, 0, 0, 0, 1, 0, 0, 0), new Message(0, 0, 0, 0, 0, 1, 0, 0, 0));
}

// the help button of the strip (Inventory_handleMessage 407540): the stage scene is current
void Game::openHelpFromBar() {
	Scene *saved = _scene;

	_scene = sceneById(table(_stage)._scenes[0]);
	openHelp();
	_scene = saved;
}

} // End of namespace Halge

} // End of namespace NGI
