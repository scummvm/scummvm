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

#include "graphics/cursorman.h"

#include "ngi/determinism.h"
#include "ngi/gamemodule.h"
#include "ngi/ngi.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/scene.h"
#include "ngi/adv/barmalei/core.h"

namespace NGI {

namespace Barmalei {

Core::Core() : _sound(this) {
}

// ShowCursor
void Core::showCursor(bool shown) {
	CursorMan.showMouse(shown);
}

// SetCursor
void Core::setCursor(int kind) {
	_cursors.set(kind);
}

// Project_getSceneById (477290)
Scene *Core::sceneById(int sceneId) {
	GameLoader *loader = g_ngi->_gameLoader.get();
	SceneTag *tag = nullptr;

	if (!loader || loader->getSceneTagBySceneId(sceneId, &tag) < 0)
		return nullptr;

	if (!tag->_scene)
		tag->loadScene();

	return static_cast<Scene *>(tag->_scene);
}

// Sound_getDurationMs (47BBE0) of the sound with the id, -1 for none
int Core::soundDurationMs(int soundId) {
	Sound *sound = _sound.findSound(soundId);

	return sound ? sound->durationTicks() : -1;
}

bool Core::aniPosition(uint16 aniId, int &x, int &y) {
	AniObject *ani = _scene ? _scene->aniById(aniId, 0) : nullptr;

	if (!ani)
		return false;

	x = ani->pivotX();
	y = ani->pivotY();

	return true;
}

// TimedCommand_start (47D6C0)
void TimedCommand::start() {
	_running = true;
	_counter = _start;
}

// sub_47D6A0
void TimedCommand::startAt(int counter) {
	if (counter != -1)
		_counter = counter;

	_running = true;
}

// TimedCommand_stop (47D720)
void TimedCommand::stop() {
	_running = false;
}

// TimedCommand_ctor (47D5D0)
TimedCommand *Core::addTimedCommand(Message *message, int limit, int trigger, bool once, int start) {
	TimedCommand *command = new TimedCommand();

	command->_message = message;
	command->_limit = limit;
	command->_trigger = trigger;
	command->_once = once;
	command->_start = start;
	command->_counter = start;
	_timedCommands.push_back(command);

	return command;
}

// staticANIObjectCallback (47C370): the frame goes back instead of forward
void staticAniCallback(int *frame) {
	--*frame;
}

// globalMessageHandler (47D240)
void Core::globalHandler(Core &game, Message *message) {
	const int kind = message->_cmd;
	Scene *scene = game._scene;
	AniObject *ani = nullptr;

	if (scene && (kind == 359 || kind == 1017 || kind == 1018))
		ani = scene->aniById(message->_parentId & 0xFFFF, message->_param);

	switch (kind) {
	case 359:
		// the priority of an object
		if (ani)
			ani->_z = message->_z;

		return;

	case 1017:
		// the object steps back by the frame, or not
		if (ani) {
			Ani::setFlags40(ani, message->_z != 0);
			ani->_callback2 = message->_z ? staticAniCallback : nullptr;
		}

		return;

	case 1018:
		if (ani) {
			Ani::setStepMove(ani, 0, 0, message->_x, message->_y);

			if (ani->currMovement()) {
				Phase *phase = ani->currMovement()->getPhase(ani->currMovement()->_curFrame);

				if (phase)
					phase->_secondMessage = 0;
			}
		}

		return;

	case 17608:
		if (game._groups)
			game._groups->setFlag(message->_parentId & 0xFFFF, message->_z != 0);

		return;

	default:
		break;
	}

	for (uint i = 0; i < game._timedCommands.size(); i++) {
		TimedCommand *command = game._timedCommands[i];

		if (command->_trigger != kind || !command->_running)
			continue;

		command->_counter++;

		if (command->_counter < command->_limit)
			continue;

		command->_running = false;
		game.post(command->_message, false);

		if (!command->_once) {
			if (command->_start != -1)
				command->_counter = command->_start;

			command->_running = true;
		}
	}

	// the hint line gets the text of the message while the hints are on
	if (game._hintsOn) {
		const Common::Array<TextEntry> &texts = game._texts.entries();

		for (uint i = 0; i < game._texts.fixedCount() && i < texts.size(); i++) {
			if (texts[i]._id == (kind & 0xFFFF)) {
				game._hintCountdown = 0;
				game._hintLine += texts[i]._text;
				break;
			}
		}
	}

	game._sound.onMessage(kind);
}

// TimedCommand_tick (47D6D0)
void Core::tickTimed(TimedCommand *command) {
	if (!command || !command->_running)
		return;

	command->_counter++;

	if (command->_counter < command->_limit)
		return;

	command->_running = false;
	post(command->_message, false);

	if (!command->_once) {
		if (command->_start != -1)
			command->_counter = command->_start;

		command->_running = true;
	}
}

// Scene_clearTempList (45BA80)
void Core::clearTempList() {
	while (!_tempAnis.empty()) {
		AniObject *ani = _tempAnis.front();

		_scene->removeAni(ani);
		Ani::queueMessageQueue(ani, nullptr);
		delete ani;
		_tempAnis.pop_front();
	}
}

// App_createWindowAndInit (462E70): the three areas of the display, all with the origin
void Core::initDisplay() {
	// the view is 800 by 480 (viewRect, set before Game_start)
	Common::Rect &view = g_ngi->_sceneRect;

	view.right = view.left + 799;
	view.bottom = view.top + 479;

	_indexed.create(kScreenWidth, kScreenHeight, Graphics::PixelFormat::createFormatCLUT8());
	_indexed.clear(0);

	_play.reset(new Vrt(0, 40, 800, 480, 256));
	_bottom.reset(new Vrt(0, 520, 800, 80, 256));
	_top.reset(new Vrt(0, 0, 800, 40, 256));

	_play->setBuffer(1);
	_bottom->setBuffer(1);
	_top->setBuffer(1);
}

// App_createWindowAndInit (40E480) of a game with two areas: the view is the play area
void Core::initDisplay(const Common::Rect &play, const Common::Rect &bottom) {
	Common::Rect &view = g_ngi->_sceneRect;

	view.right = view.left + play.width() - 1;
	view.bottom = view.top + play.height() - 1;

	_indexed.create(kScreenWidth, kScreenHeight, Graphics::PixelFormat::createFormatCLUT8());
	_indexed.clear(0);

	_play.reset(new Vrt(play.left, play.top, play.width(), play.height(), 256));
	_bottom.reset(new Vrt(bottom.left, bottom.top, bottom.width(), bottom.height(), 256));
	_top.reset();

	_play->setBuffer(1);
	_bottom->setBuffer(1);
}

// palette_findColor (477A40): the entry that is white, 0 when there is none
int Core::keyColor() const {
	for (int i = 0; i < 256; i++) {
		if (_colors[i][0] == 0xFF && _colors[i][1] == 0xFF && _colors[i][2] == 0xFF)
			return i;
	}

	return 0;
}

// palette_set (479990)
void Core::setCurrentPalette(const byte *bgr0) {
	memcpy(_current, bgr0, sizeof(_current));
	_hasCurrent = true;
}

// ngiSetPalette (10001340)
void Core::setPalette(const byte *bgr0) {
	for (int i = 0; i < 256; i++) {
		_colors[i][0] = bgr0[4 * i + 2];
		_colors[i][1] = bgr0[4 * i + 1];
		_colors[i][2] = bgr0[4 * i];
	}
}

void Core::show(const Common::Rect &area) {
	const Common::Rect part = area.findIntersectingRect(_indexed.getBounds());

	if (part.isEmpty())
		return;

	Graphics::ManagedSurface &screen = g_ngi->_backgroundSurface;
	const Graphics::PixelFormat &format = screen.format;

	for (int y = part.top; y < part.bottom; y++) {
		const byte *src = static_cast<const byte *>(_indexed.getBasePtr(part.left, y));
		byte *dest = static_cast<byte *>(screen.getBasePtr(part.left, y));

		for (int x = 0; x < part.width(); x++) {
			const byte *color = _colors[src[x]];
			const uint32 pixel = format.RGBToColor(color[0], color[1], color[2]);

			if (format.bytesPerPixel == 2)
				WRITE_UINT16(dest + x * 2, pixel);
			else
				WRITE_UINT32(dest + x * 4, pixel);
		}
	}

	g_ngi->presentRect(part.left, part.top, part.width(), part.height());
}

// vrtFlush
void Core::flush(Vrt &ctx) {
	show(ctx.flush(_indexed));
}

void Core::present() {
	g_system->updateScreen();
}

// palette_fade (4799C0): the palette that the fades work on is the one of palette_set
void Core::fadePalette(int mode, int steps, int delta, bool tick) {
	byte zero[1024] = {};

	if (!_hasCurrent) {
		setPalette(zero);

		return;
	}

	for (int step = 0; step < steps; step++) {
		for (int i = 0; i < 256; i++) {
			for (int c = 0; c < 3; c++) {
				if (_current[4 * i + c])
					_current[4 * i + c] += delta;
			}
		}

		setPalette(_current);
		show(_indexed.getBounds());

		if (!(step % 5)) {
			_sound.fadeOutStep(mode);

			if (tick)
				this->tick();
		}

		if (!determinismActive())
			g_system->delayMillis(5);
	}

	if (steps == 256 && delta == -1)
		_hasCurrent = false;
}

// palette_fadeIn (479C30): the colours without their darkest component
void fadeInLower(const byte *bgr0, byte *lower) {
	for (int e = 0; e < 256; e++) {
		const byte *target = bgr0 + 4 * e;
		const byte low = MIN(MIN(target[0], target[1]), target[2]);

		for (int c = 0; c < 3; c++)
			lower[4 * e + c] = target[c] - low;
	}
}

// palette_fadeIn (479C30): one step; level counts from 255 down, bright enough colours grow by one
void fadeInStepOf(const byte *bgr0, const byte *lower, byte *shown, int level) {
	for (int e = 0; e < 256; e++) {
		const byte *target = bgr0 + 4 * e;
		const byte *part = lower + 4 * e;
		byte *now = shown + 4 * e;

		if (MAX(MAX(target[0], target[1]), target[2]) < level)
			continue;

		bool changed = false;
		// the labels of the original: 21, 24 and 26
		int entry = 21;

		if (!part[0] && now[2] - now[1] == part[2] - part[1])
			entry = 26;

		if (entry == 21) {
			if (part[1] || now[2] - now[0] != part[2] - part[0])
				entry = 24;
			else
				entry = 26;
		}

		if (entry == 24) {
			if (!part[2] && now[1] - now[0] == part[1] - part[0]) {
				entry = 26;
			} else if (now[2] < part[2] || now[1] < part[1] || now[0] < part[0]) {
				if (part[2] <= part[1] || part[2] <= part[0]) {
					if (part[1] <= part[0])
						now[0]++;
					else
						now[1]++;
				} else {
					now[2]++;
				}

				changed = true;
			}
		}

		if (entry == 26) {
			if (now[2] < part[2]) {
				changed = true;
				now[2]++;
			}

			if (now[1] < part[1]) {
				changed = true;
				now[1]++;
			}

			if (now[0] < part[0]) {
				now[0]++;
				changed = true;
			}
		}

		if (!changed && now[2] < target[2]) {
			now[2]++;
			now[1]++;
			now[0]++;
		}
	}
}

// palette_fadeIn (479C30): every colour grows by one on a step, the brightest ones first
void Core::fadeInPalette(const byte *bgr0, int mode) {
	byte lower[1024] = {};
	byte shown[1024] = {};

	fadeInLower(bgr0, lower);

	for (int i = 255; i >= 0; i--) {
		fadeInStepOf(bgr0, lower, shown, i);
		setPalette(shown);
		show(_indexed.getBounds());
		_sound.fadeInStep(mode);

		if (!determinismActive())
			g_system->delayMillis(3);
	}

	setCurrentPalette(bgr0);
}

// Scene_setPalette (46B9C0)
void Core::setScenePalette(bool fade, bool render) {
	setScenePalette(_scene, fade, render);
}

void Core::setScenePalette(Scene *scene, bool fade, bool render) {
	if (!scene)
		return;

	const byte *colors = scene->colors();

	if (!colors)
		return;

	if (fade) {
		if (_ctx && render)
			scene->render();

		fadePalette(-1, 256, -1, true);

		if (_ctx && render)
			flush(*_ctx);

		_sound.disc().volumeTick(1);
		fadeInPalette(colors, 1);
	} else {
		if (_ctx && render) {
			scene->render();
			flush(*_ctx);
		}

		setPalette(colors);
	}

	setCurrentPalette(colors);
}

Core *activeCore() {
	return g_ngi && g_ngi->_game ? g_ngi->_game->activeGame() : nullptr;
}

} // End of namespace Barmalei

} // End of namespace NGI
