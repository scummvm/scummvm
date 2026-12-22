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

#include "cblood/debug.h"
#include "cblood/screen_controller.h"
#include "cblood/upcom_data.h"
#include "common/debug.h"
#include "common/system.h"

namespace CBlood {

static const int kPromptDelayFrames = 1194;
static const int kTitleHoldFrames = 1500;
static const int kCreatureHoldFrames = 338;

StartupScreen::StartupScreen(ScreenController &host, GameState &state, Resources &resources, Renderer &renderer,
		CockpitPanel &panel, Sound &sound, PlanetScreen &planet)
	: Screen(host, state, resources, renderer, panel, sound),
	  _planet(planet),
	  _introActive(false),
	  _keyPressed(false) {}

bool StartupScreen::loadFile(const char *name, Common::Array<byte> &data) {
	return _resources.loadFile(name, data, _host);
}

void StartupScreen::handleEvent(const Common::Event &event) {
	if (event.type == Common::EVENT_LBUTTONDOWN)
		_keyPressed = true;
}

bool StartupScreen::runStartup() {
	Common::Array<byte> images;

	if (!loadFile("BLOOD_I", images) || images.size() < Atari::kBloodISize || !_sound.setupTitleMusic())
		return false;

	memcpy(_renderer.creature, &images[Atari::kCreatureImage], Planar::kScreenBytes);
	memcpy(_renderer.screen, &images[Atari::kTitleImage], Planar::kScreenBytes);

	for (int i = 0; i < 16; ++i) {
		_renderer.palettes[Planar::kTitle][i] = READ_BE_UINT16(&images[Atari::kTitlePalette + i * 2]);
		_renderer.palettes[Planar::kCreature][i] = READ_BE_UINT16(&images[Atari::kCreaturePalette + i * 2]);
		_renderer.palettes[Planar::kCockpit][i] = _resources.readU16(Atari::kCockpitPalette + i * 2);
	}

	_renderer.palettes[Planar::kTitle][1] = 0;
	_resources.readResource(Atari::kLanguageFlags, _resources.flags, sizeof(_resources.flags));
	_renderer.setPalette(_renderer.palettes[Planar::kTitle]);
	_renderer.present();
	_renderer.palettes[Planar::kTitle][1] = READ_BE_UINT16(&images[Atari::kTitlePalette + sizeof(uint16)]);
	_host.startFrames();

	if (!_sound.loadSpeech())
		return false;

	_host.purgeKeys();
	debugC(1, kDebugScreens, "cblood: intro key gate ready");

	if (!runTitleLoop())
		return false;

	debugC(1, kDebugScreens, "cblood: intro key accepted");
	_keyPressed = false;
	fadeIntro(Planar::kCreature);
	debugC(1, kDebugScreens, "cblood: creature hold started");

	for (int tick = 0; tick < kCreatureHoldFrames && !_host.shouldQuit(); ++tick)
		_host.waitFrame();

	if (!loadFile("BLOOD_M", _resources.bloodM) || _resources.bloodM.size() < Atari::kBloodMSize ||
			!loadFile("BLOOD.DIK", _state.dialogue) || _state.dialogue.size() < Dialogue::kRaceTable)
		return false;

	Common::Array<byte> arche;

	if (!loadFile("ARCHE", arche) || arche.size() < Planar::kScreenBytes)
		return false;

	uint16 oldColors[16];
	memcpy(oldColors, _renderer.currentPalette, sizeof(oldColors));
	fadeIntroColors(oldColors, 0, 1);

	memcpy(_renderer.screen, &arche[0], Planar::kScreenBytes);
	memcpy(_renderer.cockpit, _renderer.screen, Planar::kScreenBytes);
	_renderer.shownImage = Planar::kTitle;
	_renderer.present();
	fadeIntroColors(_renderer.palettes[Planar::kCockpit], 7, -1);
	_renderer.setPalette(_renderer.palettes[Planar::kCockpit]);
	debugC(1, kDebugScreens, "cblood: Arche fade complete");

	_introActive = true;
	_panel.buttonMask = _resources.readU16(Atari::kActiveButtons);

	for (int index = 0; index < kShipControlCount; ++index) {
		const uint32 descriptor = Atari::ButtonCover::address(index);
		if (_resources.readU16(descriptor + Atari::ButtonCover::kWidth) != 1 ||
				_resources.readU16(descriptor + Atari::ButtonCover::kHeight) != 19 ||
				_resources.readU16(descriptor + Atari::ButtonCover::kDestination) +
				19 * Planar::kPitch + Planar::kMaskedPitch > Planar::kScreenBytes)
			return false;
	}

	// The first cover waits 33 VBLs; subsequent publications wait one.
	_coverWait = 32;
	_panel.updateButtons(kNoButtons);

	if (_host.shouldQuit())
		return false;

	debugC(1, kDebugScreens, "cblood: initial cover publications complete");
	_sound.stopTitleMusic();
	_introActive = false;
	_panel.hand.active = true;
	_renderer.shownImage = Planar::kTitle;
	_renderer.setPalette(_renderer.palettes[Planar::kCockpit]);
	_host.lockMouse(true);
	_panel.updateButtons(kNoButtons);

	if (!chooseLanguage())
		return false;

	if (!initPlanets())
		return false;

	_panel.clock.poll();
	_panel.updateButtons(kNavigationButtons);
	_host.showPlanet();

	return !_host.shouldQuit();
}

bool StartupScreen::runTitleLoop() {
	int promptTicks = kPromptDelayFrames;
	int imageTicks = kTitleHoldFrames;
	bool promptShown = false;

	while (!_host.shouldQuit()) {
		_host.pollInput();
		if (_keyPressed)
			return true;

		if (--imageTicks < 0) {
			fadeIntro(_renderer.shownImage == Planar::kCreature ? Planar::kTitle : Planar::kCreature);
			imageTicks = kTitleHoldFrames;
		}

		_host.waitFrame();

		if (!promptShown && --promptTicks <= 0) {
			if (_renderer.shownImage == Planar::kTitle)
				_renderer.setPalette(_renderer.palettes[Planar::kTitle]);

			promptShown = true;
			debugC(1, kDebugScreens, "cblood: title prompt restored");
		}
	}

	return false;
}

void StartupScreen::fadeIntroColors(const uint16 *colors, int level, int step) {
	const uint32 start = _host.millis();
	int lastLevel = -1;

	while (!_host.shouldQuit()) {
		uint32 elapsed = _host.millis() - start;
		if (elapsed >= 320)
			break;

		int current = level + (int)(elapsed / 40) * step;
		uint16 faded[16];

		for (int i = 0; i < 16; ++i)
			faded[i] = Startup::fadeColor(colors[i], current);

		_renderer.setPalette(faded);
		_renderer.present();
		lastLevel = current;
		const uint32 nextStep = (elapsed / 40 + 1) * 40;

		while (!_host.shouldQuit() && _host.millis() - start < nextStep) {
			_host.pollInput();
			_host.delay(1);
		}
	}

	int finalLevel = level + 7 * step;

	if (!_host.shouldQuit() && lastLevel != finalLevel) {
		uint16 faded[16];
		for (int i = 0; i < 16; ++i)
			faded[i] = Startup::fadeColor(colors[i], finalLevel);

		_renderer.setPalette(faded);
		_renderer.present();
	}

	debugC(1, kDebugScreens, "cblood: intro fade %s completed in %u ms",
			step > 0 ? "out" : "in", _host.millis() - start);
	_host.resyncFrame();
}

void StartupScreen::fadeIntro(Planar::Palette image) {
	uint16 oldColors[16];
	memcpy(oldColors, _renderer.currentPalette, sizeof(oldColors));
	fadeIntroColors(oldColors, 0, 1);
	_renderer.shownImage = image;
	_renderer.present();
	fadeIntroColors(_renderer.palettes[image], 7, -1);
	_renderer.setPalette(_renderer.palettes[image]);
}

bool StartupScreen::chooseLanguage() {
	_host.showRing(kSelectorRing);
	_host.queueDraw(kFlags);
	debugC(1, kDebugScreens, "cblood: language flags queued");
	_panel.hand.maxY = kCockpitLimit;

	while (!_host.shouldQuit()) {
		_host.pollInput();
		if (_panel.hand.pressed & kHandLeft) {
			_state.language = Startup::hitLanguage(_panel.hand.x, _panel.hand.y);
			if (_state.language != Startup::kNoLanguage) {
				Startup::selectLanguage(&_state.dialogue[0], _state.language);
				WRITE_BE_UINT16(_resources.flags, READ_BE_UINT16(_resources.flags) - 1);
				_host.queueDraw(kRestore);
				debugC(1, kDebugScreens, "cblood: language %d selected, restore queued", (int)_state.language);

				return true;
			}

			_panel.hand.pressed = 0;
		}

		_host.waitFrame();
	}

	return false;
}

bool StartupScreen::initPlanets() {
	_planet.initData();
	_panel.initData();

	bool revealed = false;

	do {
		_state.gameStartMillis = _host.millis();
		_panel.clock.reset();

		// IKBD clock-reset command: 1,310,952 cycles at 8,021,247 Hz.
		const uint32 clockResetStart = _host.millis();

		while (!_host.shouldQuit() && _host.millis() - clockResetStart < 164) {
			_host.pumpFrames();
			_host.delay(1);
		}

		if (_host.shouldQuit())
			return false;

		debugC(1, kDebugScreens, "cblood: startup clock reset completed in %u ms", _host.millis() - clockResetStart);

		if (!revealed) {
			_panel.revealFrame = 0;
			int sampled;

			do {
				sampled = _panel.revealFrame;
				_host.queueDraw(kOorxx);
			} while (sampled <= CockpitPanel::kOorxxFullyVisible && !_host.shouldQuit());

			if (_host.shouldQuit())
				return false;

			revealed = true;
		}
	} while (!_state.initCoordinates());
	debugC(1, kDebugScreens, "cblood: initial reveal publication complete, counter=%u", _panel.revealFrame);
	_state.currentPlanet = _state.aliens().location(_state.alienOffset).packed;
	_planet.setPlanet(_state.currentPlanet);
	_state.alienRewrite = _state.alienOffset;
	const Dialogue::Flags flags = _state.scriptFlags();
	if (!flags.readAlien(_state.alienOffset, _state.alienState))
		return false;

	_host.waitForDraw();
	_panel.setCoordinates(CockpitPanel::kLocation, _state.currentPlanet);
	_panel.setCoordinates(CockpitPanel::kMapTarget, _state.currentPlanet);
	_host.queueDraw(kDigits);
	debugC(1, kDebugScreens, "cblood: planet coordinates %u,%u, alien %u",
			(byte)_state.currentPlanet, _state.currentPlanet >> 8, Alien::index(_state.alienOffset) + 1);
	return !_host.shouldQuit();
}

void StartupScreen::tickFrame() {
	if (_coverWait > 0) {
		--_coverWait;
		return;
	}

	_host.executeDraw();
}

} // namespace CBlood
