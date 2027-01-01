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
#include "common/system.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/xtras-cast/shockwave3devents.h"
#include "director/lingo/xtras-cast/shockwave3dobject.h"

namespace Director {

static const char *const collisionProps[] = { "modelA", "modelB", "pointOfContact", "collisionNormal", nullptr };

CollisionDataObject::CollisionDataObject(const Common::SharedPtr<W3DWorld> &world, const Common::SharedPtr<W3DContact> &contact, int first)
		: ValueObject("collisionData"), _world(world), _contact(contact), _first(first) {
}

static int findCollisionProp(const Common::String &name) {
	for (int i = 0; collisionProps[i]; i++)
		if (name.equalsIgnoreCase(collisionProps[i]))
			return i;
	return -1;
}

bool CollisionDataObject::hasProp(const Common::String &propName) {
	return findCollisionProp(propName) >= 0;
}

Datum CollisionDataObject::getProp(const Common::String &propName) {
	switch (findCollisionProp(propName)) {
	case 0:
		return Datum(new Shockwave3DObject(_world, Shockwave3DObject::kModel, _contact->models[_first]));
	case 1:
		return Datum(new Shockwave3DObject(_world, Shockwave3DObject::kModel, _contact->models[1 - _first]));
	case 2:
		return Datum(new VectorObject(_contact->point));
	case 3:
		return Datum(new VectorObject(_contact->normals[1 - _first]));
	default:
		return Datum();
	}
}

// resolveA() and resolveB()
template<int model>
static void m_resolve(int nargs) {
	const CollisionDataObject *me = static_cast<CollisionDataObject *>(g_lingo->_state->me.u.obj);
	me->_contact->resolve[model] = g_lingo->pop().asInt() != 0;
	g_lingo->pushVoid();
}

static const MethodProto collisionMethods[] = {
	{ "resolveA",	m_resolve<0>,	1, 1, 850 },
	{ "resolveB",	m_resolve<1>,	1, 1, 850 },
	{ nullptr, nullptr, 0, 0, 0 }
};

namespace W3DEvents {

void initMethods() {
	CollisionDataObject::initMethods(collisionMethods);
}

void cleanupMethods() {
	CollisionDataObject::cleanupMethods();
}

static Datum makeSymbol(const Common::String &name) {
	Datum d(name);
	d.type = SYMBOL;
	return d;
}

bool add(W3DWorld &world, const Common::SharedPtr<W3DItem> &node, const Common::Array<Datum> &args) {
	if (args[0].type != SYMBOL || args[1].type != SYMBOL) {
		g_lingo->lingoError("Symbol expected");
		return false;
	}

	Common::SharedPtr<W3DEventHandler> handler(new W3DEventHandler());
	handler->event = *args[0].u.s;
	handler->handler = *args[1].u.s;
	handler->script = args[2];
	handler->node = node;

	const bool isTime = handler->event.equalsIgnoreCase("timeMS");

	// A model has it already
	const bool needsModel = !node && handler->event.equalsIgnoreCase("collideWith");
	if (args.size() != (isTime ? 6 : (needsModel ? 4 : 3))) {
		g_lingo->lingoError("Wrong number of parameters");
		return false;
	}

	if (needsModel) {
		const Shockwave3DObject *model = args[3].type == OBJECT ? dynamic_cast<const Shockwave3DObject *>(args[3].u.obj) : nullptr;
		if (!model || !model->isModel()) {
			g_lingo->lingoError("Wrong type");
			return false;
		}

		handler->node = model->getItem();
	}

	if (isTime) {
		handler->start = g_system->getMillis() + args[3].asInt();
		handler->period = MAX(args[4].asInt(), 0);
		handler->repetitions = MAX(args[5].asInt(), 0);
	}

	world._eventHandlers.push_back(handler);

	return true;
}

void removeAll(W3DWorld &world) {
	for (auto &it : world._eventHandlers)
		it->isActive = false;	// They may be in use
	world._eventHandlers.clear();
}

static void call(const W3DEventHandler &handler, const Common::Array<Datum> &args) {
	const int frame = g_lingo->_state->callstack.size();
	g_lingo->push(handler.script);
	for (auto &it : args)
		g_lingo->push(it);
	LC::call(handler.handler, args.size() + 1, false);
	g_lingo->execute(frame);
}

bool send(W3DWorld &world, const Common::String &event) {
	const W3DWorld::List<W3DEventHandler> handlers = world._eventHandlers;
	bool isFound = false;
	for (auto &it : handlers) {
		if (!it->isActive || !it->event.equalsIgnoreCase(event))
			continue;

		isFound = true;
		if (!it->node)
			call(*it, { makeSymbol(event) });
	}

	return isFound;
}

static void runMotionEvents(W3DWorld &world) {
	const W3DWorld::List<W3DNode> nodes = world._nodes;
	const W3DWorld::List<W3DEventHandler> handlers = world._eventHandlers;
	for (auto &node : nodes) {
		for (W3DMotionPlayer *player : { &node->keyframePlayer, &node->bonesPlayer }) {
			const Common::Array<W3DMotionEvent> events = player->events;
			player->events.clear();

			for (auto &event : events) {
				const char *name = event.isStart ? "animationStarted" : "animationEnded";
				for (auto &it : handlers)
					if (it->isActive && it->event.equalsIgnoreCase(name) && (!it->node || it->node.get() == node.get()))
						call(*it, { makeSymbol(name), Datum(event.motion), Datum((int)(event.time * 1000)) });
			}
		}
	}
}

// Director calls a handler as often as its time came since the last frame
static void runTimeEvents(W3DWorld &world) {
	const uint32 now = g_system->getMillis();
	const W3DWorld::List<W3DEventHandler> handlers = world._eventHandlers;
	bool isDone = false;
	while (!isDone) {
		isDone = true;

		for (int i = (int)handlers.size() - 1; i >= 0; i--) {	// The last one is called first
			W3DEventHandler &handler = *handlers[i];
			const uint32 time = handler.start + handler.count * handler.period;
			if (!handler.isActive || !handler.event.equalsIgnoreCase("timeMS") || (int32)(now - time) < 0)
				continue;

			const uint32 duration = handler.repetitions ? (handler.repetitions - 1) * handler.period : 0;
			const uint32 offset = handler.count * handler.period;
			const uint32 delta = handler.count ? handler.period : 0;
			handler.count++;
			if (handler.repetitions && handler.count >= handler.repetitions)
				handler.isActive = false;
			if (handler.period)	// Otherwise once in a frame
				isDone = false;

			call(handler, { Datum(0), Datum((int)delta), Datum((int)offset), Datum((int)duration), Datum((int)time) });
		}
	}

	for (int i = (int)world._eventHandlers.size() - 1; i >= 0; i--)
		if (!world._eventHandlers[i]->isActive)
			world._eventHandlers.remove_at(i);
}

static void runCollisions(const Common::SharedPtr<W3DWorld> &world) {
	for (auto &it : world->findContacts()) {
		const Common::SharedPtr<W3DContact> contact(new W3DContact(it));
		const W3DWorld::List<W3DEventHandler> handlers = world->_eventHandlers;
		for (int i = 0; i < 2; i++)
			for (auto &handler : handlers)
				if (handler->isActive && handler->event.equalsIgnoreCase("collideWith") && handler->node.get() == contact->models[i].get())
					call(*handler, { Datum(new CollisionDataObject(world, contact, i)) });
		for (auto &handler : handlers)
			if (handler->isActive && handler->event.equalsIgnoreCase("collideAny"))
				call(*handler, { Datum(new CollisionDataObject(world, contact, 0)) });

		world->resolveContact(*contact);
	}

	world->applyCollisions();
}

void run(const Common::SharedPtr<W3DWorld> &world) {
	runTimeEvents(*world);
	runMotionEvents(*world);
	runCollisions(world);
}

} // End of namespace W3DEvents

} // End of namespace Director
