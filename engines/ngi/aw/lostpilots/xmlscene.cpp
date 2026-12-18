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
#include "ngi/ngiarchive.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/aw/lostpilots/framework.h"

// The repositories (repo*.xml): the NGI scene of a repository file and the lookups in it

namespace NGI {

namespace Lostpilots {

namespace {

// GameVar_getAttrInt (415EE0), GameVar_getAttrString (415F60): a missing node or attribute gives 0
int varInt(GameVar *node, const char *name) {
	return node ? node->getAttrAsInt(name) : 0;
}

Common::String varText(GameVar *node, const char *name) {
	const char *text = node ? node->getAttrAsString(name) : nullptr;

	return text ? text : "";
}

bool isNamed(GameVar *node, const char *name) {
	return !strcmp(node->_varName.c_str(), name);
}

// GameObject_initFromXml (427DC0)
void initFromXml(VisibleObject *object, GameVar *node) {
	object->_id = static_cast<int16>(varInt(node, "id"));
	object->setPos(varInt(node, "x"), varInt(node, "y"));
	object->_z = varInt(node, "z");
	object->setFlags(static_cast<int16>(varInt(node, "dwFlags")));
	object->_objectFlags = varInt(node, "dwPersistFlags");
	object->_title = varText(node, "title");
}

// ExCommand_ctorFromXml (418600) and CObjstateCommand_ctorFromXml (418950)
Command *commandFromXml(GameVar *node, bool objstate) {
	Command *command;

	if (objstate) {
		ObjstateCommand *state = new ObjstateCommand();

		state->_objCommandName = varText(node, "sObject");
		state->_value = varInt(node, "dwState");
		command = state;
	} else {
		command = new Command();
		command->_objtype = kObjTypeExCommand;
	}

	ExCommand_initFromXml(command, node);

	return command;
}

// PictureObject_ctorFromXml (427EA0)
PictureObject *pictureFromXml(GameVar *node, int sceneId) {
	const Common::String fileName = Common::String::format("%08i\\%08i.dib", sceneId, varInt(node, "id"));
	PictureObject *picture = new PictureObject(Common::Path(fileName), false);

	picture->_id = static_cast<int16>(varInt(node, "id"));
	picture->setFlags(static_cast<int16>(varInt(node, "dwFlags")));
	picture->_objectFlags = varInt(node, "dwPersistFlags");
	picture->_title = varText(node, "title");

	const byte alpha = static_cast<byte>(varInt(node, "nAlpha"));

	if (alpha)
		picture->_picture->setAlpha(alpha);

	return picture;
}

// Statics_ctorFromXml (41E080): the file is given by StaticANIObject_ctorFromXml (genDibPath3)
Statics *staticsFromXml(GameVar *node, int sceneId, int aniId) {
	if (varInt(node, "nIdMirror") != 0)
		return new Statics(Common::Path("no file"));

	const uint16 id = static_cast<uint16>(varInt(node, "id"));

	// GameObject_clearDirtyFlag (the bit 0x4000 of the id) decides whether the file is given
	const uint16 masked = (id & 0x4000) ? (id & ~0x4000) : 0;
	Common::String fileName = "no file";

	if (masked == 0)
		fileName = Common::String::format("%08i\\%08i\\%08i.dib", sceneId, aniId, id);

	Statics *statics = new Statics(Common::Path(fileName));

	statics->_title = varText(node, "title");
	statics->_id = id;

	return statics;
}

// Movement_ctorFromXml (41E1B0): the phase files come from StaticANIObject_ctorFromXml
Movement *movementFromXml(GameVar *node, int sceneId, int aniId) {
	Movement *movement = new Movement();

	if (varInt(node, "nIdMirror") != 0)
		return movement;

	movement->_id = static_cast<int16>(varInt(node, "id"));
	movement->_title = varText(node, "title");
	movement->_prevStepX = varInt(node, "nPrevStepX");
	movement->_prevStepY = varInt(node, "nPrevStepY");
	movement->_nextStepX = varInt(node, "nNextStepX");
	movement->_nextStepY = varInt(node, "nNextStepY");
	movement->_loopDelay = varInt(node, "dwLoopDelay");

	if (varInt(node, "bUseAuto") != 1)
		movement->_link = 0;

	const int numPhases = varInt(node, "dwNumPhases");

	movement->_framePosOffsets.resize(MAX(numPhases, 0) + 2);

	int count = 0;

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		if (!isNamed(child, "PHASE"))
			continue;

		if (static_cast<uint>(count) >= movement->_framePosOffsets.size())
			movement->_framePosOffsets.resize(count + 2);

		movement->_framePosOffsets[count].x = varInt(child, "csStep.x");
		movement->_framePosOffsets[count].y = varInt(child, "csStep.y");

		const Common::String fileName = Common::String::format("%08i\\%08i\\%08i\\%08i.%03i", sceneId, aniId,
				(uint16)movement->_id, (uint16)movement->_id, count);
		Phase *phase = new Phase(Common::Path(fileName));
		GameVar *first = child->_subVars;

		if (first && isNamed(first, "COMMAND"))
			phase->setCommand(commandFromXml(first, varInt(first, "id") == 34));

		phase->_delay = static_cast<int16>(varInt(child, "iPouse"));
		movement->_phases.push_back(phase);
		count++;
	}

	return movement;
}

// StaticANIObject_ctorFromXml (41DCC0)
AniObject *aniFromXml(GameVar *node, int sceneId) {
	AniObject *ani = new AniObject();

	initFromXml(ani, node);

	if (varInt(node, "iCopy") != 0)
		return ani;

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		if (isNamed(child, "STATICS"))
			ani->_staticsList.push_back(staticsFromXml(child, sceneId, (uint16)ani->_id));
	}

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		if (!isNamed(child, "MOVEMENT"))
			continue;

		Movement *movement = movementFromXml(child, sceneId, (uint16)ani->_id);
		const int prevId = varInt(child, "nIdPrev");
		const int nextId = varInt(child, "nIdNext");

		for (uint i = 0; i < ani->_staticsList.size(); i++) {
			Statics *statics = ani->_staticsList[i];

			if (prevId == static_cast<uint16>(statics->_id))
				movement->_prevStatic = statics;

			if (nextId == static_cast<uint16>(statics->_id))
				movement->_nextStatic = statics;

			if (movement->_prevStatic && movement->_nextStatic)
				break;
		}

		// the last phase of the file is the end statics
		if (!movement->_phases.empty()) {
			delete movement->_phases.back();
			movement->_phases.pop_back();
		}

		movement->_phases.push_back(movement->_nextStatic);
		movement->updateCurrDynamicPhase();

		ani->_movements.push_back(movement);
	}

	if (ani->_objectFlags & 0x10000)
		ani->setFlags(ani->_flags | 4);

	if (!ani->_staticsList.empty())
		ani->_staticsId = static_cast<uint16>(ani->_staticsList[0]->_id);

	return ani;
}

} // End of anonymous namespace

// MessageQueue_ctorFromXml (4189E0): a command with sObject is a CObjstateCommand
MessageQueue *queueFromXml(GameVar *node) {
	MessageQueue *queue = new MessageQueue();

	queue->_title = varText(node, "title");
	queue->_id = static_cast<int16>(varInt(node, "iDataId"));
	queue->setFlags(varInt(node, "dwFlags"));
	queue->_parId = varInt(node, "iParentId");

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		if (!isNamed(child, "COMMAND"))
			continue;

		Command *command = commandFromXml(child, child->getAttrAsString("sObject") != nullptr);

		command->_excFlags |= 2;
		queue->addCommandToEnd(command);
	}

	return queue;
}

// Scene_ctorFromXml (4256F0): the NGI scene of a repository file
Popovich::PopScene *Scene_ctorFromXml(GameVar *node) {
	Popovich::PopScene *scene = new Popovich::PopScene();

	scene->_sceneName = varText(node, "title");
	scene->_sceneId = static_cast<int16>(varInt(node, "id"));
	scene->_lowDetailId = static_cast<int16>(varInt(node, "LowDetailId"));

	const int partsX = varInt(node, "nPartsX");
	const int partsY = varInt(node, "nPartsY");
	int width = 0;
	int height = 0;
	bool alpha = false;

	scene->setBigPictureGrid(partsX, partsY);

	for (int x = 0; x < partsX; x++) {
		int tileWidth = 0;

		height = 0;

		for (int y = 0; y < partsY; y++) {
			BigPicture *tile = new BigPicture(Common::Path(Popovich::genSceneAssetPath(scene->_sceneId, x + y * partsX)));

			scene->setBigPicture(tile, x, y);

			const Dims size = tile->getDimensions();

			tileWidth = size.x;
			height += size.y;

			const Bitmap *bitmap = tile->getPixelData();

			if (bitmap && (bitmap->_type == 0x43428888 || bitmap->_type == 0x43428008 || bitmap->_type == 0x43420888))
				alpha = true;
		}

		width += tileWidth;
	}

	// the picture of the size of the whole background, without pixels
	Bitmap *bitmap = new Bitmap();

	bitmap->_x = 0;
	bitmap->_y = 0;
	bitmap->_width = width;
	bitmap->_height = height;
	bitmap->_type = alpha ? 0x43428888 : 0x43420565;

	PictureObject *background = new PictureObject(bitmap);

	background->_picture->setFlag1(true);
	scene->_pictureObjects.insert_at(0, background);

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		if (isNamed(child, "PICTURE")) {
			scene->_pictureObjects.push_back(pictureFromXml(child, scene->_sceneId));
		} else if (isNamed(child, "ANI")) {
			AniObject *ani = aniFromXml(child, scene->_sceneId);

			ani->_sceneId = scene->_sceneId;
			scene->addStaticAni(ani, true);
		} else if (isNamed(child, "QUEUE")) {
			scene->_messageQueues.push_back(queueFromXml(child));
		} else if (isNamed(child, "DIALOGS")) {
			scene->_dialogs = new DialogController(child);
		}
	}

	if (!scene->_sounds)
		scene->_sounds = Popovich::SoundList_create();

	Popovich::SoundList_loadFromVar(scene->_sounds, scene->_sceneId, node);

	if (!scene->_dialogs)
		scene->_dialogs = new DialogController();

	GameVar *grids = node->getSubVarByName("GRIDOBJECTSLIST");

	if (grids)
		scene->_gridList.loadFromVar(grids);

	return scene;
}

// ---- CRepository ----

// Repository_load (48B460): the file of the repository, its pack and the scene
int CRepository::load() {
	if (_scene || _var)
		return 0;

	CProject *project = getProject();

	_var = Popovich::var_loadXml(Common::Path(_fileName), Common::Path(project->_headerFilename));

	if (!_var)
		return 0;

	// the pack %08i.nl of the repository (rsOpenLib), the library of the scene
	Popovich::openArchive(Popovich::genNlFileName(getId()));

	Common::Archive *lib = g_ngi->_currArchive;

	Popovich::PopScene *scene = Scene_ctorFromXml(_var);

	_scene = scene;
	scene->setLibHandle(lib);

	loadMovements(_var->getSubVarByName("DXMOVEMENTS"));

	return 1;
}

// Repository_findAniObject (48B770)
AniObject *CRepository::findAniObject(int id) {
	if (!_scene)
		load();

	if (!_scene)
		return nullptr;

	AniObject *result = nullptr;

	for (uint i = 0; i < _scene->_aniObjects.size(); i++) {
		if (static_cast<uint16>(_scene->_aniObjects[i]->_id) == id) {
			result = _scene->_aniObjects[i];

			break;
		}
	}

	return result;
}

// Repository_findBitmap (48B7C0): the texture of the picture with the id
Texture *CRepository::findBitmap(int id) {
	if (!_scene)
		load();

	if (!_scene)
		return nullptr;

	for (uint i = 0; i < _scene->_pictureObjects.size(); i++) {
		if (static_cast<uint16>(_scene->_pictureObjects[i]->_id) == id)
			return _scene->_pictureObjects[i]->_picture;
	}

	return nullptr;
}

// Repository_getTexture (48B6D0): a texture around the bitmap of the picture (a copy)
Texture *CRepository::getTexture(int id) {
	Texture *source = findBitmap(id);

	if (!source)
		return nullptr;

	const Bitmap *bitmap = source->getPixelData();

	if (!bitmap)
		return nullptr;

	Texture *texture = new Texture(new Bitmap(*bitmap));

	texture->setFlag1(false);

	return texture;
}

// Repository_createAniObject (48B620)
AniObject *CRepository::createAniObject(int id) {
	AniObject *source = findAniObject(id);

	if (!source)
		return nullptr;

	source->loadMovements();

	AniObject *ani = new AniObject(source);

	ani->setFlags(ani->_flags | 4);

	if (!ani->_staticsList.empty())
		ani->_staticsId = static_cast<uint16>(ani->_staticsList[0]->_id);

	return ani;
}

// Repository_resetDialogParts (48B840)
void CRepository::resetDialogParts() {
	if (!_scene || !_scene->_dialogs)
		return;

	const Common::Array<DialogPart *> &parts = _scene->_dialogs->getPartList();

	for (uint i = 0; i < parts.size(); i++)
		parts[i]->resetCurItem();
}

// Repository_getDialogPart (48B810)
DialogPart *CRepository::getDialogPart(int id) {
	// guard: the original reads the scene and its controller without a test
	if (!_scene || !_scene->_dialogs)
		return nullptr;

	DialogPart *part = _scene->_dialogs->getPart(id);

	if (!part || (int)part->_id != id)
		return nullptr;

	return part;
}

// Repository_loadFile (48B880): a file of the pack of the repository, null when it is not there
byte *CRepository::loadFile(const char *name, int *size) {
	Common::String path = Common::String::format("%08i\\%s", getId(), name);

	// the .nl pack of the repository is the library of the scene (getFileInfo, rsLoad)
	Common::Archive *lib = _scene ? _scene->_lib : nullptr;
	Common::SeekableReadStream *stream = nullptr;

	if (lib)
		stream = lib->createReadStreamForMember(Common::Path(name));

	if (!stream)
		stream = SearchMan.createReadStreamForMember(Common::Path(path));

	if (!stream) {
		if (size)
			*size = 0;

		return nullptr;
	}

	const int length = (int)stream->size();
	byte *data = (byte *)malloc(length ? length : 1);

	stream->read(data, length);
	delete stream;

	if (size)
		*size = length;

	return data;
}

// Repository_copyMovement (48B960): the movement with the id is copied into dest
bool CRepository::copyMovement(int id, CDxMovement *dest) {
	for (uint i = 0; i < _movements.size(); i++) {
		CDxMovement *movement = _movements[i];

		if (movement->getId() != id)
			continue;

		if (!movement->ensureTextures())
			return false;

		dest->copyFrom(*movement);

		for (uint k = 0; k < movement->_phases.size(); k++)
			movement->_phases[k]->release();

		return true;
	}

	return false;
}

// Repository_loadMovements (48B9D0): a CDxMovement per child of the DXMOVEMENTS node
void CRepository::loadMovements(GameVar *node) {
	if (!node)
		return;

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		CDxMovement *movement = new CDxMovement();

		movement->serialize(child, 0, 1);
		_movements.push_back(movement);
	}
}

// findTextureById (48BA70): the project repository first, then every loaded repository
Texture *findTextureById(int id) {
	CProject *project = getProject();
	Texture *texture = nullptr;

	if (project->_currentRepo) {
		texture = project->_currentRepo->getTexture(id);

		if (texture)
			return texture;
	}

	for (uint i = 0; i < project->_repos.size(); i++) {
		CRepository *repo = project->getScene(i);

		if (repo->isLoaded())
			texture = repo->getTexture(id);

		if (texture)
			return texture;
	}

	return nullptr;
}

// loadRepositoryFile (48BB00, vladimir 4A2340): the current repository, else a loaded one
byte *loadRepositoryFile(const char *name, int *size) {
	CProject *project = getProject();
	byte *data = nullptr;

	if (project->_currentRepo) {
		data = project->_currentRepo->loadFile(name, size);

		if (data)
			return data;
	}

	// vladimir (4A2340): the repository of the current scene comes before the loaded ones
	if (g_ngi->_gameVersion >= 200605) {
		CRepository *sceneRepo = Project_getCurrentSceneRepo(project);

		if (sceneRepo) {
			data = sceneRepo->loadFile(name, size);

			if (data)
				return data;
		}
	}

	for (uint i = 0; i < project->_repos.size(); i++) {
		CRepository *repo = project->getScene(i);

		if (repo->isLoaded())
			data = repo->loadFile(name, size);

		if (data)
			return data;
	}

	return nullptr;
}

void freeRepositoryFile(byte *data) {
	free(data);
}

// Repository_getTexture of the pictures (CAwPicture_vf16 45D840): project repository, else scene
Texture *lrGetTexture(int id) {
	CProject *project = getProject();
	Texture *texture = project->_currentRepo ? project->_currentRepo->getTexture(id) : nullptr;

	if (texture)
		return texture;

	CRepository *repo = Project_getCurrentSceneRepo(project);

	return repo ? repo->getTexture(id) : nullptr;
}

// CAnimatedObject_vf16 (461AF0)
AniObject *lrCreateAniObject(int id) {
	CProject *project = getProject();
	AniObject *ani = project->_currentRepo ? project->_currentRepo->createAniObject(id) : nullptr;

	if (ani)
		return ani;

	CRepository *repo = Project_getCurrentSceneRepo(project);

	return repo ? repo->createAniObject(id) : nullptr;
}

// CDxAnimatedObject_vf16 (4622C0)
bool lrCopyMovement(int id, CDxMovement *dest) {
	CRepository *repo = getProject()->_currentRepo;

	return repo && repo->copyMovement(id, dest);
}

Texture *Repository_getTexture(CRepository *repo, int id) {
	return repo ? repo->getTexture(id) : nullptr;
}

} // End of namespace Lostpilots

} // End of namespace NGI
