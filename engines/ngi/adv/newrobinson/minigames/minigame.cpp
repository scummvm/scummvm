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
#include "common/util.h"
#include "common/textconsole.h"

#include "graphics/cursorman.h"

#include "ngi/ngi.h"
#include "ngi/adv/newrobinson/minigames/minigame.h"

namespace NGI {

namespace Newrobinson {

enum {
	kKeyEscape = 27,
	kKeyF1 = 112,
	kKeyUp = 38,
	kKeyDown = 40,
	kKeyPageDown = 34,
	kKeyDelete = 46,
	kKeyEnd = 35,
	kKeyHome = 36
};

// the arrow of the window class: the DLL sets it again in every idle pass (IDC_ARROW)
static void setArrowCursor() {
	static const char *const rows[] = {
		"B...........",
		"BB..........",
		"BWB.........",
		"BWWB........",
		"BWWWB.......",
		"BWWWWB......",
		"BWWWWWB.....",
		"BWWWWWWB....",
		"BWWWWWWWB...",
		"BWWWWWWWWB..",
		"BWWWWWWWWWB.",
		"BWWWWWBBBBBB",
		"BWWBWWB.....",
		"BWB.BWWB....",
		"BB..BWWB....",
		"B....BWWB...",
		".....BWWB...",
		"......BB...."
	};
	const int width = 12;
	const int height = ARRAYSIZE(rows);
	const Graphics::PixelFormat format(4, 8, 8, 8, 8, 16, 8, 0, 24);
	uint32 pixels[12 * 18];

	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			const char c = rows[y][x];

			pixels[y * width + x] = c == 'B' ? 0xFF000000 : (c == 'W' ? 0xFFFFFFFF : 0);
		}
	}

	CursorMan.replaceCursor(pixels, width, height, 0, 0, 0, &format);
}

MiniGame::MiniGame(Game &game, MiniGameMemory &memory, int param) : _game(game), _memory(memory), _param(param) {
	_volume = game.sfxVolume();
	_period = frequency() / 100;
}

MiniGame::~MiniGame() {
}

// QueryPerformanceCounter: the clock of the host in microseconds
uint64 MiniGame::counter() {
	return static_cast<uint64>(g_system->getMillis()) * 1000;
}

// the paint handlers of the games that have one picture: vrtRedrawRect (main, the clip box)
void MiniGame::paint(const Common::Rect &clip) {
	_game.redraw(*_main, clip.left, clip.top, clip.right, clip.bottom);
}

// the key handler of the games: ESC cancels
void MiniGame::keyDown(int key) {
	if (key == kKeyEscape)
		_state = kCancelled;
}

// the virtual key of a key of the host, 0 for a key that no game reads
static int virtualKey(Common::KeyCode code) {
	switch (code) {
	case Common::KEYCODE_ESCAPE:
		return kKeyEscape;

	case Common::KEYCODE_F1:
		return kKeyF1;

	case Common::KEYCODE_UP:
		return kKeyUp;

	case Common::KEYCODE_DOWN:
		return kKeyDown;

	case Common::KEYCODE_PAGEDOWN:
		return kKeyPageDown;

	case Common::KEYCODE_DELETE:
		return kKeyDelete;

	case Common::KEYCODE_END:
		return kKeyEnd;

	case Common::KEYCODE_HOME:
		return kKeyHome;

	default:
		return 0;
	}
}

// MiniGame_0 (1000C120): the message loop of the window of the exe until the state is 3 or 4
bool MiniGame::run() {
	_state = kRunning;
	init();
	_game.setPalette(_palette);
	setArrowCursor();

	int passes = 0;

	while (_state != kCancelled && _state != kWon) {
		if (g_ngi->shouldQuit()) {
			_state = kCancelled;

			break;
		}

		if (_game._miniProbe)
			_game._miniProbe->pass(*this, passes++);

		_game.pumpEvents();

		if (_game._events.empty()) {
			idle();
			g_system->updateScreen();
			g_system->delayMillis(1);

			continue;
		}

		const Common::Event event = _game._events.front();

		_game._events.pop_front();

		switch (event.type) {
		case Common::EVENT_KEYDOWN: {
			const int key = virtualKey(event.kbd.keycode);

			if (key)
				keyDown(key);

			break;
		}

		case Common::EVENT_MOUSEMOVE:
			_game._cursorPos = event.mouse;
			mouseMove(event.mouse);
			break;

		case Common::EVENT_LBUTTONDOWN:
			_game._cursorPos = event.mouse;
			leftButtonDown(event.mouse);
			break;

		case Common::EVENT_RBUTTONDOWN:
			_game._cursorPos = event.mouse;
			rightButtonDown(event.mouse);
			break;

		case Common::EVENT_SCREEN_CHANGED:
			paint(Common::Rect(0, 0, 640, 480));
			break;

		default:
			break;
		}
	}

	return _state == kWon;
}

// SndObjCreate of a member of MINIGAME.WDT (the exe's DirectSound object) and the first SetVolume
SoundPtr MiniGame::loadSound(int member, int copies) {
	Common::Array<byte> wave;

	if (!_wdt || !_wdt->load(member, wave)) {
		warning("MiniGame::loadSound: no member %d in MINIGAME.WDT", member);

		return SoundPtr();
	}

	SoundPtr sound(new Sound(wave, copies, Audio::Mixer::kSFXSoundType));

	sound->setParams(0, _volume, 0);

	return sound;
}

// SndObj_setPanVolFreq (10008960) and SndObj_play (10008860)
void MiniGame::playSound(const SoundPtr &sound, int flags) {
	if (!sound)
		return;

	sound->setParams(0, _volume, 0);
	sound->play(flags);
}

// rsOpenLib (name, 0); the DLL does not test the result, a missing file stops the port
bool MiniGame::openLibrary(Common::ScopedPtr<NlLibrary> &lib, const char *name) {
	lib.reset(new NlLibrary(Common::Path(name)));

	if (lib->isOpen())
		return true;

	warning("MiniGame::openLibrary: %s does not open", name);
	lib.reset();

	return false;
}

// rsLoad of a picture of a library: null when the member is not a frame
NgbPtr MiniGame::picture(const NlLibrary &lib, int member) {
	return loadPicture(lib, member);
}

// MiniGame_paintTwoPalettes (10001FE0): the picture and the strip of the bar with their palettes
void MiniGame::paintTwoPalettes(const Common::Rect &clip) {
	_game.setPalette(_palette);
	_game.redraw(*_main, clip.left, clip.top, clip.right, clip.bottom);
	_game.setPalette(_barPalette);
	_game.redraw(*_bar, clip.left, clip.top, clip.right, clip.bottom);
}

// MovieScript_nextToken (1000D3A0)
MovieTokens::Token MovieTokens::next() {
	while (_pos < _line.size() && Common::isSpace(static_cast<byte>(_line[_pos])))
		_pos++;

	if (_pos >= _line.size())
		return kEnd;

	const char c = _line[_pos];

	if (c == ',') {
		_pos++;

		return kComma;
	}

	if (c == '"') {
		_pos++;

		return kQuote;
	}

	if (Common::isDigit(static_cast<byte>(c))) {
		const uint start = _pos;

		while (_pos < _line.size() && Common::isDigit(static_cast<byte>(_line[_pos])))
			_pos++;

		_name = _line.substr(start, _pos - start);

		return kNumber;
	}

	if (Common::isAlpha(static_cast<byte>(c))) {
		const uint start = _pos;

		while (_pos < _line.size() && (Common::isAlnum(static_cast<byte>(_line[_pos])) || _line[_pos] == '.'))
			_pos++;

		_name = _line.substr(start, _pos - start);

		static const char *const keywords[] = { "delay", "sound", "text" };

		for (int i = 0; i < 3; i++) {
			if (_name == keywords[i]) {
				_keyword = i;

				return kKeyword;
			}
		}

		return kWord;
	}

	return kOther;
}

// the text of a member cut at the line feeds as strtok (0, "\n") does: no empty parts
static void splitLines(const Common::Array<byte> &data, Common::Array<Common::String> &lines) {
	Common::String line;

	for (uint i = 0; i < data.size() && data[i]; i++) {
		if (data[i] == '\n') {
			if (!line.empty())
				lines.push_back(line);

			line.clear();
		} else {
			line += static_cast<char>(data[i]);
		}
	}

	if (!line.empty())
		lines.push_back(line);
}

MovieSlot::MovieSlot(MiniGame &host) : _host(host) {
}

// MovieSlot_loadScript (1000CA60): rsLoad of a .FS text of MINIGAME.SDT
bool MovieSlot::loadScript(const NlLibrary &lib, int index) {
	Common::Array<byte> data;
	Common::Array<Common::String> lines;

	if (!lib.load(index, data))
		return false;

	splitLines(data, lines);

	// auto-accepted crash guard: the original does not test the count of lines
	if (lines.size() < 4) {
		warning("MovieSlot::loadScript: the script %d is too short", index);

		return false;
	}

	Common::String movie;

	// "MovieName\t\t%[^;\r\n]"
	{
		const Common::String &line = lines[1];
		uint at = line.findFirstOf(" \t");

		if (line.hasPrefix("MovieName") && at != Common::String::npos) {
			while (at < line.size() && Common::isSpace(static_cast<byte>(line[at])))
				at++;

			while (at < line.size() && line[at] != ';' && line[at] != '\r' && line[at] != '\n')
				movie += line[at++];
		}
	}

	// "Shift\t\t\t%d,%d" and "TotalFrames\t\t%d"
	if (lines[2].hasPrefix("Shift"))
		sscanf(lines[2].c_str() + 5, "%d , %d", &_shiftX, &_shiftY);

	if (lines[3].hasPrefix("TotalFrames"))
		sscanf(lines[3].c_str() + 11, "%d", &_total);

	_frames.clear();
	_frames.resize(_total + 1);

	if (!loadMovie(movie))
		return false;

	uint at = 4;

	for (int i = 0; i < _total; i++) {
		// the empty line and the line "Frame %d,%d"
		at++;

		int number = 0;
		int count = 0;

		if (at < lines.size() && lines[at].hasPrefix("Frame"))
			sscanf(lines[at].c_str() + 5, "%d , %d", &number, &count);

		at++;
		parseFrame(lines, at, count, _frames[i]);
	}

	return true;
}

// MovieSlot_loadMovie (1000CD60): the frames are the members that the table of the .MV file lists
bool MovieSlot::loadMovie(const Common::String &name) {
	NlLibrary lib((Common::Path(name)));
	Common::Array<byte> table;

	// auto-accepted crash guard: a movie that is not there is not tested in the original
	if (!lib.isOpen() || !lib.load(0, table) || table.size() < 12) {
		warning("MovieSlot::loadMovie: %s does not open", name.c_str());

		return false;
	}

	const uint entries = READ_LE_UINT32(&table[0]);
	const int count = READ_LE_INT32(&table[8]);
	uint frame = 0;

	for (int i = 0; i < count; i++) {
		const uint at = entries + 8 * i + 4;

		if (at + 4 > table.size())
			break;

		const uint32 id = READ_LE_UINT32(&table[at]);

		if (!id)
			continue;

		if (frame >= _frames.size())
			break;

		_frames[frame++]._ngb = loadPicture(lib, id);
	}

	return true;
}

// MovieSlot_start (1000CE20)
void MovieSlot::start(int frame) {
	_current = frame;
	_nextTick = _host._now + frameDelay(frame);
	_finished = 0;
	_host._dirty = true;
}

// MovieSlot_nextFrame (1000CE60)
void MovieSlot::nextFrame() {
	_current++;

	if (_current == _total) {
		_current = 0;
		_finished = 1;
	}
}

// MovieSlot_draw (1000CE90): the frame goes to the picture and its sound plays at every draw
void MovieSlot::draw() {
	// auto-accepted crash guard: the frame number is not tested in the original
	if (_current < 0 || _current >= static_cast<int>(_frames.size()))
		return;

	MovieFrame &frame = _frames[_current];

	if (frame._ngb) {
		frame._ngb->setOrigin(_x + _shiftX, _y + _shiftY);
		_host._main->putNgb(*frame._ngb);
	}

	_host.playSound(frame._sound);
}

// MovieSlot_tick (1000CF20)
void MovieSlot::tick() {
	if (_host._now < _nextTick)
		return;

	_current++;

	if (_current == _total) {
		_current = 0;
		_finished = 1;
	}

	_host._dirty = true;
	_nextTick = _host._now + frameDelay(_current);
}

// MovieSlot_setOrigin (1000CF90)
void MovieSlot::setOrigin(int x, int y) {
	if (_x != x || _y != y)
		_host._dirty = true;

	_x = x;
	_y = y;
}

// MovieSlot_parseFrame (1000D1A0): the Delay line and the lines after it, in lower case
void MovieSlot::parseFrame(const Common::Array<Common::String> &lines, uint &at, int count, MovieFrame &frame) {
	frame._text = -2;
	frame._sound.reset();

	for (int i = 0; i < count + 1; i++) {
		// auto-accepted crash guard: the original reads a line that is not there
		if (at >= lines.size())
			break;

		Common::String line = lines[at++];

		line.toLowercase();
		_host._tokens.setLine(line);

		if (_host._tokens.next() == MovieTokens::kEnd)
			continue;

		MovieTokens &tokens = _host._tokens;

		if (tokens._keyword == 0) {
			tokens.next();
			frame._delay = atoi(tokens._name.c_str());
		} else if (tokens._keyword == 1) {
			if (tokens.next() == MovieTokens::kQuote && tokens.next() == MovieTokens::kWord) {
				const Common::String name = tokens._name;

				if (_host._wdt && _host._wdt->find(name) > -1) {
					frame._sound = _host.loadSound(_host._wdt->find(name), 1);

					if (frame._sound)
						frame._sound->setParams(0, _host._volume, 0);
				}

				frame._soundParam = 0;

				if (tokens.next() == MovieTokens::kQuote && tokens.next() == MovieTokens::kComma && tokens.next() == MovieTokens::kNumber)
					frame._soundParam = atoi(tokens._name.c_str());
			}
		} else if (tokens._keyword == 2 && tokens.next() == MovieTokens::kNumber) {
			frame._text = atoi(tokens._name.c_str());
		}
	}
}

// ButtonGroup_load (1000F440)
void ButtonGroup::load(const NlLibrary &lib, int first, int count, const Common::Rect *boxes) {
	_count = MIN(count, 7);
	_strip = loadPicture(lib, first);

	for (int i = 0; i < _count; i++) {
		_buttons[i] = loadPicture(lib, first + 1 + i);

		if (_buttons[i])
			_buttons[i]->setOrigin(boxes[i].left + 1, boxes[i].top - 400);
	}

	_pressed = -1;
}

// ButtonGroup_draw (1000F500): the strip and the button that was pressed, once
void ButtonGroup::draw(Vrt &bar) {
	if (_strip) {
		_strip->setOrigin(0, 0);
		bar.putNgb(*_strip);
	}

	if (_pressed > -1) {
		if (_pressed < _count && _buttons[_pressed])
			bar.putNgb(*_buttons[_pressed]);

		_pressed = -1;
	}
}

// StartGame (419FF0): MiniGame (number, ...); true when the game ends won
bool Game::startMiniGame(int number, int param) {
	if (!_miniMemory)
		_miniMemory.reset(new MiniGameMemory());

	MiniGame *game = nullptr;

	switch (number) {
	case 0:
		game = createMap(*this, *_miniMemory, param);
		break;

	case 1:
		game = createHouse(*this, *_miniMemory, param);
		break;

	case 2:
		game = createCheckers(*this, *_miniMemory, param);
		break;

	case 3:
		game = createBalloon(*this, *_miniMemory, param);
		break;

	case 4:
		game = createPipe(*this, *_miniMemory, param);
		break;

	case 5:
		game = createCrypt(*this, *_miniMemory, param);
		break;

	default:
		break;
	}

	// auto-accepted crash guard: the table of the DLL has six games
	if (!game) {
		warning("STUB/untested: StartGame %d: no such game", number);

		return false;
	}

	CursorMan.showMouse(true);
	_inMiniGame = 1;
	_idleEnabled = false;

	const bool won = game->run();

	delete game;
	_idleEnabled = true;
	_inMiniGame = 0;
	_barRedrawFlag = 1;
	_skipPresent = 1;

	return won;
}

} // End of namespace Newrobinson

} // End of namespace NGI
