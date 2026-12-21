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

#include "common/debug.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/debugger.h"
#include "ngi/scene.h"

namespace NGI {

// CDebugger::CDebugger (F603C)
Debugger::Debugger() {
	_color.r = 1.0f;
	_color.g = 1.0f;
	_color.b = 1.0f;
	_color.a = 1.0f;
}

// CDebugger::Init (F63EC): white, black, red, green, blue, yellow
void Debugger::init(const Common::String &fontName) {
	_font = g_ngi->getFont(fontName);
	static const Color colors[] = {
		{ 1.0f, 1.0f, 1.0f, 1.0f },
		{ 0.0f, 0.0f, 0.0f, 1.0f },
		{ 1.0f, 0.0f, 0.0f, 1.0f },
		{ 0.0f, 1.0f, 0.0f, 1.0f },
		{ 0.0f, 0.0f, 1.0f, 1.0f },
		{ 1.0f, 1.0f, 0.0f, 1.0f }
	};
	for (uint i = 0; i < ARRAYSIZE(colors); i++)
		_colors.push_back(colors[i]);
}

// CDebugger::OnKeyDown (F6150): F2 steps the wait mode
void Debugger::onKeyDown(uint32 key) {
	if (key == 132 && _wait) {
		_resumeKey = true;
		_resume = true;
	}
}

// CDebugger::OnKeyUp (F6164)
void Debugger::onKeyUp(uint32 key) {
	switch (key) {
	case 0xDC:
		_showGraph = !_showGraph;
		break;
	case 0x43:
		_colorIndex++;
		if (_colorIndex >= _colors.size())
			_colorIndex = 0;
		_color = _colors[_colorIndex];
		break;
	case 0x84:
		_resumeKey = false;
		_resume = false;
		break;
	default:
		break;
	}
}

// CDebugger::IsPaused (F61B0)
bool Debugger::isPaused() const {
	return _wait && !_resume;
}

// CDebugger::OnChar (F61C8): the last ten characters are searched for the words
void Debugger::onChar(char ch) {
	if (_typed.size() > 9)
		_typed.deleteChar(0);
	_typed += ch;

	if (_typed.contains("faster")) {
		_typed.clear();
		_faster = !_faster;
		debugC(1, kDebugInfo, "INFO t %u CDEBUGGER faster %s", g_system->getMillis(), _faster ? "on" : "off");
	}
	if (_typed.contains("wait")) {
		_typed.clear();
		_wait = !_wait;
		debugC(1, kDebugInfo, "INFO t %u CDEBUGGER wait %s", g_system->getMillis(), _wait ? "on" : "off");
	}
	if (_typed.contains("cheater")) {
		_typed.clear();
		_cheater = !_cheater;
		debugC(1, kDebugInfo, "INFO t %u CDEBUGGER cheater %s", g_system->getMillis(), _cheater ? "on" : "off");
		Scene *scene = g_ngi->getCurrentScene();
		if (scene)
			scene->message(_cheater ? "CHEATER_ENABLED" : "CHEATER_DISABLED", Common::String(), nullptr);
	}
}

// CDebugger::SwitchCheater (B39E8): the 201509 OnChar has the same code inline
void Debugger::switchCheater() {
	_cheater = !_cheater;
	debugC(1, kDebugInfo, "INFO t %u CDEBUGGER cheater %s", g_system->getMillis(), _cheater ? "on" : "off");
	Scene *scene = g_ngi->getCurrentScene();
	if (scene) // D6502: crash guard, the original has no test
		scene->message(_cheater ? "CHEATER_ENABLED" : "CHEATER_DISABLED", Common::String(), nullptr);
}

// CDebugger::Update (F655C)
void Debugger::update(uint32 elapsed) {
	if (elapsed != 0)
		_frameRates.push_back(1000.0f / (float)elapsed);
	if (_frameRates.size() >= 20)
		_frameRates.remove_at(0);
	if (_wait && _resumeKey)
		_resume = true;
}

} // End of namespace NGI
