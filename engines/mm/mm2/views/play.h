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
 */

#ifndef MM_MM2_VIEWS_PLAY_H
#define MM_MM2_VIEWS_PLAY_H

#include "common/queue.h"
#include "common/ptr.h"
#include "mm/mm2/views/play/monster_animation.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/game/command_dispatch.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/map_view.h"
#include "mm/mm2/views/play/panels.h"

namespace MM {
namespace MM2 {
namespace Views {

class PlayView : public PlayInput {
	enum Phase { kStartSession, kBeginTurn, kAfterDeath, kAfterTileEvent, kAfterSearch, kWaitForKey, kAfterCommand, kFinishTurn };
	uint16 _commandKey = 0;
	Phase _phase = kStartSession;
	Common::Queue<Common::Event> _input;
	Common::Array<Common::Event> _peeked;
	bool _stepping = false;
	bool _framePending = false;
	bool _advanceAfterMove = false;
	uint32 _nextPollTick = 0;
	uint _pollsLeft = 0;

	void inputReady() override;
	bool nextInputPoll(uint32 &deadline) const override;
	MonsterAnimationServices _monsterAnimation;

	bool processBoundaryTransition(const Maps::MapBoundaryResult &boundary);
	void refreshPlayBoundary();
	bool syncControlRoster();
	bool redrawPartyLost();
	bool advanceRest(int16 ticks);
	bool resumeControlDeath();
	void startPlaySession();
	bool restorePendingSave();
	bool advance();
	uint16 pollCommand(bool firstPoll);
	bool readEvent(Common::Event &event);

public:
	void bufferEvent(const Common::Event &event) { _input.push(event); }
	bool hasPendingKey();
	uint16 pollKey();

	void clearPeeked(bool consumed);
	MapView _mapView;
	Common::ScopedPtr<RuntimeServices> _playServices;
	Common::ScopedPtr<ScriptServices> _scriptServices;
	PlayPanelsView _panels;

	PlayView() : PlayInput("Play"), _mapView(this), _panels(this) {}
	MonsterAnimationServices &monsterAnimation() { return _monsterAnimation; }
	bool processPlayLoopAction(Game::PlayLoopAction action, uint16 argument);
	bool openInnSelection(byte mode);
	bool finishInnSelection(bool selected);
	void movementEffect(int16 effect, std::function<void()> resume);
	bool processCommand(Game::PlayCommandAction action, uint16 argument);
	bool isWaitingForKey() const { return _phase == kWaitForKey; }
	void rebuildScreen(PlayPanelsView::Frame frame);
	void draw() override;
	bool tick() override;
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif
