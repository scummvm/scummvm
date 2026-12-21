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

#ifndef NGI_BARMALEI_CORE_H
#define NGI_BARMALEI_CORE_H

#include "common/array.h"
#include "common/list.h"
#include "common/ptr.h"
#include "common/rect.h"

#include "graphics/managed_surface.h"

#include "ngi/messages.h"
#include "ngi/ngi32vrt.h"
#include "ngi/adv/barmalei/cursor.h"
#include "ngi/adv/barmalei/data.h"
#include "ngi/adv/barmalei/scroll.h"
#include "ngi/adv/barmalei/sound.h"

namespace NGI {

namespace Barmalei {

enum {
	kScreenWidth = 800,
	kScreenHeight = 600
};

/** How a picture goes to the display (dib_put, dib_putShadedOrShadow) */
enum PutMode {
	kPutPlain = 0,
	kPutShaded = 1,
	kPutShadow = 2
};

/** palette_fadeIn (479C30): the colours without the darkest component; one step (level 255 to 0) */
void fadeInLower(const byte *bgr0, byte *lower);
void fadeInStepOf(const byte *bgr0, const byte *lower, byte *shown, int level);

/** TimedCommand (47D5D0): a message that is sent after a number of ticks of another message */
struct TimedCommand {
	/** The kind of message that counts the ticks (+32) and the number of ticks (+36) */
	int _trigger = 0;
	int _limit = 0;
	/** +44: sent once; +40: the counter at the start; +48: counting; +56: the counter */
	bool _once = false;
	int _start = 0;
	bool _running = false;
	int _counter = 0;
	/** +52: the message that is sent, kept by the command */
	Message *_message = nullptr;

	/** TimedCommand_start (47D6C0), TimedCommand_stop (47D720) */
	void start();
	void stop();
	/** sub_47D6A0: the command runs; a counter other than -1 is set */
	void startAt(int counter);
};

/** staticANIObjectCallback (47C370): the frame goes back instead of forward */
void staticAniCallback(int *frame);

class Scene;

/** What the games of the family share: display, palette, scenes, sounds and commands */
class Core : public SoundHost {
public:
	Core();

	/** App_createWindowAndInit (462E70): the three areas of the display, all with the origin */
	void initDisplay();
	/** The same with two areas (the play area and the bottom one) and no top one */
	void initDisplay(const Common::Rect &play, const Common::Rect &bottom);

	/** The part of the display goes to the screen in the colours that are set now */
	void show(const Common::Rect &area);
	/** vrtFlush */
	void flush(Vrt &ctx);
	/** The host shows what the loops of the original that wait for a key have drawn */
	void present();
	/** ngiSetPalette: 256 entries of four bytes, blue first */
	void setPalette(const byte *bgr0);
	/** The colour of the key in the 256 entries (palette_findColor of white), 0 without one */
	int keyColor() const;
	/** palette_set (479990): the start palette of the fades, 256 entries of four bytes, blue first */
	void setCurrentPalette(const byte *bgr0);
	const byte *currentPalette() const { return _hasCurrent ? _current : nullptr; }
	/** Scene_setPalette (46B9C0): the colours of the scene, faded in when fade is set */
	void setScenePalette(bool fade, bool render);
	void setScenePalette(Scene *scene, bool fade, bool render);
	/** palette_fade (4799C0): steps of delta on the colours that are not 0; the fades start at 0,
	    mode is the one of the volume, tick runs the game every fifth step */
	void fadePalette(int mode, int steps, int delta, bool tick);
	/** palette_fadeIn (479C30): the palette grows to the one of the scene */
	void fadeInPalette(const byte *bgr0, int mode);

	/** ShowCursor: the mouse pointer of the window */
	void showCursor(bool shown);
	/** SetCursor: one of the CursorKind */
	void setCursor(int kind);

	/** Project_getSceneById (477290): the scene, read when it is not there */
	Scene *sceneById(int sceneId);
	/** Sound length in ticks, -1 for none (sound_findById 47C800, Sound_getDurationMs 47BBE0) */
	int soundDurationMs(int soundId);
	/** SoundHost: Scene_getAniById (4771F0) */
	bool aniPosition(uint16 aniId, int &x, int &y) override;
	/** Scene_clearTempList (45BA80): the animations of the temporary list are removed and freed */
	void clearTempList();

	/** dib_put, dib_putShadedOrShadow (477F50, 4788A0): a bitmap picture in the current area */
	virtual void putBitmap(const Bitmap *bitmap, int x, int y, PutMode mode, bool mirror, bool flip, int angle = 0);
	/** Texture_render (465D70): style 0 plain, 1 turned over and shaded, 2 with the fade table */
	virtual void drawTexture(Texture *texture, int x, int y, int style, int angle);
	/** Movement_draw (471460): the picture of the current phase; reflect draws it turned over */
	virtual void drawMovement(Movement *movement, bool reflect, int angle);

	/** ExCommand_handle (47C840): the command of a queue; false for a kind that is not known */
	bool handleCommand(Command *cmd, MessageQueue *queue);
	/** The part of ExCommand_handle that plays an animation as many times as a sound lasts */
	void startSoundAnimation(Command *cmd, MessageQueue *queue, AniObject *ani);
	/** TimedCommand_ctor (47D5D0): the command is kept in the list the game handler counts */
	TimedCommand *addTimedCommand(Message *message, int limit, int trigger, bool once, int start);
	/** TimedCommand_tick (47D6D0) */
	void tickTimed(TimedCommand *command);
	/** The handler of the game itself (globalMessageHandler 47D240) */
	static void globalHandler(Core &game, Message *message);

	/** Game_tick (461460): a step of the game, the fades call it */
	virtual void tick() = 0;
	/** off_4E1D98: the message goes to the handler; it is deleted after it when the game owns it */
	virtual void post(Message *message, bool owned = true) = 0;

	/** The picture of the display as the palette indices */
	Graphics::ManagedSurface _indexed;
	/** The area above the scenes (0, 0, 800, 40), none in a game with two areas */
	Common::SharedPtr<Vrt> _top;
	/** The area of the scenes (0, 40, 800, 480) */
	Common::SharedPtr<Vrt> _play;
	/** The status bar (0, 520, 800, 80) */
	Common::SharedPtr<Vrt> _bottom;
	FadeTable _fade;
	byte _colors[256][3] = {};
	/** setVrtContext (477A30): the area the drawing goes to (dword_4E9714) */
	Vrt *_ctx = nullptr;

	/** g_scrollX, g_scrollY: added to every picture */
	int _scrollX = 0;
	int _scrollY = 0;
	/** scrollStep (4E17A8): the pixels the view scrolls by in a tick, set by the scenes that scroll */
	int _scrollStep = 4;
	/** The shade ratio and the distance of the reflections (floatParam 4E4154, scrollParamA 4E3BF4) */
	float _shadeRatio = 0.15f;
	int _reflectionOffset = 30;
	/** the edges the view may scroll to (the object of ScrollLimits_ctor 42B3E0) */
	ScrollLimits _scrollLimits;

	/** currentScene and statusScene (dword_4E9BAC) */
	Scene *_scene = nullptr;
	Scene *_status = nullptr;
	/** heroAni (4E74D4) */
	AniObject *_hero = nullptr;
	/** g_tempAniList (4E8938) */
	Common::List<AniObject *> _tempAnis;

	/** The sounds of the game and the music of the stage (dword_4E96EC) */
	SoundSystem _sound;
	/** The groups of hero.000 and the sounds of the heroes */
	Heroes _heroes;
	Common::ScopedPtr<HeroGroups> _groups;
	/** the cursors of the exe */
	Cursors _cursors;

	/** The texts of the project; dword_4E9FC0: the hint line shows the text of a message */
	ProjectTexts _texts;
	bool _hintsOn = false;
	/** g_hintText: the text that waits for the hint line */
	Common::String _hintLine;
	/** dword_4E9FCC: the ticks before the next text */
	int _hintCountdown = 0;
	Common::Array<TimedCommand *> _timedCommands;

protected:
	byte _current[1024] = {};
	bool _hasCurrent = false;
};

/** The game of the family that runs (GameModule::activeGame), null when another game runs */
Core *activeCore();

} // End of namespace Barmalei

} // End of namespace NGI

#endif
