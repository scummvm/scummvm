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
#include "cblood/screen_controller.h"
#include "cblood/input.h"
#include "backends/keymapper/action.h"
#include "backends/keymapper/keymapper.h"
#include "backends/keymapper/keymap.h"
#include "cblood/ring_timing.h"
#include "common/debug.h"
#include "common/system.h"
#include "cblood/cblood.h"

namespace CBlood {
ScreenController::ScreenController(CBloodEngine &engine, OSystem &system, Common::EventManager &events,
	GameState &state, Resources &resources, Renderer &renderer, Sound &sound)
	: _engine(engine), _system(system), _events(events), _renderer(renderer),
	_panel(*this, state, resources, renderer),
	_cockpit(*this, state, resources, renderer, _panel, sound),
	_planet(*this, state, resources, renderer, _panel, sound),
	_map(*this, state, resources, renderer, _panel, sound),
	_startup(*this, state, resources, renderer, _panel, sound, _planet),
	_active(nullptr), _nextScreen(nullptr), _clockActive(false), _nextFrame(0),
	_pending(kNoJob), _pendingButton(0) {}
ScreenController::~ScreenController() {
	if (_active) _active->close();
	_system.lockMouse(false);
}
void ScreenController::saveLoad() {
	_panel.updateButtons(4);
	if (!NativeSave::isSave(_panel.elapsedClock())) {
		_engine.loadGameDialog();
		return;
	}
	_panel.pollGameClock();
	_engine.saveGameDialog();
}
bool ScreenController::shouldQuit() const { return _engine.shouldQuit() || !_loadData.empty(); }
uint32 ScreenController::millis() const { return _system.getMillis(); }
uint32 ScreenController::playTime() const { return _engine.getTotalPlayTime(); }
void ScreenController::delay(uint32 milliseconds) { _system.delayMillis(milliseconds); }
void ScreenController::lockMouse(bool lock) { _system.lockMouse(lock); }
void ScreenController::purgeKeys() {
	_events.purgeKeyboardEvents();
	clearKey();
}

void ScreenController::latchKey(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_FOCUS_LOST:
	case Common::EVENT_KEYUP:
	case Common::EVENT_CUSTOM_ENGINE_ACTION_END:
		clearKey();
		break;
	case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
		_keyAction = event.customType;
		break;
	case Common::EVENT_KEYDOWN:
		if (event.kbdRepeat) break;
		// A key pressed before its screen opens arrives without an action.
		_keyAction = event.kbd.keycode == Common::KEYCODE_ESCAPE ? kFlightExit : kFlightPause;
		for (const char *id : {"cblood-flight", "cblood-map"}) {
			Common::Keymap *map = _events.getKeymapper()->getKeymap(id);
			if (!map || map->isEnabled()) continue;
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
	if (keymap) keymap->setEnabled(enabled);
}
void ScreenController::startFrames() { _clockActive = true; resyncFrame(); }
void ScreenController::resyncFrame() { _nextFrame = millis() + 20; }
bool ScreenController::serviceLoading() {
	if (!_loading) pumpFrames();
	return !shouldQuit();
}
bool ScreenController::runStartup() {
	_active = &_startup;
	return _startup.runStartup() || !_loadData.empty();
}
void ScreenController::activate(Screen &screen) {
	Screen *previous = _active;
	_active = nullptr;
	if (previous) previous->close();
	if (screen.open() || !_loadData.empty()) _active = &screen;
}
void ScreenController::showPlanet() {
	_gameReady = true;
	activate(_planet);
}
void ScreenController::handleInput() {
	if (_ending) {
		if (!hasPendingDraw() && !shouldQuit())
			_panel.updateButtons(_panel.buttonMask ? 0 : 0x3fc);
		return;
	}
	if (_nextScreen) {
		Screen *next = _nextScreen;
		_nextScreen = nullptr;
		activate(*next);
	}
	if (_active && !shouldQuit()) _active->handleInput();
}
void ScreenController::pollInput() {
	Common::Event event;
	while (!shouldQuit() && _events.pollEvent(event)) {
		latchKey(event);
		_panel.handleEvent(event);
		if (_active) _active->handleEvent(event);
	}
	_startup.pollMusic();
}
void ScreenController::pumpFrames() {
	if (!_clockActive) return;
	pollInput();
	if (shouldQuit()) return;
	const uint32 now = millis();
	const bool native = atariDrawTiming();
	if (!native && int32(now - _nextFrame) > 100)
		_nextFrame = now - 100;
	while (int32(now - _nextFrame) >= 0) {
		const uint32 frame = _nextFrame;
		if (_active == &_planet) _planet.tickFlightInput();
		if (_active) _active->update(frame);
		if (shouldQuit() || (!native && _nextFrame != frame)) return;
		_nextFrame += 20;
		tickFrame();
		if (shouldQuit() || (!native && int32(now - _nextFrame) >= 0)) return;
	}
	if (_active) _active->update(now);
}

void ScreenController::waitFrame() {
	if (shouldQuit() || _map.ownsFrames()) return;
	uint32 next = _nextFrame;
	do {
		pumpFrames();
		if (_nextFrame != next || shouldQuit()) return;
		const int32 remaining = int32(_nextFrame - millis());
		if (atariDrawTiming()) delay(1);
		else if (remaining > 0) delay(MIN<int32>(remaining, 5));
	} while (true);
}

void ScreenController::queueDraw(DrawJob job, int button) {
	while (_pending != kNoJob && !shouldQuit()) waitFrame();
	if (shouldQuit()) return;
	_pendingButton = button;
	_pending = job;
}

void ScreenController::showRing(bool planetEntry, bool reactivation) {
	const uint32 start = millis();
	const RingTiming *timings = planetEntry || reactivation ? kPlanetRings : kSelectorRings;
	if (reactivation && atariDrawTiming()) timings = kReactivationRings;
	int step = 0;
	auto waitUntil = [this, start](uint32 cycles) {
		const uint32 deadline = ringMillis(cycles);
		while (!shouldQuit() && millis() - start < deadline) {
			pumpFrames();
			delay(1);
		}
	};
	queueDraw(kBackup);
	while (_pending != kNoJob && !shouldQuit()) waitFrame();
	for (int radius = 2, increment = 1; radius <= 128 && !shouldQuit(); increment += 2) {
		waitUntil(timings[step].begin);
		Startup::ring(_renderer.screen, _renderer.backup, radius, false);
		waitUntil(timings[step].end);
		Startup::ring(_renderer.screen, _renderer.backup, radius, true);
		pumpFrames();
		++step;
		radius += increment;
	}
	debug(1, "cblood: %s ring completed in %u ms", reactivation ? "reactivation" : (planetEntry ? "planet" : "selector"), millis() - start);
}

void ScreenController::waitForDraw() {
	while (_pending != kNoJob && !shouldQuit()) waitFrame();
}
void ScreenController::executeDraw() {
	DrawJob job = _pending;
	_pending = kNoJob;
	if (job == kPlanet) {
		_planet.render();
	} else if (job == kMap) {
		_map.render();
	} else if (job == kFlightBackup) {
		_planet.backupFlightBackground();
	} else if (job == kFlightRestore) {
		_planet.restoreFlightBackground();
	} else if (job == kUpcomEntryRestore) {
		_planet.restoreUpcomEntry();
	} else if (job == kUpcomGlyphStart || job == kUpcomGlyphEnd) {
		_planet.drawUpcomGlyph(job == kUpcomGlyphStart);
	} else if (job == kUpcomReplyRow || job == kUpcomInitialReplyRow) {
		_planet.drawUpcomReplyRow(job == kUpcomInitialReplyRow);
	} else if (job == kUpcomSentenceRow || job == kUpcomSentenceCursor) {
		_planet.drawUpcomSentence(job == kUpcomSentenceCursor);
	} else if (job == kUpcomReplyRestore) {
		_planet.restoreUpcomReply();
	} else if (job == kUpcomScroll) {
		_planet.drawUpcomScroll();
	} else if (job == kUpcomMarker) {
		_planet.drawUpcomMarker();
	} else if (job == kUpcomOption) {
		_planet.drawUpcomOption();
	} else if (job == kUpcomChamberClear || job == kUpcomChamberBand) {
		_planet.drawUpcomChamber(job == kUpcomChamberBand);
	} else if (job == kUpcomMouth || job == kUpcomInitialMouth) {
		_planet.drawUpcomMouth(job == kUpcomInitialMouth);
	} else if (job == kUpcomDictionary) {
		_planet.drawUpcomDictionary();
	} else {
		_panel.draw(job, _pendingButton);
		if (job == kOorxx) ++_panel.revealFrame;
	}
}
void ScreenController::tickFrame() {
	if (_map.ownsFrames()) return;
	if (_active == &_planet) _planet.tickFlightFeedback();
	if (!_planet.paletteFrame()) _panel.tickClock();
	if (_startup.introActive()) {
		_startup.tickFrame();
	} else {
		drawHandFrame();
		return;
	}
	_renderer.present();
}
void ScreenController::drawHandFrame() {
	if (_panel.handActive) _panel.restoreHand();
	executeDraw();
	if (_active == &_planet && int32(millis() - _nextFrame) < 0)
		_planet.tickUpcomScroll();
	if (_panel.handActive) {
		_panel.updateHand();
		_panel.drawHand();
	}
	if (atariDrawTiming() || _map.ownsFrames() || int32(millis() - _nextFrame) < 0) {
		_renderer.present();
	}
}

} // namespace CBlood
