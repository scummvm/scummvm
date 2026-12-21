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

#include "ngi/utils.h"
#include "ngi/statics.h"
#include "ngi/gameloader.h"
#include "ngi/motion.h"
#include "ngi/xmlnode.h"
#include "ngi/adv/fullpipe/mobile/statemanager.h"

namespace NGI {

bool MotionController::load(MfcArchive &file) {
	// Is originally empty	file.readClass();

	debugC(5, kDebugLoading, "MotionController::load()");

	return true;
}

void MotionController::lockLink(const char *linkName, bool enable) {
	if (g_ngi->_gameVersion >= 201501) {
		// LockLink takes the FIRST link of the title (CMovGraphLink::Lock, 0x20000000);
		// scenes 6, 11, 20 and 35 have duplicate titles
		if (MovGraphLink *lnk = getGraphLink(linkName)) {
			if (enable)
				lnk->_flags |= 0x20000000;
			else
				lnk->_flags &= 0xDFFFFFFF;
		}
		return;
	}

	if (_objtype != kObjTypeMctlCompound)
		return;

	MctlCompound *obj = static_cast<MctlCompound *>(this);

	for (uint i = 0;  i < obj->getNumChildren(); i++) {
		MotionController *con = obj->getChild(i);

		if (con->_objtype == kObjTypeMovGraph) {
			MovGraph *gr = static_cast<MovGraph *>(con);

			for (MovGraph::LinkList::iterator l = gr->_links.begin(); l != gr->_links.end(); ++l) {
				assert((*l)->_objtype == kObjTypeMovGraphLink);

				MovGraphLink *lnk = static_cast<MovGraphLink *>(*l);

				if (lnk->_title == linkName) {
					if (enable)
						lnk->_flags |= 0x20000000;
					else
						lnk->_flags &= 0xDFFFFFFF;
				}
			}
		}
	}
}

// CMctlCompound::GetGraphLink (1A97E6): the first link of the title in the children in order
MovGraphLink *MctlCompound::getGraphLink(const char *name) {
	debugC(4, kDebugPathfinding, "MctlCompound::getGraphLink(%s)", transCyrillic(name));

	for (uint i = 0; i < getNumChildren(); i++) {
		if (MovGraphLink *link = getChild(i)->getGraphLink(name))
			return link;
	}

	return nullptr;
}

// CMctlGraph::GetGraphLink (1AA2B6)
MovGraphLink *MovGraph::getGraphLink(const char *name) {
	debugC(4, kDebugPathfinding, "MovGraph::getGraphLink(%s)", transCyrillic(name));

	for (LinkList::iterator l = _links.begin(); l != _links.end(); ++l) {
		assert((*l)->_objtype == kObjTypeMovGraphLink);

		MovGraphLink *lnk = static_cast<MovGraphLink *>(*l);

		if (lnk->_title == name)
			return lnk;
	}

	return nullptr;
}

// CMctlCompound::GetNearestPoint (1A9580): nearest of the graph points, (-1, -1) when none
Vector2 MctlCompound::getNearestWalkPoint(float x, float y) {
	Vector2 best;
	best.x = -1.0f;
	best.y = -1.0f;
	float bestDistance = 0.0f;
	for (MctlItem *item : _motionControllers) {
		// crash guard (D1030): the original calls the controller without a test
		if (!item->_motionControllerObj)
			continue;
		const Vector2 point = item->_motionControllerObj->getNearestWalkPoint(x, y);
		if (point.x == -1.0f || point.y == -1.0f)
			continue;
		const float distance = (x - point.x) * (x - point.x) + (y - point.y) * (y - point.y);
		if ((best.x == -1.0f && best.y == -1.0f) || distance < bestDistance) {
			best = point;
			bestDistance = distance;
		}
	}
	return best;
}

// CMctlCompound::CMctlCompound (1A9F18)
MctlCompound::MctlCompound(const XmlNode &node, Scene *scene) : MotionController(node, scene) {
	_objtype = kObjTypeMctlCompound;

	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() != "MCTL_ITEM")
			continue;

		const XmlNode &itemNode = node[i];
		MctlItem *item = new MctlItem();

		for (uint j = 0; j < itemNode.childCount(); j++) {
			const XmlNode &child = itemNode[j];

			if (child.name() == "MCTL_GRAPH") {
				item->_motionControllerObj.reset(new MctlGraph(child, _scene));
			} else if (child.name() == "MOTION_POINT") {
				// no MOTION_POINT in the data of any build
				MctlConnectionPoint *point = new MctlConnectionPoint();
				point->_x = child.attrFloat("x", 0.0f);
				point->_y = child.attrFloat("y", 0.0f);
				point->_flags = child.attrInt("flags", 0);
				point->_static = child.attrInt("static", 0);
				point->_mirror = child.attrBool("mirror", false);
				point->_motionControllerObj = item->_motionControllerObj.get();
				item->_connectionPoints.push_back(point);
			} else if (child.name() == "REACT_POLYGONAL") {
				item->_movGraphReactObj.reset(new ReactPolygonal(child));
			} else if (child.name() == "REACT_PARALLEL") {
				item->_movGraphReactObj.reset(new ReactParallel(child));
			} else if (child.name() == "REACT_ELLIPTIC") {
				item->_movGraphReactObj.reset(new ReactElliptic(child));
			}
		}

		item->_ofsX = itemNode.attrFloat("ofsX", 0.0f);
		item->_ofsY = itemNode.attrFloat("ofsY", 0.0f);
		item->_ofsZ = itemNode.attrFloat("ofsZ", 0.0f);
		_motionControllers.push_back(item);
	}
}

MctlCompound::~MctlCompound() {
	Common::for_each(_motionControllers.begin(), _motionControllers.end(), Common::DefaultDeleter<MctlItem>());
}

bool MctlCompound::checkPoint(float x, float y) {
	for (MctlItem *item : _motionControllers) {
		if (item->_movGraphReactObj && item->_movGraphReactObj->hitTest(x, y))
			return item->_motionControllerObj->checkPoint(x, y);
	}
	return false;
}

bool MctlCompound::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "MctlCompound::load()");

	int count = file.readUint32LE();

	debugC(6, kDebugLoading, "MctlCompound::count = %d", count);

	for (int i = 0; i < count; i++) {
		debugC(6, kDebugLoading, "CompoundArray[%d]", i);
		MctlItem *obj = new MctlItem();

		obj->_motionControllerObj.reset(file.readClass<MotionController>());

		int count1 = file.readUint32LE();

		debugC(6, kDebugLoading, "ConnectionPoint::count: %d", count1);
		for (int j = 0; j < count1; j++) {
			debugC(6, kDebugLoading, "ConnectionPoint[%d]", j);
			MctlConnectionPoint *obj1 = file.readClass<MctlConnectionPoint>();

			obj->_connectionPoints.push_back(obj1);
		}

		obj->_ofsX = file.readSint32LE();
		obj->_ofsY = file.readSint32LE();

		debugC(6, kDebugLoading, "graphReact");
		obj->_movGraphReactObj.reset(file.readClass<MovGraphReact>());

		_motionControllers.push_back(obj);
	}

	return true;
}

void MctlCompound::attachObject(AniObject *obj) {
	debugC(4, kDebugPathfinding, "MctlCompound::attachObject(*%d)", obj->_id);

	for (uint i = 0; i < _motionControllers.size(); i++)
		_motionControllers[i]->_motionControllerObj->attachObject(obj);
}

int MctlCompound::detachObject(AniObject *obj) {
	debugC(4, kDebugPathfinding, "MctlCompound::detachObject(*%d)", obj->_id);

	for (uint i = 0; i < _motionControllers.size(); i++)
		_motionControllers[i]->_motionControllerObj->detachObject(obj);

	return 1;
}

void MctlCompound::initMctlGraph() {
	if (_objtype != kObjTypeMctlCompound)
		return;

	debugC(4, kDebugPathfinding, "MctlCompound::initMctlGraph()");

	for (uint i = 0; i < _motionControllers.size(); i++) {
		if (_motionControllers[i]->_motionControllerObj->_objtype != kObjTypeMovGraph)
			continue;

		MovGraph *gr = static_cast<MovGraph *>(_motionControllers[i]->_motionControllerObj.get());

		MctlGraph *newgr = new MctlGraph();

		newgr->_links = gr->_links;
		gr->_links.clear();
		newgr->_nodes = gr->_nodes;
		gr->_nodes.clear();

		_motionControllers[i]->_motionControllerObj.reset(newgr);
	}
}

void MctlCompound::detachAllObjects() {
	debugC(4, kDebugPathfinding, "MctlCompound::detachAllObjects()");

	for (uint i = 0; i < _motionControllers.size(); i++)
		_motionControllers[i]->_motionControllerObj->detachAllObjects();
}

MessageQueue *MctlCompound::startMove(AniObject *ani, float x, float y, int fuzzyMatch, int staticsId, bool mirror) {
	const int sourceX = static_cast<int>(x);
	const int sourceY = static_cast<int>(y);
	const bool android = g_ngi->_gameVersion >= 201501;
	int idx = -1;
	int sourceIdx = -1;

	debugC(4, kDebugPathfinding, "MctlCompound::startMove(*%d, %d, %d, %d, %d)", (ani ? ani->_id : -1), sourceX, sourceY, fuzzyMatch, staticsId);

	if (!ani)
		return nullptr;

	// CMctlCompound::StartMove (1A9C2A) tests the center of the object and the float target
	float startX = ani->pivotX();
	float startY = ani->pivotY();
	if (android) {
		const Vector2 center = ani->getCenterF();
		startX = center.x;
		startY = center.y;
	}

	for (uint i = 0; i < _motionControllers.size(); i++) {
		if (_motionControllers[i]->_movGraphReactObj) {
			if (_motionControllers[i]->_movGraphReactObj->hitTest(startX, startY)) {
				idx = i;
				break;
			}
		}
	}

	for (uint i = 0; i < _motionControllers.size(); i++) {
		if (_motionControllers[i]->_movGraphReactObj) {
			if (_motionControllers[i]->_movGraphReactObj->hitTest(android ? x : sourceX, android ? y : sourceY)) {
				sourceIdx = i;
				break;
			}
		}
	}

	if (idx == -1)
		return nullptr;

	if (sourceIdx == -1)
		return nullptr;

	debugC(1, kDebugPathfinding, "WWW 2");
	if (idx == sourceIdx)
		return _motionControllers[idx]->_motionControllerObj->startMove(ani, x, y, fuzzyMatch, staticsId, mirror);

	double dist;
	if (android) {
		// no walk to the target after the connection; the XML loader gives a point no queue
		// (no compound of the data has two controllers)
		const Vector2 pos = ani->getPositionF();
		MctlConnectionPoint *point = getNextPoint(pos.x, pos.y, idx, x, y, sourceIdx, &dist);
		if (!point)
			return nullptr;
		MessageQueue *queue = _motionControllers[idx]->_motionControllerObj->makeQueue(ani, point->_x, point->_y, 1, point->_static, mirror);
		if (!queue)
			return nullptr;
		for (uint i = 0; i < point->_messageQueueObj->getCount(); i++)
			queue->addCommandToEnd(new Command(point->_messageQueueObj->getCommandByIndex(i)));
		_scene->runQueueObject(queue, ani, 0);
		return queue;
	}
	MctlConnectionPoint *cp = getNextPoint(ani->pivotX(), ani->pivotY(), idx, sourceX, sourceY, sourceIdx, &dist);

	if (!cp)
		return nullptr;

	MessageQueue *mq = _motionControllers[idx]->_motionControllerObj->makeQueue(ani, cp->_x, cp->_y, 1, cp->_mirror);

	if (!mq)
		return nullptr;

	for (uint i = 0; i < cp->_messageQueueObj->getCount(); i++) {
		Command *ex = new Command(cp->_messageQueueObj->getCommandByIndex(i));

		ex->_excFlags |= 2;

		mq->addCommandToEnd(ex);
	}

	Command *ex = new Command(ani->_id, kCmdStartWalkTo, 0, sourceX, sourceY, 0, 1, 0, 0, 0);

	ex->_excFlags |= 2;
	ex->_invId = fuzzyMatch;
	ex->_param = ani->_copyId;

	mq->addCommandToEnd(ex);

	if (!mq->run(ani)) {
		delete mq;
		return nullptr;
	}

	return mq;
}

MessageQueue *MctlCompound::makeQueue(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror) {
	const int xpos = static_cast<int>(x);
	const int ypos = static_cast<int>(y);
	int match1 = -1;
	int match2 = -1;

	debugC(1, kDebugPathfinding, "MctlCompound::makeQueue(*%d, %d, %d, %d, %d)", (subj ? subj->_id : -1), xpos, ypos, fuzzyMatch, staticsId);

	if (!subj)
		return nullptr;

	// --debugflags=info: logged walks (scripts/ngi_play_actions.sh keeps them)
	debugC(1, kDebugInfo, "INFO t %u WALK of %d from %d,%d to %d,%d fuzzy %d statics %d", g_system->getMillis(), subj->_id, subj->pivotX(), subj->pivotY(), xpos, ypos, fuzzyMatch, staticsId);

	// CMctlCompound::MakeQueue (1A9B08) tests the center of the object and the float target
	const bool android = g_ngi->_gameVersion >= 201501;
	float startX = subj->pivotX();
	float startY = subj->pivotY();
	if (android) {
		const Vector2 center = subj->getCenterF();
		startX = center.x;
		startY = center.y;
	}

	for (uint i = 0; i < _motionControllers.size(); i++) {
		if (_motionControllers[i]->_movGraphReactObj) {
			if (_motionControllers[i]->_movGraphReactObj->hitTest(startX, startY)) {
				match1 = i;
				break;
			}
		}
	}

	if (match1 == -1) {
		debugC(1, kDebugInfo, "INFO t %u WALK refused: the start %d,%d is on no motion controller", g_system->getMillis(), subj->pivotX(), subj->pivotY());
		return nullptr;
	}

	for (uint i = 0; i < _motionControllers.size(); i++) {
		if (_motionControllers[i]->_movGraphReactObj) {
			if (_motionControllers[i]->_movGraphReactObj->hitTest(android ? x : xpos, android ? y : ypos)) {
				match2 = i;
				break;
			}
		}
	}

	if (match2 == -1) {
		debugC(1, kDebugInfo, "INFO t %u WALK refused: the target %d,%d is on no motion controller", g_system->getMillis(), xpos, ypos);
		return nullptr;
	}

	if (match1 == match2) {
		MessageQueue *queue = _motionControllers[match1]->_motionControllerObj->makeQueue(subj, x, y, fuzzyMatch, staticsId, mirror);
		debugC(1, kDebugInfo, "INFO t %u WALK %s", g_system->getMillis(), queue ? "queue made" : "refused: no path on the graph");
		return queue;
	}

	double dist;
	if (android) {
		// the walk ends at the connection point (no compound of the data has two controllers)
		const Vector2 pos = subj->getPositionF();
		MctlConnectionPoint *point = getNextPoint(pos.x, pos.y, match1, x, y, match2, &dist);
		if (!point)
			return nullptr;
		return _motionControllers[match1]->_motionControllerObj->makeQueue(subj, point->_x, point->_y, 1, point->_static, point->_mirror);
	}

	MctlConnectionPoint *closestP = getNextPoint(subj->pivotX(), subj->pivotY(), match1, xpos, ypos, match2, &dist);

	if (!closestP)
		return nullptr;

	MessageQueue *mq = _motionControllers[match1]->_motionControllerObj->makeQueue(subj, closestP->_x, closestP->_y, 1, closestP->_mirror);

	Command *ex;

	if (mq) {
		for (uint i = 0; i < closestP->_messageQueueObj->getCount(); i++) {
			ex = closestP->_messageQueueObj->getCommandByIndex(i)->createClone();
			ex->_excFlags |= 2;
			mq->addCommandToEnd(ex);
		}

		ex = new Command(subj->_id, kCmdStartWalkTo, 0, xpos, ypos, 0, 1, 0, 0, 0);

		ex->_invId = fuzzyMatch;
		ex->_param = subj->_copyId;
		ex->_excFlags |= 2;

		mq->addCommandToEnd(ex);
	}

	return mq;
}

AniHandler &sharedAniHandler(AniHandler &own) {
	return g_ngi->_gameVersion >= 201501 && g_ngi->_aniHandler ? *g_ngi->_aniHandler : own;
}

// the walk and ladder tables key on CGameObject +12 (id and copy) from 201501
static int tableKey(const VisibleObject *obj) {
	return g_ngi->_gameVersion >= 201501 ? static_cast<int>(obj->getKey()) : obj->_id;
}

MctlLadder::MctlLadder() {
	_objtype = kObjTypeMctlLadder;
	_stepX = 0;
	_x = 0;
	_stepY = 0;
	_y = 0;
	_z = 0;

	_entryOffsetX = 0;
	_entryOffsetY = 0;
}

// CMctlLadder::CMctlLadder (1ACCDC): the base keeps the scene, the type +16 is 3
MctlLadder::MctlLadder(Scene *scene) : MotionController(scene) {
	_objtype = kObjTypeMctlLadder;
	_x = 0;
	_y = 0;
	_z = 0;
	_stepX = 0;
	_stepY = 0;
	_entryOffsetX = 0;
	_entryOffsetY = 0;
}

MctlLadder::~MctlLadder() {
	// CMctlLadder::~CMctlLadder (1ACC98) frees the list only: the entries are vector values there,
	// their arrays stay (DetachAllObjects frees them)
	if (g_ngi->_gameVersion >= 201501) {
		for (LmctlAni *entry : _ladmovements)
			delete entry;
	} else {
		detachAllObjects();
	}
}

int MctlLadder::getCurrentStep(AniObject *man) {
	if (findIndex(man) < 0)
		return 0;

	double delta;

	// CMctlLadder::GetCurrentStep (1AD008): the height is the y of the center
	const float manY = g_ngi->_gameVersion >= 201501 ? man->getCenterF().y : (float)man->pivotY();

	if ((double)(float)(manY - (float)_y) / (double)_stepY < 0.0)
		delta = -0.5;
	else
		delta = 0.5;

	int res = (int)((double)(float)(manY - (float)_y) / (double)_stepY + delta);

	if (res < 0)
		return 0;

	return res;
}

void MctlLadder::attachObject(AniObject *obj) {
	debugC(4, kDebugPathfinding, "MctlLadder::attachObject(*%d)", obj->_id);

	if (findIndex(obj) < 0) {
		LmctlAni *movement = new LmctlAni;

		if (fillData(obj, movement)) {
			_aniHandler.attachObject(obj->_id);
			_ladmovements.push_back(movement);
		} else {
			delete movement->movementIds;
			delete[] movement->staticIds;
			delete movement;
		}
	}
}

// CMctlLadder::FindIndex (1ACD5C)
int MctlLadder::findIndex(AniObject *obj) {
	const int key = tableKey(obj);
	for (uint i = 0; i < _ladmovements.size(); i++)
		if (_ladmovements[i]->aniId == key)
			return i;

	return -1;
}

bool MctlLadder::fillData(AniObject *ani, LmctlAni *movement) {
	debugC(4, kDebugPathfinding, "MctlLadder::fillData(*%d, ...)", ani->_id);
	movement->movementIds = nullptr;
	movement->staticIds = nullptr;

	// CMctlLadder::FillData (1ACDAC) reads data.xml, the Windows games their GameVar
	const bool xml = g_ngi->_gameVersion >= 201501;
	const XmlNode *node = nullptr;
	GameVar *l = nullptr;
	if (xml) {
		const XmlNode &root = g_ngi->_stateManager->getRootData(g_ngi->_gameProject->_objectIds.findName(static_cast<uint16>(ani->_id)).c_str());
		if (!root.checkChild("Test_Ladder"))
			return false;
		node = &root.child("Test_Ladder");
	} else {
		GameVar *var = g_ngi->getGameLoaderGameVar()->getSubVarByName(ani->getName());
		l = var ? var->getSubVarByName("Test_Ladder") : nullptr;
		if (!l)
			return false;
	}

	movement->staticIdCount = 6;
	movement->movementIds = new MctlLadderMovementVars;
	movement->staticIds = new int[movement->staticIdCount];

	const XmlNode *direction = nullptr;
	GameVar *v = nullptr;
	auto moveId = [&](const char *name) { return xml ? direction->attrInt(name, 0) : v->getSubVarAsInt(name); };

	if (xml) {
		if (!node->checkChild("Up"))
			return false;
		direction = &node->child("Up");
	} else {
		v = l->getSubVarByName("Up");
		if (!v)
			return false;
	}

	movement->movementIds->upStartId = moveId("Start");
	movement->movementIds->upGoId = moveId("Go");
	movement->movementIds->upStopId = moveId("Stop");

	movement->staticIds[0] = ani->getMovement(movement->movementIds->upStartId)->_prevStatic->_id;
	movement->staticIds[2] = ani->getMovement(movement->movementIds->upGoId)->_prevStatic->_id;

	if (xml) {
		if (!node->checkChild("Down"))
			return false;
		direction = &node->child("Down");
	} else {
		v = l->getSubVarByName("Down");
		if (!v)
			return false;
	}

	movement->movementIds->downStartId = moveId("Start");
	movement->movementIds->downGoId = moveId("Go");
	movement->movementIds->downStopId = moveId("Stop");

	movement->staticIds[1] = ani->getMovement(movement->movementIds->downStartId)->_prevStatic->_id;
	movement->staticIds[3] = ani->getMovement(movement->movementIds->downGoId)->_prevStatic->_id;

	movement->aniId = tableKey(ani);

	return true;
}

void MctlLadder::detachAllObjects() {
	debugC(4, kDebugPathfinding, "MctlLadder::detachAllObjects()");

	_aniHandler.detachAllObjects();
	freeMovements();
}

void MctlLadder::freeMovements() {
	for (uint i = 0; i < _ladmovements.size(); i++) {
		delete _ladmovements[i]->movementIds;
		delete[] _ladmovements[i]->staticIds;
	}

	_ladmovements.clear();
}

MessageQueue *MctlLadder::startMove(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror) {
	debugC(4, kDebugPathfinding, "MctlLadder::startMove(*%d, %g, %g, %d, %d)", (subj ? subj->_id : -1), x, y, fuzzyMatch, staticsId);

	MessageQueue *mq = makeQueue(subj, x, y, fuzzyMatch, staticsId, mirror);

	if (g_ngi->_gameVersion >= 201501) {
		// CMctlLadder::StartMove (1ACC56): never interrupted
		// the Windows scene code makes ladders without a scene (D02)
		if (mq)
			(_scene ? _scene : g_ngi->getCurrentScene())->runQueue(mq, 2, true);
		return mq;
	}

	if (mq) {
		if (mq->run(subj))
			return mq;
	}

	return nullptr;
}

MessageQueue *MctlLadder::makeQueue(AniObject *ani, float x, float y, int fuzzyMatch, int staticsId, bool mirror) {
	debugC(1, kDebugPathfinding, "MctlLadder::makeQueue(*%d, %g, %g, %d, %d)", (ani ? ani->_id : -1), x, y, fuzzyMatch, staticsId);

	int pos = findIndex(ani);

	if (pos < 0)
		return nullptr;

	const bool revised = g_ngi->_gameVersion >= 201501;
	static bool reported = false;
	if (revised && !reported) {
		reported = true;
		warning("STUB/untested: CMctlLadder::MakeQueue / StartMove (the ladder of scene 4): played up and down from the foot, from ST_MAN_STANDLADDER and from the idle ST_MAN_LADDERDOWN with the scene 4 controller running the scene; not played: the cases of the idle statics ST_MAN_GOLADDER / ST_MAN_GOLADDERD and a call while a movement runs");
	}
	// CMctlLadder::MakeQueue (1AD110): every height is the y of the center of the object
	const float aniY = revised ? ani->getCenterF().y : (float)ani->pivotY();
	double dh = _stepY;
	double corr = (double)(float)(aniY - (float)_y) / dh;
	int dl = (int)(corr + (corr < 0.0 ? -0.5 : 0.5));

	const float targetY = revised ? y : (float)static_cast<int>(y);
	corr = (double)(float)(targetY - _y) / dh;
	int dl2 = (int)(corr + (corr < 0.0 ? -0.5 : 0.5));

	const float normx = (float)dl2 * _stepX + _x;
	const float normy = _y + _stepY * (float)dl2;

	if (dl == dl2 || dl2 < 0)
		return nullptr;

	int direction = (normy - aniY) < 0.0f ? 0 : 1;

	MakeQueueStruct mkQueue;
	PicAniInfo picinfo;
	MessageQueue *mq;
	Command *ex;

	if (ani->currMovement()) {

		if (revised) {
			// CMctlLadder::MakeQueue: StopMovement(false) again for the ladder step, no restore
			ani->stopMovement(false);
			return makeQueue(ani, normx, normy, fuzzyMatch, staticsId, mirror);
		} else {
			ani->getPicAniInfo(picinfo);

			int ox = ani->pivotX();
			int oy = ani->pivotY();

			const Common::Point point = ani->currMovement()->getMovementSize(1, ani->_targetFrame);
			ani->setCurStatics(ani->currMovement()->_nextStatic);
			ani->setCurMovement(nullptr);
			ani->setPos(point.x + ox, point.y + oy);
		}

		mq = makeQueue(ani, normx, normy, fuzzyMatch, staticsId);

		ani->setPicAniInfo(picinfo);

		return mq;
	}

	if (ani->currStatics()->_id == _ladmovements[pos]->staticIds[0]) {
		mkQueue.ani = ani;

		if (staticsId)
			mkQueue.staticsId2 = staticsId;
		else
			mkQueue.staticsId2 = _ladmovements[pos]->staticIds[direction];

		mkQueue.x1 = normx;
		mkQueue.y1 = normy;
		mkQueue.destZ = _z;
		mkQueue.flags = 14;
		mkQueue.movementId = direction ? _ladmovements[pos]->movementIds->downGoId : _ladmovements[pos]->movementIds->upGoId;

		return _aniHandler.makeRunQueue(&mkQueue);
	}

	if (ani->currStatics()->_id == _ladmovements[pos]->staticIds[2]) {
		if (!direction) {
			mkQueue.ani = ani;

			if (staticsId)
				mkQueue.staticsId2 = staticsId;
			else
				mkQueue.staticsId2 = _ladmovements[pos]->staticIds[0];

			mkQueue.x1 = normx;
			mkQueue.y1 = normy;
			mkQueue.destZ = _z;
			mkQueue.flags = 14;
			mkQueue.movementId = _ladmovements[pos]->movementIds->upGoId;

			return _aniHandler.makeRunQueue(&mkQueue);
		}

		// CMctlLadder::MakeQueue reads +40, +44 (top left), not the center
		Vector2 topLeft = ani->getPositionF();
		if (!revised) {
			topLeft.x = ani->pivotX();
			topLeft.y = ani->pivotY();
		}

		Movement *upStop = ani->getMovement(_ladmovements[pos]->movementIds->upStopId);
		// CMovement::GetMovementSize
		Vector2 size;
		if (revised) {
			size = upStop->getCenterMovementSizeF(0, -1);
		} else {
			const Common::Point point = upStop->getMovementSize(0, -1);
			size.x = point.x;
			size.y = point.y;
		}

		mkQueue.ani = ani;

		if (staticsId)
			mkQueue.staticsId2 = staticsId;
		else
			mkQueue.staticsId2 = _ladmovements[pos]->staticIds[1];

		mkQueue.destZ = _z;
		mkQueue.x1 = normx;
		mkQueue.y1 = normy;
		mkQueue.y2 = topLeft.y + size.y;
		mkQueue.x2 = topLeft.x + size.x;
		mkQueue.flags = 63;
		mkQueue.staticsId1 = _ladmovements[pos]->staticIds[0];
		mkQueue.movementId = _ladmovements[pos]->movementIds->downGoId;

		mq = _aniHandler.makeRunQueue(&mkQueue);

		ex = new Command(ani->_id, kCmdStartMovement, _ladmovements[pos]->movementIds->upStopId, 0, 0, 0, 1, 0, 0, 0);
		ex->_param = ani->_copyId;
		ex->setMovementParams(ani->_id, _ladmovements[pos]->movementIds->upStopId, ani->_copyId, false, false, false, -1, -1);
		ex->_excFlags |= 2;
		if (revised)
			ex->_wait = 1; // CCommand(START_MOVEMENT, wait 1)

		mq->addCommand(0, ex);

		return mq;
	}

	if (ani->currStatics()->_id != _ladmovements[pos]->staticIds[3]) {
		mq = _aniHandler.makeQueue(ani, _ladmovements[pos]->staticIds[0], 0, nullptr, nullptr);

		if (!mq)
			return nullptr;

		if (revised) {
			// ladder statics: StopMovement(false), SetStatic(statics, 0), step queue, MergeQueue, restore
			ani->stopMovement(false);
			const Vector2 center = ani->getCenterF();
			const int oldStatics = ani->getStaticsId();
			ani->setStatic(_ladmovements[pos]->staticIds[0], false);
			MessageQueue *next = makeQueue(ani, normx, normy, fuzzyMatch, staticsId, mirror);
			if (next)
				mq->mergeQueue(next);
			ani->setStatic(oldStatics, false);
			ani->setCenterF(center.x, center.y);
			return mq;
		}

		ani->getPicAniInfo(picinfo);

		int nx = ani->pivotX();
		int ny = ani->pivotY();

		const Vector2 size = _aniHandler.getTransitionSize(ani->_id, ani->currStatics()->_id, _ladmovements[pos]->staticIds[0]);

		nx += static_cast<int>(size.x);
		ny += static_cast<int>(size.y);

		ani->setCurStatics(ani->getStatic(_ladmovements[pos]->staticIds[0]));
		ani->setCurMovement(nullptr);
		ani->setPos(nx, ny);

		MessageQueue *newmq = makeQueue(ani, normx, normy, fuzzyMatch, staticsId);

		mq->mergeQueue(newmq);

		delete newmq;

		ani->setPicAniInfo(picinfo);

		return mq;
	}

	if (!direction) {
		// +40, +44
		Vector2 topLeft = ani->getPositionF();
		if (!revised) {
			topLeft.x = ani->pivotX();
			topLeft.y = ani->pivotY();
		}

		Movement *downStop = ani->getMovement(_ladmovements[pos]->movementIds->downStopId);
		Vector2 size;
		if (revised) {
			size = downStop->getCenterMovementSizeF(0, -1);
		} else {
			const Common::Point point = downStop->getMovementSize(0, -1);
			size.x = point.x;
			size.y = point.y;
		}

		mkQueue.ani = ani;
		if (staticsId)
			mkQueue.staticsId2 = staticsId;
		else
			mkQueue.staticsId2 = _ladmovements[pos]->staticIds[0];

		mkQueue.destZ = _z;
		mkQueue.x1 = normx;
		mkQueue.y1 = normy;
		mkQueue.y2 = topLeft.y + size.y;
		mkQueue.x2 = topLeft.x + size.x;
		mkQueue.flags = 63;
		mkQueue.staticsId1 = _ladmovements[pos]->staticIds[1];
		mkQueue.movementId = _ladmovements[pos]->movementIds->upGoId;

		mq = _aniHandler.makeRunQueue(&mkQueue);

		ex = new Command(ani->_id, kCmdStartMovement, _ladmovements[pos]->movementIds->downStopId, 0, 0, 0, 1, 0, 0, 0);
		ex->_param = ani->_copyId;
		ex->setMovementParams(ani->_id, _ladmovements[pos]->movementIds->downStopId, ani->_copyId, false, false, false, -1, -1);
		ex->_excFlags |= 2;
		if (revised)
			ex->_wait = 1; // CCommand(START_MOVEMENT, wait 1)

		mq->addCommand(0, ex);

		return mq;
	}


	mkQueue.ani = ani;

	if (staticsId)
		mkQueue.staticsId2 = staticsId;
	else
		mkQueue.staticsId2 = _ladmovements[pos]->staticIds[1];

	mkQueue.x1 = normx;
	mkQueue.y1 = normy;
	mkQueue.destZ = _z;
	mkQueue.flags = 14;
	mkQueue.movementId = _ladmovements[pos]->movementIds->downGoId;

	return _aniHandler.makeRunQueue(&mkQueue);
}

MessageQueue *MctlLadder::makeQueue(AniObject *ani, int off) {
	return makeQueue(ani, _x + off * _stepX, _y + off * _stepY, 1, 0);
}

// CMctlLadder::MakeQueue(CAniObject *, int, uint, uint) (1AD5E8): queue from step `from` to `to`
MessageQueue *MctlLadder::makeQueue(AniObject *ani, int index, int from, int to) {
	// no caller in the original
	if (from == to)
		return nullptr;

	// direction index: (to >> 31 logical) + (from >= to unsigned) + (from >> 31 arithmetic)
	const uint uFrom = (uint)from;
	const uint uTo = (uint)to;
	const int dir = (int)(uTo >> 31) + (uFrom >= uTo ? 1 : 0) + (from >> 31);

	MakeQueueStruct mkQueue;
	mkQueue.ani = ani;
	mkQueue.staticsId1 = _ladmovements[index]->staticIds[dir];
	mkQueue.staticsId2 = _ladmovements[index]->staticIds[dir];
	mkQueue.x2 = (int)(_x + _entryOffsetX * (float)from);
	mkQueue.y2 = (int)(_y + _entryOffsetY * (float)from);
	mkQueue.x1 = (int)(_x + _entryOffsetX * (float)to);
	mkQueue.y1 = (int)(_y + _entryOffsetY * (float)to);
	mkQueue.destZ = _z;
	mkQueue.flags = 63;
	mkQueue.movementId = dir ? _ladmovements[index]->movementIds->downGoId : _ladmovements[index]->movementIds->upGoId;

	return _aniHandler.makeRunQueue(&mkQueue);
}

MctlConnectionPoint *MctlCompound::getNextPoint(float ox, float oy, int destIndex, float connectionX, float connectionY, int sourceIdx, double *minDistancePtr) {
	if (destIndex == sourceIdx) {
		*minDistancePtr = sqrtf((ox - connectionX) * (ox - connectionX) + (oy - connectionY) * (oy - connectionY));

		return nullptr;
	}

	double currDistance = 0.0;
	double minDistance = 1.0e10;
	MctlConnectionPoint *minConnectionPoint = nullptr;

	for (uint i = 0; i < _motionControllers[sourceIdx]->_connectionPoints.size(); i++) {
		for (uint j = 0; j < _motionControllers.size(); j++) {
			if (_motionControllers[j]->_movGraphReactObj) {
				MctlConnectionPoint *pt = _motionControllers[sourceIdx]->_connectionPoints[i];

				if (_motionControllers[j]->_movGraphReactObj->hitTest(pt->_x, pt->_y)) {
					MctlConnectionPoint *npt = getNextPoint(ox, oy, destIndex, pt->_x, pt->_y, j, &currDistance);

					if (currDistance < minDistance) {
						minDistance = currDistance;

						if (npt)
							minConnectionPoint = npt;
						else
							minConnectionPoint = pt;
					}
				}
			}
		}
	}

	*minDistancePtr = minDistance;

	return minConnectionPoint;
}

void MctlCompound::replaceNodeX(int from, int to) {
	for (uint i = 0; i < _motionControllers.size(); i++) {
		if (_motionControllers[i]->_motionControllerObj->_objtype == kObjTypeMovGraph) {
			MovGraph *gr = static_cast<MovGraph *>(_motionControllers[i]->_motionControllerObj.get());

			for (MovGraph::NodeList::iterator n = gr->_nodes.begin(); n != gr->_nodes.end(); ++n) {
				MovGraphNode *node = static_cast<MovGraphNode *>(*n);

				if (node->_x == from)
					node->_x = to;
			}

			gr->recalcLinkParams();
		}
	}
}

MctlConnectionPoint::MctlConnectionPoint() {
	_x = 0;
	_y = 0;
	_flags = 0;
	_static = 0;
	_mirror = 0;
}

void GmctlMqStruct::clear() {
	objectIndex = 0;
	sourcePos.x = sourcePos.y = 0;
	destPos.x = destPos.y = 0;
	sourceZ = 0;
	destZ = 0;
	sourceDir = 0;
	destDir = 0;
	items.clear();
	flags = 0;
}

MctlItem::~MctlItem() {
	Common::for_each(_connectionPoints.begin(), _connectionPoints.end(), Common::DefaultDeleter<MctlConnectionPoint>());
}

NavDatum::NavDatum() {
	ani = nullptr;
	field_4 = 0;
	candidatePaths = nullptr;
	candidatePathCount = 0;
	field_30 = 0;
	field_34 = 0;
	field_38 = 0;
	field_3C = 0;
}

// ClearPathList (1AE342)
void NavDatum::clearPathList() {
	if (candidatePaths) {
		for (uint i = 0; i < candidatePaths->size(); i++) {
			(*candidatePaths)[i]->path->_steps.clear();
			delete (*candidatePaths)[i]->path;
		}

		delete candidatePaths;
	}

	candidatePaths = nullptr;
	candidatePathCount = 0;
}

GrPathDesc *getPreferredPath(AniObject *ani, Common::Array<PathDesc *> *items, signed int counter) {
	// MovGraph_getPreferredPath (44FA20): the shortest path
	int residx = 0;

	for (int i = 1; i < counter; i++) {
		if ((*items)[i]->_length < (*items)[residx]->_length)
			residx = i;
	}

	return (*items)[residx]->path;
}

MovGraph::MovGraph() {
	init();
}

void MovGraph::init() {
	_selFunc = getPreferredPath;
	_linkItemOffset = 0;
	if (g_ngi->_gameVersion < 201501)
		insertMessageHandler(MovGraph::messageHandler, getMessageHandlersCount() - 1, 129);

	_objtype = kObjTypeMovGraph;
}

// CMovGraph::CMovGraph (1AF950): the nodes first, the links find their ends by node id
MovGraph::MovGraph(const XmlNode &node, Scene *scene) : MotionController(node, scene) {
	init();

	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() == "GRAPH_NODE")
			_nodes.push_back(new MovGraphNode(node[i]));
	}

	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() == "GRAPH_LINK")
			_links.push_back(new MovGraphLink(node[i], this));
	}
}

MovGraph::~MovGraph() {
	for (LinkList::iterator i = _links.begin(); i != _links.end(); ++i)
		delete *i;

	for (NodeList::iterator i = _nodes.begin(); i != _nodes.end(); ++i)
		delete *i;

	detachAllObjects();
}

MovGraphNode *MovGraph::getNodeById(int id) const {
	for (MovGraphNode *node : _nodes) {
		if (node->_id == id)
			return node;
	}
	return nullptr;
}

bool MovGraph::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "MovGraph::load()");

	_links.load(file);
	_nodes.load(file);

	return true;
}

void MovGraph::attachObject(AniObject *obj) {
	debugC(4, kDebugPathfinding, "MovGraph::attachObject(*%d)", obj->_id);

	_aniHandler.detachAllObjects();
	_aniHandler.attachObject(obj->_id);

	for (uint i = 0; i < _items.size(); i++)
		if (_items[i].ani == obj)
			return;

	_items.push_back(NavDatum());
	NavDatum &item = _items.back();
	item.ani = obj;

	_aniHandler.attachObject(obj->_id); // FIXME: Is it really needed?
}

int MovGraph::detachObject(AniObject *obj) {
	debugC(4, kDebugPathfinding, "MovGraph::detachObject(%d)", obj->_id);

	// CMovGraph::DetachObject: remove the item of the object, 1 when it was attached
	const int idx = getObjectIndex(obj);
	if (idx < 0)
		return 0;

	_items[idx].clearPathList();
	_items[idx].currentPath._steps.clear();
	_items.remove_at(idx);

	return 1;
}

void MovGraph::detachAllObjects() {
	debugC(4, kDebugPathfinding, "MovGraph::detachAllObjects()");

	for (uint i = 0; i < _items.size(); i++) {
		_items[i].clearPathList();

		_items[i].currentPath._steps.clear();
	}

	_items.clear();
}

Common::Array<PathDesc *> *MovGraph::getPaths(AniObject *ani, float fx, float fy, int flag1, int *rescount) {
	const int x = static_cast<int>(fx);
	const int y = static_cast<int>(fy);
	debugC(4, kDebugPathfinding, "MovGraph::getPaths(*%d, %d, %d, %d, &rescount)", (ani ? ani->_id : -1), x, y, flag1);

	*rescount = 0;

	if (_items.size() <= 0)
		return nullptr;

	uint idx = 0;

	while (_items[idx].ani != ani) {
		idx++;

		if (idx >= _items.size())
			return nullptr;
	}
	_items[idx].clearPathList();

	recalcLinkParams();

	_items[idx].currentPath._steps.clear();

	Common::Point point;

	point.x = ani->pivotX();
	point.y = ani->pivotY();

	if (!getHitPoint(idx, ani->pivotX(), ani->pivotY(), &_items[idx].currentPath, 0))
		getNearestPoint(idx, &point, &_items[idx].currentPath);

	_items[idx].candidatePathCount = 0;

	delete _items[idx].candidatePaths;
	_items[idx].candidatePaths = nullptr;

	int arrSize;
	Common::Array<GrPathDesc *> *movarr = getHitPoints(x, y, &arrSize, flag1, 0);

	if (movarr) {
		for (int i = 0; i < arrSize; i++) {
			int sz;
			Common::Array<PathDesc *> *movitems = getPaths(&_items[idx].currentPath, (*movarr)[i], &sz);

			if (sz > 0) {
				_items[idx].candidatePaths = new Common::Array<PathDesc *>;
				for (int j = 0; j < sz; j++)
					_items[idx].candidatePaths->push_back(movitems[j]);
			}

			delete movitems;
		}

		delete movarr;
	}

	if (_items[idx].candidatePathCount) {
		*rescount = _items[idx].candidatePathCount;

		return _items[idx].candidatePaths;
	}

	return nullptr;
}

// CMovGraph::GetNearestPoint(vector2) (1AD998): projection on every link (ends not clamped),
// the nearest accepted wins, else the nearest node
Vector2 MovGraph::getNearestWalkPoint(float px, float py) {
	float bestX = -1.0f, bestY = -1.0f, best = 0.0f;

	for (LinkList::iterator l = _links.begin(); l != _links.end(); ++l) {
		const MovGraphLink *lnk = static_cast<MovGraphLink *>(*l);
		const float x1 = lnk->_graphSrc->_x, y1 = lnk->_graphSrc->_y;
		const float x2 = lnk->_graphDst->_x, y2 = lnk->_graphDst->_y;
		float nx, ny;

		if (x1 == x2) {
			if (y1 != y2) {
				nx = x1;
				ny = py;
			} else {
				nx = px;
				ny = y1;
			}
		} else if (y1 == y2) {
			nx = px;
			ny = y1;
		} else {
			const float dy = y2 - y1, dx = x2 - x1;
			nx = (x1 * dy * dy + px * dx * dx + dx * dy * (py - y1)) / (dy * dy + dx * dx);
			ny = py + dx * (px - nx) / dy;
		}

		const float distance = (px - nx) * (px - nx) + (py - ny) * (py - ny);
		if ((bestX == -1.0f && bestY == -1.0f) || distance < best) {
			// crash guard (D1030): the original calls HitTest of the link's react without a test
			if (lnk->_movGraphReact && lnk->_movGraphReact->hitTest(nx, ny)) {
				bestX = nx;
				bestY = ny;
				best = distance;
			}
		}
	}

	if (bestX == -1.0f && bestY == -1.0f) {
		for (NodeList::iterator n = _nodes.begin(); n != _nodes.end(); ++n) {
			const MovGraphNode *node = static_cast<MovGraphNode *>(*n);
			const float distance = ((float)node->_x - px) * (node->_x - px) + ((float)node->_y - py) * (node->_y - py);
			if ((bestX == -1.0f && bestY == -1.0f) || distance < best) {
				best = distance;
				bestX = node->_x;
				bestY = node->_y;
			}
		}
	}

	Vector2 point;
	point.x = bestX;
	point.y = bestY;
	return point;
}

// CMovGraph::SetPosImmediate (1ADE5A)
bool MovGraph::setPosImmediate(AniObject *obj, float x, float y) {
	if (g_ngi->_gameVersion >= 201501)
		obj->setPositionF(x, y);
	else
		obj->setPos(static_cast<int>(x), static_cast<int>(y));
	return resetPosition(obj, 1);
}

MessageQueue *MovGraph::startMove(AniObject *ani, float x, float y, int fuzzyMatch, int staticsId, bool mirror) {
	const int xpos = static_cast<int>(x);
	const int ypos = static_cast<int>(y);
	debugC(4, kDebugPathfinding, "MovGraph::startMove(*%d, %d, %d, %d, %d)", (ani ? ani->_id : -1), xpos, ypos, fuzzyMatch, staticsId);

	if (!ani) {
		if (!_items.size())
			return nullptr;

		ani = _items[0].ani;
	}

	if (ABS(ani->pivotX() - xpos) < 50 && ABS(ani->pivotY() - ypos) < 50)
		return nullptr;

	if (!ani->isIdle())
		return nullptr;

	if (ani->_flags & 0x100)
		return nullptr;

	int count;
	Common::Array<PathDesc *> *movitems = getPaths(ani, xpos, ypos, fuzzyMatch, &count);

	if (!movitems)
		return nullptr;

	if (ani->currMovement()) {
		Common::Point point;

		ani->calcStepLen(&point);

		MessageQueue *mq = sub1(ani, ani->pivotX() - point.x, ani->pivotY() - point.y, ani->currMovement()->_prevStatic->_id, xpos, ypos, 0, fuzzyMatch);

		if (!mq || !mq->getCommandByIndex(0))
			return nullptr;

		Command *ex = mq->getCommandByIndex(0);

		if ((ex->_cmd != kCmdStartMovement && ex->_cmd != kCmdStartSliding) || ex->_messageNum != ani->currMovement()->_id ||
			(ex->_z >= 1 && ex->_z <= ani->currMovement()->_curFrame)) {
			mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

			ex = new Command(ani->_id, kCmdPlayIdle, 0, 0, 0, 0, 1, 0, 0, 0);
			ex->_param = ani->_copyId;
			ex->_freeWithQueue = 1;
			ex->_wait = 0;
			mq->addCommandToEnd(ex);

			ex = new Command(ani->_id, kCmdStartWalkTo, 0, xpos, ypos, 0, 1, 0, 0, 0);
			ex->_param = ani->_copyId;
			ex->_freeWithQueue = 1;
			ex->_wait = 0;
			ex->_invId = fuzzyMatch;
			mq->addCommandToEnd(ex);

			if (mq->run(nullptr))
				return mq;

			delete mq;

			return nullptr;
		}

		int count2;

		ani->setTargetFrame(ex->_z);
		getPaths(ani, xpos, ypos, fuzzyMatch, &count2);

		int idx = getObjectIndex(ani);
		count = _items[idx].candidatePathCount;
		movitems = _items[idx].candidatePaths;
	}

	return startMove(ani, _selFunc(ani, movitems, count), staticsId);
}

void MovGraph::setSelFunc(GrPathDesc *(*callback1)(AniObject *ani, Common::Array<PathDesc *> *items, signed int counter)) {
	_selFunc = callback1;
}

bool MovGraph::resetPosition(AniObject *ani, int flag) {
	debugC(4, kDebugPathfinding, "MovGraph::resetPosition(*%d, %d)", (ani ? ani->_id : -1), flag);

	int idx = getObjectIndex(ani);

	if (idx == -1)
		return false;

	Common::Point point;
	GrPathDesc movarr;

	point.x = ani->pivotX();
	point.y = ani->pivotY();

	getNearestPoint(idx, &point, &movarr);
	ani->setPos(point.x, point.y);

	if (flag) {
		Statics *st;

		if (ani->currStatics()) {
			int t = _aniHandler.getNumMovements(ani->_id, ani->currStatics()->_id, movarr._link->_staticsIds[_linkItemOffset]);
			if (t > _aniHandler.getNumMovements(ani->_id, ani->currStatics()->_id, movarr._link->_staticsIds[_linkItemOffset + 1]))
				st = ani->getStatic(movarr._link->_staticsIds[_linkItemOffset + 1]);
			else
				st = ani->getStatic(movarr._link->_staticsIds[_linkItemOffset]);
		} else {
			ani->stopMovement();
			st = ani->getStatic(movarr._link->_staticsIds[_linkItemOffset]);
		}

		ani->setCurStatics(st);
		// the pivot stays where it was set, the top left of the 2015 build follows the new statics
		if (g_ngi->_gameVersion >= 201501)
			ani->setPos(point.x, point.y);
	}

	return true;
}

bool MovGraph::canDropInventory(AniObject *ani, float fx, float fy) {
	const int x = static_cast<int>(fx);
	const int y = static_cast<int>(fy);
	int idx = getObjectIndex(ani);
	GrPathDesc m;

	if (idx != -1) {
		if (x != -1 || y != -1) {
			int counter;

			Common::Array<PathDesc *> *movitem = getPaths(ani, x, y, 0, &counter);

			if (movitem) {
				GrPathDesc *movarr = _selFunc(ani, movitem, counter);
				int cnt = movarr->_stepCount;

				if (cnt > 0) {
					if (movarr->_steps[cnt - 1]->link->_flags & 0x4000000)
						return true;
				}
			}
		} else if (getHitPoint(idx, ani->pivotX(), ani->pivotY(), &m, 0) && m._link && (m._link->_flags & 0x4000000)) {
			return true;
		}
	}

	return false;
}

MessageQueue *MovGraph::makeQueue(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror) {
	const int xpos = static_cast<int>(x);
	const int ypos = static_cast<int>(y);
	debugC(1, kDebugPathfinding, "MovGraph::makeQueue(*%d, %d, %d, %d, %d)", (subj ? subj->_id : -1), xpos, ypos, fuzzyMatch, staticsId);

	PicAniInfo picAniInfo;
	int ss;

	Common::Array<PathDesc *> *movitem = getPaths(subj, xpos, ypos, fuzzyMatch, &ss);

	subj->getPicAniInfo(picAniInfo);

	if (movitem) {
		GrPathDesc *goal = _selFunc(subj, movitem, ss);
		int idx = getObjectIndex(subj);

		for (int i = 0; i < _items[idx].candidatePathCount; i++) {
			if ((*_items[idx].candidatePaths)[i]->path == goal) {
				if (subj->currMovement()) {
					Common::Point point;

					subj->calcStepLen(&point);

					MessageQueue *mq = sub1(subj, subj->pivotX() - point.x, subj->pivotY() - point.y, subj->currMovement()->_prevStatic->_id, xpos, ypos, 0, fuzzyMatch);

					if (!mq || !mq->getCommandByIndex(0))
						return nullptr;

					Command *ex = mq->getCommandByIndex(0);

					if ((ex->_cmd != kCmdStartMovement && ex->_cmd != kCmdStartSliding) ||
						ex->_messageNum != subj->currMovement()->_id ||
						(ex->_z >= 1 && ex->_z <= subj->currMovement()->_curFrame))
						subj->playIdle();
				}
			}
		}
	}

	movitem = getPaths(subj, xpos, ypos, fuzzyMatch, &ss);
	if (movitem) {
		GrPathDesc *goal = _selFunc(subj, movitem, ss);
		int idx = getObjectIndex(subj);

		if (_items[idx].candidatePathCount > 0) {
			int arridx = 0;

			while ((*_items[idx].candidatePaths)[arridx]->path != goal) {
				arridx++;

				if (arridx >= _items[idx].candidatePathCount) {
					subj->setPicAniInfo(picAniInfo);
					return nullptr;
				}
			}

			_items[idx].currentPath._steps.clear();
			_items[idx].currentPath = *(*_items[idx].candidatePaths)[arridx]->path;
			_items[idx].currentPath._steps = (*_items[idx].candidatePaths)[arridx]->path->_steps;
			_items[idx].currentPath._afield_8 = -1;
			_items[idx].currentPath._link = nullptr;

			MessageQueue *mq = makeWholeQueue(_items[idx].ani, &_items[idx].currentPath, staticsId);
			if (mq) {
				Command *ex = new Command();
				ex->_cmd = kCmdMessage;
				ex->_messageNum = 54;
				ex->_parentId = subj->_id;
				ex->_freeWithQueue = 1;
				mq->addCommandToEnd(ex);
			}
			subj->setPicAniInfo(picAniInfo);

			return mq;
		}
	}

	subj->setPicAniInfo(picAniInfo);

	return nullptr;
}

MessageQueue *MovGraph::sub1(AniObject *ani, int x, int y, int stid, int x1, int y1, int stid2, int flag1) {
	debugC(4, kDebugPathfinding, "MovGraph::sub1(*%d, %d, %d, %d, %d, %d, %d, %d)", (ani ? ani->_id : -1), x, y, stid, x1, y1, stid2, flag1);

	PicAniInfo picinfo;

	ani->getPicAniInfo(picinfo);

	ani->setCurStatics(ani->getStatic(stid));
	ani->setCurMovement(nullptr);
	ani->setPos(x, y);

	int rescount;

	Common::Array<PathDesc *> *movitems = getPaths(ani, x1, y1, flag1, &rescount);

	if (!movitems) {
		ani->setPicAniInfo(picinfo);

		return nullptr;
	}

	MessageQueue *res = nullptr;

	GrPathDesc *goal = _selFunc(ani, movitems, rescount);
	int idx = getObjectIndex(ani);

	NavDatum &movgitem = _items[idx];
	int cnt = movgitem.candidatePathCount;

	for (int nidx = 0; nidx < cnt; nidx++) {
		if ((*movgitem.candidatePaths)[nidx]->path == goal) {
			movgitem.currentPath._steps.clear();
			_items[idx].currentPath = *(*movgitem.candidatePaths)[nidx]->path;
			_items[idx].currentPath._steps = (*movgitem.candidatePaths)[nidx]->path->_steps;
			_items[idx].currentPath._afield_8 = -1;
			_items[idx].currentPath._link = nullptr;

			res = makeWholeQueue(_items[idx].ani, &_items[idx].currentPath, stid2);

			break;
		}
	}

	ani->setPicAniInfo(picinfo);

	return res;
}

MessageQueue *MovGraph::makeWholeQueue(AniObject *ani, GrPathDesc *movarr, int staticsId) {
	debugC(4, kDebugPathfinding, "MovGraph::makeWholeQueue(*%d, *, %d)", (ani ? ani->_id : -1), staticsId);

	if (!movarr->_stepCount)
		return nullptr;

	MessageQueue *mq = nullptr;
	int ox = ani->pivotX();
	int oy = ani->pivotY();
	int id1 = 0;
	int id2;

	for (int i = 0; i < movarr->_stepCount; i++) {
		while (i < movarr->_stepCount - 1) {
			if (movarr->_steps[i    ]->link->_movementIds[movarr->_steps[i    ]->reverse + _linkItemOffset] !=
				movarr->_steps[i + 1]->link->_movementIds[movarr->_steps[i + 1]->reverse + _linkItemOffset])
				break;
			i++;
		}

		MovStep *st = movarr->_steps[i];

		ani->getMovement(st->link->_movementIds[_linkItemOffset + st->reverse]);

		if (i == movarr->_stepCount - 1 && staticsId) {
			id2 = staticsId;
		} else {
			if (i < movarr->_stepCount - 1)
				id2 = ani->getMovement(movarr->_steps[i + 1]->link->_movementIds[_linkItemOffset + st->reverse])->_prevStatic->_id;
			else
				id2 = st->link->_staticsIds[_linkItemOffset + st->reverse];
		}

		int nx, ny, nd;

		if (i == movarr->_stepCount - 1) {
			nx = movarr->_position.x;
			ny = movarr->_position.y;
			nd = st->link->_graphSrc->_z;
		} else {
			if (st->reverse) {
				nx = st->link->_graphSrc->_x;
				ny = st->link->_graphSrc->_y;
				nd = st->link->_graphSrc->_z;
			} else {
				nx = st->link->_graphDst->_x;
				ny = st->link->_graphDst->_y;
				nd = st->link->_graphDst->_z;
			}
		}

		MakeQueueStruct mkQueue;

		mkQueue.reset();
		mkQueue.ani = ani;
		mkQueue.staticsId2 = id2;
		mkQueue.staticsId1 = id1;
		mkQueue.x1 = nx;
		mkQueue.x2 = ox;
		mkQueue.y2 = oy;
		mkQueue.y1 = ny;
		mkQueue.destZ = nd;
		mkQueue.movementId = st->link->_movementIds[_linkItemOffset + st->reverse];

		mkQueue.flags = 0xe;
		if (mq)
			mkQueue.flags |= 0x31;

		MessageQueue *newmq = _aniHandler.makeRunQueue(&mkQueue);

		if (mq) {
			if (newmq) {
				mq->mergeQueue(newmq);

				if (g_ngi->_gameVersion < 201501)
					delete newmq;
			}
		} else {
			mq = newmq;
		}

		ox = nx;
		oy = ny;
		id1 = id2;
	}

	return mq;
}

MessageQueue *MovGraph::startMove(AniObject *ani, GrPathDesc *movarr, int staticsId) {
	debugC(4, kDebugPathfinding, "MovGraph::startMove(*%d, *, %d)", (ani ? ani->_id : -1), staticsId);

	if (_items.size() == 0)
		return nullptr;

	uint idx;
	int movidx = 0;
	bool done = false;

	for (idx = 0; idx <= _items.size() && !done; idx++) {
		if (idx == _items.size())
			return nullptr;

		if (_items[idx].ani == ani) {
			if (!_items[idx].candidatePaths)
				return nullptr;

			if (_items[idx].candidatePathCount < 1)
				return nullptr;

			for (movidx = 0; movidx < _items[idx].candidatePathCount; movidx++) {
				if ((*_items[idx].candidatePaths)[movidx]->path == movarr) {
					done = true;

					break;
				}
			}
		}
	}

	_items[idx].currentPath._steps.clear();
	_items[idx].currentPath = *(*_items[idx].candidatePaths)[movidx]->path;
	_items[idx].currentPath._steps = (*_items[idx].candidatePaths)[movidx]->path->_steps;
	_items[idx].currentPath._afield_8 = -1;
	_items[idx].currentPath._link = nullptr;

	MessageQueue *mq = makeWholeQueue(_items[idx].ani, &_items[idx].currentPath, 0);

	if (!mq)
		return nullptr;

	Command *ex = new Command();

	ex->_cmd = kCmdMessage;
	ex->_messageNum = 54;
	ex->_parentId = ani->_id;
	ex->_freeWithQueue = 1;
	mq->addCommandToEnd(ex);

	if (!mq->run(ani)) {
		delete mq;

		return nullptr;
	}

	return mq;
}

// the ARM conversion float to int: NaN gives 0
static int armInt(double value) {
	if (value != value)
		return 0;
	if (value >= 2147483647.0)
		return 2147483647;
	if (value <= -2147483648.0)
		return (-2147483647 - 1);
	return static_cast<int>(value);
}

double MovGraph::putToLink(Vector2 *point, MovGraphLink *link, int fuzzyMatch) {
	// CMovGraph::PutToLink (1AEA58): float products and roots, double quotients
	const float srcX = link->_graphSrc->_x;
	const float srcY = link->_graphSrc->_y;
	const float px = point->x - srcX;
	const float py = point->y - srcY;
	const float lx = link->_graphDst->_x - srcX;
	const float ly = link->_graphDst->_y - srcY;
	const float pxx = px * px;
	const float pyy = py * py;
	const float lxx = lx * lx;
	const float lyy = ly * ly;
	const double dist = sqrtf(pxx + pyy);
	const double length = sqrtf(lxx + lyy);
	const float dotX = px * lx;
	const float dotY = py * ly;
	const float dot = dotX + dotY;
	const double cosine = static_cast<double>(dot) / length / dist;
	const double along = cosine * dist;
	const double cosineSquared = cosine * cosine;
	const double res = sqrt(fabs(1.0 - cosineSquared)) * dist;

	if (cosine > 0.0 && along <= link->_length) {
		point->x = srcX + static_cast<float>(armInt(lx * along / length));
		point->y = srcY + static_cast<float>(armInt(ly * along / length));
		return res;
	}

	if (cosine == 0.0) {
		if (res <= link->_length)
			return along;
		if (!fuzzyMatch)
			return -1.0;
	} else {
		if (!fuzzyMatch)
			return -1.0;
		// a NaN cosine leaves the point where it is
		if (cosine > 0.0 || cosine != cosine) {
			if (along >= link->_length) {
				point->x = link->_graphDst->_x;
				point->y = link->_graphDst->_y;
			}
			return res;
		}
	}

	point->x = link->_graphSrc->_x;
	point->y = link->_graphSrc->_y;
	return res;
}

double MovGraph::putToLink(Common::Point *point, MovGraphLink *link, int fuzzyMatch) {
	if (g_ngi->_gameVersion >= 201501) {
		Vector2 target;
		target.x = point->x;
		target.y = point->y;
		const double res = putToLink(&target, link, fuzzyMatch);
		point->x = static_cast<int>(target.x);
		point->y = static_cast<int>(target.y);
		return res;
	}

	int n1x = link->_graphSrc->_x;
	int n1y = link->_graphSrc->_y;
	int n2x = link->_graphDst->_x;
	int n2y = link->_graphDst->_y;
	double dist1x = (double)(point->x - n1x);
	double dist1y = (double)(n1y - point->y);
	double dist2x = (double)(n2x - n1x);
	double dist2y = (double)(n1y - n2y);
	double length = link->_length;
	double radiusSquared = dist1x * dist1x + dist1y * dist1y;
	double dist1 = sqrt(radiusSquared);
	double dot = dist2y * dist1y + dist2x * dist1x;
	double dist2 = dot / length / dist1;
	double distm = dist2 * dist1;
	double sinSquared = 1.0 - dist2 * dist2;
	double res = sqrt(sinSquared) * dist1;

	if (dist2 <= 0.0 || distm >= link->_length) {
		if (fuzzyMatch) {
			if (dist2 > 0.0) {
				if (distm >= link->_length) {
					point->x = n2x;
					point->y = n2y;
				}
			} else {
				point->x = n1x;
				point->y = n1y;
			}
		} else {
			return -1.0;
		}
	} else {
		point->x = n1x + (int)((double)(n2x - n1x) * distm / length);
		point->y = n1y + (int)((double)(n2y - n1y) * distm / length);
	}

	return res;
}

void MovGraph::recalcLinkParams() {
	debugC(4, kDebugPathfinding, "MovGraph::recalcLinkParams()");

	for (LinkList::iterator i = _links.begin(); i != _links.end(); ++i) {
		assert((*i)->_objtype == kObjTypeMovGraphLink);

		MovGraphLink *lnk = static_cast<MovGraphLink *>(*i);

		lnk->_flags &= 0x7FFFFFFF;

		lnk->recalcLength();
	}
}

bool MovGraph::getNearestPoint(int unusedArg, Common::Point *p, GrPathDesc *movarr) {
	debugC(4, kDebugPathfinding, "MovGraph::getNearestPoint(...)");

	MovGraphLink *link = nullptr;
	double mindist = 1.0e20;
	int resx = 0, resy = 0;

	for (LinkList::iterator i = _links.begin(); i != _links.end(); ++i) {
		MovGraphLink *lnk = static_cast<MovGraphLink *>(*i);

		if ((lnk->_flags & 0x10000000) && !(lnk->_flags & 0x20000000) ) {
			// MovGraph_getNearestPoint (451170): the vectors run from the nodes to the point
			double dx1 = p->x - lnk->_graphSrc->_x;
			double dy1 = p->y - lnk->_graphSrc->_y;
			double dx2 = p->x - lnk->_graphDst->_x;
			double dy2 = p->y - lnk->_graphDst->_y;
			double dx3 = lnk->_graphDst->_x - lnk->_graphSrc->_x;
			double dy3 = lnk->_graphDst->_y - lnk->_graphSrc->_y;
			double sq1 = sqrt(dy1 * dy1 + dx1 * dx1);
			double sdist = (dy3 * dy1 + dx3 * dx1) / lnk->_length / sq1;
			double ldist = sdist * sq1;
			double dist = sqrt(1.0 - sdist * sdist) * sq1;

			if (ldist < 0.0) {
				ldist = 0.0;
				dist = sqrt(dx1 * dx1 + dy1 * dy1);
			}

			if (ldist > lnk->_length) {
				ldist = lnk->_length;
				dist = sqrt(dx2 * dx2 + dy2 * dy2);
			}

			if (ldist >= 0.0 && ldist <= lnk->_length && dist < mindist) {
				resx = lnk->_graphSrc->_x + (int)(dx3 * ldist / lnk->_length);
				resy = lnk->_graphSrc->_y + (int)(dy3 * ldist / lnk->_length);

				mindist = dist;
				link = lnk;
			}
		}
	}

	if (mindist < 1.0e20) {
		if (movarr)
			movarr->_link = link;

		if (p) {
			p->x = resx;
			p->y = resy;
		}

		return true;
	}

	return false;
}

int MovGraph::getObjectIndex(AniObject *ani) {
	for (uint i = 0; i < _items.size(); i++)
		if (_items[i].ani == ani)
			return i;

	return -1;
}

Common::Array<GrPathDesc *> *MovGraph::getHitPoints(int x, int y, int *arrSize, int flag1, int flag2) {
	debugC(4, kDebugPathfinding, "MovGraph::getHitPoints(...)");

	if (!_links.size()) {
		*arrSize = 0;

		return nullptr;
	}

	Common::Array<GrPathDesc *> *arr = new Common::Array<GrPathDesc *>;
	GrPathDesc *movarr;

	for (LinkList::iterator i = _links.begin(); i != _links.end(); ++i) {
		MovGraphLink *lnk = static_cast<MovGraphLink *>(*i);

		if (flag1) {
			Common::Point point(x, y);
			double dist = putToLink(&point, lnk, 0);

			if (dist >= 0.0 && dist < 2.0) {
				movarr = new GrPathDesc;

				movarr->_link = lnk;
				movarr->_linkFraction = ((double)(lnk->_graphSrc->_y - lnk->_graphDst->_y) * (double)(lnk->_graphSrc->_y - point.y) +
								 (double)(lnk->_graphDst->_x - lnk->_graphSrc->_x) * (double)(point.x - lnk->_graphSrc->_x)) /
					lnk->_length / lnk->_length;
				movarr->_position = point;

				arr->push_back(movarr);
			}
		} else {
			if (lnk->_movGraphReact) {
				if (lnk->_movGraphReact->hitTest(x, y)) {
					if (!(lnk->_flags & 0x10000000) || lnk->_flags & 0x20000000) {
						if (!flag2) {
							movarr = new GrPathDesc;
							movarr->_link = lnk;
							movarr->_linkFraction = 0.0;
							movarr->_position.x = lnk->_graphSrc->_x;
							movarr->_position.y = lnk->_graphSrc->_y;
							arr->push_back(movarr);

							movarr = new GrPathDesc;
							movarr->_link = lnk;
							movarr->_linkFraction = 1.0;
							movarr->_position.x = lnk->_graphDst->_x;
							movarr->_position.y = lnk->_graphDst->_y;
							arr->push_back(movarr);
						}
					} else {
						movarr = new GrPathDesc;
						movarr->_link = lnk;
						movarr->_linkFraction = ((double)(lnk->_graphSrc->_y - lnk->_graphDst->_y) * (double)(lnk->_graphSrc->_y - y) +
										 (double)(lnk->_graphDst->_x - lnk->_graphSrc->_x) * (double)(x - lnk->_graphSrc->_x)) /
							lnk->_length / lnk->_length;
						movarr->_position.x = x;
						movarr->_position.y = y;

						putToLink(&movarr->_position, lnk, 0);

						arr->push_back(movarr);
					}
				}
			}
		}
	}

	*arrSize = arr->size();

	// MovGraph_getHitPoints (450610): nothing matched, no array
	if (!arr->size()) {
		delete arr;

		return nullptr;
	}

	return arr;
}

void MovGraph::findAllPaths(MovGraphLink *lnk, MovGraphLink *lnk2, MovGraphLinkList &tempObList1, MovGraphLinkList &allPaths) {
	debugC(4, kDebugPathfinding, "MovGraph::findAllPaths(...)");

	if (lnk == lnk2) {
		for (uint i = 0; i < tempObList1.size(); i++)
			allPaths.push_back(tempObList1[i]);

		allPaths.push_back(lnk);
	} else {
		lnk->_flags |= 0x80000000;

		tempObList1.push_back(lnk);

		for (LinkList::iterator i = _links.begin(); i != _links.end(); ++i) {
			MovGraphLink *l = static_cast<MovGraphLink *>(*i);

			if (l->_graphSrc != lnk->_graphSrc) {
				if (l->_graphDst != lnk->_graphSrc) {
					if (l->_graphSrc != lnk->_graphDst && l->_graphDst != lnk->_graphDst)
						continue;
				}
			}

			if (!(l->_flags & 0xA0000000))
				findAllPaths(l, lnk2, tempObList1, allPaths);
		}

		lnk->_flags &= 0x7FFFFFFF;
	}
}

// Returns a list of possible paths two points in graph space
Common::Array<PathDesc *> *MovGraph::getPaths(GrPathDesc *currPos, GrPathDesc *destPos, int *pathCount) {
	debugC(4, kDebugPathfinding, "MovGraph::getPaths(...)");

	MovGraphLinkList tempObList1;
	MovGraphLinkList allPaths;

	// Get all paths between two edges of the graph
	findAllPaths(currPos->_link, destPos->_link, tempObList1, allPaths);

	*pathCount = 0;

	if (!allPaths.size())
		return nullptr;

	*pathCount = allPaths.size();

	Common::Array<PathDesc *> *res = new Common::Array<PathDesc *>;

	for (int i = 0; i < *pathCount; i++) {
		PathDesc *r = new PathDesc;

		genMovItem(r, allPaths[i], currPos, destPos);

		res->push_back(r);

		delete allPaths[i];
	}

	// Start the resulting path from current position
	destPos->_link = currPos->_link;

	return res;
}

void MovGraph::genMovItem(PathDesc *movitem, MovGraphLink *grlink, GrPathDesc *movarr1, GrPathDesc *movarr2) {
	warning("STUB: MovGraph::genMovItem()");
}

bool MovGraph::getHitPoint(int idx, int x, int y, GrPathDesc *arr, int a6) {
	int staticsId;

	if (_items[idx].ani->currStatics()) {
		staticsId = _items[idx].ani->currStatics()->_id;
	} else {
		if (!_items[idx].ani->currMovement()->_nextStatic)
			return 0;

		staticsId = _items[idx].ani->currMovement()->_nextStatic->_id;
	}

	int arrSize;

	Common::Array<GrPathDesc *> *movarr = getHitPoints(x, y, &arrSize, 0, 1);

	if (!movarr) {
		Common::Point point(x, y);

		return getNearestPoint(idx, &point, arr);
	}

	bool res = false;

	int idxmin = -1;
	int offmin = 100;

	for (int i = 0; i < arrSize; i++) {
		int off = _aniHandler.getNumMovements(_items[idx].ani->_id, staticsId, (*movarr)[i]->_link->_staticsIds[_linkItemOffset]);

		if (off < offmin) {
			offmin = off;
			idxmin = i;
		}

		off = _aniHandler.getNumMovements(_items[idx].ani->_id, staticsId, (*movarr)[i]->_link->_staticsIds[_linkItemOffset + 1]);
		if (off < offmin) {
			offmin = off;
			idxmin = i;
		}
	}

	if (idxmin != -1) {
		*arr = *(*movarr)[idxmin];

		res = true;
	}

	delete movarr;

	return res;
}

void MovGraph::setEnds(MovStep *step1, MovStep *step2) {
	debugC(4, kDebugPathfinding, "MovGraph::setEnds(...)");

	if (step1->link->_graphSrc == step2->link->_graphDst) {
		step1->reverse = 1;
		step2->reverse = 1;

		return;
	}

	if (step1->link->_graphSrc == step2->link->_graphSrc) {
		step1->reverse = 1;
		step2->reverse = 0;
	} else {
		step1->reverse = 0;

		if (step1->link->_graphDst != step2->link->_graphSrc) {
			step2->reverse = 1;
		} else {
			step2->reverse = 0;
		}
	}
}

// CMctlGraph::GetObjIndex (1AA408)
int MctlGraph::getObjIndex(int objectId) {
	for (uint i = 0; i < _aniData.size(); i++)
		if (_aniData[i]._objectId == objectId)
			return i;

	return -1;
}

int MctlGraph::getDirByStatics(int idx, int staticsId, bool mirror) {
	for (int i = 0; i < 4; i++) {
		const MctlAniSub &dir = _aniData[idx]._directions[i];
		if (dir._walk[0]._mirror == mirror && (dir._prevStaticId == staticsId || dir._nextStaticId == staticsId))
			return i;
	}
	return -1;
}

int MctlGraph::getDirByMovement(int idx, int movId, bool mirror) {
	for (int i = 0; i < 4; i++) {
		for (const MG2I &walk : _aniData[idx]._directions[i]._walk) {
			if (walk._movementId == movId && walk._mirror == mirror)
				return i;
		}
	}
	return -1;
}

// CMctlGraph::GetDirByTurn: only turn[0..2] are compared, turn[3] never (as in the original)
int MctlGraph::getDirByTurn(int idx, int movId, bool mirror) {
	for (int i = 0; i < 4; i++) {
		const MctlAniSub &dir = _aniData[idx]._directions[i];
		for (int j = 0; j < 3; j++) {
			if (dir._turn[j]._movementId == movId && dir._turn[j]._mirror == mirror)
				return i;
		}
	}
	return -1;
}

int MctlGraph::getDirByPoint(int index, AniObject *ani) {
	if (g_ngi->_gameVersion >= 201501) {
		// CMctlGraph::GetDirByPoint (1AB07C): the movement counts are not used, the result is -1
		if (getHitNode(static_cast<int>(ani->getCenterF().x), static_cast<int>(ani->getCenterF().y), 0)
				|| getHitLink(static_cast<int>(ani->getCenterF().x), static_cast<int>(ani->getCenterF().y), -1, 0)
				|| getNearestLink(static_cast<int>(ani->getCenterF().x), static_cast<int>(ani->getCenterF().y))) {
			for (int i = 0; i < 4; i++)
				_aniHandler.getNumMovements(ani->_id, ani->_staticsId, _aniData[index]._directions[i]._prevStaticId);
		}
		return -1;
	}

	if (getHitNode(ani->pivotX(), ani->pivotY(), 0) || getHitLink(ani->pivotX(), ani->pivotY(), -1, 0) || getNearestLink(ani->pivotX(), ani->pivotY())) {
		int minidx = -1;
		int min = 0;

		for (int i = 0; i < 4; i++) {
			debugC(1, kDebugPathfinding, "WWW 5");
			int tmp = _aniHandler.getNumMovements(ani->_id, ani->currStatics()->_id, _aniData[index]._directions[i]._prevStaticId);

			if (tmp >= 0 && (minidx == -1 || tmp < min)) {
				minidx = i;
				min = tmp;
			}
		}

		return minidx;
	}

	return -1;
}

bool MG2I::setMovement(AniObject *ani, int id, const ObjectIdList *ids) {
	_mirror = false;
	_deltaX = _deltaY = 0;
	if (ids) {
		// CMctlGraph::FillData (1AAB34): the "r" prefix of the name is the mirrored base movement
		_movementId = id;
		if (id) {
			const Common::String name = ids->findName(id);
			if (name.hasPrefix("r")) {
				_movementId = ids->find(name.c_str() + 1);
				_mirror = true;
			}
		}
		_movement = ani->getMovement(_movementId);
		if (_movement) {
			const Vector2 size = _movement->getCenterMovementSizeF(0, -1);
			_deltaX = size.x;
			_deltaY = size.y;
		}
		if (_mirror)
			_deltaX = -_deltaX;
		return true;
	}

	_movementId = id;
	_movement = ani->getMovement(_movementId);
	if (!_movement)
		return !id;

	const Common::Point delta = _movement->getMovementSize(0, -1);
	_deltaX = delta.x;
	_deltaY = delta.y;
	return true;
}

bool MctlGraph::fillData(AniObject *obj, GmctlAni &item) {
	debugC(4, kDebugPathfinding, "MctlGraph::fillData(%d, ...)", obj->_id);

	item._ani = obj;
	item._objectId = tableKey(obj);

	// CMctlGraph::FillData (1AAB34) reads data.xml, the Windows games their GameVar
	const ObjectIdList *ids = nullptr;
	const XmlNode *walkNode = nullptr;
	GameVar *walkData = nullptr;
	if (g_ngi->_gameVersion >= 201501) {
		ids = &g_ngi->_gameProject->_objectIds;
		const XmlNode &root = g_ngi->_stateManager->getRootData(ids->findName(static_cast<uint16>(obj->_id)).c_str());
		if (!root.checkChild("Test_walk"))
			return false;
		walkNode = &root.child("Test_walk");
	} else {
		GameVar *var = g_ngi->getGameLoaderGameVar()->getSubVarByName(obj->_title);
		walkData = var ? var->getSubVarByName("Test_walk") : nullptr;
		if (!walkData)
			return false;
	}

	static const char *const directions[] = { "Right", "Left", "Up", "Down" };
	static const char *const walk[] = { "Start", "Go", "Stop" };
	static const char *const turn[] = { "TurnR", "TurnL", "TurnU", "TurnD" };
	static const char *const turnS[] = { "TurnSR", "TurnSL", "TurnSU", "TurnSD" };
	for (uint dir = 0; dir < ARRAYSIZE(directions); ++dir) {
		const XmlNode *node = nullptr;
		GameVar *var = nullptr;
		if (walkNode) {
			if (!walkNode->checkChild(directions[dir]))
				return false;
			node = &walkNode->child(directions[dir]);
		} else {
			var = walkData->getSubVarByName(directions[dir]);
			if (!var)
				return false;
		}
		auto moveId = [&](const char *name) { return node ? node->attrInt(name, 0) : var->getSubVarAsInt(name); };

		MctlAniSub &data = item._directions[dir];
		for (uint i = 0; i < ARRAYSIZE(walk); ++i) {
			if (!data._walk[i].setMovement(obj, moveId(walk[i]), ids))
				return false;
		}
		for (uint i = 0; i < ARRAYSIZE(turn); ++i) {
			if (!data._turn[i].setMovement(obj, moveId(turn[i]), ids) ||
					!data._turnS[i].setMovement(obj, moveId(turnS[i]), ids))
				return false;
		}
		Movement *start = data._walk[0]._movement;
		if (!start)
			return false;
		data._prevStaticId = start->_prevStatic->_id;
		data._nextStaticId = start->_nextStatic->_id;
	}
	return true;
}

void MctlGraph::attachObject(AniObject *obj) {
	debugC(4, kDebugPathfinding, "MctlGraph::attachObject(*%d)", obj->_id);

	// CMctlGraph::AttachObject (1ABE24): FillData and push_back, the base class is not called;
	// 201611 (1BD648) calls the base class and reuses the entry of an object that is attached already
	if (g_ngi->_gameVersion >= 201501 && g_ngi->_gameVersion < 201611) {
		_aniData.push_back(GmctlAni());
		if (!fillData(obj, _aniData.back()))
			_aniData.pop_back();
		return;
	}

	MovGraph::attachObject(obj);

	int id = getObjIndex(tableKey(obj));

	if (id >= 0) {
		_aniData[id]._ani = obj;
	} else {
		// this is a little dumb due to no move semantics
		_aniData.push_back(GmctlAni());
		if (!fillData(obj, _aniData.back())) {
			_aniData.pop_back();
		}
	}
}

void MctlGraph::generateList(GmctlMqStruct &movinfo, MovGraphLinkList *linkList, LinkOrNode *lnkSrc, LinkOrNode *lnkDst) {
	debugC(4, kDebugPathfinding, "MctlGraph::generateList(...)");

	GmctlPathItem *elem;
	Common::Point point;
	Common::Rect rect;

	int subIndex = movinfo.sourceDir;

	movinfo.items.clear();

	movinfo.items.push_back(GmctlPathItem());
	elem = &movinfo.items.back();
	elem->direction = subIndex;
	elem->x = movinfo.sourcePos.x;
	elem->y = movinfo.sourcePos.y;
	elem->z = -1;

	int prevSubIndex = movinfo.sourceDir;

	for (uint i = 0; i < linkList->size(); i++) {
		int idx1;

		if (linkList->size() <= 1) {
			if (linkList->size() == 1)
				idx1 = getDirBySize((*linkList)[0], movinfo.destPos.x - movinfo.sourcePos.x, movinfo.destPos.y - movinfo.sourcePos.y);
			else
				idx1 = getDirBySize(nullptr, movinfo.destPos.x - movinfo.sourcePos.x, movinfo.destPos.y - movinfo.sourcePos.y);

			point.y = -1;
			rect.bottom = -1;
			rect.right = -1;
			rect.top = -1;
			rect.left = -1;
		} else {
			idx1 = getLinkDir(linkList, i, &rect, &point);
		}

		if (idx1 != prevSubIndex) {
			prevSubIndex = idx1;
			subIndex = idx1;

			movinfo.items.push_back(GmctlPathItem());
			elem = &movinfo.items.back();
			elem->direction = subIndex;
			elem->x = rect.left;
			elem->y = rect.top;
			elem->z = -1;
		}

		if (i != linkList->size() - 1) {
			for (;;) {
				i++;
				if (getLinkDir(linkList, i, &rect, nullptr) != prevSubIndex) {
					i--;
					getLinkDir(linkList, i, &rect, &point);

					break;
				}

				if (i == linkList->size() - 1)
					break;
			}
		}

		if (movinfo.items.back().direction != 10) {
			subIndex = prevSubIndex;

			movinfo.items.push_back(GmctlPathItem());
			elem = &movinfo.items.back();
			elem->direction = 10;
			elem->x = -1;
			elem->y = -1;
			elem->z = -1;

			movinfo.items.push_back(GmctlPathItem());
			elem = &movinfo.items.back();
			elem->direction = prevSubIndex;
			if (i == linkList->size() - 1) {
				elem->x = movinfo.destPos.x;
				elem->y = movinfo.destPos.y;
				elem->z = movinfo.destZ;
			} else {
				elem->x = rect.right;
				elem->y = rect.bottom;
				elem->z = point.y;
			}
		}
	}

	if (subIndex != movinfo.destDir) {
		movinfo.items.push_back(GmctlPathItem());
		elem = &movinfo.items.back();
		elem->direction = movinfo.destDir;
		elem->x = movinfo.destPos.x;
		elem->y = movinfo.destPos.y;
		elem->z = movinfo.destZ;
	}
}

static MessageQueue *newWalkQueue();

// A SHOW that keeps the position: the object, its copy, the movement of its statics
static void setShowParams(Command *show, int aniId, int copy, int moveId) {
	show->setParamInt("aniId", aniId);
	show->setParamInt("copy", copy);
	if (moveId != -1)
		show->setParamInt("moveId", moveId);
}

MessageQueue *MctlGraph::makeWholeQueue(GmctlMqStruct &mctlMQ) {
	debugC(4, kDebugPathfinding, "MctlGraph::makeWholeQueue(...)");

	GmctlMqStruct movinfo(mctlMQ);

	int curX = mctlMQ.sourcePos.x;
	int curY = mctlMQ.sourcePos.y;
	int curDistance = mctlMQ.sourceZ;

	MessageQueue *mq = newWalkQueue();

	int numItems = mctlMQ.items.size();

	for (int i = 0; i < numItems - 1; i++) {
		if (mctlMQ.items[i + 1].direction != 10) {
			MG2I *mg2i;

			if (i >= numItems - 2 || mctlMQ.items[i + 2].direction != 10) {
				movinfo.flags = 0;
				mg2i = &_aniData[mctlMQ.objectIndex]._directions[mctlMQ.items[i].direction]._turnS[mctlMQ.items[i + 1].direction];
			} else {
				movinfo.flags = 2;
				mg2i = &_aniData[mctlMQ.objectIndex]._directions[mctlMQ.items[i].direction]._turn[mctlMQ.items[i + 1].direction];
			}
			if (i < numItems - 2
				|| (mctlMQ.items[i].x == mctlMQ.items[i + 1].x
					&& mctlMQ.items[i].y == mctlMQ.items[i + 1].y)
				 || mctlMQ.items[i].x == -1
				 || mctlMQ.items[i].y == -1
				 || mctlMQ.items[i + 1].x == -1
				 || mctlMQ.items[i + 1].y == -1) {

				Command *ex;
				if (g_ngi->_gameVersion >= 201501) {
					ex = new Command(kCmdStartMovement, true);
					ex->setParamInt("aniId", _aniData[mctlMQ.objectIndex]._objectId);
					ex->setParamInt("moveId", mg2i->_movementId);
					ex->setParamBool("mirror", mg2i->_mirror);
					ex->setParamInt("copy", static_cast<uint16>(_aniData[mctlMQ.objectIndex]._ani->_copyId));
				} else {
					ex = new Command(_aniData[mctlMQ.objectIndex]._objectId, kCmdStartMovement, mg2i->_movementId, 0, 0, 0, 1, 0, 0, 0);

					ex->_excFlags |= 2;
					ex->_mirror = mg2i->_mirror;
					ex->_param = _aniData[mctlMQ.objectIndex]._ani->_copyId;
					ex->_wait = 1;
					ex->_z = -1;
				}
				mq->addCommandToEnd(ex);

				curX += mg2i->_deltaX;
				curY += mg2i->_deltaY;
			} else {
				MakeQueueStruct mkQueue;

				mkQueue.reset();

				mkQueue.ani = _aniData[mctlMQ.objectIndex]._ani;
				mkQueue.staticsId2 = mg2i->_movement->_nextStatic->_id;
				mkQueue.x1 = mctlMQ.items[i + 1].x;
				mkQueue.y1 = mctlMQ.items[i + 1].y;
				mkQueue.destZ = mctlMQ.items[i + 1].z;
				mkQueue.staticsId1 = mg2i->_movement->_prevStatic->_id;

				mkQueue.x2 = mctlMQ.items[i].x;
				mkQueue.y2 = mctlMQ.items[i].y;
				mkQueue.cycleCount = 1;
				mkQueue.flags = 0x7f;
				mkQueue.movementId = mg2i->_movementId;

				MessageQueue *mq2 = _aniHandler.makeRunQueue(&mkQueue);
				if (!mq2) {
					warning("STUB/untested: CMctlGraph::MakeWholeQueue: MakeRunQueue gave no queue (the original crashes)");
					delete mq;
					return nullptr;
				}
				mq->mergeQueue(mq2);
				if (g_ngi->_gameVersion < 201501)
					delete mq2;

				curX = mctlMQ.items[i + 1].x;
				curY = mctlMQ.items[i + 1].y;
			}
		} else {
			movinfo.destDir = mctlMQ.items[i].direction;
			movinfo.sourceDir = movinfo.destDir;
			movinfo.sourcePos.y = curY;
			movinfo.sourcePos.x = curX;

			movinfo.sourceZ = curDistance;
			movinfo.destPos.x = mctlMQ.items[i + 2].x;
			movinfo.destPos.y = mctlMQ.items[i + 2].y;
			movinfo.destZ = mctlMQ.items[i + 2].z;

			if (i < numItems - 4
				&& mctlMQ.items[i + 2].direction != 10
				&& mctlMQ.items[i + 3].direction != 10
				&& mctlMQ.items[i + 2].direction != mctlMQ.items[i + 3].direction
				&& mctlMQ.items[i + 4].direction == 10) {

				MG2I *m = &_aniData[mctlMQ.objectIndex]._directions[mctlMQ.items[i + 2].direction]._turn[mctlMQ.items[i + 3].direction];

				if (movinfo.destDir && movinfo.destDir != 1) {
					movinfo.destPos.y -= m->_deltaY;
					movinfo.flags = (movinfo.flags & 2) | 1;
				} else {
					movinfo.destPos.x -= m->_deltaX;
					movinfo.flags = (movinfo.flags & 2) | 1;
				}

			} else if (i < numItems - 3
				&& mctlMQ.items[i + 2].direction != 10
				&& mctlMQ.items[i + 3].direction != 10
				&& mctlMQ.items[i + 2].direction != mctlMQ.items[i + 3].direction) {

				MG2I *m = &_aniData[mctlMQ.objectIndex]._directions[mctlMQ.items[i + 2].direction]._turnS[mctlMQ.items[i + 3].direction];
				movinfo.destPos.x -= m->_deltaX;
				movinfo.destPos.y -= m->_deltaY;
				movinfo.flags = (movinfo.flags & 2) | (mctlMQ.flags & 1);

			} else {
				movinfo.flags = (movinfo.flags & 2) | (mctlMQ.flags & 1);
			}

			i++; // intentional

			MessageQueue *mq2 = makeLineQueue(&movinfo);

			if (!mq2) {
				delete mq;
				return nullptr;
			}

			mq->mergeQueue(mq2);

			if (g_ngi->_gameVersion < 201501)
				delete mq2;

			curX = movinfo.destPos.x;
			curY = movinfo.destPos.y;
			curDistance = movinfo.destZ;
		}
	}

	mctlMQ.destPos.x = movinfo.destPos.x;
	mctlMQ.destPos.y = movinfo.destPos.y;

	return mq;
}

int MctlGraph::detachObject(AniObject *obj) {
	debugC(4, kDebugPathfinding, "MctlGraph::detachObject(%d)", obj->_id);

	// CMctlGraph::DetachObject: CMovGraph::DetachObject, then the walk table entry
	MovGraph::detachObject(obj);
	const int idx = getObjIndex(tableKey(obj));
	if (idx < 0)
		return 0;

	_aniData.remove_at(idx);
	return 1;
}

void MctlGraph::detachAllObjects() {
	debugC(4, kDebugPathfinding, "MctlGraph::detachAllObjects()");
	// CMctlGraph::DetachAllObjects: the base class frees the per-object path lists first
	MovGraph::detachAllObjects();
	_aniData.clear();
}

MessageQueue *MctlGraph::startMove(AniObject *ani, float x, float y, int fuzzyMatch, int staticsId, bool mirror) {
	// CMctlGraph::StartMove (1AA2FE): MakeQueue, RunQueueWithAni
	if (g_ngi->_gameVersion >= 201501) {
		MessageQueue *queue = makeQueue(ani, x, y, fuzzyMatch, staticsId, mirror);
		if (queue)
			_scene->runQueueObject(queue, ani, 0);
		return queue;
	}

	const int xpos = static_cast<int>(x);
	const int ypos = static_cast<int>(y);
	debugC(4, kDebugPathfinding, "MctlGraph::startMove(*%d, %d, %d, %d, %d)", ani->_id, xpos, ypos, fuzzyMatch, staticsId);

	if (!ani->isIdle())
		return nullptr;

	if (ani->_flags & 0x100)
		return nullptr;

	debugC(1, kDebugPathfinding, "WWW 3");
	MessageQueue *mq = makeQueue(ani, xpos, ypos, fuzzyMatch, staticsId, mirror);

	if (!mq)
		return nullptr;

	if (ani->currMovement()) {
		if (mq->getCount() <= 1 || mq->getCommandByIndex(0)->_cmd != kCmdSetStatic) {
			PicAniInfo picAniInfo;

			ani->getPicAniInfo(picAniInfo);
			ani->updateStepPos();
			MessageQueue *mq1 = makeQueue(ani, xpos, ypos, fuzzyMatch, staticsId);

			ani->setPicAniInfo(picAniInfo);

			if (mq1) {
				delete mq;

				mq = mq1;
			}
		} else {
			ani->setCurMovement(nullptr);
		}
	}

	if (!mq->run(ani)) {
		delete mq;

		return nullptr;
	}

	return mq;
}

// CMctlGraph::MakeQueue: CMctrlMessageQueue(scene, 1, 1), interrupt state 1
static MessageQueue *newWalkQueue() {
	if (g_ngi->_gameVersion >= 201501)
		return new MctrlMessageQueue(nullptr, true, 1); // Scene::addQueue gives it its scene
	return new MessageQueue(g_ngi->_globalMessageQueueList->compact());
}

// CMctlGraph::ResetObjMove (1AA3C2): after a failed MakeQueue the stopped movement restarts
// at its frame and center; nothing when no movement ran (id 0)
void MctlGraph::resetObjMove(AniObject *ani, int movementId, Vector2 center, int frame) {
	if (movementId == 0)
		return;

	debugC(1, kDebugInfo, "INFO t %u WALK reset: the movement %d of %d goes back to frame %d at the center %g,%g", g_system->getMillis(), movementId, ani->_id, frame, center.x, center.y);

	ani->startMovement(movementId, 0, -1, false, false, false, -1);
	ani->setCurFrame(frame, true, false);
	ani->setCenterF(center.x, center.y);
}

MessageQueue *MctlGraph::makeQueue(AniObject *obj, float x, float y, int fuzzyMatch, int staticsId, bool mirror) {
	const int xpos = static_cast<int>(x);
	const int ypos = static_cast<int>(y);
	LinkOrNode linkInfoDest;
	LinkOrNode linkInfoSource;
	GmctlMqStruct mctlMQ1;
	PicAniInfo picAniInfo;
	Common::Point point;

	debugC(1, kDebugPathfinding, "MctlGraph::makeQueue(%d, %d, %d, %d, %d)", obj->_id, xpos, ypos, fuzzyMatch, staticsId);
	// --debugflags=info: walks asked for and refusals
	debugC(1, kDebugInfo, "INFO t %u WALK of %d from %d,%d to %d,%d fuzzy %d statics %d%s", g_system->getMillis(), obj->_id, obj->pivotX(), obj->pivotY(), xpos, ypos, fuzzyMatch, staticsId,
		obj->currMovement() ? " (while a movement runs)" : "");

	int idx = getObjIndex(tableKey(obj));

	if (idx < 0) {
		debugC(1, kDebugInfo, "INFO t %u WALK refused: the object %d is not in this graph", g_system->getMillis(), obj->_id);
		return nullptr;
	}

	linkInfoSource.link = nullptr;
	linkInfoSource.node = nullptr;

	linkInfoDest.link = nullptr;
	linkInfoDest.node = nullptr;

	point.x = 0;

	obj->getPicAniInfo(picAniInfo);

	const bool revised = g_ngi->_gameVersion >= 201501;
	const int startStaticsId = obj->currStatics()->_id;
	if (revised && (staticsId & 0x4000)) {
		// Windows scene code passes the facing as 0x4000 | id, the 2015 build as a separate argument
		// (CMctlGraph::MakeQueue a7)
		mirror = true;
		staticsId &= ~0x4000;
	}

	int idxsub;
	const bool objMirror = revised && (obj->_flags & 8);

	if (obj->currMovement())
		idxsub = getDirByMovement(idx, obj->currMovement()->_id, objMirror);
	else
		idxsub = getDirByStatics(idx, obj->currStatics()->_id, objMirror);

	bool subMgm = false;

	if (idxsub == -1 && revised) {
		// CMctlGraph::MakeQueue: GetDirByTurn, then the facing of the object
		// +168, also when the object stands
		idxsub = getDirByTurn(idx, obj->currMovement() ? obj->currMovement()->_id : obj->getLastMovementId(), objMirror);
		if (idxsub == -1) {
			idxsub = getDirByPoint(idx, obj);
			if (idxsub == -1)
				idxsub = objMirror ? 1 : 0;
		}
	} else if (idxsub == -1) {
		debugC(1, kDebugPathfinding, "WWW 4");
		idxsub = getDirByPoint(idx, obj);
		subMgm = true;

		if (idxsub == -1) {
			debugC(1, kDebugInfo, "INFO t %u WALK refused: no direction for the statics of the object", g_system->getMillis());
			return nullptr;
		}
	}

	// CMctlGraph::MakeQueue keeps id (+168), center and frame for ResetObjMove
	int resetMovementId = 0;
	int resetFrame = 0;
	Vector2 resetCenter;
	resetCenter.x = -1.0f;
	resetCenter.y = -1.0f;

	if (obj->currMovement() && revised) {
		resetMovementId = obj->currMovement()->_id; // +168 is the running movement while one runs
		resetCenter = obj->getCenterF();
		resetFrame = obj->getCurFrame();

		// CAniObject::StopMovementToPrev, then SetCenter(x before, y now)
		obj->stopMovementToPrev(true);
		obj->setCenterF(resetCenter.x, obj->getCenterF().y);
	} else if (obj->currMovement()) {
		int newx, newy;

		if (subMgm) {
			obj->_messageQueueId = 0;
			obj->setStatic(_aniData[idx]._directions[idxsub]._prevStaticId);
			newx = obj->pivotX();
			newy = obj->pivotY();
		} else {
			point = obj->currMovement()->getMovementSize(0, picAniInfo.curFrame);
			newx = obj->currMovement()->_x - point.x;
			newy = obj->currMovement()->_y - point.y;
			if (idxsub != 1 && idxsub) {
				if (idxsub == 2 || idxsub == 3) {
					newy = obj->currMovement()->_y;
				}
			} else {
				newx = obj->currMovement()->_x;
			}
		}

		obj->setCurMovement(nullptr);
		obj->setPos(newx, newy);
	}

	// CMctlGraph::MakeQueue: the walk starts at the center of the texture, cut to whole numbers
	int startX = obj->pivotX();
	int startY = obj->pivotY();
	if (revised) {
		const Vector2 center = obj->getCenterF();
		startX = static_cast<int>(center.x);
		startY = static_cast<int>(center.y);
	}

	// CMctlGraph::MakeQueue: already there within one pixel
	// 2015: the target is the float of the caller
	const bool near = revised ? (fabsf(static_cast<float>(startX) - x) <= 1.0f && fabsf(static_cast<float>(startY) - y) <= 1.0f) : (startX == xpos && startY == ypos);
	if (near) {
		MessageQueue *mq = newWalkQueue();

		if (staticsId && obj->currStatics()->_id != staticsId) {
			int idxwalk = getDirByStatics(idx, staticsId, mirror);
			if (idxwalk == -1 || (revised && !_aniData[idx]._directions[idxsub]._turnS[idxwalk]._movementId)) {
				if (revised)
					resetObjMove(obj, resetMovementId, resetCenter, resetFrame);
				else
					obj->setPicAniInfo(picAniInfo);

				delete mq;

				return nullptr;
			}

			Command *ex;
			if (revised) {
				const MG2I &turn = _aniData[idx]._directions[idxsub]._turnS[idxwalk];
				ex = new Command(kCmdStartMovement, true);
				ex->setParamInt("aniId", obj->_id);
				ex->setParamInt("moveId", turn._movementId);
				ex->setParamBool("mirror", turn._mirror);
				ex->setParamInt("copy", static_cast<uint16>(obj->_copyId));
			} else {
				ex = new Command(picAniInfo.objectId, kCmdStartMovement, _aniData[idx]._directions[idxsub]._turnS[idxwalk]._movementId, 0, 0, 0, 1, 0, 0, 0);

				ex->_wait = 1;
				ex->_param = picAniInfo.copyId;
				ex->_excFlags |= 2;
			}

			mq->addCommandToEnd(ex);
		} else if (!revised) {
			Command *ex = new Command(picAniInfo.objectId, kCmdSetStatic, obj->currStatics()->_id, 0, 0, 0, 1, 0, 0, 0);

			ex->_param = picAniInfo.copyId;
			ex->setStaticParams(picAniInfo.objectId, obj->currStatics()->_id, picAniInfo.copyId);
			ex->_excFlags |= 3;
			mq->addCommandToEnd(ex);

			ex = new Command(picAniInfo.objectId, kCmdShow, -1, obj->pivotX(), obj->pivotY(), 0, 1, 0, 0, 0);

			ex->_z = -1;
			ex->_param = picAniInfo.copyId;
			setShowParams(ex, picAniInfo.objectId, picAniInfo.copyId, -1);
			ex->_excFlags |= 3;
			mq->addCommandToEnd(ex);
		}

		// 2015: the object stays where the movement stopped (the original returns the empty queue)
		if (!revised)
			obj->setPicAniInfo(picAniInfo);

		return mq;
	}

	linkInfoSource.node = getHitNode(startX, startY, 0);

	if (!linkInfoSource.node) {
		linkInfoSource.link = getHitLink(startX, startY, idxsub, 0);

		if (!linkInfoSource.link) {
			linkInfoSource.link = getNearestLink(startX, startY);

			if (!linkInfoSource.link) {
				debugC(1, kDebugInfo, "INFO t %u WALK refused: no link near the start %d,%d", g_system->getMillis(), startX, startY);
				if (revised)
					resetObjMove(obj, resetMovementId, resetCenter, resetFrame);
				else
					obj->setPicAniInfo(picAniInfo);

				return nullptr;
			}
		}
	}

	linkInfoDest.node = getHitNode(xpos, ypos, fuzzyMatch);

	if (!linkInfoDest.node) {
		linkInfoDest.link = getHitLink(xpos, ypos, idxsub, fuzzyMatch);

		if (!linkInfoDest.link) {
			debugC(1, kDebugInfo, "INFO t %u WALK refused: the target %d,%d is on no node or link", g_system->getMillis(), xpos, ypos);
			if (revised)
				resetObjMove(obj, resetMovementId, resetCenter, resetFrame);
			else
				obj->setPicAniInfo(picAniInfo);

			return nullptr;
		}
	}

	MovGraphLinkList tempLinkList;
	double minPath = iterate(&linkInfoSource, &linkInfoDest, &tempLinkList);

	debugC(0, kDebugPathfinding, "MctlGraph::makeQueue(): path: %g  parts: %d", minPath, tempLinkList.size());

	if (minPath < 0.0 || ((linkInfoSource.node != linkInfoDest.node || !linkInfoSource.node) && !tempLinkList.size())) {
		debugC(1, kDebugInfo, "INFO t %u WALK refused: no path (%g)", g_system->getMillis(), minPath);
		if (revised)
			resetObjMove(obj, resetMovementId, resetCenter, resetFrame);
		return nullptr;
	}

	mctlMQ1.clear();

	mctlMQ1.sourceDir = idxsub;
	mctlMQ1.sourcePos.x = startX;
	mctlMQ1.sourcePos.y = startY;

	int dx1 = startX;
	int dy1 = startY;
	int dx2 = 0;
	int dy2 = 0;

	if (linkInfoSource.node)
		mctlMQ1.sourceZ = linkInfoSource.node->_z;
	else
		mctlMQ1.sourceZ = linkInfoSource.link->_graphSrc->_z;

	if (linkInfoDest.node) {
		dx2 = linkInfoDest.node->_x;
		dy2 = linkInfoDest.node->_y;

		mctlMQ1.destPos.x = linkInfoDest.node->_x;
		mctlMQ1.destPos.y = linkInfoDest.node->_y;

		mctlMQ1.destZ = linkInfoDest.node->_z;
	} else if (revised) {
		// the target stays a float vector, the depth is cut in float and double steps
		MovGraphNode *nod = linkInfoDest.link->_graphSrc;
		const double dz = static_cast<float>(linkInfoDest.link->_graphDst->_z - nod->_z);
		const double dx = static_cast<float>(x - nod->_x);
		const double dy = static_cast<float>(y - nod->_y);
		const double dst = sqrt(dx * dx + dy * dy);

		mctlMQ1.destPos.x = x;
		mctlMQ1.destPos.y = y;
		mctlMQ1.destZ = armInt(nod->_z + static_cast<float>(armInt(dz * (dst / linkInfoDest.link->_length))));
		putToLink(&mctlMQ1.destPos, linkInfoDest.link, 1);
	} else {
		mctlMQ1.destPos.x = xpos;
		mctlMQ1.destPos.y = ypos;

		MovGraphNode *nod = linkInfoDest.link->_graphSrc;
		double dst1 = sqrt((double)((ypos - nod->_y) * (ypos - nod->_y) + (xpos - nod->_x) * (xpos - nod->_x)));
		int dst = linkInfoDest.link->_graphDst->_z - nod->_z;

		mctlMQ1.destZ = nod->_z + (int)(dst1 * (double)dst / linkInfoDest.link->_length);

		Common::Point linked(static_cast<int>(mctlMQ1.destPos.x), static_cast<int>(mctlMQ1.destPos.y));
		putToLink(&linked, linkInfoDest.link, 1);
		mctlMQ1.destPos.x = linked.x;
		mctlMQ1.destPos.y = linked.y;

		dx1 = mctlMQ1.sourcePos.x;
		dy1 = mctlMQ1.sourcePos.y;
		dx2 = mctlMQ1.destPos.x;
		dy2 = mctlMQ1.destPos.y;
	}

	int sizeX = dx2 - dx1;
	int sizeY = dy2 - dy1;
	if (revised) {
		// the original takes the float vector from the source to the target
		sizeX = static_cast<int>(mctlMQ1.destPos.x - mctlMQ1.sourcePos.x);
		sizeY = static_cast<int>(mctlMQ1.destPos.y - mctlMQ1.sourcePos.y);
	}

	if (staticsId) {
		mctlMQ1.destDir = getDirByStatics(idx, staticsId, mirror);
	} else if (tempLinkList.size() <= 1) {
		if (tempLinkList.size() == 1)
			mctlMQ1.destDir = getDirBySize(tempLinkList[0], sizeX, sizeY);
		else
			mctlMQ1.destDir = getDirBySize(nullptr, sizeX, sizeY);
	} else if (revised) {
		// the original passes the first element of the list
		mctlMQ1.destDir = getLinkDir(&tempLinkList, 0, nullptr, nullptr);
	} else {
		mctlMQ1.destDir = getLinkDir(&tempLinkList, tempLinkList.size() - 1, nullptr, nullptr);
	}

	mctlMQ1.flags = fuzzyMatch != 0;

	if (revised) {
		// the object index of the record is 0, the statics is the one before the movement stopped
		if (_aniData[mctlMQ1.objectIndex]._directions[mctlMQ1.sourceDir]._prevStaticId != startStaticsId)
			mctlMQ1.flags |= 2;
	} else if (_aniData[mctlMQ1.objectIndex]._directions[idxsub]._prevStaticId != obj->currStatics()->_id) {
		mctlMQ1.flags |= 2;
	}

	generateList(mctlMQ1, &tempLinkList, &linkInfoSource, &linkInfoDest);

	MessageQueue *mq = makeWholeQueue(mctlMQ1);

	linkInfoDest.node = getHitNode(mctlMQ1.destPos.x, mctlMQ1.destPos.y, fuzzyMatch);

	if (!linkInfoDest.node)
		linkInfoDest.link = getHitLink(mctlMQ1.destPos.x, mctlMQ1.destPos.y, mctlMQ1.destDir, fuzzyMatch);

	if (fuzzyMatch || linkInfoDest.link || linkInfoDest.node) {
		if (!revised && mq && mq->getCount() > 0 && picAniInfo.movementId) {
			Command *ex = mq->getCommandByIndex(0);

			if (ex && (ex->_cmd == kCmdStartMovement || ex->_cmd == kCmdStartSliding)
					&& picAniInfo.movementId == ex->_messageNum
					&& picAniInfo.targetFrame == ex->_z) {
				mq->removeCommand(0, 1);
			} else {
				ex = new Command(picAniInfo.objectId, kCmdShow, ex->_messageNum, obj->pivotX(), obj->pivotY(), 0, 1, 0, 0, 0);
				ex->_z = -1;
				ex->_param = picAniInfo.copyId;
				setShowParams(ex, picAniInfo.objectId, picAniInfo.copyId, ex->_messageNum);
				ex->_excFlags |= 2;
				mq->addCommandToFront(ex);

				ex = new Command(picAniInfo.objectId, kCmdSetStatic, _aniData[idx]._directions[idxsub]._prevStaticId, 0, 0, 0, 1, 0, 0, 0);

				ex->_param = picAniInfo.copyId;
				ex->setStaticParams(picAniInfo.objectId, _aniData[idx]._directions[idxsub]._prevStaticId, picAniInfo.copyId);
				ex->_excFlags |= 3;
				mq->addCommandToFront(ex);
			}
		}
	} else {
		delete mq;
		mq = nullptr;

		// 2015: on success the object stays stopped; on failure ResetObjMove restores it
		if (revised)
			resetObjMove(obj, resetMovementId, resetCenter, resetFrame);
	}

	if (!revised)
		obj->setPicAniInfo(picAniInfo);

	return mq;
}

bool MctlGraph::checkPoint(float fx, float fy) {
	const int x = static_cast<int>(fx);
	const int y = static_cast<int>(fy);
	return getHitNode(x, y, 0) || getHitLink(x, y, -1, 0);
}

MovGraphNode *MctlGraph::getHitNode(int x, int y, int strictMatch) {
	for (NodeList::iterator i = _nodes.begin(); i != _nodes.end(); ++i) {
		assert((*i)->_objtype == kObjTypeMovGraphNode);

		MovGraphNode *node = *i;

		if (!strictMatch) {
			if (abs(node->_x - x) < 15 && abs(node->_y - y) < 15)
				return node;
		} else {
			if (node->_x == x && node->_y == y)
				return node;
		}
	}

	return nullptr;
}

int MctlGraph::getDirBySize(MovGraphLink *lnk, int x, int y) {
	bool cond;

	if (lnk)
		cond = abs(lnk->_graphDst->_x - lnk->_graphSrc->_x) > abs(lnk->_graphDst->_y - lnk->_graphSrc->_y);
	else
		cond = abs(x) > abs(y);

	if (cond)
		return x <= 0;
	else
		return ((y > 0) + 2);
}

int MctlGraph::getLinkDir(MovGraphLinkList *linkList, int idx, Common::Rect *rect, Common::Point *point) {
	debugC(4, kDebugPathfinding, "MctlGraph::getLinkDir(...)");

	MovGraphNode *node1 = (*linkList)[idx]->_graphSrc;
	MovGraphNode *node2 = (*linkList)[idx]->_graphDst;
	MovGraphNode *node3 = node1;

	if (idx != 0) {
		MovGraphLink *lnk = (*linkList)[idx - 1];

		if (lnk->_graphDst != node1) {
			if (lnk->_graphSrc != node1) {
				if (lnk->_graphDst == node2 || lnk->_graphSrc == node2) {
					node3 = node2;
					node2 = node1;
				}
				goto LABEL_7;
			}
		}
		node3 = node1;
	} else if (idx != (int)(linkList->size() - 1)) {
		MovGraphLink *lnk = (*linkList)[idx + 1];

		if (lnk->_graphDst == node1 || lnk->_graphSrc == node1) {
			node3 = node2;
			node2 = node1;
		} else if (lnk->_graphDst == node2 || lnk->_graphSrc == node2) {
			node3 = node1;
		}
	}

 LABEL_7:
	if (rect) {
		rect->left = node3->_x;
		rect->top = node3->_y;
		rect->right = node2->_x;
		rect->bottom = node2->_y;
	}
	if (point) {
		point->x = node3->_z;
		point->y = node2->_z;
	}

	if (abs(node3->_x - node2->_x) <= abs(node3->_y - node2->_y))
		return (node3->_y < node2->_y) + 2;
	else
		return node3->_x >= node2->_x;
}

MessageQueue *MctlGraph::makeLineQueue(GmctlMqStruct *info) {
	debugC(4, kDebugPathfinding, "MctlGraph::makeLineQueue(...)");

	if (g_ngi->_gameVersion >= 201501)
		return makeLineQueueAndroid(info);

	int mx1 = 0;
	int my1 = 0;

	if (!(info->flags & 2)) {
		mx1 = _aniData[info->objectIndex]._directions[info->sourceDir]._walk[0]._deltaX;
		my1 = _aniData[info->objectIndex]._directions[info->sourceDir]._walk[0]._deltaY;
	}

	int mx2 = 0;
	int my2 = 0;

	if (!(info->flags & 4)) {
		mx2 = _aniData[info->objectIndex]._directions[info->sourceDir]._walk[2]._deltaX;
		my2 = _aniData[info->objectIndex]._directions[info->sourceDir]._walk[2]._deltaY;
	}

	Common::Point point;

	int y = info->destPos.y - info->sourcePos.y - my2 - my1;
	int x = info->destPos.x - info->sourcePos.x - mx2 - mx1;
	int a2 = 0;
	int mgmLen;

	const MG2I *walk = _aniData[info->objectIndex]._directions[info->sourceDir]._walk;
	point = _aniHandler.getNumCycles(walk[1]._movement, walk[1]._mirror ? -x : x, y, &mgmLen, &a2, info->flags & 1);
	if (walk[1]._mirror)
		point.x = -point.x;

	int x1 = point.x;
	int y1 = point.y;

	if (!(info->flags & 1)) {
		if (info->sourceDir == 1 || info->sourceDir == 0) {
			a2 = -1;
			x1 = mgmLen * _aniData[info->objectIndex]._directions[info->sourceDir]._walk[1]._deltaX;
			x = x1;
			info->destPos.x = x1 + info->sourcePos.x + mx1 + mx2;
		}
	}

	if (!(info->flags & 1)) {
		if (info->sourceDir == 2 || info->sourceDir == 3) {
			a2 = -1;
			y1 = mgmLen * _aniData[info->objectIndex]._directions[info->sourceDir]._walk[1]._deltaY;
			y = y1;
			info->destPos.y = y1 + info->sourcePos.y + my1 + my2;
		}
	}

	int cntX = 0;
	int cntY = 0;

	if (!(info->flags & 2)) {
		cntX = _aniData[info->objectIndex]._directions[info->sourceDir]._walk[0]._movement->countPhasesWithFlag(-1, 1);
		cntY = _aniData[info->objectIndex]._directions[info->sourceDir]._walk[0]._movement->countPhasesWithFlag(-1, 2);
	}

	if (mgmLen > 1) {
		cntX += (mgmLen - 1) * _aniData[info->objectIndex]._directions[info->sourceDir]._walk[1]._movement->countPhasesWithFlag(-1, 1);
		cntY += (mgmLen - 1) * _aniData[info->objectIndex]._directions[info->sourceDir]._walk[1]._movement->countPhasesWithFlag(-1, 2);
	}

	if (mgmLen > 0) {
		cntX += _aniData[info->objectIndex]._directions[info->sourceDir]._walk[1]._movement->countPhasesWithFlag(a2, 1);
		cntY += _aniData[info->objectIndex]._directions[info->sourceDir]._walk[1]._movement->countPhasesWithFlag(a2, 2);
	}

	if (!(info->flags & 4)) {
		cntX += _aniData[info->objectIndex]._directions[info->sourceDir]._walk[2]._movement->countPhasesWithFlag(-1, 1);
		cntY += _aniData[info->objectIndex]._directions[info->sourceDir]._walk[2]._movement->countPhasesWithFlag(-1, 2);
	}

	int dx1 = x - x1;
	int dy1 = y - y1;

	if (cntX)
		x1 = (int)((double)dx1 / (double)cntX);
	else
		x1 = 0;

	if (cntY)
		y1 = (int)((double)dy1 / (double)cntY);
	else
		y1 = 0;

	int v34 = dx1 - cntX * x1;
	int v35 = dy1 - cntY * y1;
	Common::Point x2;
	Common::Point y2(v34, v35);

	if (v34)
		x2.x = v34 / abs(v34);
	else
		x2.x = 0;

	if (v35)
		x2.y = v35 / abs(v35);
	else
		x2.y = 0;

	MessageQueue *mq = new MessageQueue(g_ngi->_globalMessageQueueList->compact());
	Command *ex;

	if (info->flags & 2) {
		ex = new Command(
							_aniData[info->objectIndex]._objectId,
							kCmdShow,
							_aniData[info->objectIndex]._directions[info->sourceDir]._walk[1]._movementId,
							info->sourcePos.x,
							info->sourcePos.y,
							0,
							1,
							0,
							0,
							0);

		ex->_z = info->sourceZ;

		ex->_param = _aniData[info->objectIndex]._ani->_copyId;
		ex->_wait = 1;
		ex->_excFlags |= 2;
	} else {
		ex = new Command(
							 _aniData[info->objectIndex]._objectId,
							 kCmdShow,
							 _aniData[info->objectIndex]._directions[info->sourceDir]._walk[0]._movementId,
							 info->sourcePos.x,
							 info->sourcePos.y,
							 0,
							 1,
							 0,
							 0,
							 0);

		ex->_z = info->sourceZ;

		ex->_param = _aniData[info->objectIndex]._ani->_copyId;
		ex->_wait = 1;
		ex->_excFlags |= 2;
		mq->addCommandToEnd(ex);

		ex = _aniHandler.createCommand(
								  _aniData[info->objectIndex]._directions[info->sourceDir]._walk[0]._movement,
								  _aniData[info->objectIndex]._objectId,
								  x1,
								  y1,
								  x2,
								  y2,
								  -1);
		ex->_mirror = walk[0]._mirror;
		ex->_parId = mq->_listId;
		ex->_param = _aniData[info->objectIndex]._ani->_copyId;
	}

	mq->addCommandToEnd(ex);

	for (int i = 0; i < mgmLen; ++i) {
		int par;

		if (i == mgmLen - 1)
			par = a2;
		else
			par = -1;

		ex = _aniHandler.createCommand(
								  _aniData[info->objectIndex]._directions[info->sourceDir]._walk[1]._movement,
								  _aniData[info->objectIndex]._objectId,
								  x1,
								  y1,
								  x2,
								  y2,
								  par);
		ex->_mirror = walk[1]._mirror;
		ex->_parId = mq->_listId;
		ex->_param = _aniData[info->objectIndex]._ani->_copyId;
		mq->addCommandToEnd(ex);
	}

	if (!(info->flags & 4)) {
		ex = _aniHandler.createCommand(
								  _aniData[info->objectIndex]._directions[info->sourceDir]._walk[2]._movement,
								  _aniData[info->objectIndex]._objectId,
								  x1,
								  y1,
								  x2,
								  y2,
								  -1);
		ex->_mirror = walk[2]._mirror;
		ex->_parId = mq->_listId;
		ex->_param = _aniData[info->objectIndex]._ani->_copyId;

		mq->addCommandToEnd(ex);
	}

	ex = new Command(_aniData[info->objectIndex]._objectId, kCmdShow, -1, info->destPos.x, info->destPos.y, 0, 1, 0, 0, 0);
	ex->_z = info->destZ;

	ex->_param = _aniData[info->objectIndex]._ani->_copyId;
	ex->_wait = 0;
	ex->_excFlags |= 2;

	mq->addCommandToEnd(ex);

	return mq;
}

// the SHOW of CMctlGraph::MakeLineQueue: x, y, z only when set, the facing of the movement
static Command *newLineShow(int aniId, int copy, int movementId, bool mirror, float x, float y, int z) {
	Command *show = new Command();
	show->_cmd = kCmdShow;
	show->_excFlags = 2;
	show->setParamInt("aniId", aniId);
	if (movementId != -1)
		show->setParamInt("moveId", movementId);
	show->_args["mirror"] = mirror ? "1" : "0";
	show->_x = -1;
	show->_y = -1;
	show->_z = -1;
	if (x != -1.0f)
		show->setParamFloat("x", x);
	if (y != -1.0f)
		show->setParamFloat("y", y);
	if (z != -1)
		show->setParamFloat("z", (float)z);
	show->setParamInt("copy", copy);
	show->_parentId = aniId;
	show->_messageNum = movementId;
	show->_auxParam = mirror;
	return show;
}

// CMctlGraph::MakeLineQueue (1AB174)
MessageQueue *MctlGraph::makeLineQueueAndroid(GmctlMqStruct *info) {
	GmctlAni &data = _aniData[info->objectIndex];
	const MG2I *walk = data._directions[info->sourceDir]._walk;
	const int flags = info->flags;
	const int aniId = data._objectId;
	const int copy = data._ani->_copyId;

	debugC(4, kDebugPathfinding, "CMctlGraph::MakeLineQueue-: Src=(%d,%d),Dest=(%d,%d)", (int)info->sourcePos.x, (int)info->sourcePos.y, (int)info->destPos.x, (int)info->destPos.y);

	float startX = 0.0f;
	float startY = 0.0f;
	if (!(flags & 2)) {
		startX = walk[0]._deltaX;
		startY = walk[0]._deltaY;
	}
	float endX = 0.0f;
	float endY = 0.0f;
	if (!(flags & 4)) {
		endX = walk[2]._deltaX;
		endY = walk[2]._deltaY;
	}

	float distX = ((info->destPos.x - info->sourcePos.x) - startX) - endX;
	float distY = ((info->destPos.y - info->sourcePos.y) - startY) - endY;

	int cycles;
	int stopFrame;
	const Vector2 cycled = _aniHandler.getNumCyclesF(walk[1]._movement, distX, distY, &cycles, &stopFrame, flags & 1, walk[1]._mirror);
	float cyclesX = cycled.x;
	float cyclesY = cycled.y;

	if (!(flags & 1)) {
		if (info->sourceDir <= 1) {
			stopFrame = -1;
			cyclesX = (float)cycles * walk[1]._deltaX;
			info->destPos.x = ((cyclesX + info->sourcePos.x) + startX) + endX;
			distX = cyclesX;
		}
		if (info->sourceDir == 2 || info->sourceDir == 3) {
			stopFrame = -1;
			cyclesY = (float)cycles * walk[1]._deltaY;
			info->destPos.y = ((cyclesY + info->sourcePos.y) + startY) + endY;
			distY = cyclesY;
		}
	}

	int framesX = 0;
	int framesY = 0;
	if (!(flags & 2)) {
		framesX = walk[0]._movement->countPhasesWithFlag(-1, 1);
		framesY = walk[0]._movement->countPhasesWithFlag(-1, 2);
	}
	if (cycles > 1) {
		framesX += walk[1]._movement->countPhasesWithFlag(-1, 1) * (cycles - 1);
		framesY += walk[1]._movement->countPhasesWithFlag(-1, 2) * (cycles - 1);
	}
	if (cycles > 0) {
		framesX += walk[1]._movement->countPhasesWithFlag(stopFrame, 1);
		framesY += walk[1]._movement->countPhasesWithFlag(stopFrame, 2);
	}
	if (!(flags & 4)) {
		framesX += walk[2]._movement->countPhasesWithFlag(-1, 1);
		framesY += walk[2]._movement->countPhasesWithFlag(-1, 2);
	}

	const float restX = distX - cyclesX;
	const float restY = distY - cyclesY;
	const float stepX = framesX != 0 ? restX / (float)framesX : 0.0f;
	const float stepY = framesY != 0 ? restY / (float)framesY : 0.0f;

	debugC(4, kDebugPathfinding, "CMctlGraph::MakeLineQueue--: nYOfs=%d,nSteps=%d,nStopPhase=%d,csOfs=(%d,%d),csOfsPerFrame=(%d,%d)", framesY, cycles, stopFrame, (int)restX, (int)restY, (int)stepX, (int)stepY);

	MessageQueue *mq = newWalkQueue();

	if (flags & 2) {
		mq->addCommandToEnd(newLineShow(aniId, copy, walk[1]._movementId, walk[1]._mirror, info->sourcePos.x, info->sourcePos.y, info->sourceZ));
	} else {
		mq->addCommandToEnd(newLineShow(aniId, copy, walk[0]._movementId, walk[0]._mirror, info->sourcePos.x, info->sourcePos.y, info->sourceZ));

		Command *command = _aniHandler.createCommand(walk[0]._movement, walk[0]._mirror, aniId, stepX, stepY, -1);
		command->setParamInt("copy", copy);
		command->_parId = mq->_listId;
		mq->addCommandToEnd(command);
	}

	for (int i = 0; i < cycles; i++) {
		Command *command = _aniHandler.createCommand(walk[1]._movement, walk[1]._mirror, aniId, stepX, stepY, i == cycles - 1 ? stopFrame : -1);
		command->setParamInt("copy", copy);
		command->_parId = mq->_listId;
		mq->addCommandToEnd(command);
	}

	if (!(flags & 4)) {
		Command *command = _aniHandler.createCommand(walk[2]._movement, walk[2]._mirror, aniId, stepX, stepY, -1);
		command->setParamInt("copy", copy);
		command->_parId = mq->_listId;
		mq->addCommandToEnd(command);
	}

	if (flags & 1)
		mq->addCommandToEnd(newLineShow(aniId, copy, -1, walk[2]._mirror, info->destPos.x, info->destPos.y, info->destZ));

	return mq;
}

MovGraphLink *MctlGraph::getHitLink(int x, int y, int idx, int fuzzyMatch) {
	debugC(4, kDebugPathfinding, "MctlGraph::getHitLink(...)");

	Common::Point point;
	const double tolerance = g_ngi->_gameVersion >= 201501 ? 3.0 : 2.0;
	MovGraphLink *res = nullptr;

	for (LinkList::iterator i = _links.begin(); i != _links.end(); ++i) {
		assert((*i)->_objtype == kObjTypeMovGraphLink);

		MovGraphLink *lnk = static_cast<MovGraphLink *>(*i);

		if (fuzzyMatch) {
			point.x = x;
			point.y = y;
			double dst = putToLink(&point, lnk, 0);

			if (dst >= 0.0 && dst < tolerance)
				return lnk;
		} else if (!(lnk->_flags & 0x20000000)) {
			if (lnk->_movGraphReact->hitTest(x, y)) {
				if (abs(lnk->_graphSrc->_x - lnk->_graphDst->_x) <= abs(lnk->_graphSrc->_y - lnk->_graphDst->_y)) {
					if (idx == 2 || idx == 3)
						return lnk;
					res = lnk;
				} else {
					if (idx == 1 || !idx)
						return lnk;
					res = lnk;
				}
			}
		}
	}

	return res;
}

MovGraphLink *MctlGraph::getNearestLink(int x, int y) {
	debugC(4, kDebugPathfinding, "MctlGraph::getNearestLink(...)");

	const bool revisedGraph = g_ngi->_gameVersion >= 201501;
	double mindist = revisedGraph ? 70.0 : 1.0e20;
	MovGraphLink *res = nullptr;

	for (LinkList::iterator i = _links.begin(); i != _links.end(); ++i) {
		assert((*i)->_objtype == kObjTypeMovGraphLink);

		MovGraphLink *lnk = static_cast<MovGraphLink *>(*i);

		if (!(lnk->_flags & 0x20000000)) {
			double n1x = lnk->_graphSrc->_x;
			double n1y = lnk->_graphSrc->_y;
			double n2x = lnk->_graphDst->_x;
			double n2y = lnk->_graphDst->_y;
			double n1dx = x - n1x;
			double n1dy = n1y - y;
			double radiusSquared = n1dy * n1dy + n1dx * n1dx;
			double dst1 = revisedGraph ? sqrtf(radiusSquared) : sqrt(radiusSquared);
			double dot = (n1y - n2y) * n1dy + (n2x - n1x) * n1dx;
			if (revisedGraph) {
				dot = static_cast<float>(dot);
				if (!dst1 || !lnk->_length)
					continue;
			}
			double coeff1 = dot / lnk->_length / dst1;
			double dst3 = coeff1 * dst1;
			double dst2 = sqrt(1.0 - coeff1 * coeff1) * dst1;

			if (dst3 < 0.0) {
				dst3 = 0.0;
				dst2 = sqrt((n1x - x) * (n1x - x) + (n1y - y) * (n1y - y));
			}
			if (dst3 > lnk->_length) {
				dst3 = lnk->_length;
				dst2 = sqrt((n2x - x) * (n2x - x) + (n2y - y) * (n2y - y));
			}
			if (dst3 >= 0.0 && dst3 <= lnk->_length && dst2 < mindist) {
				mindist = dst2;
				res = lnk;
			}
		}
	}

	return res;
}

double MctlGraph::iterate(LinkOrNode *linkInfoSource, LinkOrNode *linkInfoDest, MovGraphLinkList *listObj) {
	debugC(4, kDebugPathfinding, "MctlGraph::iterate(...)");

	LinkOrNode linkInfoWorkSource;

	if (linkInfoSource->link != linkInfoDest->link || linkInfoSource->node != linkInfoDest->node) {
		double minDistance = -1.0;

		if (linkInfoSource->node) {
			for (LinkList::iterator i = _links.begin(); i != _links.end(); ++i) {
				MovGraphLink *lnk = static_cast<MovGraphLink *>(*i);

				if ((lnk->_graphSrc == linkInfoSource->node || lnk->_graphDst == linkInfoSource->node) && !(lnk->_flags & 0xA0000000)) {
					linkInfoWorkSource.node = nullptr;
					linkInfoWorkSource.link = lnk;

					MovGraphLinkList tmpList;

					lnk->_flags |= 0x80000000;

					double newDistance = iterate(&linkInfoWorkSource, linkInfoDest, &tmpList);

					if (newDistance >= 0.0 && (minDistance < 0.0 || newDistance + lnk->_length < minDistance)) {
						listObj->clear();
						listObj->push_back(tmpList);

						minDistance = newDistance + lnk->_length;
					}

					lnk->_flags &= 0x7FFFFFFF;
				}
			}
		} else if (linkInfoSource->link) {
			linkInfoWorkSource.node = linkInfoSource->link->_graphSrc;
			linkInfoWorkSource.link = nullptr;

			MovGraphLinkList tmpList;

			double newDistance = iterate(&linkInfoWorkSource, linkInfoDest, &tmpList);

			if (newDistance >= 0.0) {
				listObj->clear();

				listObj->push_back(linkInfoSource->link);
				listObj->push_back(tmpList);

				minDistance = newDistance;
			}

			linkInfoWorkSource.link = nullptr;
			linkInfoWorkSource.node = linkInfoSource->link->_graphDst;

			tmpList.clear();

			newDistance = iterate(&linkInfoWorkSource, linkInfoDest, &tmpList);

			if (newDistance >= 0 && (minDistance < 0.0 || newDistance < minDistance)) {
				listObj->clear();

				listObj->push_back(linkInfoSource->link);
				listObj->push_back(tmpList);

				minDistance = newDistance;
			}
		}

		return minDistance;
	} else {
		if (linkInfoSource->link)
			listObj->push_back(linkInfoSource->link);

		return 0.0;
	}
}

MovGraphNode *MovGraph::findNearestNode(int ox, int oy) {
	MovGraphNode *res = nullptr;
	double mindist = 1.0e10;

	for (NodeList::iterator i = _nodes.begin(); i != _nodes.end(); ++i) {
		assert((*i)->_objtype == kObjTypeMovGraphNode);

		MovGraphNode *node = static_cast<MovGraphNode *>(*i);

		double dist = sqrt((double)((node->_x - oy) * (node->_x - oy) + (node->_x - ox) * (node->_x - ox)));
		if (dist < mindist) {
			mindist = dist;
			res = node;
		}
	}

	return res;
}

MovGraphLink::MovGraphLink() {
	_length = 0;
	_angle = 0;
	_flags = 0x10000000;
	_graphDst = nullptr;
	_graphSrc = nullptr;
	_field_3C = 0;
	_field_38 = 0;
	_movGraphReact = nullptr;

	_objtype = kObjTypeMovGraphLink;
}

// CMovGraphLink::CMovGraphLink (1AFEA8)
MovGraphLink::MovGraphLink(const XmlNode &node, MovGraph *graph) : MovGraphLink() {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;

	_flags = node.attrInt("flags", 0x10000000);
	_length = node.attrFloat("length", 0.0f);
	_angle = node.attrFloat("angle", 0.0f);
	_title = node.attrStr("title", "");

	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];
		MovGraphReact *react = nullptr;

		if (child.name() == "MOVE" || child.name() == "STAT") {
			const bool move = child.name() == "MOVE";
			const uint32 id = ids.find(child.attrStr("id", ""));
			(move ? _movementIds : _staticsIds).push_back(id);
			(move ? _movementMirrors : _staticsMirrors).push_back(child.attrBool("mirror", false));
		} else if (child.name() == "GRAPH_SRC") {
			_graphSrc = graph->getNodeById(child.attrInt("id", 0));
		} else if (child.name() == "GRAPH_DST") {
			_graphDst = graph->getNodeById(child.attrInt("id", 0));
		} else if (child.name() == "REACT_POLYGONAL") {
			react = new ReactPolygonal(child);
		} else if (child.name() == "REACT_PARALLEL") {
			react = new ReactParallel(child);
		} else if (child.name() == "REACT_ELLIPTIC") {
			react = new ReactElliptic(child);
		}

		if (react) {
			delete _movGraphReact;
			_movGraphReact = react;
		}
	}
}

MovGraphLink::~MovGraphLink() {
	delete _movGraphReact;

	_movementIds.clear();
	_staticsIds.clear();
}


bool MovGraphLink::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "MovGraphLink::load()");

	_movementIds.load(file);
	_staticsIds.load(file);

	_flags = file.readUint32LE();

	debugC(8, kDebugLoading, "GraphNode1");
	_graphSrc = file.readClass<MovGraphNode>();
	debugC(8, kDebugLoading, "GraphNode2");
	_graphDst = file.readClass<MovGraphNode>();

	_length = file.readDoubleLE();
	_angle = file.readDoubleLE();

	debugC(8, kDebugLoading, "length: %g, angle: %g", _length, _angle);

	_movGraphReact = file.readClass<MovGraphReact>();
	_title = file.readPascalString();

	return true;
}

void MovGraphLink::recalcLength() {
	if (_graphSrc) {
		double dx = _graphDst->_x - _graphSrc->_x;
		double dy = _graphDst->_y - _graphSrc->_y;

		_length = sqrt(dy * dy + dx * dx);
		_angle = atan2(dy, dx);
	}
}

// CMovGraphNode::CMovGraphNode (1AFAF4)
MovGraphNode::MovGraphNode(const XmlNode &node) : MovGraphNode() {
	_id = node.attrInt("id", 0);
	_flags = node.attrInt("flags", 0);
	_x = node.attrFloat("x", 0.0f);
	_y = node.attrFloat("y", 0.0f);
	_z = node.attrFloat("z", 0.0f);
}

bool MovGraphNode::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "MovGraphNode::load()");

	_flags = file.readUint32LE();
	_x = file.readSint32LE();
	_y = file.readSint32LE();
	_z = file.readSint32LE();

	return true;
}

ReactParallel::ReactParallel(int left, int right) {
	_x1 = 0;
	_x2 = 0;
	_right = right;
	_left = left;
	_y1 = 0;
	_y2 = 0;
}

// CReactParallel::CReactParallel (1B07B8)
ReactParallel::ReactParallel(const XmlNode &node) : ReactParallel() {
	_x1 = node.attrFloat("x1", 0.0f);
	_y1 = node.attrFloat("y1", 0.0f);
	_x2 = node.attrFloat("x2", 0.0f);
	_y2 = node.attrFloat("y2", 0.0f);
	_left = node.attrInt("left", 0);
	_right = node.attrInt("right", 0);
	create();
}

bool ReactParallel::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "ReactParallel::load()");

	_x1 = file.readSint32LE();
	_y1 = file.readSint32LE();
	_x2 = file.readSint32LE();
	_y2 = file.readSint32LE();
	_left = file.readSint32LE();
	_right = file.readSint32LE();

	create();

	return true;
}

void ReactParallel::create() {
	_points.resize(4);

	if (g_ngi->_gameVersion >= 201501) {
		// CReactParallel::Create (1B0590): the points are floats, the offsets are cut to int
		const float angle = atan2f(_y1 - _y2, _x1 - _x2);
		const double at = angle + 1.570796; // pi/2
		const double sn = sin(at);
		const double cs = cos(at);
		const float lx = (int)(_left * cs);
		const float ly = (int)(_left * sn);
		const float rx = (int)(_right * cs);
		const float ry = (int)(_right * sn);

		_points[0].x = _x1 - lx;
		_points[0].y = _y1 - ly;
		_points[1].x = _x2 - lx;
		_points[1].y = _y2 - ly;
		_points[2].x = _x2 + rx;
		_points[2].y = _y2 + ry;
		_points[3].x = _x1 + rx;
		_points[3].y = _y1 + ry;
	} else {
		const double angle = atan2((double)(_y1 - _y2), (double)(_x1 - _x2));
		const double at = angle + 1.570796; // pi/2
		const double sn = sin(at);
		const double cs = cos(at);
		// ReactParallel_create (4588D0): the offsets are cut first, the region has integer points
		const int lx = (int)(_left * cs);
		const int ly = (int)(_left * sn);
		const int rx = (int)(_right * cs);
		const int ry = (int)(_right * sn);

		_points[0].x = (int)_x1 - lx;
		_points[0].y = (int)_y1 - ly;
		_points[1].x = (int)_x2 - lx;
		_points[1].y = (int)_y2 - ly;
		_points[2].x = (int)_x2 + rx;
		_points[2].y = (int)_y2 + ry;
		_points[3].x = (int)_x1 + rx;
		_points[3].y = (int)_y1 + ry;
	}

	_region = Region();
	_region.createPolygonRgn(_points.data(), 4);
}

void ReactParallel::setAnchorPoints(float x1, float y1, float x2, float y2) {
	_x1 = x1;
	_y1 = y1;
	_x2 = x2;
	_y2 = y2;
}

ReactPolygonal::ReactPolygonal(int centerX, int centerY) {
	// hack for using isValid to avoid creating another state variable for
	// getBBox
	_bbox.right = -1;

	_centerX = centerX;
	_centerY = centerY;
}

// CReactPolygonal::CReactPolygonal (1B086C): every child is a point
ReactPolygonal::ReactPolygonal(const XmlNode &node) : ReactPolygonal() {
	_centerX = node.attrFloat("centerX", 0.0f);
	_centerY = node.attrFloat("centerY", 0.0f);
	_points.resize(node.childCount());
	for (uint i = 0; i < _points.size(); i++) {
		_points[i].x = node[i].attrFloat("x", 0.0f);
		_points[i].y = node[i].attrFloat("y", 0.0f);
	}
	create();
}

bool ReactPolygonal::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "ReactPolygonal::load()");

	_centerX = file.readSint32LE();
	_centerY = file.readSint32LE();
	_points.resize(file.readUint32LE());

	for (uint i = 0; i < _points.size(); ++i) {
		_points[i].x = file.readSint32LE();
		_points[i].y = file.readSint32LE();
	}

	create();

	return true;
}

void ReactPolygonal::create() {
	_region = Region();
	if (!_points.empty())
		_region.createPolygonRgn(_points.data(), _points.size());
}

void ReactPolygonal::setAnchorPoints(float x1, float y1, float x2, float y2) {
	float cX;
	float cY;
	if (g_ngi->_gameVersion >= 201501) {
		cX = (x1 + x2) * 0.5f;
		cY = (y1 + y2) * 0.5f;
	} else {
		// the Windows centre is an integer division
		cX = ((int)x2 + (int)x1) / 2;
		cY = ((int)y2 + (int)y1) / 2;
	}

	for (uint i = 0; i < _points.size(); ++i) {
		_points[i].x = (_points[i].x - _centerX) + cX;
		_points[i].y = (_points[i].y - _centerY) + cY;
	}

	_centerX = cX;
	_centerY = cY;
}

Common::Rect ReactPolygonal::getBBox() {
	if (!_points.size())
		return Common::Rect();

	if (!_bbox.isValidRect()) {
		_bbox.left = static_cast<int>(_points[0].x);
		_bbox.top = static_cast<int>(_points[0].y);
		_bbox.right = static_cast<int>(_points[0].x);
		_bbox.bottom = static_cast<int>(_points[0].y);

		for (uint i = 1; i < _points.size(); ++i) {
			if (_bbox.left > _points[i].x)
				_bbox.left = static_cast<int>(_points[i].x);

			if (_bbox.top > _points[i].y)
				_bbox.top = static_cast<int>(_points[i].y);

			if (_bbox.right < _points[i].x)
				_bbox.right = static_cast<int>(_points[i].x);

			if (_bbox.bottom < _points[i].y)
				_bbox.bottom = static_cast<int>(_points[i].y);
		}
	}

	return _bbox;
}


// CReactElliptic::CReactElliptic (1B0738): no data uses it, the region is made by a later Create
ReactElliptic::ReactElliptic(const XmlNode &node) {
	_centerX = node.attrInt("centerX", 0);
	_centerY = node.attrInt("centerY", 0);
	_radiusX = node.attrFloat("radiusX", 0.0f);
	_radiusY = node.attrFloat("radiusY", 0.0f);
}

// CReactElliptic::SetAnchorPoints (1B02F2): the first point is the centre that Create uses
void ReactElliptic::setAnchorPoints(float x1, float y1, float x2, float y2) {
	_radiusX = x1;
	_radiusY = y1;
}

// CReactElliptic::Create (1B04D2)
void ReactElliptic::create() {
	_region = Region();
	_region.createEllipticRgn(_radiusX - (float)_centerX, _radiusY - (float)_centerY, _radiusX + (float)_centerX, _radiusY + (float)_centerY);
}

bool MovGraphReact::hitTest(float x, float y) {
	// CReactPolygonal::HitTest (4547E0) of popovich: PtInRegion
	if (g_ngi->_gameVersion >= 201501 || g_ngi->usesEngine2005())
		return _region.ptInRegion(x, y); // CMovGraphReact::HitTest (1B04AE)
	if (_points.size() < 3) {
		return false;
	}

	int counter = 0;
	double xinters;
	Common::Point p, p1, p2;

	p.x = static_cast<int>(x);
	p.y = static_cast<int>(y);

	p1.x = static_cast<int>(_points[0].x);
	p1.y = static_cast<int>(_points[0].y);

	for (uint i = 1; i <= _points.size(); i++) {
		p2.x = static_cast<int>(_points[i % _points.size()].x);
		p2.y = static_cast<int>(_points[i % _points.size()].y);

		if (p.y > MIN(p1.y, p2.y)) {
			if (p.y <= MAX(p1.y, p2.y)) {
				if (p.x <= MAX(p1.x, p2.x)) {
					if (p1.y != p2.y) {
						xinters = (p.y - p1.y) * (p2.x - p1.x) / (p2.y - p1.y) + p1.x;
						if (p1.x == p2.x || p.x <= xinters) {
							counter++;
						}
					}
				}
			}
		}
		p1 = p2;
	}

	if (counter % 2 == 0) {
		return false;
	} else {
		return true;
	}
}

int startWalkTo(int objId, int objKey, int x, int y, int fuzzyMatch) {
	MctlCompound *mc = getCurrSceneSc2MotionController();

	if (mc)
		return (mc->startMove(g_ngi->_currentScene->findAniObjectByCopy(objId, objKey), x, y, fuzzyMatch, 0) != nullptr);

	return 0;
}

bool doSomeAnimation(int objId, int objKey, int a3) {
	AniObject *ani = g_ngi->_currentScene->findAniObjectByCopy(objId, objKey);
	MctlCompound *cmp = getCurrSceneSc2MotionController();

	if (ani && cmp)
		return cmp->resetPosition(ani, a3);

	return false;
}

bool doSomeAnimation2(int objId, int objKey) {
	return doSomeAnimation(objId, objKey, 0);
}

} // End of namespace NGI
