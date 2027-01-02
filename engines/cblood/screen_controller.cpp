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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "backends/keymapper/action.h"
#include "backends/keymapper/keymap.h"
#include "backends/keymapper/keymapper.h"
#include "cblood/cblood.h"
#include "cblood/debug.h"
#include "cblood/input.h"
#include "cblood/ring_timing.h"
#include "cblood/screen_controller.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/system.h"

namespace CBlood {

ScreenController::ScreenController(CBloodEngine &engine, OSystem &system, Common::EventManager &events,
		GameState &state, Resources &resources, Renderer &renderer, Sound &sound)
	: _engine(engine),
	  _system(system),
	  _events(events),
	  _state(state),
	  _options(ConfMan.hasKey("original_atari_behavior") && ConfMan.getBool("original_atari_behavior")),
	  _renderer(renderer),
	  _panel(*this, state, resources, renderer),
	  _cockpit(*this, state, resources, renderer, _panel, sound),
	  _planet(*this, state, resources, renderer, _panel, sound),
	  _map(*this, state, resources, renderer, _panel, sound),
	  _startup(*this, state, resources, renderer, _panel, sound, _planet),
	  _active(nullptr),
	  _nextScreen(nullptr),
	  _pending(kNoJob),
	  _pendingButton(0) {}

ScreenController::~ScreenController() {
	if (_active)
		_active->close();

	_system.lockMouse(false);
}

void ScreenController::saveLoad() {
	_panel.updateButtons(controlBit(kSaveLoad));

	if (!NativeSave::isSave(_panel.clock.elapsed())) {
		_engine.loadGameDialog();
		return;
	}

	_panel.clock.poll();
	_engine.saveGameDialog();
}

bool ScreenController::shouldQuit() const {
	return _engine.shouldQuit() || !_loadData.empty();
}

uint32 ScreenController::millis() const {
	return _engine.getTotalPlayTime();
}

void ScreenController::delay(uint32 milliseconds) {
	_system.delayMillis(milliseconds);
}

void ScreenController::lockMouse(bool lock) {
	_system.lockMouse(lock);
}

void ScreenController::purgeKeys() {
	_events.purgeKeyboardEvents();
	clearKey();
}

void ScreenController::latchKey(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_FOCUS_LOST:
	case Common::EVENT_MAINMENU:
	case Common::EVENT_KEYUP:
	case Common::EVENT_CUSTOM_ENGINE_ACTION_END:
		clearKey();
		break;
	case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
		_keyAction = event.customType;
		break;
	case Common::EVENT_KEYDOWN:
		if (event.kbdRepeat ||
				(event.kbd.keycode >= Common::KEYCODE_NUMLOCK && event.kbd.keycode <= Common::KEYCODE_MODE))
			break;

		// A key pressed before its screen opens arrives without an action.
		_keyAction = kFlightPause;

		for (const char *id : {"cblood-flight", "cblood-map"}) {
			Common::Keymap *map = _events.getKeymapper()->getKeymap(id);
			if (!map || map->isEnabled())
				continue;

			Common::Keymap::ActionArray actions;
			map->getMappedActions(event, actions);

			for (const auto *action : actions) {
				if (action->event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START) {
					_keyAction = action->event.customType;
					return;
				}
			}
		}

		break;
	default:
		break;
	}
}

void ScreenController::enableKeymap(const char *id, bool enabled) {
	Common::Keymap *keymap = _events.getKeymapper()->getKeymap(id);

	if (keymap)
		keymap->setEnabled(enabled);
}

void ScreenController::startFrames() {
	_frames.start(millis());
}

void ScreenController::resyncFrame() {
	_frames.resync(millis());
}

bool ScreenController::serviceLoading() {
	if (!_loading)
		pumpFrames();

	return !shouldQuit();
}

bool ScreenController::runStartup() {
	_active = &_startup;
	return _startup.runStartup() || !_loadData.empty();
}

void ScreenController::activate(Screen &screen) {
	Screen *previous = _active;
	_active = nullptr;

	if (previous)
		previous->close();

	if (screen.open() || !_loadData.empty())
		_active = &screen;
}

void ScreenController::showPlanet() {
	_gameReady = true;
	activate(_planet);
}

void ScreenController::handleInput() {
	if (_ending) {
		if (!hasPendingDraw() && !shouldQuit())
			_panel.updateButtons(_panel.buttonMask ? kNoButtons : kEndingButtons);

		return;
	}

	if (_nextScreen) {
		Screen *next = _nextScreen;
		_nextScreen = nullptr;
		activate(*next);
	}

	if (_active && !shouldQuit())
		_active->handleInput();
}

void ScreenController::pollInput() {
	Common::Event event;

	while (!shouldQuit() && _events.pollEvent(event)) {
		latchKey(event);
		if (!_options.originalTiming() && _keyAction == kFlightExit &&
				(event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START ||
						(event.type == Common::EVENT_KEYDOWN && !event.kbdRepeat)))
			_skipRequested = true;

		_panel.hand.handleEvent(event);

		if (_active)
			_active->handleEvent(event);
	}
}

void ScreenController::pumpFrames() {
	if (!_frames.active())
		return;

	pollInput();

	if (shouldQuit())
		return;

	const uint32 now = millis();
	const bool native = _options.originalTiming();

	if (!native)
		_frames.limitLag(now);

	while (_frames.due(now)) {
		const uint32 frame = _frames.next();
		if (_active == &_planet)
			_planet.tickFlightInput();

		if (_active)
			_active->update(frame);

		if (shouldQuit() || (!native && _frames.next() != frame))
			return;

		_frames.advance();
		tickFrame();

		if (shouldQuit() || (!native && _frames.due(now)))
			return;
	}

	if (_active)
		_active->update(now);
}

void ScreenController::waitFrame() {
	if (shouldQuit() || _map.ownsFrames())
		return;

	const uint32 next = _frames.next();

	do {
		pumpFrames();
		if (_frames.next() != next || shouldQuit())
			return;

		const uint32 sleep = _frames.sleepTime(millis(), _options.originalTiming());
		if (sleep)
			delay(sleep);
	} while (true);
}

void ScreenController::queueDraw(DrawJob job, int button) {
	while (_pending != kNoJob && !shouldQuit())
		waitFrame();

	if (shouldQuit())
		return;

	_pendingButton = button;
	_pending = job;
}

void ScreenController::showRing(RingEffect effect, bool skippable) {
	const uint32 start = millis();
	const RingTiming *timings = effect != kSelectorRing ? kPlanetRings : kSelectorRings;

	if (effect == kReactivationRing && _options.originalTiming())
		timings = kReactivationRings;

	int step = 0;
	auto waitUntil = [this, start, skippable](uint32 cycles) {
		const uint32 deadline = ringMillis(cycles);

		while (!shouldQuit() && !(skippable && skipRequested()) && millis() - start < deadline) {
			pumpFrames();
			delay(1);
		}
	};
	queueDraw(kBackup);
	waitForDraw();

	for (int radius = 2, increment = 1; radius <= 128 && !shouldQuit(); increment += 2) {
		waitUntil(timings[step].begin);
		Startup::ring(_renderer.screen, _renderer.backup, radius, false);
		waitUntil(timings[step].end);
		Startup::ring(_renderer.screen, _renderer.backup, radius, true);
		pumpFrames();
		++step;
		radius += increment;
	}

	debugC(1, kDebugScreens, "cblood: %s ring completed in %u ms",
			effect == kReactivationRing ? "reactivation" : (effect == kPlanetRing ? "planet" : "selector"),
			millis() - start);
}

void ScreenController::waitForDraw() {
	while (_pending != kNoJob && !shouldQuit())
		waitFrame();
}

void ScreenController::executeDraw() {
	DrawJob job = _pending;
	_pending = kNoJob;

	if (job == kPlanet) {
		_planet.render();
	} else if (job == kMap) {
		_map.render();
	} else if (!_planet.drawWindow(job)) {
		_panel.draw(job, _pendingButton);

		if (job == kOorxx)
			++_panel.revealFrame;
	}
}

void ScreenController::tickFrame() {
	if (_map.ownsFrames())
		return;

	if (_active == &_planet)
		_planet.tickFlightFeedback();

	if (!_planet.paletteFrame())
		_panel.tickClock();

	if (_startup.introActive()) {
		_startup.tickFrame();
	} else {
		drawHandFrame();
		return;
	}

	_renderer.present();
}

void ScreenController::drawHandFrame() {
	if (_panel.hand.active)
		_panel.hand.restore();

	executeDraw();

	if (_active == &_planet && !_frames.due(millis()))
		_planet.tickUpcomScroll();

	if (_panel.hand.active) {
		_panel.hand.update();
		_panel.hand.draw();
	}

	if (_options.originalTiming() || _map.ownsFrames() || !_frames.due(millis())) {
		_renderer.present();
	}
}

} // namespace CBlood
