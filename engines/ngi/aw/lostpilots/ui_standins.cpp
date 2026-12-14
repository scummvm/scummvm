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

#include "ngi/ngi.h"
#include "ngi/aw/lostpilots/framework.h"

// Adapters of the UI code to the other classes, STUB bodies where not yet ported

namespace NGI {

namespace Lostpilots {

int g_debugDraw = 0;







bool CAwPicture_hasImage(CAwPicture *pic) {
	return pic->_texture != nullptr;
}

Common::Point CAwPicture_getImageSize(CAwPicture *pic) {
	const Dims size = pic->_texture->getDimensions();

	return Common::Point(size.x, size.y);
}

void CAwPicture_setImagePos(CAwPicture *pic, int x, int y) {
	pic->_texture->_x = x;
	pic->_texture->_y = y;
}

bool CAwPicture_isPixelOpaque(CAwPicture *pic, int x, int y) {
	return pic->_texture->isPixelOpaqueAtPos(x, y);
}

// the end of CAwPickable_vf16 (45B2D0): the image (size / 2 + position) or the first D3D tile
bool CAwPicture_getCenter(CAwPicture *pic, const int *pos, int *center) {
	if (pic->_texture) {
		const Dims size = pic->_texture->getDimensions();

		center[0] = size.x / 2 + pos[0];
		center[1] = size.y / 2 + pos[1];

		return true;
	}

	if (pic->_tiles.empty())
		return false;

	const DxTile &tile = pic->_tiles[0];

	center[0] = (int)(int64)((double)pos[0] + tile._width * 0.5);
	center[1] = (int)(int64)((double)pos[1] + tile._height * 0.5);

	return true;
}

void CAwPicture_setFile(CAwPicture *pic, const Common::String &file) {
	pic->setFile(file);
}

CAwDynamicDxPicture *CAwDynamicDxPicture_ctorSized(int width, int height, uint32 color) {
	return new CAwDynamicDxPicture(width, height, color);
}

bool CFader_isFinished(CFader *fader) {
	warning("STUB/untested: CFader_isFinished");
	return false;
}

void CDxAnimatedObject_getFrameSize(CDxAnimatedObject *dxAni, float *size) {
	warning("STUB/untested: CDxAnimatedObject_getFrameSize");
}

int CHero_addInvItem(CHero *hero, CAwInvItem *item) {
	warning("STUB/untested: CHero_addInvItem");
	return 0;
}

int CHero_cycleInvItem(CHero *hero, int step) {
	warning("STUB/untested: CHero_cycleInvItem");
	return 0;
}

CAwInvItem *CHero_getCurInvItem(CHero *hero) {
	warning("STUB/untested: CHero_getCurInvItem");
	return nullptr;
}

int CHero_removeInvItemById(CHero *hero, CAwInvItem *item) {
	warning("STUB/untested: CHero_removeInvItemById");
	return 0;
}

CAwInvItem *CHero_getInvItem(CHero *hero, int slot) {
	warning("STUB/untested: CHero_getInvItem");
	return nullptr;
}

int CHero_getCurSlot(CHero *hero) {
	warning("STUB/untested: CHero_getCurSlot");
	return 0;
}

void CHero_drawIcon(CHero *hero, int x, int y, int flag) {
	warning("STUB/untested: CHero_drawIcon");
}

int CCharacter_getHitpoints(CCharacter *character) {
	warning("STUB/untested: CCharacter_getHitpoints");
	return 0;
}

// ExCommand_initFromXml (418BD0)
void ExCommand_initFromXml(Command *cmd, GameVar *node) {
	cmd->_cmd = node->getAttrAsInt("iId");
	cmd->_parentId = static_cast<int16>(node->getAttrAsInt("oWho"));
	cmd->_x = node->getAttrAsInt("cpXY.x");
	cmd->_y = node->getAttrAsInt("cpXY.y");
	cmd->_sceneClickX = node->getAttrAsInt("cpXYStep.x");
	cmd->_sceneClickY = node->getAttrAsInt("cpXYStep.y");
	cmd->_oneShot = node->getAttrAsInt("cpReserved.x");
	cmd->_armed = node->getAttrAsInt("cpReserved.y");
	cmd->_z = node->getAttrAsInt("iZ");
	cmd->_invId = node->getAttrAsInt("iZStep");
	cmd->_param = node->getAttrAsInt("iReserved");
	cmd->_auxParam = node->getAttrAsInt("iReserved2");
	cmd->_messageNum = node->getAttrAsInt("iNum");
	cmd->_excFlags = node->getAttrAsInt("dwFlags");
	cmd->_parId = node->getAttrAsInt("dwParent");
	cmd->_wait = node->getAttrAsInt("bWait");
	cmd->_field_3C = node->getAttrAsInt("bFree");
}

// the graphic ids of the project (CHelperGraphicIds, +68)
int Project_getGraphicId(CProject *project, int index) {
	const CHelperGraphicIds &ids = project->_graphicIds;

	switch (index) {
	case 1:
		return ids._idRestartBgr;
	case 2:
		return ids._idLdrBgr;
	case 3:
		return ids._idRestartBtnInactive;
	case 4:
		return ids._idRestartBtnYes;
	case 5:
		return ids._idRestartBtnNo;
	case 6:
		return ids._idSaveBgr;
	case 7:
		return ids._idCsr;
	default:
		return 0;
	}
}

// Project_getCurrentSceneRepo (459D10)
CRepository *Project_getCurrentSceneRepo(CProject *project) {
	CScene *container = project->getCurrentContainer();

	if (!container)
		return nullptr;

	return project->getSceneById(Scene_getId(container));
}

// Scene_getId (44B260)
int Scene_getId(CScene *scene) {
	return scene->_idRepo;
}

// Scene_setIdRepo: the store to +680
void Scene_setIdRepo(CScene *scene, int id) {
	scene->_idRepo = id;
}

// Scene_getChildCount (44B240)
uint Scene_getChildCount(CScene *scene) {
	return scene->_children.size();
}

// Scene_getChild (44B250)
CGameObject *Scene_getChild(CScene *scene, int index) {
	if (index < 0 || index >= (int)scene->_children.size())
		return nullptr;

	return scene->_children[index];
}

// the append of the children array (+596)
void Scene_pushChild(CScene *scene, CGameObject *child) {
	scene->_children.push_back(child);
}

// the size of the scene (+528, +532)
void Scene_setSceneSize(CScene *scene, int cx, int cy) {
	scene->_sceneWidth = cx;
	scene->_sceneHeight = cy;
}

// the size of a cell of the object grid (+636, +640)
void Scene_setBinSize(CScene *scene, int cx, int cy) {
	scene->_cellWidth = cx;
	scene->_cellHeight = cy;
}

} // End of namespace Lostpilots

} // End of namespace NGI
