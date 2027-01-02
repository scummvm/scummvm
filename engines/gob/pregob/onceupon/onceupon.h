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

#include "gob/pregob/onceupon/checkpoint.h"
#include "gob/pregob/onceupon/input.h"
#include "gob/pregob/onceupon/palette.h"
#include "gob/pregob/onceupon/reading.h"
#include "gob/pregob/onceupon/runtime_clock.h"
#include "gob/pregob/onceupon/scene.h"

#ifdef USE_TTS
#include "gob/pregob/onceupon/tts.h"
#endif

namespace Gob {

class ANIFile;
class Font;
class GCTFile;
class SEQFile;
class Surface;

namespace OnceUpon {

class BossEncounter;
class CastleEncounter;
class CharacterCreation;
class DwellingSearch;
class Ending;
class Forest;
class HouseChoice;
class Parents;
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
	bool canSaveGameState(Common::U32String *msg = nullptr) const override;
	bool canLoadGameState(Common::U32String *msg = nullptr) const override;
	Common::Error saveGameStream(Common::WriteStream &stream, bool isAutosave = false) const override;
	Common::Error loadGameStream(Common::SeekableReadStream &stream) override;

private:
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

	void init();
	void deinit();

	bool doCopyProtection();
	bool cmd_cpSolve(int argc, const char **argv);
	void doStartMenu();
	const MenuButton &animalNamesButton() const;

	bool prepareStartupLoad();
	void runStory();

	friend class DwellingSearch;
	friend class Forest;
	friend class Encounter;
	friend class CastleEncounter;
	friend class BossEncounter;
	friend class StoryText;
	friend class Ending;
	friend class HouseChoice;
	friend class CharacterCreation;
	friend class Title;
	friend class Parents;

	enum MenuAction {
		kMenuActionNone = 0,
		kMenuActionAnimals,
		kMenuActionPlay,
		kMenuActionSave,
		kMenuActionLoad,
		kMenuActionSkipRoom,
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

	// Keep the original 12-second timeout for intermediate caption pages.
	// Input can advance a page sooner and narration can extend the wait.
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
	int8 _protectionAnswer;

	Font *_plettre;
	Font *_glettre;

	Palette _palette;

	bool _quit; ///< Did the user request a normal game quit?

	/** Each dwelling keeps its animation frames between visits. */
	struct DwellingHotspots {
		int16 cabin[13], castle[11];
		DwellingHotspots();
	};

	RuntimeClock _clock;
	uint32 _frameStart, _menuFrameStart;
	DwellingHotspots _dwellingHotspots;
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
		uint32 keys, pressed;
		bool activation, awaitingRelease;

		bool selected() const { return activation || (pressed & kActionConfirm); }
		bool menu() const { return (pressed & kActionMenu) || buttons == kMouseButtonsRight || key == kKeyEscape; }
	};
	enum InputPolicy {
		kSceneInput = 0,
		kWaitNameMouseRelease = 1,
		kFlushCharacters = 2
	};
	SceneInput readSceneInput(uint policy = kSceneInput);
	ReadingPage _page;
	uint32 readPagePresses(int16 key = 0);
	void openPreparedPage();
	void publishPreparedPage();

	enum YieldPoint { kNotYielded, kInputYield, kMovieYield };
	YieldPoint _yield;
	enum IntroStage { kIntroLoading, kIntroQuote, kIntroTitle, kIntroGameTitle, kIntroReady, kIntroDone };
	IntroStage _introStage;
	Checkpoint _checkpoint;
	Common::ScopedPtr<Checkpoint> _pendingRestore;
	bool _initialized;
	SoundDesc _commonSounds[kSoundCount];
	ANIFile *loadCharacterAnimation(byte hair, byte jacket, byte trousers);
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
	bool _menuInputActive;
	MouseButtons _menuHeld, _menuIgnoredButtons;
#ifdef USE_TTS
	OnceUponTTS _narration;
	// Publication requests are transient, never continuation state.
	Common::String _menuWords;
	bool _menuNarrationPending;
#endif

	// -- General helpers --

#ifdef USE_TTS
	void narrateText(const Common::String &text);
#endif
	void resetProgress();
	void captureChapterCheckpoint();
	void captureRoomCheckpoint(uint room, uint energy);
	void commitRestore();
	void beginScene(SceneKind kind);
	void beginMovie(SEQFile &movie);
	void endMovie(SEQFile &movie);
	void finishScene();
	void beginStorySection();
	SectionOutcome stepScene();
	void leaveScene(SectionOutcome outcome);
	void completeScene(SectionOutcome outcome);
	bool atSaveBoundary() const;
#ifdef USE_TTS
	void cancelNarration();
	void publishCaptionNarration();
	void publishMenuNarration();
	void waitMenuNarration();
#endif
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

	void fixTXTStrings(TXTFile &txt) const override;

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
	enum MenuInput { kMenuIdle, kMenuBack, kMenuSelect, kMenuOtherKey };
	MenuInput checkMenuInput(int16 &x, int16 &y, MouseButtons &buttons);

	void drawStartMenu(const MenuButton &animalsButton);
	void drawMainMenu();
	void drawIngameMenu();

	void drawMenuDifficulty();

	/** Clear the ingame menu in an animated way. */
	void clearIngameMenu(const ScreenBackup &backup);

	MenuAction doIngameMenu();
	SectionOutcome sceneMenu(bool *resumePage = nullptr);

	// -- Menu button helpers --

	int checkButton(const MenuButton *buttons, uint count, int16 x, int16 y) const;

	void drawButton(const Surface &src, const MenuButton &button);

	void drawButtonBorder(const MenuButton &button, uint8 color);

	// -- Animal names helpers --

	void anSetupChooser();
	void anSetupNames(const MenuButton &animal);
	void anPlayAnimalName(const Common::String &animal, uint language);

	// -- Game sections --

	void beginHouseChoice();
	void beginParents();
	void pollFreshInput();
	void discardCharacters();
	void discardTextBeforePrompt();
	void drawScore(uint8 color = 10);
	void drawScore(Surface &dest, int32 score, uint8 color = 10) const;
	void changeScore(int16 amount);
	void beginForest(uint variant, uint room = 0, uint energy = 180);
	void beginForestRoom(uint room, uint energy);
	SectionOutcome skipForestRoom();
	Surface *captureSceneTextBackground(const Surface &source) const;
	void clearSceneCaption(const Surface &background);
	bool keepActionCaption(const Surface &background, uint32 start);
	bool drawScenePage(GCTFile &text, const Surface &background, uint16 item, uint32 &captionStart, ReadingPage::Mode lastPage = ReadingPage::kNoReading);
	struct EncounterSpec {
		SceneKind kind;
		int16 exteriorPalette, fightPalette, frameRate, retrySection;
		const char *text;
	};
	static const EncounterSpec &encounterSpec(bool boss);
	void beginEncounter(bool boss);
	SectionOutcome playEnding();

	void beginCharacterCreation();
};

} // End of namespace OnceUpon

} // End of namespace Gob

#endif // GOB_PREGOB_ONCEUPON_ONCEUPON_H
