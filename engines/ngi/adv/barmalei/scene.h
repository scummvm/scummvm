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

#ifndef NGI_BARMALEI_SCENE_H
#define NGI_BARMALEI_SCENE_H

#include "common/array.h"

#include "ngi/gfx.h"
#include "ngi/ngi32.h"
#include "ngi/scene.h"
#include "ngi/statics.h"

namespace NGI {

class Vrt;

namespace Barmalei {

class Core;

/** How a picture goes to the display (dib_put, dib_putShadedOrShadow) */
enum PutMode {
	kPutPlain = 0,
	kPutShaded = 1,
	kPutShadow = 2
};

/** dib_put, dib_putShadedOrShadow (477F50, 4788A0): a bitmap picture in the current area */
void putBitmap(Core &game, const Bitmap *bitmap, int x, int y, PutMode mode, bool mirror, bool flip, int angle = 0);

/** dib_putRotated (478950): the picture turned by the angle (degrees), any picture format */
void putRotated(Vrt &ctx, const Dib16 &dib, int angle);

/** The picture of a bitmap as the DIB of the library; false for one that has no pixels */
bool makeDib(const Bitmap *bitmap, Dib16 &dib);

/** dib_overlap (47A370): a pixel that is not the key in both pictures; the pictures sit at the two
 *  points, part is the piece of the first that counts, none for all of it */
bool dibOverlap(const Dib16 &first, const Dib16 &second, int firstX, int firstY, int secondX, int secondY, const Common::Rect *part);

/** Texture_render (465D70): style 0 plain, 1 turned over and shaded, 2 with the fade table */
void drawTexture(Core &game, Texture *texture, int x, int y, int style, int angle);

/** Texture_hit (4666F0): the pixel at the point is not transparent */
bool hitTexture(Texture *texture, int x, int y);
/** PictureObject_hitTest: the picture at the position of its object has a pixel at the point */
bool hitPicture(PictureObject *picture, int x, int y);
/** Texture_getAOIdAtPixel (465F80): the id of the object in the grid of the picture, 0 outside */
int objectIdAt(Texture *texture, int x, int y);

/** Movement_getCurrPhaseCentre (470A10) */
Common::Point phaseCentre(Movement *movement);

/** Movement_draw (471460): the picture of the current phase; reflect draws it turned over */
void drawMovement(Core &game, Movement *movement, bool reflect, int angle);

/** ScrollList_shift (42EBE0): every object of the list moves by -dx, -dy */
void shiftObjects(const Common::Array<VisibleObject *> &objects, int dx, int dy);

/** The scene of New Barmaley (Scene, 196 bytes) */
class Scene : public NGI::Scene {
public:
	~Scene() override;

	/** Scene_render (46B800): the scrolling, the pictures and the animations by priority */
	void render(bool clear = true) override;
	void draw() override;
	/** Scene_update (46B7E0): a step of every animation */
	bool update(int counterdiff) override;
	/** Scene_load (46B9C0 reads the palette): the shadow frames of the .shd file */
	void loadShadows() override;

	/** Scene_drawContent (4697F0): the pictures from minPriority up to the one before maxPriority */
	void drawContent(int minPriority, int maxPriority, bool grid);
	/** Scene_updateScrolling (469720) */
	void updateScrolling();
	/** Scene_updateScrolling2 (469670): the view stays inside the first picture */
	void clampView();
	/** Scene_init (46B880) */
	void reset();
	/** Scene_initStaticANIObjects (46A1F0): the pixels of all movements are read (switch -m) */
	void initStaticAnis();
	/** StaticANIObjectList_sortByPriority (46B750): the largest priority first */
	void sortAnimations();
	/** MemoryObjectList_findNearestWidth (46A120) */
	const Ngb *findShadow(int width) const;
	/** AniObject_draw (4745C0): the shadow, then the picture */
	void drawAni(AniObject *ani);
	/** AniObject_draw2 (4748B0): the turned over picture of an object with the flag 0x10 */
	bool drawAniReflection(AniObject *ani);

	/** AniObject_getPixelAtPos (474AC0): the picture has a pixel at the point; its grid id */
	bool aniPixelAt(AniObject *ani, int x, int y, int &objectId);
	/** Scene_hitTest (45B910): the id of what is at the point, the copy of the animation in copyId */
	int hitTest(int x, int y, int *copyId);
	/** Scene_clickHit (45B650): the same, and the message 2103 for the one that was hit */
	int clickHit(int x, int y);
	/** Scene_getPictureObjectIdAtPos (469D70): the id of the picture at the point, 0 for none */
	int pictureIdAt(int x, int y);
	/** Scene_findPictureObjectById (469E00) */
	PictureObject *pictureById(int id, int copyId);
	/** Scene_getAniById (4771F0) */
	AniObject *aniById(int id, int copyId = 0);
	/** Scene_findMessageQueue (477230) */
	MessageQueue *queueById(int id);
	/** Scene_addAni (46B5F0): listed puts the object in the drawn list; a first copy starts over */
	void enterAni(AniObject *ani, bool listed);
	/** Scene_clearAniMovements (46B910): no animation has a movement */
	void clearAniMovements();

	/** The .col file (Scene_setPalette 46B9C0): 256 entries of 4 bytes, blue first */
	const byte *colors();

private:
	Common::Array<Ngb> _shadowFrames;
	Common::Array<byte> _colors;
	bool _colorsRead = false;
};

} // End of namespace Barmalei

} // End of namespace NGI

#endif
