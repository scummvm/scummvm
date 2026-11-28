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

#include "common/debug.h"
#include "common/hashmap.h"

#include "ngi/ngi.h"
#include "ngi/sceneobjects.h"

namespace NGI {

static void stub(const char *name) {
	static Common::HashMap<Common::String, bool> reported;
	if (reported.contains(name))
		return;
	reported[name] = true;
	warning("STUB/untested: %s", name);
}

Selection::Selection() {
	stub("Selection::Selection");
}

Selection::Selection(Scene *arg2) {
	stub("Selection::Selection");
}

Selection::Selection(Scene *arg2, int arg3, uint32 *arg4) {
	stub("Selection::Selection");
}

int Selection::getTexture() {
	stub("Selection::getTexture");
	return 0;
}

Selection *Selection::getFullSize(int arg2) {
	stub("Selection::getFullSize");
	return nullptr;
}

int Selection::removeThis(int arg2, int arg3) {
	stub("Selection::removeThis");
	return 0;
}

void *Selection::loadTexture() {
	stub("Selection::loadTexture");
	return nullptr;
}

void Selection::setParam(uint32 *arg2) {
	stub("Selection::setParam");
}

void Selection::setRadius(int arg2) {
	stub("Selection::setRadius");
}

void Selection::setSigma(float arg2) {
	stub("Selection::setSigma");
}

void Selection::setColor() {
	stub("Selection::setColor");
}

int Selection::unloadTexture() {
	stub("Selection::unloadTexture");
	return 0;
}

void Selection::blurTexture() {
	stub("Selection::blurTexture");
}

void Selection::recreateTexture() {
	stub("Selection::recreateTexture");
}

float Selection::init(void *arg2) {
	stub("Selection::init");
	return 0.0f;
}

int Selection::getXmlData(int *arg2, int arg3) {
	stub("Selection::getXmlData");
	return 0;
}

bool Selection::setXmlData(void *arg2) {
	stub("Selection::setXmlData");
	return false;
}

void *Selection::update(uint32 arg2) {
	stub("Selection::update");
	return nullptr;
}

GridObject::GridObject() {
	stub("GridObject::GridObject");
}

GridObject::GridObject(Scene *arg2) {
	stub("GridObject::GridObject");
}

bool GridObject::hit(float arg2, float arg3) {
	stub("GridObject::hit");
	return false;
}

GridObject *GridObject::getRealRect(float *arg2) {
	stub("GridObject::getRealRect");
	return nullptr;
}

void GridObject::getFullSize(int arg2) {
	stub("GridObject::getFullSize");
}

void GridObject::renderDbg(float arg2, float arg3) {
	stub("GridObject::renderDbg");
}

float GridObject::init(void *arg2) {
	stub("GridObject::init");
	return 0.0f;
}

HitregionObject::HitregionObject() {
	stub("HitregionObject::HitregionObject");
}

HitregionObject::HitregionObject(GameObject *arg2) {
	stub("HitregionObject::HitregionObject");
}

HitregionObject::HitregionObject(HitregionObject *arg2) {
	stub("HitregionObject::HitregionObject");
}

void HitregionObject::setXmlData(void *arg2) {
	stub("HitregionObject::setXmlData");
}

void HitregionObject::getXmlData(int *arg2, int arg3) {
	stub("HitregionObject::getXmlData");
}

HitregionObject *HitregionObject::calcPos(int arg2) {
	stub("HitregionObject::calcPos");
	return nullptr;
}

HitregionObject *HitregionObject::calcSize(float arg2, int arg3) {
	stub("HitregionObject::calcSize");
	return nullptr;
}

bool HitregionObject::hit(float arg2, float arg3) {
	stub("HitregionObject::hit");
	return false;
}

HitregionObject *HitregionObject::getCenter(int arg2) {
	stub("HitregionObject::getCenter");
	return nullptr;
}

void HitregionObject::renderDbg(float arg2, float arg3) {
	stub("HitregionObject::renderDbg");
}

void HitregionObject::init(void *arg2) {
	stub("HitregionObject::init");
}

VisComposition::VisComposition() {
	stub("VisComposition::VisComposition");
}

void VisComposition::render(float arg2, uint32 arg3) {
	stub("VisComposition::render");
}

int VisComposition::renderAtPos(float arg2, float arg3, float arg4) {
	stub("VisComposition::renderAtPos");
	return 0;
}

int VisComposition::hit(int arg2, int arg3, int arg4) {
	stub("VisComposition::hit");
	return 0;
}

void VisComposition::remove() {
	stub("VisComposition::remove");
}

VisComposition *VisComposition::getSizeCompos(int arg2) {
	stub("VisComposition::getSizeCompos");
	return nullptr;
}

VisComposition *VisComposition::getPosCompos(int arg2) {
	stub("VisComposition::getPosCompos");
	return nullptr;
}

void VisComposition::sortRenderables() {
	stub("VisComposition::sortRenderables");
}

int VisComposition::checkId(int arg2) {
	stub("VisComposition::checkId");
	return 0;
}

void VisComposition::add(int arg2, int arg3, int arg4) {
	stub("VisComposition::add");
}

void VisComposition::add(GameObject *arg2) {
	stub("VisComposition::add");
}

MoveAniObject::MoveAniObject() {
	stub("MoveAniObject::MoveAniObject");
}

MoveAniObject::MoveAniObject(MoveAniObject *arg2, uint32 arg3) {
	stub("MoveAniObject::MoveAniObject");
}

MoveAniObject::MoveAniObject(Scene *arg2) {
	stub("MoveAniObject::MoveAniObject");
}

MoveAniObject::MoveAniObject(AniObject *arg2, uint32 arg3) {
	stub("MoveAniObject::MoveAniObject");
}

MoveAniObject *MoveAniObject::centr(int arg2) {
	stub("MoveAniObject::centr");
	return nullptr;
}

int MoveAniObject::setXY(int arg2, int arg3, bool arg4) {
	stub("MoveAniObject::setXY");
	return 0;
}

MoveAniObject *MoveAniObject::getXY(int arg2) {
	stub("MoveAniObject::getXY");
	return nullptr;
}

int MoveAniObject::move(uint32 arg2) {
	stub("MoveAniObject::move");
	return 0;
}

int MoveAniObject::init(void *arg2) {
	stub("MoveAniObject::init");
	return 0;
}

int MoveAniObject::update() {
	stub("MoveAniObject::update");
	return 0;
}

MoveLineAniObject::MoveLineAniObject() {
	stub("MoveLineAniObject::MoveLineAniObject");
}

MoveLineAniObject::MoveLineAniObject(Scene *arg2) {
	stub("MoveLineAniObject::MoveLineAniObject");
}

void MoveLineAniObject::changeTraekt() {
	stub("MoveLineAniObject::changeTraekt");
}

int MoveLineAniObject::changeLine(int arg2, int arg3, int arg4, int arg5, char arg6) {
	stub("MoveLineAniObject::changeLine");
	return 0;
}

int MoveLineAniObject::move(uint32 arg2) {
	stub("MoveLineAniObject::move");
	return 0;
}

int MoveLineAniObject::init(void *arg2) {
	stub("MoveLineAniObject::init");
	return 0;
}

MoveCircleAniObject::MoveCircleAniObject() {
	stub("MoveCircleAniObject::MoveCircleAniObject");
}

MoveCircleAniObject::MoveCircleAniObject(Scene *arg2) {
	stub("MoveCircleAniObject::MoveCircleAniObject");
}

MoveCircleAniObject::MoveCircleAniObject(AniObject *arg2, uint32 arg3) {
	stub("MoveCircleAniObject::MoveCircleAniObject");
}

int MoveCircleAniObject::move(uint32 arg2) {
	stub("MoveCircleAniObject::move");
	return 0;
}

int MoveCircleAniObject::getRadius() {
	stub("MoveCircleAniObject::getRadius");
	return 0;
}

float MoveCircleAniObject::setCenterCircle(int arg2, int arg3) {
	stub("MoveCircleAniObject::setCenterCircle");
	return 0.0f;
}

void MoveCircleAniObject::getCenterCircle(int arg2) {
	stub("MoveCircleAniObject::getCenterCircle");
}

void MoveCircleAniObject::setAngle(float arg2) {
	stub("MoveCircleAniObject::setAngle");
}

int MoveCircleAniObject::getAngle() {
	stub("MoveCircleAniObject::getAngle");
	return 0;
}

void MoveCircleAniObject::setStop(char arg2) {
	stub("MoveCircleAniObject::setStop");
}

int MoveCircleAniObject::isStopped() {
	stub("MoveCircleAniObject::isStopped");
	return 0;
}

void MoveCircleAniObject::init(void *arg2) {
	stub("MoveCircleAniObject::init");
}

BezierSpline::BezierSpline() {
	stub("BezierSpline::BezierSpline");
}

BezierSpline *BezierSpline::calculateBezierPoint(float *arg2, float arg3) {
	stub("BezierSpline::calculateBezierPoint");
	return nullptr;
}

void BezierSpline::getDrawPoints() {
	stub("BezierSpline::getDrawPoints");
}

void BezierSpline::getPointFirst(int *arg2) {
	stub("BezierSpline::getPointFirst");
}

void BezierSpline::getControlPoint1(int arg2) {
	stub("BezierSpline::getControlPoint1");
}

void BezierSpline::getControlPoint2(int arg2) {
	stub("BezierSpline::getControlPoint2");
}

void BezierSpline::getPointLast(int arg2) {
	stub("BezierSpline::getPointLast");
}

void BezierSpline::calcDrawPoints() {
	stub("BezierSpline::calcDrawPoints");
}

void BezierSpline::renderDbg() {
	stub("BezierSpline::renderDbg");
}

Motion8Controller::Motion8Controller() {
	stub("Motion8Controller::Motion8Controller");
}

Motion8Controller::Motion8Controller(Scene *arg2, void *arg3) {
	stub("Motion8Controller::Motion8Controller");
}

MessageQueue *Motion8Controller::update(uint32 arg2) {
	stub("Motion8Controller::update");
	return nullptr;
}

Motion8Grid *Motion8Controller::clearQueue() {
	stub("Motion8Controller::clearQueue");
	return nullptr;
}

Motion8Grid *Motion8Controller::getCursorType(float arg2, float arg3) {
	stub("Motion8Controller::getCursorType");
	return nullptr;
}

void Motion8Controller::renderDbg(uint32 arg2, uint32 arg3) {
	stub("Motion8Controller::renderDbg");
}

int Motion8Controller::calcPath(float arg2, float arg3, int arg4, float arg5) {
	stub("Motion8Controller::calcPath");
	return 0;
}

Motion8Grid::Motion8Grid() {
	stub("Motion8Grid::Motion8Grid");
}

Motion8Grid::Motion8Grid(Scene *arg2, void *arg3) {
	stub("Motion8Grid::Motion8Grid");
}

MessageQueue *Motion8Grid::update(uint32 arg2) {
	stub("Motion8Grid::update");
	return nullptr;
}

int Motion8Grid::getCell(uint32 arg2, uint32 arg3) {
	stub("Motion8Grid::getCell");
	return 0;
}

void Motion8Grid::getCellCenter(int arg2, uint32 arg3, int arg4) {
	stub("Motion8Grid::getCellCenter");
}

int Motion8Grid::getCell8State(uint32 arg2, uint32 arg3) {
	stub("Motion8Grid::getCell8State");
	return 0;
}

void Motion8Grid::checkCell(int arg2, int arg3, int arg4, int arg5, int arg6, int arg7) {
	stub("Motion8Grid::checkCell");
}

int Motion8Grid::clearQueue() {
	stub("Motion8Grid::clearQueue");
	return 0;
}

int Motion8Grid::getCursorType(float arg2, float arg3) {
	stub("Motion8Grid::getCursorType");
	return 0;
}

void Motion8Grid::renderDbg() {
	stub("Motion8Grid::renderDbg");
}

MessageQueue *Motion8Grid::createQueue() {
	stub("Motion8Grid::createQueue");
	return nullptr;
}

int Motion8Grid::calcPath(float arg2, float arg3, int arg4, float arg5) {
	stub("Motion8Grid::calcPath");
	return 0;
}

} // End of namespace NGI
