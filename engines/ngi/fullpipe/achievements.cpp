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
#include "ngi/fullpipe/achievements.h"

namespace NGI {

static void stub(const char *name) {
	static Common::HashMap<Common::String, bool> reported;
	if (reported.contains(name))
		return;
	reported[name] = true;
	warning("STUB/untested: %s", name);
}

AchievementsManager::AchievementsManager() {
	stub("AchievementsManager::AchievementsManager");
}

void AchievementsManager::getXmlData(int *arg2) {
	stub("AchievementsManager::getXmlData");
}

uint32 AchievementsManager::setXmlData(void *arg2) {
	stub("AchievementsManager::setXmlData");
	return 0;
}

float AchievementsManager::onUpdate(uint32 arg2) {
	stub("AchievementsManager::onUpdate");
	return 0.0f;
}

void AchievementsManager::onRender(uint32 arg2, uint32 arg3) {
	stub("AchievementsManager::onRender");
}

int AchievementsManager::onMouseLKeyDown(float arg2, float arg3) {
	stub("AchievementsManager::onMouseLKeyDown");
	return 0;
}

int AchievementsManager::onMouseMove(float arg2, float arg3) {
	stub("AchievementsManager::onMouseMove");
	return 0;
}

int AchievementsManager::getNumVisibleAchievements() {
	stub("AchievementsManager::getNumVisibleAchievements");
	return 0;
}

float AchievementsManager::onMouseLKeyUp(float arg2, float arg3) {
	stub("AchievementsManager::onMouseLKeyUp");
	return 0.0f;
}

int AchievementsManager::findAchievement(void **arg2) {
	stub("AchievementsManager::findAchievement");
	return 0;
}

void AchievementsManager::blockActivatingCounter(int *arg2, int arg3) {
	stub("AchievementsManager::blockActivatingCounter");
}

int AchievementsManager::isActivatingItem(void *arg2, int *arg3) {
	stub("AchievementsManager::isActivatingItem");
	return 0;
}

AchievementsManager *AchievementsManager::getSavePath(int arg2, int arg3) {
	stub("AchievementsManager::getSavePath");
	return nullptr;
}

int AchievementsManager::addActivatingCounter(int *arg2, int arg3, int *arg4) {
	stub("AchievementsManager::addActivatingCounter");
	return 0;
}

int AchievementsManager::cheatAchievements(uint32 arg2) {
	stub("AchievementsManager::cheatAchievements");
	return 0;
}

void AchievementsManager::cleanXml() {
	stub("AchievementsManager::cleanXml");
}

void AchievementsManager::init(char **arg2) {
	stub("AchievementsManager::init");
}

Achievement::Achievement() {
	stub("Achievement::Achievement");
}

void Achievement::getXmlData(int *arg2, int arg3) {
	stub("Achievement::getXmlData");
}

bool Achievement::setXmlData(void *arg2) {
	stub("Achievement::setXmlData");
	return false;
}

bool Achievement::isVisible() {
	stub("Achievement::isVisible");
	return false;
}

int Achievement::onHide() {
	stub("Achievement::onHide");
	return 0;
}

float Achievement::onUpdate(uint32 arg2) {
	stub("Achievement::onUpdate");
	return 0.0f;
}

void Achievement::onRender(float arg2, float arg3) {
	stub("Achievement::onRender");
}

int Achievement::blockActivatingCounter(int arg2) {
	stub("Achievement::blockActivatingCounter");
	return 0;
}

float Achievement::onMouseLKeyUp(float arg2, float arg3) {
	stub("Achievement::onMouseLKeyUp");
	return 0.0f;
}

void Achievement::fBPublish(int arg2, int arg3, char *arg4) {
	stub("Achievement::fBPublish");
}

int Achievement::init(void *arg2) {
	stub("Achievement::init");
	return 0;
}

bool Achievement::loadParam(void *arg2) {
	stub("Achievement::loadParam");
	return false;
}

float Achievement::onShow() {
	stub("Achievement::onShow");
	return 0.0f;
}

bool Achievement::isActivatingItem(void **arg2) {
	stub("Achievement::isActivatingItem");
	return false;
}

int Achievement::getParentAchievement(void *arg2) {
	stub("Achievement::getParentAchievement");
	return 0;
}

int Achievement::getChildAchievement() {
	stub("Achievement::getChildAchievement");
	return 0;
}

Achievement *Achievement::isAnyChildReached() {
	stub("Achievement::isAnyChildReached");
	return nullptr;
}

int Achievement::addActivatingCounter(int arg2, int *arg3) {
	stub("Achievement::addActivatingCounter");
	return 0;
}

void Achievement::cleanXml() {
	stub("Achievement::cleanXml");
}

} // End of namespace NGI
