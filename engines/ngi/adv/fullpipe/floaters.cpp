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
#include "ngi/adv/fullpipe/floaters.h"
#include "ngi/utils.h"
#include "ngi/objects.h"
#include "ngi/motion.h"
#include "ngi/statics.h"
#include "ngi/scene.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/objectnames.h"
#include "ngi/adv/fullpipe/mobile/catalog.h"
#include "ngi/adv/fullpipe/mobile/fpcontroller.h"
#include "ngi/xmlnode.h"

namespace NGI {

namespace Fullpipe {

void FlyPack::init(GameVar *var) {
	_idlePoints.clear();
	_flies.clear();

	GameVar *varFliers = var->getSubVarByName(sO_Fliers);

	if (!varFliers)
		return;

	GameVar *sub = varFliers->getSubVarByName("flyIdleRegion");

	if (sub) {
		_idleRegion.reset(new ReactPolygonal());

		_idleRegion->_points.resize(sub->getSubVarsCount());

		sub = sub->_subVars;
		uint idx = 0;
		while (sub) {
			_idleRegion->_points[idx].x = sub->_subVars->_value.intValue;
			_idleRegion->_points[idx].y = sub->_subVars->_nextVarObj->_value.intValue;
			++idx;
			sub = sub->_nextVarObj;
		}
		// the region that hitTest reads (CFlyPack::Init 1508A8 adds the points to its CRegion)
		_idleRegion->create();
	}

	sub = varFliers->getSubVarByName("flyIdlePath");

	if (sub) {
		_idlePoints.resize(sub->getSubVarsCount());

		sub = sub->_subVars;

		uint idx = 0;
		while (sub) {
			FloaterArray1 &f = _idlePoints[idx];

			f.x = sub->_subVars->_value.intValue;
			f.y = sub->_subVars->_nextVarObj->_value.intValue;

			++idx;
			sub = sub->_nextVarObj;
		}
	}
}

// CFlyPack::Init (1508A8): FLIES of the scene in data.xml
void FlyPack::init(const XmlNode &node, Scene *scene) {
	_scene = scene;
	_region.reset();
	_idlePoints.clear();
	_flies.clear();

	if (!node.checkChild("FLIES"))
		return;
	const XmlNode &flies = node.child("FLIES");

	if (flies.checkChild("FlyIdleRegion")) {
		const XmlNode &region = flies.child("FlyIdleRegion");
		_region.reset(new Region());
		for (uint i = 0; i < region.childCount(); i++) {
			if (region[i].name() == "POINT")
				_region->addPoint(region[i].attrFloat("x", 0.0f), region[i].attrFloat("y", 0.0f));
		}
	}

	if (flies.checkChild("FlyPoints")) {
		const XmlNode &path = flies.child("FlyPoints");
		for (uint i = 0; i < path.childCount(); i++) {
			if (path[i].name() != "POINT")
				continue;
			FloaterArray1 point;
			point.x = path[i].attrFloat("x", 0.0f);
			point.y = path[i].attrFloat("y", 0.0f);
			_idlePoints.push_back(point);
		}
	}
}

// 2^-31, the factor of lrand48() in the original
static const float kInverseRand = 1.0f / 2147483648.0f;

// the double of the original code from its two words
static double doubleFromWords(uint32 hi, uint32 lo) {
	const uint64 bits = ((uint64)hi << 32) | lo;
	double value;
	memcpy(&value, &bits, sizeof(value));
	return value;
}

void FlyPack::addFly(Scene *sc, int x, int y, int priority, int flags) {
	if (g_ngi->_gameVersion >= 201501) {
		addFlyAndroid(x, y, priority, flags);
		return;
	}

	AniObject *ani = new AniObject(g_ngi->findScene(SC_COMMON)->findAniObjectByCopy(ANI_FLY));
	ani->setCurStatics(ani->getStatic(ST_FLY_FLY));
	ani->setCurMovement(nullptr);
	ani->setPos(x, y);
	ani->_flags |= 4;
	ani->_z = priority;

	sc->addStaticAni(ani, 1);

	ani->startMovement(MV_FLY_FLY, 0, -1);

	int nummoves;

	if (ani->currMovement()->_currMovement)
		nummoves = ani->currMovement()->_currMovement->_phases.size();
	else
		nummoves = ani->currMovement()->_phases.size();

	ani->currMovement()->setCurFrame(g_ngi->_rnd.getRandomNumber(nummoves - 1));

	_flies.push_back(GutlFly());
	GutlFly &arr2 = _flies.back();
	arr2.ani = ani;
	arr2.maxSpeed = 15.0;
	arr2.targetY = y;
	arr2.y = y;
	arr2.targetX = x;
	arr2.x = x;
	arr2.flags = flags;
}

// CFlyPack::AddFly (1506E8): the scene is the first one of the stack, not the caller's
void FlyPack::addFlyAndroid(int x, int y, int priority, int flags) {
	_scene = g_ngi->getSceneInStack(0);
	AniObject *ani = new AniObject(g_ngi->findScene(SC_COMMON)->findAniObjectByCopy(ANI_FLY));
	ani->_copyId = ++_flyCounter;

	ani->setStatic(ST_FLY_FLY, false);
	ani->setCenterF((float)x, (float)y);
	ani->_flags |= 4;
	ani->_z = priority;

	_scene->addAni(ani, true);

	ani->startMovement(MV_FLY_FLY, 0, -1);

	int nummoves;

	if (ani->currMovement()->_currMovement)
		nummoves = ani->currMovement()->_currMovement->_phases.size();
	else
		nummoves = ani->currMovement()->_phases.size();

	// the int product wraps as shipped: only 0 or 1 come out
	ani->setCurFrame(((uint32)nummoves * random31()) >> 31, true, false); // CAniObject::SetCurFrame (F0C76)

	_flies.push_back(GutlFly());
	GutlFly &arr2 = _flies.back();
	arr2.ani = ani;
	arr2.maxSpeed = doubleFromWords(0x3FD99999, 0xA0000000);
	arr2.targetY = (float)y;
	arr2.y = (float)y;
	arr2.targetX = (float)x;
	arr2.x = (float)x;
	arr2.flags = flags;

	g_ngi->_catalogManager->unlockItem("ANI_FLY");
}

void FlyPack::onUpdate(uint32 elapsed) {
	if (g_ngi->_gameVersion >= 201501) {
		onUpdateAndroid(elapsed);
		return;
	}

	const double minSpeed = 2.0;

	for (uint i = 0; i < _flies.size(); ++i) {
		GutlFly &a2 = _flies[i];
		if (_flies[i].idleTicks <= 0) {
			if (_flies[i].x != a2.targetX || a2.y != a2.targetY) {
				if (_flies[i].speed < minSpeed)
					_flies[i].speed = minSpeed;

				int dy = a2.targetY - a2.y;
				int dx = a2.targetX - a2.x;
				double dst = sqrt((double)(dy * dy + dx * dx));
				double at = atan2((double)dy, (double)dx);
				int newX = (int)(cos(at) * a2.speed);
				int newY = (int)(sin(at) * a2.speed);

				if (dst < a2.speed) {
					newX = a2.targetX - a2.x;
					newY = a2.targetY - a2.y;
				}
				if (dst <= 30.0) {
					if (dst < 30.0) {
						a2.speed = a2.speed - a2.speed * 0.5;

						if (a2.speed < minSpeed)
							a2.speed = minSpeed;
					}
				} else {
					a2.speed = a2.speed * 0.5 + a2.speed;

					if (a2.speed > a2.maxSpeed)
						a2.speed = a2.maxSpeed;
				}

				a2.x += newX;
				a2.y += newY;
				a2.ani->setPos(newX + a2.ani->pivotX(), newY + a2.ani->pivotY());

				if (a2.x == a2.targetX && a2.y == a2.targetY) {
					a2.speed = 0.0;

					a2.idleTicks = g_ngi->_rnd.getRandomNumber(200) + 20;

					if (a2.flags & 1) {
						g_ngi->_currentScene->removeAni(a2.ani);

						if (a2.ani)
							delete a2.ani;

						_flies.remove_at(i);

						i--;

						if (!_flies.size())
							g_ngi->stopAllSoundInstances(SND_CMN_060);

						continue;
					}
				}
			} else {
				if ((a2.flags & 4) && a2.countdown < 1) {
					a2.flags |= 1;
					a2.targetX = a2.exitX;
					a2.targetY = a2.exitY;
				} else {
					if (a2.flags & 2) {
						int idx1 = g_ngi->_rnd.getRandomNumber(_idlePoints.size() - 1);

						a2.targetX = _idlePoints[idx1].x;
						a2.targetY = _idlePoints[idx1].y;
					} else {
						if (!_idleRegion)
							error("FlyPack::onUpdate(): empty fliers region");

						const Common::Rect rect = _idleRegion->getBBox();

						int x2 = rect.left + g_ngi->_rnd.getRandomNumber(rect.right - rect.left);
						int y2 = rect.top + g_ngi->_rnd.getRandomNumber(rect.bottom - rect.top);

						if (_idleRegion->hitTest(x2, y2)) {
							int dx = a2.targetX - x2;
							int dy = a2.targetY - y2;
							double dst = sqrt((double)(dy * dy + dx * dx));

							if (dst < 300.0 || !_idleRegion->hitTest(a2.x, a2.y)) {
								a2.targetX = x2;
								a2.targetY = y2;
							}
						}
					}

					g_ngi->playSound(SND_CMN_061, 0);

					if (a2.flags & 4)
						a2.countdown--;
				}
			}
		} else {
			a2.idleTicks -= 1;
		}

		if (!a2.ani->currMovement() && a2.ani->currStatics()->_id == ST_FLY_FLY) {
			if (!a2.soundPlayed) {
				g_ngi->playSound(SND_CMN_060, 1);

				a2.soundPlayed = 1;
			}

			a2.ani->startMovement(MV_FLY_FLY, 0, -1);
		}
	}
}

// CFlyPack::OnUpdate (150040)
void FlyPack::onUpdateAndroid(uint32 elapsed) {
	const double minSpeed = doubleFromWords(0x3F947AE1, 0x47AE147B);

	for (uint i = 0; i < _flies.size(); ++i) {
		GutlFly &fly = _flies[i];
		if (fly.idleTicks > 0) {
			fly.idleTicks -= elapsed;
		} else if (fly.x == fly.targetX && fly.y == fly.targetY) {
			if ((fly.flags & 4) && fly.countdown <= 0) {
				fly.flags |= 1;
				fly.targetX = fly.exitX;
				fly.targetY = fly.exitY;
			} else {
				if (fly.flags & 2) {
					// the int product wraps as shipped: the index is 0 or 1
					const uint idx = ((uint32)(random31() * (uint32)_idlePoints.size())) >> 31;
					if (idx < _idlePoints.size()) { // the original reads past the vector otherwise
						fly.targetX = _idlePoints[idx].x;
						fly.targetY = _idlePoints[idx].y;
					}
				} else if (_region) {
					// the original writes the box and the destination to the log here (CLogger level 4)
					const float rx = (_region->_left + ((_region->_right - _region->_left) * (float)random31()) * kInverseRand);
					const int destX = (int)rx;
					const float ry = (_region->_top + ((_region->_bottom - _region->_top) * (float)random31()) * kInverseRand);
					const int destY = (int)ry;
					const float px = (float)destX;
					const float py = (float)destY;
					bool taken = false;

					if (_region->ptInRegion(px, py)) {
						const float dx = fly.targetX - px;
						const float dy = fly.targetY - py;
						const double dst = sqrt((double)(dx * dx + dy * dy));

						taken = dst < 300.0 || !_region->ptInRegion(fly.x, fly.y);
					}
					if (taken) {
						fly.targetX = px;
						fly.targetY = py;
					}
				}

				g_ngi->playSound(SND_CMN_061, 0);

				if (fly.flags & 4)
					fly.countdown--;
			}
		} else {
			if (fly.speed < minSpeed)
				fly.speed = minSpeed;

			const float dx = fly.targetX - fly.x;
			const float dy = fly.targetY - fly.y;
			const double dst = sqrtf(dx * dx + dy * dy);
			const double angle = atan2f(fly.targetY - fly.y, fly.targetX - fly.x);
			const double speed = fly.speed;
			int stepX;
			int stepY;

			if (speed > dst) {
				stepX = (int)(fly.targetX - fly.x);
				stepY = (int)(fly.targetY - fly.y);
			} else {
				const double scaled = speed * (double)elapsed;
				stepX = (int)(scaled * cos(angle));
				stepY = (int)(scaled * sin(angle));
			}

			if (dst > 30.0) {
				fly.speed = speed + speed * 0.5;
				if (fly.speed > fly.maxSpeed)
					fly.speed = fly.maxSpeed;
			} else if (dst < 30.0) {
				fly.speed = speed - speed * 0.5;
				if (fly.speed < minSpeed)
					fly.speed = minSpeed;
			}

			fly.x += (float)stepX;
			fly.y += (float)stepY;

			Vector2 center = fly.ani->getCenterF();
			center.x += (float)stepX;
			center.y += (float)stepY;
			fly.ani->setCenterF(center.x, center.y);

			if (fly.x == fly.targetX && fly.y == fly.targetY) {
				fly.speed = 0.0;
				fly.idleTicks = (int)(((float)random31() * 16600.0f) * kInverseRand + 1660.0f);

				if (fly.flags & 1) {
					_scene->removeAni(fly.ani);
					delete fly.ani;
					_flies.remove_at(i);
					i--;

					if (_flies.empty())
						g_ngi->stopAllSoundInstances(SND_CMN_060);
					continue;
				}
			}
		}

		GutlFly &now = _flies[i];
		if (!now.ani->currMovement() && now.ani->currStatics()->_id == ST_FLY_FLY) {
			if (!now.soundPlayed) {
				g_ngi->playSound(SND_CMN_060, 1);
				now.soundPlayed = 1;
			}

			now.ani->startMovement(MV_FLY_FLY, 0, -1);
		}
	}
}

void FlyPack::deleteAllFlies() {
	if (g_ngi->_gameVersion >= 201501) {
		deleteAllFliesAndroid();
		return;
	}

	for (uint i = 0; i < _flies.size(); i++) {
		GutlFly &a2 = _flies[i];
		g_ngi->_currentScene->removeAni(a2.ani);
		delete a2.ani;
	}

	_flies.clear();

	g_ngi->stopAllSoundInstances(SND_CMN_060);
}

// CFlyPack::DeleteAllFlies (14FFFC): the flies leave the scene they were added to
void FlyPack::deleteAllFliesAndroid() {
	for (uint i = 0; i < _flies.size(); i++) {
		_scene->removeAni(_flies[i].ani);
		delete _flies[i].ani;
	}

	_flies.clear();
	_flyCounter = 0;

	g_ngi->stopAllSoundInstances(SND_CMN_060);
}


} // End of namespace Fullpipe

} // End of namespace NGI
