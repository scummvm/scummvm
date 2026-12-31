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
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 *
 */

#ifndef GOB_PREGOB_ONCEUPON_ONCEUPON_H
#define GOB_PREGOB_ONCEUPON_ONCEUPON_H

#include "common/list.h"
#include "common/ptr.h"
#include "common/str.h"

#include "gob/detection/detection.h"
#include "gob/pregob/pregob.h"
#include "gob/sound/sounddesc.h"

#include "gob/pregob/onceupon/input.h"
#include "gob/pregob/onceupon/palette.h"
#include "gob/pregob/onceupon/reading.h"
#include "gob/pregob/onceupon/runtime_clock.h"
#include "gob/pregob/onceupon/scene.h"
#include "gob/pregob/onceupon/housechoice.h"

namespace Gob {

class ANIFile;
class Font;
class GCTFile;
class SEQFile;
class Surface;

namespace OnceUpon {

class Ending;
class StoryText;
class Title;

class OnceUpon : public PreGob {
public:
	static const uint kLanguageCount = 5;

	explicit OnceUpon(GobEngine *vm);
	~OnceUpon() override;
	void run() override;
	void handleMouseDown(int16 x, int16 y, MouseButtons buttons) override;
	void handleFocusLost() override;
	bool handleKeyEvent(const Common::Event &event) override;
	void pauseChanged(bool paused, uint32 duration) override;

protected:
	struct MenuButton {
		bool needDraw;

		int16 left;
		int16 top;
		int16 right;
		int16 bottom;

		int16 srcLeft;
		int16 srcTop;
		int16 srcRight;
		int16 srcBottom;

		int16 dstX;
		int16 dstY;

		uint id;
	};

	/** Parameters for the stork section. */
	struct StorkParam {
		const char *backdrop; ///< Backdrop image file.

		uint  houseCount;         ///< Number of houses.
		const MenuButton *houses; ///< House button definitions.

		const Stork::BundleDrop *drops; ///< The bundle drop parameters.
	};

	virtual const StorkParam &getStorkParameters() const = 0;

private:
	void init();
	void deinit();

	bool doCopyProtection();
	void doStartMenu();
	const MenuButton &animalNamesButton() const;

	void runStory();

	friend class StoryText;
	friend class Ending;
	friend class Title;

	enum MenuAction {
		kMenuActionNone = 0,
		kMenuActionAnimals,
		kMenuActionPlay,
		kMenuActionRestart,
		kMenuActionMainMenu,
		kMenuActionQuit
	};

	enum Sound {
		kSoundClick = 0,
		kSoundCourier,
		kSoundJump,
		kSoundReward,
		kSoundCount
	};

	struct ScreenBackup {
		Common::ScopedPtr<Surface> screen;
		Palette::State palette; ///< Target and visible color roles.

		bool cursorVisible;

		ScreenBackup();
		~ScreenBackup();
	};


	static const uint32 kGCTDelay = 12000;

	static const MenuButton kMainMenuDifficultyButton[];
	static const MenuButton kSectionButtons[];
	static const MenuButton kIngameButtons[];

	static const MenuButton kAbracadabraAnimalsButtons;
	static const MenuButton kAbracadabraAnimalButtons[10];
	static const char *kAbracadabraAnimalNames[10];
	static const MenuButton kBabaYagaAnimalsButtons;
	static const MenuButton kBabaYagaAnimalButtons[10];
	static const char *kBabaYagaAnimalNames[10];
	static const MenuButton kAnimalNamesBack;
	static const MenuButton kLanguageButtons[];

	static const char *kSound[kSoundCount];

	bool _openedArchives;

	Font *_plettre;
	Font *_glettre;

	Palette _palette;

	bool _quit; ///< Did the user request a normal game quit?

	RuntimeClock _clock;
	uint32 _frameStart, _menuFrameStart;
	Progress _progress;
	Common::ScopedPtr<Section> _scene;
	SceneKind _sceneKind;
	int16 _sceneFrameRate;

	struct Activation {
		int16 x, y;
		MouseButtons buttons;
	};
	enum RightPress { kRightUnqueued, kRightQueued, kRightIgnored };

	struct SceneInput {
		int16 x, y, key;
		MouseButtons buttons;
		uint32 keys;
		uint8 confirmation;
		bool activation, awaitingRelease;
	};
	enum InputPolicy {
		kSceneInput = 0,
		kNameConfirmation = 1,
		kWaitNameMouseRelease = 2,
		kFlushCharacters = 4
	};
	SceneInput readSceneInput(uint policy = kSceneInput);
	ReadingPage _page;
	void readPagePresses(int16 key = 0);
	void openPreparedPage();
	void publishPreparedPage();

	enum IntroStage { kIntroLoading, kIntroQuote, kIntroTitle, kIntroGameTitle, kIntroReady, kIntroDone };
	IntroStage _introStage;
	SoundDesc _commonSounds[kSoundCount];
	void drawFramedBackground(Surface &dest, bool ending);
	void loadSample(SoundDesc &sample, const char *name);
	void playSample(SoundDesc &sample, int16 repeats);
	void replaceSample(SoundDesc &sample, int16 repeats);
	void playSound(Sound sound);
	bool _paused;
	bool _selectionCursor;
	const ANIFile *_actionCursorANI;
	uint16 _actionCursorAnimation, _actionCursorFrame;
	int16 _actionCursorX, _actionCursorY;
	bool _acceptActivations;
	bool _freshInput;
	RightPress _rightPress;
	KeyboardInput _keyboard;
	Common::List<Activation> _activations;
	bool _menuInputActive, _menuIgnoreEscape;
	uint _menuEscapePending;
	MouseButtons _menuHeld, _menuIgnoredButtons;

	// -- General helpers --

	void resetProgress();
	void beginScene(SceneKind kind);
	void beginMovie(SEQFile &movie);
	void endMovie(SEQFile &movie);
	void finishScene();
	void beginStorySection();
	SectionOutcome stepScene();
	void leaveScene();
	void completeScene(SectionOutcome outcome);
	void pauseGameplay();
	void setFrameRate(int16 rate);
	void restartFrameTimer();
	bool waitFrame();
	bool endFrame();
	bool finishPage(bool timedOut);
	bool captionReady(uint32 start) { return finishPage(_clock.now() - start > kGCTDelay); }
	GCTFile *loadStoryGCT(const Common::String &name) const;
	void setGamePalette(uint palette); ///< Select the next game palette.
	void showTemporaryPalette(uint palette); ///< Publish a temporary color pulse.
	void fadeOut();
	void fadeIn();
	void fadeToTarget(bool pollBeforeReveal = false);
	bool fadeDOS(bool toBlack, bool pollBeforeReveal = false);
	void fadeAmigaAtariST(bool toBlack);
	void setGameCursor();
	void setGameCursor(Surface &icons);
	void showSelectionCursor(Surface &cursor);
	void showActionCursor(const ANIFile &ani, uint16 animation, uint16 frame, int16 x, int16 y);
	void holdActionCursor();
	void removeSelectionCursor();

	/** Reveal alternating rows downwards, then the remaining rows upwards. */
	void drawLineByLine(const Surface &src, int16 left, int16 top, int16 right, int16 bottom,
	                    int16 x, int16 y) const;

	void backupScreen(ScreenBackup &backup);
	void restoreScreen(ScreenBackup &backup, bool keepBlack = false);
	void finishMenu(ScreenBackup &backup, bool fade);
	void waitInputDelay(uint16 milliseconds);

	Common::String fixString(const Common::String &str) const; ///< Fix a string if necessary.
	void fixTXTStrings(TXTFile &txt) const override;                    ///< Fix all strings in a TXT.


	// -- Copy protection helpers --

	int8 cpSetup(const uint8 colors[7], const uint8 shapes[7 * 20],
	             const uint8 obfuscate[4], const Surface sprites[2]);
	void cpWrong();

	// -- Show different game screens --

	void showWait(uint palette);
	void beginStoryText(int chapter);
	void beginTitle();
	void showByeBye();

	void handleAnimalNames();

	// -- Menu helpers --

	MenuAction handleStartMenu();
	MenuAction handleMainMenu();
	MenuAction handleIngameMenu();
	void beginMenuInput();
	void endMenuInput();
	int16 checkMenuInput(int16 &x, int16 &y, MouseButtons &buttons);

	void drawStartMenu(const MenuButton &animalsButton);
	void drawMainMenu();
	void drawIngameMenu();

	void drawMenuDifficulty();

	/** Clear the ingame menu in an animated way. */
	void clearIngameMenu(const Surface &background);

	MenuAction doIngameMenu();
	SectionOutcome sceneMenu(bool *resumePage = nullptr);

	// -- Menu button helpers --

	int checkButton(const MenuButton *buttons, uint count, int16 x, int16 y) const;

	void drawButton(Surface &dest, const Surface &src, const MenuButton &button, int transp = -1) const;
	void drawButtons(Surface &dest, const Surface &src, const MenuButton *buttons, uint count, int transp = -1) const;

	void drawButtonBorder(const MenuButton &button, uint8 color);

	// -- Animal names helpers --

	void anSetupChooser();
	void anSetupNames(const MenuButton &animal);
	void anPlayAnimalName(const Common::String &animal, uint language);

	// -- Game sections --

	enum CharGenAction {
		kCharGenDone    = 0, ///< Created a character, move on.
		kCharGenAbort,       ///< Aborted the character generation.
		kCharGenRestart      ///< Restart the character generation.
	};

	static const MenuButton kCharGenHeadButtons[];
	static const MenuButton kCharGenHeads[];
	static const MenuButton kCharGenHairButtons[];
	static const MenuButton kCharGenJacketButtons[];
	static const MenuButton kCharGenTrousersButtons[];
	static const MenuButton kCharGenNameEntry[];
	static const AnimProperties kSectionStorkAnimations[];
	MenuAction doIngameMenu(int16 &key, MouseButtons &mouseButtons);
	bool sectionStork();
	CharGenAction characterGenerator();
	void charGenSetup(uint stage);
	void charGenDrawName();
	static bool enterString(Common::String &name, int16 key, uint maxLength, const Font &font);
	int16 checkInput(int16 &x, int16 &y, MouseButtons &buttons);

	bool sectionParents();
	void pollFreshInput();
	void discardCharacters();
	void drawScore(uint8 color = 10);
	void drawScore(Surface &dest, int32 score, uint8 color = 10) const;
	void changeScore(int16 amount);
	bool sectionForest0();
	bool sectionForest1();
	bool sectionForest2();
	Surface *captureSceneTextBackground(const Surface &source) const;
	bool drawScenePage(GCTFile &text, const Surface &background, uint16 item, uint32 &captionStart);
	bool sectionEvilCastle();
	bool sectionBossFight();
	SectionOutcome playEnding();

};

} // End of namespace OnceUpon

} // End of namespace Gob

#endif // GOB_PREGOB_ONCEUPON_ONCEUPON_H
