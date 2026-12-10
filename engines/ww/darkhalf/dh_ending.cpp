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
#include "graphics/cursorman.h"

#include "ww/darkhalf/dh_game.h"
#include "ww/graphics.h"
#include "ww/gxlarchive.h"
#include "ww/ww.h"

namespace WW {
namespace DarkHalf {

// The ending, in the study (room 3): George comes to make Thad write the next Alexis Machine novel with him.
// Each piece of advice which helps George makes him stronger and Thad weaker (endingNextStage): at the fifth stage,
// George no longer needs Thad. Each piece of advice which stalls him leads to endingStall: unless Thad has swapped
// George's razor with the very dull one (r3_putRazorOnTable, bit 0x2000 of _gameFlags4), George kills him.
// At the fourth one, the final cutscene is played (endingFinalCutscene). Asking for another pencil gives Thad 15 seconds
// to act in the study, alone. Bit 0x1000 of _gameFlags4: a razor is on the table (cleared by r3_pickUpRazor).

// The stages of the conversation, after the title: the choices, the one which stalls George, and his answer to it.
// The first choice (29) is always "First, get another pencil".
struct EndingStage {
	int16 choices[3];
	int16 stallChoice;
	int16 stallAnswer;
};

static const EndingStage kEndingStages[7] = {
	{ { 29, 30, 31 }, 30, 32 },
	{ { 29, 34, 35 }, 35, 37 },
	{ { 29, 39, 40 }, 40, 42 },
	{ { 29, 43, 44 }, 43, 45 },
	{ { 29, 47, 48 }, 48, 49 },
	{ { 29, 50, 51 }, 51, 52 },
	{ { 29, 53, 54 }, 54, 55 }
};

// Thad sits at the table of the study (tsit0.pcx to tsit5.pcx), and George walks in
void GameDarkHalf::r3_startEnding() {
	static const char *const kSitPictures[6] = { "tsit0.pcx", "tsit1.pcx", "tsit2.pcx", "tsit3.pcx", "tsit4.pcx", "tsit5.pcx" };

	walkTo(155, 105);
	playAnimation("kra03", kSitPictures, 6, 140, 68, 150);
	_gameFlags0 |= 0x2000;
	r3_georgeWalksIn();
	_vm->waitMillis(2000);
	// The room area is saved in the work virtual, to be displayed again when George goes to get another pencil
	_vm->_screen->saveScreenshot();
	_workSurface->copyRectToSurface(*_vm->_screen->_screenCopy, 0, 0, Common::Rect(0, 0, 320, 132));
	_gameFlags4 |= 0x4000;
	_gameFlags4 |= 0x1000;
	endingWriteWithGeorge();
}

// George walks in the study (gwalkr0.pcx to gwalkr13.pcx), with his razor while bit 0x1000 of _gameFlags4 is set
void GameDarkHalf::r3_georgeWalksIn() {
	GxlArchive *kra03Gxl = new GxlArchive("kra03");
	WWSurface *frameSurface = new WWSurface(117, 49);
	_gameFlags4 |= 0x800;
	for (int i = 0; i < 14; ++i) {
		_vm->drawImageToSurface(kra03Gxl, Common::String::format("gwalkr%d.pcx", i).c_str(), frameSurface, 0, 0);
		if ((_gameFlags4 & 0x1000) && i < 8)
			_vm->drawImageToSurface(kra03Gxl, "razor.pcx", frameSurface, 91, 16);
		_vm->_screen->drawSurface(frameSurface, 57, 78);
		_vm->waitMillis(150);
	}
	delete frameSurface;
	delete kra03Gxl;
	moveObjectToRoom(kObjR03Razor, 3);
}

// George goes to get another pencil (gwalkl0.pcx to gwalkl11.pcx)
void GameDarkHalf::r3_georgeWalksOut() {
	GxlArchive *kra03Gxl = new GxlArchive("kra03");
	WWSurface *frameSurface = new WWSurface(120, 49);
	_gameFlags4 &= ~0x800;
	// Original bug: the loop displays 14 frames, but there are only 12 names. The last 2 names are read
	// in the stack, so the last valid frame stays on the screen.
	for (int i = 0; i < 14; ++i) {
		if (i < 12)
			_vm->drawImageToSurface(kra03Gxl, Common::String::format("gwalkl%d.pcx", i).c_str(), frameSurface, 0, 0);
		if ((_gameFlags4 & 0x1000) && i > 3)
			_vm->drawImageToSurface(kra03Gxl, "razor.pcx", frameSurface, 92, 15);
		_vm->_screen->drawSurface(frameSurface, 56, 79);
		_vm->waitMillis(150);
	}
	delete frameSurface;
	delete kra03Gxl;
}

// The conversation with George (kea02.gxl, misc2.txt): George on the left, Thad on the right
void GameDarkHalf::endingWriteWithGeorge() {
	static const int16 kTitleChoices[3] = { 24, 25, 26 };
	int stallCount = 0;

	_vm->paletteFadeOut(0, 256, 4);
	_vm->_screen->clear(0);
	_kea02Gxl = new GxlArchive("kea02");
	_vm->drawImageToScreen(_kea02Gxl, "thada1.pcx", 184, 0);
	_vm->drawImageToScreen(_kea02Gxl, "grga1.pcx", 0, 0);
	_vm->paletteFadeIn(0, 256, 4);
	endingNextStage();
	beginDialog("misc2.txt");
	displayDialog(56, false, 0, false, nullptr, 0);
	endingAnimateGeorge(25);
	displayDialog(57, false, 0, false, nullptr, 0);
	endingAnimateGeorge(25);

	// The title of the novel
	displayDialog(24, false, 1, false, kTitleChoices, 0);
	int choice = selectDialogChoice(kTitleChoices);
	displayDialog(choice, false, 0, true, nullptr, 1);
	endingAnimateThad(9);
	if (choice != 26) {
		displayDialog(27, true, 0, false, nullptr, 0);
		endingAnimateGeorge(25);
		endingStall(++stallCount);
	} else {
		displayDialog(23, true, 0, false, nullptr, 0);
		endingAnimateGeorge(13);
		endingGeorgeWrites();
	}
	if (_vm->shouldQuit())
		return;
	endingDrawFaces();
	displayDialog(28, false, 0, false, nullptr, 0);
	endingAnimateGeorge(13);

	for (int i = 0; i < 7 && !_vm->shouldQuit(); ++i) {
		const EndingStage &stage = kEndingStages[i];
		for (;;) {
			displayDialog(29, false, 1, false, stage.choices, 0);
			choice = selectDialogChoice(stage.choices);
			displayDialog(choice, false, 0, true, nullptr, 1);
			endingAnimateThad(25);
			if (choice != 29 || _vm->shouldQuit())
				break;
			endingNewPencil();
			if (_vm->shouldQuit())
				return;
		}

		if (choice == stage.stallChoice) {
			displayDialog(stage.stallAnswer, true, 0, false, nullptr, 0);
			endingAnimateGeorge(25);
			endingStall(++stallCount);
			if (_vm->shouldQuit())
				return;
			endingDrawFaces();
			displayDialog(38, false, 0, false, nullptr, 0);
			endingAnimateGeorge(9);
		} else {
			displayDialog(23, true, 0, false, nullptr, 0);
			endingAnimateGeorge(9);
			endingGeorgeWrites();
			endingNextStage();
			if (_vm->shouldQuit())
				return;
			endingDrawFaces();
			displayDialog(58, false, 0, false, nullptr, 0);
			endingAnimateGeorge(17);
		}
	}

	delete _kea02Gxl;
	_kea02Gxl = nullptr;
	if (!_vm->shouldQuit())
		endingFinalCutscene();
}

// George talks: grg<stage>1.pcx to grg<stage>4.pcx at (0, 0)
void GameDarkHalf::endingAnimateGeorge(int count) {
	// Possible improvement compared to the original: the original displays the count frames without delay,
	// then waits for count * 200 ms. Here, a frame is displayed every 200 ms.
	for (int i = 0; i < count; ++i) {
		_vm->drawImageToScreen(_kea02Gxl, _endingGeorgeFrames[i % 4].c_str(), 0, 0);
		_vm->waitMillis(200);
	}
}

// Thad talks: thad<stage>1.pcx to thad<stage>4.pcx at (184, 0)
void GameDarkHalf::endingAnimateThad(int count) {
	// Possible improvement compared to the original: see endingAnimateGeorge
	for (int i = 0; i < count; ++i) {
		_vm->drawImageToScreen(_kea02Gxl, _endingThadFrames[i % 4].c_str(), 184, 0);
		_vm->waitMillis(200);
	}
}

// The first frames of George and Thad
void GameDarkHalf::endingDrawFaces() {
	_vm->drawImageToScreen(_kea02Gxl, _endingGeorgeFrames[0].c_str(), 0, 0);
	_vm->drawImageToScreen(_kea02Gxl, _endingThadFrames[0].c_str(), 184, 0);
}

// George writes (write1.pcx to write8.pcx)
void GameDarkHalf::endingGeorgeWrites() {
	for (int i = 0; i < 4; ++i) {
		_vm->drawImageToScreen(_kea02Gxl, "write1.pcx", 0, 0);
		for (int j = 2; j <= 8; ++j) {
			_vm->drawImageToScreen(_kea02Gxl, Common::String::format("write%d.pcx", j).c_str(), 32, 5);
			// Possible improvement compared to the original: the original has no delay, the speed depended on the CPU
			_vm->waitMillis(80);	// CHECKME: delay
		}
	}
	_vm->waitMillis(2000);
}

// George gets stronger and Thad weaker: the next series of frames (a to e) is used, and Thad deteriorates.
// At the fifth stage, George has his novel and Thad dies.
void GameDarkHalf::endingNextStage() {
	static const int kDeteriorationFrameCounts[4] = { 5, 6, 3, 11 };
	static const int kDeteriorationTextIds[4] = { 33, 36, 41, 46 };

	++_endingStage;
	for (int i = 1; i < 5; ++i) {
		_endingThadFrames[i - 1] = Common::String::format("thad%c%d.pcx", 'a' + _endingStage - 1, i);
		_endingGeorgeFrames[i - 1] = Common::String::format("grg%c%d.pcx", 'a' + _endingStage - 1, i);
	}

	if (_endingStage < 2 || _endingStage > 5)
		return;

	const int index = _endingStage - 2;
	for (int i = 1; i <= kDeteriorationFrameCounts[index]; ++i) {
		_vm->drawImageToScreen(_kea02Gxl, Common::String::format("det%c%02d.pcx", 'a' + index, i).c_str(), 184, 0);
		// Possible improvement compared to the original: the original has no delay, the speed depended on the CPU
		_vm->waitMillis(80);	// CHECKME: delay
	}

	if (_endingStage < 5) {
		displayDialog(kDeteriorationTextIds[index], false, 0, false, nullptr, 0);
		endingAnimateGeorge(25);
		_vm->waitMillis(2000);
		return;
	}

	// "Well, Hoss ... You did good! So good in fact, I don't think I'll need you anymore!"
	_vm->waitMillis(2000);
	displayDialog(kDeteriorationTextIds[index], false, 0, false, nullptr, 0);
	endingAnimateGeorge(25);
	_vm->waitMillis(4000);
	delete _kea02Gxl;
	_kea02Gxl = nullptr;

	GxlArchive *kea00Gxl = new GxlArchive("kea00");
	_vm->_screen->clear(0);
	_vm->drawImageToScreen(kea00Gxl, "gameover.pcx", 57, 83, true);
	delete kea00Gxl;
	endDialog();
	_vm->waitMillis(6000);
	_vm->paletteFadeOut(0, 256, 2);
	_vm->_screen->clear(0);
	_vm->paletteFadeIn(0, 256, 32);
	_vm->quitGame();
	// The quit event is processed at once, so that shouldQuit() is true when returning to the caller
	_vm->updateEvents();
}

// Thad stalls George (kea03.gxl): backg1.pcx and a face, then backg2.pcx. Unless the razors were swapped,
// George kills Thad. At the fourth time, the final cutscene is played.
void GameDarkHalf::endingStall(int stallCount) {
	static const char *const kFacePictures[4] = { "face1.pcx", "face2.pcx", "face3.pcx", "face4.pcx" };

	GxlArchive *kea03Gxl = new GxlArchive("kea03");
	WWSurface *backgroundSurface = kea03Gxl->loadSurface("backg2.pcx");
	_vm->_screen->clear(0);
	_vm->paletteFadeOut(0, 256, 32);
	_vm->drawImageToScreen(kea03Gxl, "backg1.pcx", 0, 15);
	// Original bug: face1.pcx is never displayed, and the fourth time, the name is read past the end of the array
	if (stallCount < 4)
		_vm->drawImageToScreen(kea03Gxl, kFacePictures[stallCount], 153, 49);
	_vm->paletteFadeIn(0, 256, 32);
	_vm->waitMillis(1000);
	_vm->_screen->drawSurface(backgroundSurface, 0, 15);
	_vm->waitMillis(100);
	delete backgroundSurface;
	delete kea03Gxl;

	if (!(_gameFlags4 & 0x2000)) {
		gameOverThadKilled();
		return;
	}
	if (stallCount == 4) {
		endingFinalCutscene();
		return;
	}

	_vm->waitMillis(2000);
	_vm->paletteFadeOut(0, 256, 32);
	_vm->_screen->clear(0);
	_vm->paletteFadeIn(0, 256, 32);
}

// "First, get another pencil": George leaves for 15 seconds, during which Thad can act in the study.
// Once the razors are swapped, George refuses. If there's no razor on the table when he comes back, he kills Thad.
void GameDarkHalf::endingNewPencil() {
	if (_gameFlags4 & 0x2000) {
		displayDialog(59, false, 0, false, nullptr, 0);
		endingAnimateGeorge(21);
		return;
	}

	_vm->paletteFadeOut(0, 256, 64);
	_vm->_screen->clear(0);
	_vm->_screen->drawSurface(_workSurface, 0, 0);
	_vm->paletteFadeIn(0, 256, 64);
	displayKeybdn();
	r3_georgeWalksOut();
	endDialog();
	CursorMan.showMouse(true);

	const uint32 startTime = g_system->getMillis();
	while (g_system->getMillis() - startTime < 15000 && !_vm->shouldQuit())
		gameLoop();
	if (_vm->shouldQuit())
		return;

	CursorMan.showMouse(false);
	r3_georgeWalksIn();
	beginDialog("misc2.txt");
	_vm->waitMillis(2000);
	_vm->paletteFadeOut(0, 256, 64);
	_vm->_screen->clear(0);
	_vm->paletteFadeIn(0, 256, 64);
	endingDrawFaces();
	if (!(_gameFlags4 & 0x1000)) {
		// "I knew you'd take my razor, hoss..."
		displayDialog(60, false, 0, false, nullptr, 0);
		endingAnimateGeorge(29);
		gameOverThadKilled();
		return;
	}

	displayDialog(28, false, 0, false, nullptr, 0);
	endingAnimateGeorge(13);
	_vm->waitMillis(2000);
}

// Game over: George kills Thad (deadthad.pcx, arrest.txt 17)
void GameDarkHalf::gameOverThadKilled() {
	CursorMan.showMouse(false);
	_vm->_screen->clear(0);
	_vm->paletteFadeOut(0, 256, 32);
	_vm->_screen->clear(0);
	_vm->stopMusic();
	_vm->changeMusic("meanwhil.xmi");
	GxlArchive *kea00Gxl = new GxlArchive("kea00");
	_vm->drawImageToScreen(kea00Gxl, "deadthad.pcx", 0, 0);
	_vm->paletteFadeIn(0, 256, 4);
	beginDialog("arrest.txt");
	displayDialog(0, false, 0, false, nullptr, 0);
	displayDialog(17, true, 0, false, nullptr, 0);
	_vm->waitMillis(8000);
	_vm->drawImageToScreen(kea00Gxl, "gameover.pcx", 57, 83, true);
	delete kea00Gxl;
	endDialog();
	_vm->waitMillis(6000);
	_vm->paletteFadeOut(0, 256, 2);
	_vm->_screen->clear(0);
	_vm->paletteFadeIn(0, 256, 32);
	_vm->quitGame();
	// The quit event is processed at once, so that shouldQuit() is true when returning to the caller
	_vm->updateEvents();
}

// The final cutscene (kea01.gxl), after the fourth stall: end02.pcx to end48.pcx over endbkg.pcx, the room area shaking
// during the first three series, then endl&t.pcx and "The End". The game ends when the music is over.
void GameDarkHalf::endingFinalCutscene() {
	// The frames of the four series, their position in the virtual, and whether the display shakes
	struct EndingSeries {
		int first;
		int count;
		int x, y;
		bool shake;
	};
	// Improvement compared to the original: the first series has 11 names (end02.pcx to end12.pcx),
	// but the original only displays the first 10. end12.pcx is displayed here, as it fits between end11.pcx and end13.pcx.
	static const EndingSeries kSeries[4] = {
		{  2, 11,  89, 20, true },
		{ 13,  8,  89, 29, true },
		{ 21, 20,  89, 29, true },
		{ 41,  8, 125, 48, false }
	};

	_vm->paletteFadeOut(0, 256, 2);
	_vm->_screen->clear(0);
	_vm->stopMusic();
	_vm->changeMusic("maintitl.xmi");
	_vm->paletteFadeIn(0, 256, 64);

	GxlArchive *kea01Gxl = new GxlArchive("kea01");
	WWSurface *frameSurface = new WWSurface(320, 117);
	_vm->drawImageToSurface(kea01Gxl, "endbkg.pcx", frameSurface, 0, 0);
	int shakeCounter = 0;
	for (int i = 0; i < 4; ++i) {
		const EndingSeries &series = kSeries[i];
		for (int j = 0; j < series.count; ++j) {
			_vm->drawImageToSurface(kea01Gxl, Common::String::format("end%02d.pcx", series.first + j).c_str(), frameSurface, series.x, series.y);
			if (series.shake) {
				// The virtual is displayed one pixel to the left, at its place or one pixel to the right, and one pixel higher every other frame
				const int x = shakeCounter % 3 - 1;
				const int y = 15 - shakeCounter % 2;
				const Graphics::Surface part = frameSurface->getSubArea(Common::Rect(MAX(0, -x), 0, 320 - MAX(0, x), 117));
				_vm->_screen->drawSurface(&part, MAX(0, x), y);
			} else {
				_vm->_screen->drawSurface(frameSurface, 0, 15);
			}
			++shakeCounter;
			// Possible improvement compared to the original: the original has no delay, the speed depended on the CPU
			_vm->waitMillis(80);	// CHECKME: delay
		}
	}
	delete frameSurface;
	_vm->waitMillis(3000);

	_vm->paletteFadeOut(0, 256, 32);
	_vm->drawImageToScreen(kea01Gxl, "endl&t.pcx", 0, 15);
	_vm->paletteFadeIn(0, 256, 2);
	WWSurface *theEndSurface = kea01Gxl->loadSurface("theend.pcx");
	delete kea01Gxl;
	_vm->waitMillis(2000);
	_vm->drawRandomEffect(theEndSurface, 80, 90, 1, 1);
	_vm->waitMillis(8000);
	_vm->paletteFadeOut(0, 256, 2);
	delete theEndSurface;
	_vm->_screen->clear(0);
	_vm->paletteFadeIn(0, 256, 64);

	while (!_vm->_midi->checkMidiDone() && !_vm->shouldQuit())
		_vm->waitMillis(10);
	_vm->quitGame();
}

} // End of namespace DarkHalf
} // End of namespace WW
