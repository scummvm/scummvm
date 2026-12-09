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

#ifndef MM_MM2_VIEWS_PLAY_SCRIPT_SERVICES_H
#define MM_MM2_VIEWS_PLAY_SCRIPT_SERVICES_H

#include "mm/mm2/game/party_rest.h"
#include "mm/mm2/game/traps.h"
#include "mm/mm2/gfx/text_window.h"
#include "mm/mm2/maps/event_script.h"
#include "mm/mm2/views/play/redraw.h"
#include "mm/mm2/views/text_entry.h"
#include <functional>

namespace MM {
namespace MM2 {

class MM2Engine;

class ScriptServices : public Maps::EventScriptServices, public Views::DirtyRegionServices,
		public Game::TrapServices, public Game::RestServices {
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
	std::function<bool()> reloadResources;
	byte textColor;
	Gfx::TextWindowState centeredWindow;
	byte trainingColumn = 0, trainingRow = 0;
	bool trainingHighlight = false;
	explicit ScriptServices(MM2Engine &owner);
	void selectDisplayPage(byte page);
	void copyPage(byte from, byte to);
	uint16 pollKey();
	uint16 waitKey(uint16 count);
	bool mixDosClock();
	bool showRandomTrap(byte *resident, uint size, uint16 &variant);
	bool redrawScriptRegions(byte *resident, uint size) override;
	void resetViewport() override;
	void reloadMapResources() override;
	void setTextColor(byte color) override;
	void drawStatusSeparator() override;
	void drawStatusBar() override;
	void drawPartyList() override;
	void drawPlayView() override;
	void copyPlayView() override;
	void setDisplayPageZero() override;
	void drawCenteredMessage(const char *message) override;
	void drawMessageAtRow(byte row, const char *message) override;
	void drawServiceJunctions() override;
	void clearScreenRegion(byte region) override;
	void drawOverlayMessage(const char *message) override;
	void drawMessageBox(const char *message, byte lineCount) override;
	void drawFramedMessage(const char *message) override;
	void drawPressSpacePrompt() override;
	void drawPlayStatusSeparator() override;
	class WindowInput : public Views::AnimatedKeyServices, public Gfx::TextWindowServices {
	public:
		ScriptServices &owner;
		uint16 &flags;
		Gfx::TextWindowState &window;
		byte foreground;
		byte background;
		WindowInput(ScriptServices &service, uint16 &outputFlags, Gfx::TextWindowState &state, byte fg, byte bg);
		bool pollKey(uint16 &key) override;
		bool readFrame(uint16 index, byte &frame) override;
		bool writeCharacter(byte character) override;
		bool drawCharacter(byte column, byte row, byte character) override;
		bool scrollWindow() override;
		bool waitTicks(uint16 ticks) override;
		bool mixEscapeTime() override;
	};
	bool readCenteredNumber(uint16 &number);
	bool readPromptInput(Maps::PromptInputMode mode, uint16 &key) override;
	bool waitScriptTimerTicks(uint16 ticks) override;
	bool pollScriptKeyboard(uint16 &key) override;
	bool writeScriptTextSpace() override;
	bool readScriptTextLine(byte *buffer, uint maxLength, uint &length) override;
	bool editScriptText(uint16 key, byte *buffer, uint maxLength, uint &length, bool &ended);
	bool drawScriptTerrainImage(byte image, byte frame) override;
	Maps::EventBlockServices &eventBlocks() override;
	bool startPlayEncounter() override;
	bool runScriptOverlay(byte command) override;
	bool readKeyRange(byte first, byte last, uint16 &key);
	bool readAnimatedKeyRange(byte column, byte row, byte first, byte last, uint16 &key);
	void clearTrainingRegion(uint16 region) override;
	void setTrainingCursor(byte x, byte y) override;
	void writeTrainingString(uint16 offset) override;
	void writeTrainingCharacter(byte value) override;
	void writeTrainingNumber(uint16 value) override;
	void writeTrainingGold(uint32 value) override;
	void writeTrainingDecimal(uint32 value);
	void clearTrainingCells(byte left, byte top, byte right, byte bottom) override;
	bool advanceTrainingAnimation() override;
	bool readTrainingKey(uint16 &key) override;
	void setTrainingHighlight(bool enabled) override;
	bool trainingStartupPrompt() override;
	void drawTrainingJunctions() override;
	void drawTrainingEscape() override;
	bool readEligibleMember(uint16 &selected);
	bool selectTrapMember(uint16 &member) override;
	void redrawTrapStatus() override;
	bool gatherTrainingGold(uint16 selected) override;
	void drawTrainingSeparator() override;
	void playRewardSound(uint16 effect) override;
	void drawTrapMessage(uint16 offset) override;
	bool waitTrapKey(uint16 count) override;
	bool waitTrapTicks(uint16 ticks) override;
	bool drawTrapFrame(uint16 frame, uint16 x, uint16 y) override;
	void drawRestMessage(uint16 offset) override;
	bool readRestKey(bool indoor, uint16 &key);
	bool startRestEncounter() override;
	bool advanceRestTime(int16 ticks) override;
	bool restMapTransition(byte map, byte x, byte y) override;
	void redrawRestParty() override;
	void finishTrainingRegions() override;
	void playToneAndWait(uint16 frequency, uint16 ticks, byte enabled) override;
	bool isKeyPending() override;
	byte getDisplayMode() override;
	void consumeKey() override;
	bool performMapTransition(Maps::MapTransitionAction action, uint16 argument, uint32 &result) override;
};

} // namespace MM2
} // namespace MM

#endif
