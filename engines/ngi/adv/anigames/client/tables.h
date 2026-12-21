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

enum {
	kAnimalRowCount = 63,
	kActiveZoneCount = 17,
	kZoneObjectCount = 91
};

/** A row of the animal table (10097EE8): the moves of an animal, where it starts and ends */
struct AnimalRow {
	uint16 _scene;
	uint16 _ani;
	/** The three moves, 0 for none */
	uint16 _move[3];
	/** The word the original keeps beside the moves, nothing reads it */
	uint16 _extra;
	int _startX;
	int _startY;
	int _endX;
	/** The depth of the animal */
	int _z;
};

/** An ActiveZone of the panorama (10098CF8): the walk of its animals, the chance, the exit */
struct ActiveZoneRow {
	int _x1;
	int _y1;
	int _x2;
	int _y2;
	float _scale;
	/** One in so many frames an animal of the zone starts */
	int _chance;
	/** The depth of the animals */
	int _speed;
	/** The process code of the zone scene */
	int _exitCode;
};

/** A ZoneObject of the panorama (10098748): an animal and its move in a zone */
struct ZoneObjectRow {
	uint16 _ani;
	uint16 _move;
	int _weight;
	int _zone;
	uint16 _scene;
};

enum {
	kSeaShipDirectionCount = 13,
	kSeaObstaclePictureCount = 3,
	kSeaShipPictureCount = 2,
	kSeaObstacleSpriteCount = 4,
	kSeaRadarLineCount = 32
};

/** A line of the grid of the radar (dword_10082750) */
struct SeaRadarLine {
	int _x1;
	int _y1;
	int _x2;
	int _y2;
};

extern const EmployeeRow kEmployeeRows[kEmployeeCount];
extern const AutoMoveRow kOfficeMoves[kEmployeeCount][kOfficeMoveCount];
extern const TalkRow kTalkRows[kTalkCount];
extern const AutoMoveRow kTalkMoves[kTalkCount][kTalkMoveCount];
extern const AnimalRow kAnimalRows[kAnimalRowCount];
extern const ActiveZoneRow kActiveZoneRows[kActiveZoneCount];
extern const ZoneObjectRow kZoneObjectRows[kZoneObjectCount];
/** Ship pictures by direction (dword_10082618), obstacle and ship ones (word_100829D8/E0) */
extern const uint16 kSeaShipDirections[kSeaShipDirectionCount];
extern const uint16 kSeaObstaclePictures[kSeaObstaclePictureCount];
extern const uint16 kSeaShipPictures[kSeaShipPictureCount];
/** The pictures of the obstacle in the radar (word_100826D4) */
extern const uint16 kSeaObstacleSprites[kSeaObstacleSpriteCount];
extern const SeaRadarLine kSeaRadarLines[kSeaRadarLineCount];

} // End of namespace AniGames

} // End of namespace NGI

#endif
