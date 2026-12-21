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


#ifndef NGI_ANIGAMES_CLIENT_GAMESYSTEM_H
#define NGI_ANIGAMES_CLIENT_GAMESYSTEM_H

#include "common/array.h"
#include "common/rect.h"

#include "ngi/ngi.h"
#include "common/ptr.h"

#include "ngi/adv/anigames/core.h"
#include "ngi/adv/anigames/interface.h"
#include "ngi/adv/anigames/text.h"
#include "ngi/adv/anigames/client/stepsounds.h"
#include "ngi/adv/barmalei/scene.h"

namespace NGI {

namespace AniGames {

/** The fonts the client takes from the server (GameSystem +16 .. +28) */
enum FontKind {
	kFontComic,
	kFontCompact,
	kFontThin,
	kFontSmall,
	kFontCount
};

/** The DIB of GameSystem_grabScreenRect (0x43420565): 565 words, the bottom row first */
struct Photo {
	int _width = 0;
	int _height = 0;
	Common::Array<byte> _data;

	/** The DIB of the pixels for the drawing functions of the core */
	Dib16 dib() const;
};

/** GameSystem ("GSYS BASE", 0x28 bytes, 100037C0): the scene that runs, the view, the fonts */
class GameSystem : public MessageHook {
public:
	GameSystem(IGameServer *server, Core *core);
	~GameSystem() override;

	IGameServer *server() const { return _server; }
	Core *core() const { return _core; }

	/** GameSystem_getFont: comic.eft, compact.eft, thin.eft and small.eft (10003D50) */
	TextFont *font(FontKind kind) const { return _fonts[kind].get(); }

	/** GameSystem_getScene (100040E0): the scene of the id, the running one for 0 */
	Barmalei::Scene *scene(uint16 id = 0);
	/** The id of the running scene (+4), 0 for none */
	uint16 sceneId() const { return _sceneId; }
	/** GameSystem_startScene (10003B70) */
	void startScene(uint16 id);
	/** GameSystem_stopScene (10003C10) */
	void stopScene();
	/** GameSystem_pulseScene (10003C50): a step of the animations, the scene on the screen */
	void pulseScene();
	/** GameSystem_getSceneRect (100040B0) */
	const Common::Rect &sceneRect() const;
	/** GameSystem_shiftSceneRect (100046F0) */
	void shiftSceneRect(int dx, int dy);
	/** The view of the running scene, stru_10099EEC */
	void setSceneRect(const Common::Rect &rect);
	/** GameSystem_getAniObject (10004040): the animation of a scene, the running one for 0 */
	AniObject *aniObject(int id, uint16 sceneId = 0);
	/** GameSystem_getPictureObject (10003FF0) */
	PictureObject *pictureObject(int id, uint16 sceneId = 0);
	/** GameSystem_getObjectAtPoint (10004120): the id at the point of the scene, 0 if none */
	int objectAtPoint(int x, int y);
	/** Scene_addAni (1002B1D0) of the running scene: the copy is drawn and updated */
	void addAni(AniObject *ani);
	/** Scene_removeAni (1002B220): the object leaves the lists, the scene does not free it */
	void removeAni(AniObject *ani);
	/** The picture joins the running scene by its priority (sub_10029430) */
	void addPicture(PictureObject *picture);
	/** Scene_removePicture (10029530): the picture leaves the scene and is freed */
	void removePicture(PictureObject *picture);
	/** GameSystem_grabScreenRect (10004330): the pixels of the screen, the corner x2, y2 is outside */
	Photo *grabScreenRect(int x1, int y1, int x2, int y2);
	/** GameSystem_putDib (100046C0), GameSystem_putDibScaled (10004790) */
	void putDib(const Photo &photo, int x, int y);
	void putDibScaled(const Photo &photo, int x, int y, float scale);
	/** GameSystem_hideCursor (10004490), GameSystem_restoreCursor (100044D0) */
	void hideCursor();
	void restoreCursor();
	/** GameSystem_setScrollSpeed (100042B0) */
	void setScrollSpeed(int speed);
	/** GameSystem_createSounds (10003AF0): the step sounds and the hook of the animation messages */
	void createSounds();
	/** GameSystem_aniStageHandler (100036E0): the message plays its step sound, then it is freed */
	void post(Message *message, bool owned) override;
	/** The step sounds (+32), null before createSounds */
	StepSounds *stepSounds() const { return _steps.get(); }

private:
	IGameServer *_server;
	Core *_core;
	Common::ScopedPtr<TextFont> _fonts[kFontCount];
	Common::ScopedPtr<StepSounds> _steps;
	uint16 _sceneId = 0;
	Barmalei::Scene *_scene = nullptr;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
