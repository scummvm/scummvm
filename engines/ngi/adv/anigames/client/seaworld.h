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


#ifndef NGI_ANIGAMES_CLIENT_SEAWORLD_H
#define NGI_ANIGAMES_CLIENT_SEAWORLD_H

#include "common/rect.h"
#include "common/ptr.h"

#include "ngi/ngi.h"
#include "ngi/adv/anigames/client/tables.h"

namespace NGI {

class AniObject;
class PictureObject;

namespace AniGames {

class GameSystem;
class SeaLaunch;

/** SeaWorld +4120: the game is on, the boat ran into a ship, the target ship is caught */
enum SeaPhase {
	kSeaPlaying = 1025,
	kSeaLost = 1026,
	kSeaWon = 1027
};

/** SeaObject +12 */
enum SeaState {
	kSeaSeagull = 0,
	kSeaShip = 1,
	kSeaObstacle = 2,
	/** The ship that has to be caught; it flees when the boat comes near */
	kSeaTarget = 3,
	kSeaFleeing = 4,
	kSeaCaught = 5,
	/** The fleeing ship that is behind an obstacle */
	kSeaBehind = 6
};

/** dword_10099574, dword_10099578 and the others: where what is not shown is */
const int kSeaHidden = -10000;

/** SeaObject (0x28 bytes, vtable off_10082734): an animation or picture with a place in the sea */
class SeaObject {
public:
	/** SeaObject_ctorAni (10019AE0), SeaObject_ctorPicture (10019C00) */
	SeaObject(GameSystem *system, AniObject *ani, int state);
	SeaObject(GameSystem *system, PictureObject *picture, int state);
	/** SeaObject_dtor (10019CE0): the picture and the animation leave the scene */
	virtual ~SeaObject();

	/** Slot 1 (nullsub_62): the object moves, the camera is at x, y */
	virtual void update(int cameraX, int cameraY);
	/** Slot 2 (SeaObject_show 10019E20): the picture's bottom middle stands at the screen place */
	virtual void show();
	/** Slot 3 (SeaObject_hide 10019F00) */
	virtual void hide();
	/** Slot 4 (SeaObject_radius 10019B50): the size in the world; the distance shrinks the object */
	virtual int radius() const;

	/** SeaObject_place (10019D60): the place on the screen, z is the distance */
	void place(int x, int y, int z);
	/** SeaObject_setScale (10019DB0) */
	void setScale(float scale);

	/** +4, +8, +12, +16, +20, +24, +28, +32, +36 */
	AniObject *_ani;
	PictureObject *_picture;
	int _state;
	float _scale = 0.0f;
	int _x = kSeaHidden;
	int _y = kSeaHidden;
	int _screenX = kSeaHidden;
	int _screenY = kSeaHidden;
	int _z = 0;

protected:
	GameSystem *_system;
};

/** SeaShip (0xA0 bytes, ctor 10018010): a ship that sails by the sprite of its direction */
class SeaShip : public SeaObject {
public:
	enum {
		kThresholds = 7
	};

	SeaShip(GameSystem *system, PictureObject *picture, int state);
	~SeaShip() override;

	/** SeaShip_update (100182C0): the target flees from the camera to an obstacle and hides there */
	void update(int cameraX, int cameraY) override;
	void show() override;
	void hide() override;
	int radius() const override { return 100; }

	/** +40: the sprite of the direction, 0 .. 12 */
	int sprite() const { return _sprite; }
	/** +44, +48: the step of the last frame of the flight */
	int stepX() const { return _stepX; }
	int stepY() const { return _stepY; }

private:
	/** The sprite of the direction by the angle of the step to the view (the end of SeaShip_update) */
	void chooseSprite(int cameraX, int cameraY, int dx, int dy, double length);

	int _sprite = 0;
	int _stepX = 0;
	int _stepY = 0;
	PictureObject *_directions[kSeaShipDirectionCount];
	double _thresholds[kThresholds];
};

/** SeaSeagull (0x2C bytes, ctor 100187F0): a bird that flies over the sea */
class SeaSeagull : public SeaObject {
public:
	SeaSeagull(GameSystem *system, AniObject *ani, int state);

	/** Slot 1 (10018980) */
	void update(int cameraX, int cameraY) override;
	int radius() const override { return 100; }

	/** SeaSeagull_isIdle (100188A0) */
	bool isIdle() const { return _frames == 0; }
	/** SeaSeagull_respawn (100188C0): a place around the camera, the flight lasts the movement 424 */
	void respawn(int cameraX, int cameraY);
	/** SeaSeagull_initialPlace (100189A0): the same, and the bird is in the middle of its flight */
	void initialPlace(int cameraX, int cameraY);

	int frames() const { return _frames; }

private:
	/** The place of respawn and initialPlace, at least about 1124 units from the origin */
	void pickPlace(int cameraX, int cameraY);

	/** +40 */
	int _frames = 0;
};

/** SeaObstacle (0x2C bytes, ctor 10018AE0): an island or a rock */
class SeaObstacle : public SeaObject {
public:
	SeaObstacle(GameSystem *system, PictureObject *picture, int state);

	int radius() const override { return 300; }

	/** +40: the picture the radar shows */
	PictureObject *sprite() const { return _sprite; }

private:
	PictureObject *_sprite;
};

/** SeaWorld (0x1024 bytes, ctor 1001B610): the objects of the sea, the boat, camera and phase */
class SeaWorld {
public:
	enum {
		kMaxObjects = 0x400
	};

	explicit SeaWorld(GameSystem *system);
	~SeaWorld();

	/** SeaWorld_setCurrent (10019EE0): dword_100995F4, the objects the ships look at */
	static SeaWorld *current() { return _current; }

	/** SeaWorld_update (1001B7E0): a frame of the game, only while it is on */
	void update();
	/** SeaWorld_project (1001BD50): the screen place and the size of the object from the camera */
	void project(int x, int y, uint index);
	/** SeaWorld_setCamera (1001BEE0): the view vector is cut to the length 5000 */
	void setCamera(int x, int y, int viewX, int viewY);
	/** SeaWorld_isVisible (1001BF80): 10 .. 5000 units away, in the cone of 90 degrees */
	bool isVisible(uint index) const;
	/** SeaWorld_addObject (1001C0A0): the first free place of the list */
	void addObject(SeaObject *object, int x, int y);
	/** SeaWorld_restart (1001C110): the boat is at the start and the game is on */
	void restart();

	/** SeaRadar_mapToScreen (1001A450): the place in the radar, kSeaHidden for what is out of it */
	Common::Point mapToScreen(int x, int y, int width, int height) const;

	SeaObject *object(uint index) const { return _objects[index]; }
	SeaLaunch *launch() const { return _launch.get(); }
	int phase() const { return _phase; }
	/** +4096 .. +4108 */
	int cameraX() const { return _cameraX; }
	int cameraY() const { return _cameraY; }
	int viewX() const { return _viewX; }
	int viewY() const { return _viewY; }

private:
	/** The radar: SeaRadar_drawGrid (1001A080), _plotSquare (1001A160), _plotPicture, _plotDirected */
	void drawGrid();
	void plotSquare(int x, int y, uint32 color);
	void plotPicture(int x, int y, PictureObject *picture);
	void plotDirected(int x, int y, int directionX, int directionY, uint32 color);
	/** The part of SeaWorld_update that handles one object */
	void updateObject(uint index);
	/** The ship is pushed away from the boat */
	void knockBack(SeaObject *object);

	GameSystem *_system;
	SeaObject *_objects[kMaxObjects];
	int _cameraX = kSeaHidden;
	int _cameraY = kSeaHidden;
	int _viewX = kSeaHidden;
	int _viewY = kSeaHidden;
	/** +4112: the camera as the radar sees it */
	Common::Point _radarCamera;
	Common::ScopedPtr<SeaLaunch> _launch;
	int _phase = kSeaPlaying;

	static SeaWorld *_current;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
