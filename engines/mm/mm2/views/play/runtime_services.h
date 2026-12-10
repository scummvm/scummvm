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

#ifndef MM_MM2_VIEWS_PLAY_RUNTIME_SERVICES_H
#define MM_MM2_VIEWS_PLAY_RUNTIME_SERVICES_H

#include "mm/mm2/game/command_dispatch.h"
#include "mm/mm2/game/encounter_rules.h"
#include "mm/mm2/game/time.h"
#include "mm/mm2/game/turn.h"
#include "mm/mm2/maps/navigation.h"
#include <functional>

namespace MM {
namespace MM2 {

class MM2Engine;

class RuntimeServices : public Game::PlayLoopServices, public Game::PlayEncounterServices,
		public Game::PlayCommandServices, public Maps::MovementServices, public Game::WorldTimeServices {
public:
	MM2Engine &engine;
	const char *missing = nullptr;
	std::function<bool(Game::PlayCommandAction, uint16)> command;
	std::function<bool()> beginEncounter;
	std::function<bool(const Maps::MapBoundaryResult &)> transition;
	std::function<bool()> redrawLost;
	std::function<void()> drawOutdoorPanel;
	explicit RuntimeServices(MM2Engine &owner);
	bool performPlayLoopAction(Game::PlayLoopAction action, uint16 argument) override;
	bool isTurnSuspended() const override;
	bool isCommandPending() const override { return isTurnSuspended(); }
	bool performPlayCommandAction(Game::PlayCommandAction action, uint16 argument) override;
	bool startEncounter() override;
	bool showLostMessageAndWait() override;
	bool refreshBoundary() override;
	bool redrawScreen() override;
	void refreshMapBoundary() override;
	int16 getBlockReason() override;
	void redrawEffectPanel() override;
	bool redrawLightEffectPanel() override;
	void showBlockedMessage(int16 reason) override;
	void drawBlockedMessage(int16 reason);
	void finishPartyTurn(byte *resident) override;
	void playMovementSound() override;
};

} // namespace MM2
} // namespace MM

#endif
