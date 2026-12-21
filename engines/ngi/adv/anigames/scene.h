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


#ifndef NGI_ANIGAMES_SCENE_H
#define NGI_ANIGAMES_SCENE_H

#include "ngi/adv/barmalei/scene.h"

namespace NGI {

namespace AniGames {

/** The scene of the 2002 core: pictures through PictureObject_draw, animations to the 565 screen */
class Scene : public Barmalei::Scene {
public:
	/** Scene_ctorFromArchive (1002A560): every animation has its palette in the library */
	bool load(MfcArchive &file) override;
	/** Scene_drawContent (10029750) */
	void drawContent(int minPriority, int maxPriority, bool grid) override;
	/** AniObject_draw (10038B90) */
	void drawAni(AniObject *ani) override;
	/** AniObject_draw2 (10039080) */
	bool drawAniReflection(AniObject *ani) override;
	void draw() override;

private:
	/** PictureObject_draw (10027860) at the position of the object */
	void drawPicture(PictureObject *picture);
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
