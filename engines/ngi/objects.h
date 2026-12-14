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

#ifndef NGI_OBJECTS_H
#define NGI_OBJECTS_H

#include "common/hashmap.h"
#include "common/ptr.h"
#include "ngi/utils.h"

namespace NGI {

class MessageQueue;
class Scene;
class SceneTag;
class SceneTagList;
class XmlNode;

class ObjectIdList {
public:
	bool load(const Common::Path &path);
	bool findId(const Common::String &symbol, uint32 &id) const;
	/** CIDList::FindId: the id of the symbol, 0 (and a log line) for an unknown one */
	uint32 find(const char *symbol) const;
	Common::String findName(uint32 id) const;

private:
	Common::HashMap<Common::String, uint32> _ids;
};

struct PicAniInfo {
	uint32 type;
	int objectId;
	int16 padding6;
	int32 copyId;
	int16 sceneId;
	int16 paddingE;
	int32 ox;
	int32 oy;
	int32 priority;
	int16 staticsId;
	int16 movementId;
	int16 curFrame;
	int16 flags;
	int32 objectFlags;
	int32 targetFrame;

	bool load(MfcArchive &file);
	void save(MfcArchive &file);
	void print();

	PicAniInfo() { memset(this, 0, sizeof(PicAniInfo)); }
};
typedef Common::Array<PicAniInfo> PicAniInfoList;

union VarValue {
	float floatValue;
	int32 intValue;
	char *stringValue;
};

class GameVar : public CObject {
 public:
	GameVar *_nextVarObj;
	GameVar *_prevVarObj;
	GameVar *_parentVarObj;
	GameVar *_subVars;
	GameVar *_firstChild;
	Common::String _varName;
	VarValue _value;
	int _varType;
	/** lostpilots: the object that serialize made of the node (+36 of the 0x28 byte node) */
	void *_serializable = nullptr;

 public:
	GameVar();
	~GameVar() override;

	bool load(MfcArchive &file) override;
	void save(MfcArchive &file) override;
	GameVar *getSubVarByName(const Common::String &name);
	bool setSubVarAsInt(const Common::String &name, int value);
	int getSubVarAsInt(const Common::String &name);
	GameVar *addSubVarAsInt(const Common::String &name, int value);
	bool addSubVar(GameVar *subvar);
	int getSubVarsCount();
	GameVar *getSubVarByIndex(int idx);

	// The attribute list of a node of the .var tree (pilot7): _firstChild, the children are _subVars.
	// The caller tests the node (pilot7/framework.h has null safe wrappers)
	GameVar *getChildByAttrString(const char *name, const char *value);
	GameVar *getChildByAttrInt(const char *name, int value);
	GameVar *getAttr(const char *name);
	int getAttrAsInt(const char *name);
	double getAttrAsFloat(const char *name);
	const char *getAttrAsString(const char *name);
	bool addAttr(GameVar *attr);
	bool setAttrAsInt(const char *name, int value);
	bool setAttrAsString(const char *name, const char *value);
};

class GameProject : public CObject {
 public:
	int _field_4;
	Common::String _headerFilename;
	Common::ScopedPtr<SceneTagList> _sceneTagList;
	ObjectIdList _objectIds;
	Common::HashMap<Common::Path, Common::Point, Common::Path::Hash> _textureSizes;
	int _field_10;
	/** PROJECT create_inv (CGame::CreateContent): the inventory scene is made from inventory.xml */
	bool _createInventory = true;
	/** create_waitscreen of the project: the scene SC_LDR of sc_waitscreen.xml (the Android build) */
	bool _createWaitScreen = true;
	/** the window attributes of CGame::Create (FDD50) */
	int _width = 800;
	int _height = 600;
	int _screenWidth = 0;
	int _screenHeight = 0;
	bool _fullscreen = false;
	bool _trueFullscreen = false;
	/** 1 for adjust "width", else 2 */
	int _adjust = 2;
	float _maxKoef = 2.0f;
	float _minKoef = 0.0f;
	Common::String _title;
	/** PROJECT start (CGame +84) and entrance (+88): where the game starts */
	int _startSceneId = 0;
	int _startEntranceId = 0;
	/** PROJECT dbg_font (CGame::CreateContent): the font of CDebugger */
	Common::String _debugFont;
	/** FullPipe.xml (CGame +128), kept for CGame::CreateContent */
	XmlNode *_document = nullptr;

 public:
	GameProject();
	~GameProject() override;
	/** CGame::Create (FDD50): the window attributes, read only */
	void initFromDocument(const XmlNode &project);
	/** CGame::CreateContent (FD88C): the children of PROJECT, then start and entrance */
	void createContent(const XmlNode &project);
	/** CGame::LoadInteractions (FE778): interactions.xml, the INTERACTION nodes go to their scenes */
	bool loadInteractions(const Common::Path &path);
	bool load(MfcArchive &file) override;
	/** CGame::FindScene (FD030): the scene of the tag, a shell until CGame::OnShow made its content */
	Scene *findScene(int sceneId);
	/** The scene if its content is initialised */
	Scene *findLoadedScene(int sceneId);
	SceneTag *findSceneTag(int sceneId);
};

} // End of namespace NGI

#endif /* NGI_OBJECTS_H */
