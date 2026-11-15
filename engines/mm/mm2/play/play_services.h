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

#ifndef MM_MM2_PLAY_PLAY_SERVICES_H
#define MM_MM2_PLAY_PLAY_SERVICES_H

#include "mm/mm2/internal.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/formats/event_script.h"
#include "mm/mm2/formats/monster_record.h"
#include "mm/mm2/formats/spellcasting.h"
#include "mm/mm2/formats/text_input.h"
#include "mm/mm2/formats/text_window.h"
#include "mm/mm2/formats/wrapped_text.h"

#include <functional>

namespace MM {
namespace MM2 {

class RuntimeServices : public Formats::PlayLoopServices, public Formats::PlayEncounterServices,
		public Formats::PlayCommandServices, public Formats::MovementServices, public Formats::WorldTimeServices {
public:
	MM2Engine &engine;
	const char *missing = nullptr;
	std::function<bool(Formats::PlayLoopAction, uint16, uint16 &)> loop;
	std::function<bool(Formats::PlayCommandAction, uint16)> command;
	std::function<bool()> beginEncounter;
	std::function<bool(const Formats::MapBoundaryResult &)> transition;
	std::function<bool()> showLost;
	std::function<bool()> redrawLost;
	std::function<void()> drawOutdoorPanel;
	explicit RuntimeServices(MM2Engine &owner) : engine(owner) {}
	bool performPlayLoopAction(Formats::PlayLoopAction action, uint16 argument, uint16 &result) override {
		return loop(action, argument, result);
	}
	bool performPlayCommandAction(Formats::PlayCommandAction action, uint16 argument) override {
		return command(action, argument);
	}
	bool startEncounter() override {
		if (beginEncounter()) return true;
		if (!missing) missing = "combat encounter display and round loop";
		return false;
	}
	bool showLostMessageAndWait() override { return showLost(); }
	bool refreshBoundary() override { refreshMapBoundary(); return true; }
	bool redrawScreen() override { return redrawLost(); }
	void refreshMapBoundary() override {
		Formats::MapBoundaryResult boundary;
		const Formats::MapRefreshResult result = Formats::WorldData::refreshResidentBoundary(
			engine._playResidentState.data(), engine._playResidentState.size(), boundary);
		if (result == Formats::kMapTransitionRequired) {
			engine._playResidentState[0x393] = boundary.x;
			engine._playResidentState[0x394] = boundary.y;
			if (!transition(boundary))
				error("MM2: Play map transition is not implemented");
		} else if (result != Formats::kMapRefreshed) {
			error("MM2: Could not update play map boundary");
		}
	}
	int16 getBlockReason() override {
		int16 reason;
		if (!Formats::WorldData::getResidentBlockReason(engine._playResidentState.data(),
				engine._playResidentState.size(), reason))
			error("MM2: Could not determine movement block reason");
		return reason;
	}
	void redrawEffectPanel() override {
		engine._activeDisplayPage = 0;
		drawOutdoorPanel();
		g_engine->updateScreen();
		engine._activeDisplayPage = 1;
	}
	bool redrawLightEffectPanel() override {
		engine._activeDisplayPage = 0;
		drawOutdoorPanel();
		g_engine->updateScreen();
		return true;
	}
	void showBlockedMessage(int16 reason) override {
		static const char *const messages[] = {
			"Barrier!", "Solid!", "Locked!", "Not Locked!", "Success!", "Impassable!", "Can't swim!"
		};
		if (reason < 0 || uint(reason) >= ARRAYSIZE(messages))
			error("MM2: Unsupported movement block reason %d", reason);
		engine._activeDisplayPage = 0;
		const byte border = engine._renderMode == Common::kRenderCGA ? 2 : 4;
		const byte color = engine._renderMode == Common::kRenderCGA ? 3 : 15;
		engine.drawTextHorizontalBorder(0, 0x27, 0x12, border);
		if (!engine._playResidentState[0x39a]) {
			static const byte columns[] = {0x0c, 0x15, 0x1f};
			for (byte column : columns) {
				engine.drawText(column, 0x10, glyphString(5), border, false);
				engine.drawText(column, 0x12, glyphString(5), border, false);
			}
		}
		engine.clearMenu2Cells(1, 0x11, 0x26, 0x11);
		if (!engine.drawPlayWrappedText(messages[reason], 0, 0, 39, 24, 0, 0x11, 2, color, 0))
			error("MM2: Could not draw movement message in its text window");
		g_engine->updateScreen();
		engine._playResidentState[0x39a] = 1;
		engine.playPlaySoundEffect(1);
		engine._activeDisplayPage = 1;
	}
	void playMovementSound() override { engine.playPlaySoundEffect(0); }
};

class ScriptServices : public Formats::EventScriptServices, public Formats::RestServices {
public:
	MM2Engine &engine;
	const char *missing = nullptr;
	std::function<void()> renderView;
	std::function<bool(uint16 &)> animateInput;
	std::function<bool(uint16 &)> animateMonsterInput;
	std::function<bool(byte, byte)> drawTerrainImage;
	std::function<bool(uint16, uint16, uint16)> trapFrame;
	std::function<bool(int16)> restAdvance;
	std::function<void()> refreshBoundary;
	std::function<void()> drawOutdoor;
	std::function<bool()> beginEncounter;
	std::function<bool(byte)> selectInnParty;
	std::function<bool()> syncControlRoster;
	std::function<bool()> resumeControlDeath;
	std::function<void()> freeMonsterFrames;
	std::function<bool(Formats::MapTransitionAction, uint16, uint32 &)> mapTransition;
	std::function<bool()> reloadResources;
	byte textColor;
	Formats::TextWindowState centeredWindow;
	byte trainingColumn = 0, trainingRow = 0;
	bool trainingHighlight = false;
	explicit ScriptServices(MM2Engine &owner) : engine(owner),
		textColor(owner._renderMode == Common::kRenderCGA ? 3 : 15) {}
	bool mixDosClock();
	void resetViewport() override;
	void reloadMapResources() override;
	void setTextColor(byte color) override { textColor = color; }
	void drawStatusSeparator() override { engine.drawTextHorizontalBorder(0, 0x27, 0x12, textColor); }
	void drawStatusBar() override { engine.drawPlayStatusBar(); }
	void drawPartyList() override { engine.drawPlayPartyList(); }
	void drawPlayView() override { engine._activeDisplayPage = 1; renderView(); }
	void copyPlayView() override;
	void setDisplayPageZero() override { engine._activeDisplayPage = 0; }
	void drawCenteredMessage(const char *message) override;
	void drawMessageAtRow(byte row, const char *message) override;
	void drawServiceJunctions() override;
	void clearScreenRegion(byte region) override;
	void drawOverlayMessage(const char *message) override;
	void drawMessageBox(const char *message, byte lineCount) override;
	void drawFramedMessage(const char *message) override;
	void drawPressSpacePrompt() override;
	void drawPlayStatusSeparator() override;
	class WindowInput : public Formats::AnimatedKeyServices, public Formats::TextWindowServices {
		public:
			ScriptServices &owner;
			uint16 &flags;
			Formats::TextWindowState &window;
			byte foreground;
			byte background;
			WindowInput(ScriptServices &service, uint16 &outputFlags, Formats::TextWindowState &state, byte fg, byte bg) :
				owner(service), flags(outputFlags), window(state), foreground(fg), background(bg) {}
			bool pollKey(uint16 &key) override {
				key = owner.engine.pollPlayKeyboard();
				return !owner.engine.shouldQuit();
			}
			bool readFrame(uint16 index, byte &frame) override {
				frame = owner.engine._playResidentState[uint16(0x50a + index)];
				return true;
			}
			bool writeCharacter(byte character) override {
				window.advance = flags != 0;
				return window.writeCharacter(character, *this);
			}
			bool drawCharacter(byte column, byte row, byte character) override {
				owner.engine.drawText(window.left + column, window.top + row,
					glyphString(character), foreground, background, false);
				if (!owner.engine._activeDisplayPage) g_engine->updateScreen();
				return true;
			}
			bool scrollWindow() override {
				return owner.engine.scrollPlayTextWindow(window.left, window.top, window.right, window.bottom, background);
			}
			bool waitTicks(uint16 ticks) override { return owner.waitScriptTimerTicks(ticks); }
			bool mixEscapeTime() override { return owner.mixDosClock(); }
	};
	bool readCenteredNumber(uint16 &number);
	bool readPromptInput(Formats::PromptInputMode mode, uint16 &key) override;
	bool waitScriptTimerTicks(uint16 ticks) override;
	bool pollScriptKeyboard(uint16 &key) override { key = engine.pollPlayKeyboard(); return !engine.shouldQuit(); }
	bool writeScriptTextSpace() override;
	bool readScriptTextLine(byte *buffer, uint maxLength, uint &length) override;
	bool drawScriptTerrainImage(byte image, byte frame) override { return drawTerrainImage(image, frame); }
	Formats::EventBlockServices &eventBlocks() override { return engine._playEventBlocks; }
	bool startPlayEncounter() override { return beginEncounter(); }
	bool runScriptOverlay(byte command) override;
	bool processControlEncounter();
	bool processControlRoom();
	bool processCavesQuest(byte lord);
	bool processSmithShop();
	bool processTavern();
	bool processTempleVisit(bool guild);
	bool processMageGuild();
	bool processCavesJoke();
	bool readKeyRange(byte first, byte last, uint16 &key);
	bool readAnimatedKeyRange(byte column, byte row, byte first, byte last, uint16 &key);
	bool processCavesCircus();
	bool processCavesWayback();
	bool processCavesTeleport();
	bool processCavesSlide();
	bool processCavesItem(byte rack);
	bool processCavesTrade(byte command);
	bool processBrainArena();
	bool processBrainDetox();
	void clearTrainingRegion(uint16 region) override { clearScreenRegion(byte(region)); }
	void setTrainingCursor(byte x, byte y) override { trainingColumn = x; trainingRow = y; }
	void writeTrainingString(uint16 offset) override;
	void writeTrainingCharacter(byte value) override;
	void writeTrainingNumber(uint16 value) override { writeTrainingDecimal(value); }
	void writeTrainingGold(uint32 value) override { writeTrainingDecimal(value); }
	void writeTrainingDecimal(uint32 value);
	void clearTrainingCells(byte left, byte top, byte right, byte bottom) override;
	bool advanceTrainingAnimation() override { uint16 key; return animateMonsterInput(key); }
	bool readTrainingKey(uint16 &key) override;
	void setTrainingHighlight(bool enabled) override { trainingHighlight = enabled; }
	bool trainingStartupPrompt() override;
	void drawTrainingJunctions() override { drawServiceJunctions(); }
	void drawTrainingEscape() override;
	bool readEligibleMember(uint16 &selected);
	bool selectTrapMember(uint16 &member) override { return readEligibleMember(member); }
	void redrawTrapStatus() override { drawStatusBar(); }
	bool gatherTrainingGold(uint16 selected) override;
	void drawTrainingSeparator() override { drawPlayStatusSeparator(); }
	void playRewardSound(uint16 effect) override { engine.playPlaySoundEffect(effect); }
	void drawTrapMessage(uint16 offset) override;
	bool waitTrapKey(uint16 count) override { engine.waitPlayKeyboard(count); return !engine.shouldQuit(); }
	bool waitTrapTicks(uint16 ticks) override { return waitScriptTimerTicks(ticks); }
	bool drawTrapFrame(uint16 frame, uint16 x, uint16 y) override { return trapFrame(frame, x, y); }
	void setRestDisplayPage(uint16 page) override { engine._activeDisplayPage = page; }
	bool readRestKey(bool indoor, uint16 &key) override;
	bool startRestEncounter() override { return beginEncounter(); }
	bool advanceRestTime(int16 ticks) override { return restAdvance(ticks); }
	bool restMapTransition(byte map, byte x, byte y) override;
	void redrawRestParty() override { drawPartyList(); }
	void finishTrainingRegions() override;
	void playToneAndWait(uint16 frequency, uint16 ticks, byte enabled) override;
	bool isKeyPending() override { return engine.isPlayKeyPending(); }
	byte getDisplayMode() override { return engine._playResidentState[0x3ce]; }
	void consumeKey() override { engine.pollPlayKeyboard(); }
	bool performMapTransition(Formats::MapTransitionAction action, uint16 argument, uint32 &result) override;
};

class MonsterAnimationServices : public Formats::PlayAnimationServices {
public:
	MM2Engine &engine;
	Formats::MonsterAnimationResource &monster;
	MonsterAnimationServices(MM2Engine &owner, Formats::MonsterAnimationResource &resource) :
		engine(owner), monster(resource) {}
	bool drawAnimationFrame(uint16 frame, uint16 x, uint16 y) override {
		const Common::Array<byte> *pixels = monster.frame(frame);
		if (!pixels || x > 224 || y > 104)
			return false;
		g_engine->getScreen()->copyRectToSurface(pixels->data(), 96, x, y, 96, 96);
		g_engine->updateScreen();
		return true;
	}
	bool waitAnimationTick(uint16 &key) override {
		key = engine.waitPlayKeyboard(1);
		return !engine.shouldQuit();
	}
};

} // namespace MM2
} // namespace MM

#endif
