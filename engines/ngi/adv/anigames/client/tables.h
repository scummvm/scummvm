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



#ifndef NGI_ANIGAMES_CLIENT_TABLES_H
#define NGI_ANIGAMES_CLIENT_TABLES_H

#include "common/scummsys.h"

namespace NGI {

namespace AniGames {

/** One automovement of a table: the movement after `from`, the delay in frames, the weight */
struct AutoMoveRow {
	uint16 _from;
	uint16 _id;
	int _minDelay;
	int _maxDelay;
	int _weight;
};

enum {
	kEmployeeCount = 8,
	kOfficeMoveCount = 20,
	kTalkCount = 3,
	kTalkMoveCount = 70
};

/** An employee of the office (the tables of Office_ctor) */
struct EmployeeRow {
	uint16 _scene;
	uint16 _ani;
	int _z;
	/** The animation and the statics of the exception */
	uint16 _exceptionMovement;
	uint16 _exceptionStatics;
	/** The corner picture of the window */
	uint16 _speechPicture;
	/** The four pictures of the blank */
	uint16 _blank[4];
	/** The index of the adviser the server knows */
	int _adviser;
	const char *_name;
};

/** A person of the talks (the tables of Talks_ctor) */
struct TalkRow {
	uint16 _scene;
	uint16 _ani;
	int _z;
	uint16 _exceptionMovement;
	uint16 _exceptionStatics;
	uint16 _speechPicture;
};

extern const EmployeeRow kEmployeeRows[kEmployeeCount];
extern const AutoMoveRow kOfficeMoves[kEmployeeCount][kOfficeMoveCount];
extern const TalkRow kTalkRows[kTalkCount];
extern const AutoMoveRow kTalkMoves[kTalkCount][kTalkMoveCount];

} // End of namespace AniGames

} // End of namespace NGI

#endif
