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
#include "common/savefile.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/adv/halge/game.h"

namespace NGI {

namespace Halge {

namespace {

// the text of a file of the saved area, else of the game folder
Common::String readTextFile(const char *name) {
	Common::String text;
	Common::ScopedPtr<Common::SeekableReadStream> saved(g_system->getSavefileManager()->openForLoading(name));
	Common::File file;
	Common::SeekableReadStream *stream = saved.get();

	if (!stream && file.open(Common::Path(name)))
		stream = &file;

	if (!stream)
		return text;

	while (!stream->eos()) {
		const char c = stream->readByte();

		if (stream->eos())
			break;

		text += c;
	}

	return text;
}

// fscanf (file, "%d", &value): false when no number follows
bool scanInt(const Common::String &text, uint &pos, int &value) {
	while (pos < text.size() && Common::isSpace(text[pos]))
		pos++;

	const uint start = pos;

	if (pos < text.size() && (text[pos] == '-' || text[pos] == '+'))
		pos++;

	const uint digits = pos;

	while (pos < text.size() && Common::isDigit(text[pos]))
		pos++;

	if (pos == digits)
		return false;

	value = atoi(text.substr(start, pos - start).c_str());

	return true;
}

}

// Scene0123_init (41C7A0): save.dat holds the open towers and the state of the seven towers
void Game::readProgress() {
	_globals._opened = 0;

	for (int i = 0; i < Globals::kTowers; i++)
		_globals._towerState[i] = 0;

	const Common::String text = readTextFile("save.dat");

	if (!text.empty()) {
		uint pos = 0;

		if (scanInt(text, pos, _globals._opened)) {
			for (int i = 0; i < Globals::kTowers; i++) {
				if (!scanInt(text, pos, _globals._towerState[i]))
					break;
			}
		}
	}

	_globals._towerState[0] = 6;
}

// Scene0809_handleMessage (4100E0): the state is written as numbers with a space after each
void Game::writeProgress() {
	Common::ScopedPtr<Common::OutSaveFile> file(g_system->getSavefileManager()->openForSaving("save.dat", false));

	if (!file)
		return;

	Common::String text = Common::String::format("%d ", _globals._opened);

	for (int i = 0; i < Globals::kTowers; i++)
		text += Common::String::format("%d ", _globals._towerState[i]);

	file->write(text.c_str(), text.size());
}

// Scene0123_init (41C7A0): the first line of link.txt, else the address of the maker
void Game::readLink() {
	Common::String text = readTextFile("link.txt");

	if (text.empty()) {
		_globals._link = "http://www.nikita.ru";

		return;
	}

	// fgets (Buffer, 100): the first line, 99 characters at most
	const uint end = text.findFirstOf('\n');

	_globals._link = text.substr(0, MIN<uint>(end == Common::String::npos ? text.size() : end, 99));

	while (_globals._link.lastChar() == '\r')
		_globals._link.deleteLastChar();
}

// Scene0123_handleMessage (41BAB0): ShellExecute (hWnd, Operation, link, 0, 0, SW_SHOWMAXIMIZED)
void Game::openLink() {
	// crash guard: the original passes the text without a test
	if (!_globals._link.empty())
		g_system->openUrl(_globals._link);
}

} // End of namespace Halge

} // End of namespace NGI
