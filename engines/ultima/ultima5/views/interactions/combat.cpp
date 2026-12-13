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

#include "ultima/ultima5/views/interactions/combat.h"
#include "ultima/ultima5/logic/actor_animation.h"
#include "ultima/ultima5/views/interactions/cast.h"
#include "ultima/ultima5/views/interactions/endgame.h"
#include "ultima/ultima5/views/interactions/object_command.h"
#include "ultima/ultima5/views/interactions/ready.h"
#include "ultima/ultima5/views/interactions/use.h"
#include "ultima/ultima5/views/interactions/ztats.h"
#include "ultima/ultima5/views/keys.h"
#include "ultima/ultima5/ultima5.h"

namespace Ultima {
namespace Ultima5 {
namespace Views {
namespace Interactions {

constexpr int KEY_ESCAPE = 27;
constexpr int KEY_ENTER = 13;
constexpr int KEY_SPACE = ' ';
constexpr int KEY_HOME = 0xD3;
constexpr int KEY_END = 0xD4;
constexpr int SHOT_STEPS_PER_FRAME = 2;
constexpr int SPARK_COUNT = 24;
constexpr int SPARK_RANGE = 3;
constexpr int KEY_PAGE_UP = 0xD5;
constexpr int KEY_PAGE_DOWN = 0xD6;

constexpr int VIEW_X = 8;
constexpr int CAMP_DUNGEON_FLAGS = 6;
constexpr int CREATURE_SPELL_BASE = 0x100;
constexpr int VIEW_Y = 8;
constexpr int ACTOR_TILE_BASE = 0x100;
constexpr byte ACTOR_REMAINS = 0xE8;
constexpr byte ACTOR_SLEEPING = 0x1E;
constexpr byte ACTOR_DEAD = 0x1F;
constexpr byte COLOR_AIM = 15;

static const char *const MAP_FILE = "brit.cbt";

Combat::Combat(MessageLog &log) : Interaction(log), _logic(log) {
}

Combat::~Combat() {
	if (_ladderLines)
		_G(tileset).setLadderLines(false);

	delete _next;
}

bool Combat::startDungeon(const DungeonLogic::Event &event) {
	_event = event;
	_dungeon = true;

	if (!DungeonLogic(_log).prepareFight(_logic, _event))
		return false;

	// The ladders look different when it's a room with both
	if (_event._bothLadders) {
		_G(tileset).setLadderLines(true);
		_ladderLines = true;
	}

	if (carryOn())
		_state = STATE_DONE;

	return true;
}

bool Combat::start(int kind, int map, bool lone) {
	if (!_logic.loadMap(MAP_FILE, map * COMBAT_MAP_BYTES))
		return false;

	_logic.begin(kind, lone, CombatLogic::KIND_NORMAL, _G(savegame)._mapId);
	if (carryOn())
		_state = STATE_DONE;

	return true;
}

bool Combat::startCamp(int guard, int hours, bool &apparition) {
	// In a dungeon the place to camp is made up, and has the flags of a room
	const bool dungeon = DungeonLogic::isDungeon(_G(savegame)._mapId);

	if (dungeon)
		DungeonLogic::buildCampMap(_logic.mapData());
	else if (!_logic.loadMap(MAP_FILE, 0))
		return false;

	const CombatLogic::CampResult result = _logic.camp(guard, hours, _G(savegame)._mapId, apparition,
		dungeon ? CAMP_DUNGEON_FLAGS : CombatLogic::KIND_CAMP);
	if (result != CombatLogic::CAMP_AMBUSHED || carryOn())
		_state = STATE_DONE;

	return true;
}

bool Combat::animate() {
	for (int i = 0; i < COMBAT_ENTITIES; ++i)
		ActorAnimation::step(_logic.actorRef(i));

	// A new shot is followed from the start, a little further each time
	const CombatLogic::Shot &latest = _logic.shot();
	if (latest._sequence != _shotSeen) {
		_shotSeen = latest._sequence;
		_shot = latest;
		_shotStep = 0;
		_shotFlying = !_shot._steps.empty();
	} else if (_shotFlying) {
		_shotStep += SHOT_STEPS_PER_FRAME;
		if (_shotStep >= _shot._steps.size())
			_shotFlying = false;
	}

	return true;
}

// Draws the shot at where it's up to, as it is by what sort it is
void Combat::drawShot(Graphics::ManagedSurface &s) const {
	const int at = _shot._steps[_shotStep];
	const int x = _shot._x[at];
	const int y = _shot._y[at];

	switch (_shot._kind) {
	case 0:
		for (int i = -4; i <= 4; ++i) {
			const int p = at + i;
			if (p >= 0 && p < (int)_shot._x.size())
				s.drawLine(_shot._x[p], _shot._y[p], _shot._x[p] + 1, _shot._y[p], COLOR_WHITE);
		}
		break;

	case 1:
		s.drawLine(x - 1, y - 2, x + 1, y - 2, COLOR_WHITE);
		s.drawLine(x - 2, y - 1, x + 2, y - 1, COLOR_WHITE);
		s.drawLine(x - 2, y, x + 2, y, COLOR_WHITE);
		s.drawLine(x - 2, y + 1, x + 2, y + 1, COLOR_WHITE);
		s.drawLine(x - 1, y + 2, x + 1, y + 2, COLOR_WHITE);
		break;

	case 3:
	case 4:
	case 5:
	case 6: {
		// Fire and magic are a spray of sparks
		static const byte COLORS[4] = { 12, 9, 10, 13 };

		for (int i = 0; i < SPARK_COUNT; ++i) {
			const int px = x + (int)g_engine->getRandomNumber(SPARK_RANGE * 2) - SPARK_RANGE;
			const int py = y + (int)g_engine->getRandomNumber(SPARK_RANGE * 2) - SPARK_RANGE;

			if (px >= 0 && px < s.w && py >= 0 && py < s.h)
				*(byte *)s.getBasePtr(px, py) = COLORS[_shot._kind - 3];
		}
		break;
	}

	default:
		s.drawLine(x - 2, y - 2, x + 2, y + 2, COLOR_WHITE);
		s.drawLine(x - 2, y + 2, x + 2, y - 2, COLOR_WHITE);
		break;
	}
}

Combat *Combat::forObject(MessageLog &log, int object, int npc) {
	AttackLogic::Fight fight;
	fight._started = true;
	fight._actor = object;
	fight._npc = npc;
	AttackLogic(log).prepare(fight);

	Combat *combat = new Combat(log);
	combat->setAftermath(fight);

	if (!combat->start(fight._kind, fight._map, fight._lone) || combat->done()) {
		delete combat;
		return nullptr;
	}

	return combat;
}

bool Combat::carryOn() {
	if (_logic.advance() == CombatLogic::STATE_FINISHED) {
		_logic.finish();

		if (_hasFight)
			AttackLogic::afterFight(_fight, _logic.won());

		if (_dungeon) {
			// What the fight led to may be a room, with another fight
			const DungeonLogic::Event next = DungeonLogic(_log).finishFight(_logic, _event);

			if (next._kind == DungeonLogic::Event::EVENT_ENDGAME) {
				_next = new Endgame(_log);
			} else if (next._kind != DungeonLogic::Event::EVENT_NONE) {
				Combat *combat = new Combat(_log);

				if (combat->startDungeon(next) && !combat->done())
					_next = combat;
				else
					delete combat;
			}
		}

		return true;
	}

	_state = STATE_COMMAND;
	return false;
}

bool Combat::handle(CombatLogic::Outcome outcome, int key) {
	switch (outcome) {
	case CombatLogic::OUTCOME_AIM:
		_state = STATE_AIM;
		return false;

	case CombatLogic::OUTCOME_CHOICE:
		_state = STATE_CHOICE;
		return false;

	case CombatLogic::OUTCOME_DIRECTION:
		_state = STATE_DIRECTION;
		return false;

	case CombatLogic::OUTCOME_SUBCOMMAND:
		_subKey = key;
		_state = STATE_SUB;

		if (key == 'R') {
			_sub.reset(new Ready(_log));
		} else if (key == 'Z') {
			_sub.reset(new Ztats(_log));
		} else if (key == 'C') {
			Cast *cast = new Cast(_log, &_logic);

			if (cast->done()) {
				delete cast;
				_logic.commandDone(key);
				return carryOn();
			}

			_sub.reset(cast);
		} else if (key == 'G' || key == 'J' || key == 'O' || key == 'S' || key == 'P') {
			ObjectCommand *command = new ObjectCommand(_log, key == 'G' ? ObjectItems::KIND_GET :
				key == 'J' ? ObjectItems::KIND_JIMMY : key == 'O' ? ObjectItems::KIND_OPEN :
				key == 'P' ? ObjectItems::KIND_PUSH : ObjectItems::KIND_SEARCH, &_logic);

			if (command->done()) {
				delete command;
				_logic.commandDone(key);
				return carryOn();
			}

			_sub.reset(command);
		} else {
			Use *use = new Use(_log);
			if (use->done()) {
				delete use;
				_logic.commandDone(key);
				return carryOn();
			}

			_sub.reset(use);
		}
		return false;

	default:
		return carryOn();
	}
}

bool Combat::keypress(const KeypressMessage &msg) {
	if (_state == STATE_SUB) {
		if (!_sub->keypress(msg))
			return false;

		// A spell may want a target to be aimed at
		const int aimItem = _subKey == 'C' ? static_cast<Cast *>(_sub.get())->aimItem() : -1;

		_sub.reset();

		if (aimItem >= CREATURE_SPELL_BASE)
			return handle(_logic.castCreature(aimItem - CREATURE_SPELL_BASE), _subKey);

		if (aimItem >= 0)
			return handle(_logic.castAimed(aimItem), _subKey);

		_logic.commandDone(_subKey);
		return carryOn();
	}

	const int key = originalKey(msg);

	if (_state == STATE_CHOICE) {
		if (key == CombatLogic::KEY_UP || key == 'U')
			return handle(_logic.klimbChosen(false), key);
		if (key == CombatLogic::KEY_DOWN || key == 'D')
			return handle(_logic.klimbChosen(true), key);
		return false;
	}

	if (_state == STATE_DIRECTION) {
		int dx = 0;
		int dy = 0;

		switch (key) {
		case CombatLogic::KEY_UP:
			dy = -1;
			break;
		case CombatLogic::KEY_DOWN:
			dy = 1;
			break;
		case CombatLogic::KEY_RIGHT:
			dx = 1;
			break;
		case CombatLogic::KEY_LEFT:
			dx = -1;
			break;
		case KEY_SPACE:
			return handle(_logic.klimbDirection(0, 0, true), key);
		default:
			return false;
		}

		return handle(_logic.klimbDirection(dx, dy, false), key);
	}

	if (_state == STATE_AIM) {
		int dx = 0;
		int dy = 0;

		switch (key) {
		case KEY_HOME:
			dx = dy = -1;
			break;
		case KEY_PAGE_DOWN:
			dx = dy = 1;
			break;
		case KEY_PAGE_UP:
			dx = 1;
			dy = -1;
			break;
		case KEY_END:
			dx = -1;
			dy = 1;
			break;
		case CombatLogic::KEY_UP:
			dy = -1;
			break;
		case CombatLogic::KEY_DOWN:
			dy = 1;
			break;
		case CombatLogic::KEY_RIGHT:
			dx = 1;
			break;
		case CombatLogic::KEY_LEFT:
			dx = -1;
			break;

		case KEY_SPACE:
			if (_logic.aimOnSelf())
				return handle(_logic.aimCancel(), key);
			// Fall through

		case KEY_ENTER:
		case 'A':
			if (!_logic.aimOnSelf() && _logic.aimAccept())
				return handle(_logic.aimFire(), key);
			break;

		case KEY_ESCAPE:
			return handle(_logic.aimCancel(), key);

		default:
			break;
		}

		_logic.aimMove(dx, dy);
		return false;
	}

	_log.prompt(false);
	return handle(_logic.command(key), key);
}

void Combat::draw(View &view) {
	if (_state == STATE_SUB) {
		_sub->draw(view);
		return;
	}

	auto s = view.getSurface();
	byte objects[COMBAT_SIZE][COMBAT_SIZE] = {};

	for (int idx = COMBAT_ENTITIES - 1; idx >= 0; --idx) {
		const Data::ActorRecord &a = _logic.actor(idx);
		if (a._tile == 0 || a._animTile == 0 || a._x >= COMBAT_SIZE || a._y >= COMBAT_SIZE)
			continue;

		byte &cell = objects[a._y][a._x];
		if ((a._tile & 0xFC) == ACTOR_REMAINS || a._tile == ACTOR_SLEEPING || a._tile == ACTOR_DEAD) {
			// Remains stay beneath anything else
			if (cell == 0)
				cell = a._animTile;
		} else {
			cell = a._animTile;
		}
	}

	for (int y = 0; y < COMBAT_SIZE; ++y) {
		for (int x = 0; x < COMBAT_SIZE; ++x) {
			const int tile = objects[y][x] != 0 ? ACTOR_TILE_BASE + objects[y][x] : _logic.tile(x, y);
			_G(tileset).drawTile(s, VIEW_X + x * Gfx::TILE_SIZE, VIEW_Y + y * Gfx::TILE_SIZE, tile);
		}
	}

	if (_shotFlying && _shotStep < _shot._steps.size())
		drawShot(s);

	if (_flash && _state != STATE_DONE)
		drawFocus(s);
}

// Goes at the pace of the animation, and changes at every step
int Combat::tick() {
	_flash = !_flash;
	return TICK_REDRAW;
}

// Whoever is to act has a thick box about them, and what is aimed at has crosshairs, which both flash
void Combat::drawFocus(Graphics::ManagedSurface &s) const {
	const CombatLogic::Entity &e = _logic.entity(_logic.current());
	const bool player = (e._flags & CombatLogic::FLAG_PLAYER) != 0;
	const bool charmed = (e._flags & CombatLogic::FLAG_CHARMED) != 0;

	// Those that are told what to do by the player are the ones shown
	if ((e._flags & CombatLogic::FLAG_DEAD) == 0 && (player ? charmed : !charmed))
		return;

	const int x = VIEW_X + e._x * Gfx::TILE_SIZE;
	const int y = VIEW_Y + e._y * Gfx::TILE_SIZE;

	for (int i = 0; i < 2; ++i) {
		for (int j = 0; j < Gfx::TILE_SIZE; j += Gfx::TILE_SIZE - 2) {
			s.hLine(x, y + i + j, x + Gfx::TILE_SIZE - 1, COLOR_AIM);
			s.vLine(x + i + j, y, y + Gfx::TILE_SIZE - 1, COLOR_AIM);
		}
	}

	if (_state != STATE_AIM)
		return;

	const int cx = VIEW_X + _logic.aimX() * Gfx::TILE_SIZE;
	const int cy = VIEW_Y + _logic.aimY() * Gfx::TILE_SIZE;

	// Each line goes on from where the last one ended, as the pen of the original does
	int penX = 0;
	int penY = 0;
	auto line = [&](int x1, int y1, int x2, int y2, byte color) {
		s.drawLine(x1, y1, x2, y2, color);
		penX = x2;
		penY = y2;
	};
	auto pen = [&](int x2, int y2, byte color) {
		line(penX, penY, x2, y2, color);
	};

	for (int i = 0; i < 2; ++i) {
		for (int j = 0; j < 2; ++j) {
			line(j * 11 + cx + 2, i * 3 + cy + 6, j * 3 + cx + 6, i * 3 + cy + 6, COLOR_AIM);
			pen(j * 3 + cx + 6, i * 11 + cy + 2, COLOR_AIM);
			line(j * 11 + cx + 2, i * 5 + cy + 5, j * 5 + cx + 5, i * 5 + cy + 5, COLOR_BLACK);
			pen(j * 5 + cx + 5, i * 11 + cy + 2, COLOR_BLACK);
			line(j * 11 + cx + 2, cy + i + 7, j * 3 + cx + 6, cy + i + 7, COLOR_BLACK);
			line(cx + j + 7, i * 3 + cy + 6, cx + j + 7, i * 11 + cy + 2, COLOR_BLACK);
		}
	}
}

} // namespace Interactions
} // namespace Views
} // namespace Ultima5
} // namespace Ultima
