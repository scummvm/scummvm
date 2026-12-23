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

#include "mm/mm2/game/advancement.h"
#include "mm/mm2/game/cave_rules.h"
#include "mm/mm2/game/party_rest.h"
#include "mm/mm2/gfx/text_window.h"
#include "mm/mm2/maps/event_script.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/text_entry.h"

namespace MM {
namespace MM2 {

class MM2Engine;

class ScriptServices : public Maps::EventScriptServices, public Views::DirtyRegionServices,
		public Game::CaveArrivalServices, public Game::TrainingServices, public Game::RestServices {
public:
	MM2Engine &engine;
	const char *missing = nullptr;
	byte textColor;
	Gfx::TextWindowState centeredWindow;
	byte trainingColumn = 0, trainingRow = 0;
	bool trainingHighlight = false;

	explicit ScriptServices(MM2Engine &owner);

	bool redrawCaveArrival() override;

	void refreshBoundary() override;

	bool resumeControlDeath();

	bool syncControlRoster();

	void clearScreenRegion(byte region) override;

	void copyPlayView() override;

	void drawCenteredMessage(const char *message) override;

	void drawFramedMessage(const char *message) override;

	void drawMessageAtRow(byte row, const char *message) override;

	void drawMessageBox(const char *message, byte lineCount) override;

	void drawOverlayMessage(const char *message) override;

	void drawPartyList() override;

	void drawPlayStatusSeparator() override;

	void drawPlayView() override;

	void drawPressSpacePrompt() override;

	void drawServiceJunctions() override;

	void drawStatusBar() override;

	void drawStatusSeparator() override;

	bool mixDosClock();

	bool redrawScriptRegions(byte *resident, uint size) override;

	void reloadMapResources() override;

	void resetViewport() override;

	void setDisplayPageZero() override;

	void setTextColor(byte color) override;
	class WindowInput : public Views::AnimatedKeyServices, public Gfx::TextWindowServices {
	public:
		ScriptServices &owner;
		uint16 &flags;
		Gfx::TextWindowState &window;
		byte foreground;
		byte background;

		WindowInput(ScriptServices &service, uint16 &outputFlags, Gfx::TextWindowState &state, byte fg, byte bg);

		bool drawCharacter(byte column, byte row, byte character) override;

		bool readFrame(uint16 index, byte &frame) override;

		bool scrollWindow() override;

		bool writeCharacter(byte character) override;

		bool mixEscapeTime();
	};

	bool writeScriptTextSpace() override;

	bool drawScriptTerrainImage(byte image, byte frame) override;

	bool editScriptText(uint16 key, byte *buffer, uint maxLength, uint &length, bool &ended);

	Maps::EventBlockServices &eventBlocks() override;

	bool runScriptOverlay(byte command) override;

	bool startPlayEncounter() override;

	bool yieldsEncounters() const override { return true; }

	void clearTrainingCells(byte left, byte top, byte right, byte bottom) override;

	void clearTrainingRegion(uint16 region) override;

	void setTrainingCursor(byte x, byte y) override;

	void writeItemName(byte item) override;

	void writeResidentText(uint16 offset);

	void writeText(const char *text) override;

	void writeTrainingCharacter(byte value) override;

	void writeTrainingDecimal(uint32 value);

	void writeTrainingGold(uint32 value) override;

	void writeTrainingNumber(uint16 value) override;

	void setTrainingHighlight(bool enabled) override;

	void drawEscapePrompt() override;

	void drawMemberPrompt();

	void drawTrainingJunctions() override;

	void drawTrainingSeparator() override;

	bool gatherTrainingGold(uint16 selected) override;

	void redrawTrapStatus();

	bool advanceRestTime(int16 ticks) override;

	bool drawTrapFrame(uint16 frame, uint16 x, uint16 y);

	void finishTrainingRegions() override;

	void redrawRestParty() override;

	bool restMapTransition(byte map, byte x, byte y) override;

	bool startRestEncounter() override;

	bool performMapTransition(Maps::MapTransitionAction action, uint16 argument, uint32 &result) override;
};

} // namespace MM2
} // namespace MM

#endif
