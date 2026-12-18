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

#ifndef GK3_ENGINE_UTIL_FUNCTION_H
#define GK3_ENGINE_UTIL_FUNCTION_H

#include "common/textconsole.h"
#include "common/type_traits.h"
#include "common/util.h"

namespace GK3 {

template<typename Signature>
class Function;

namespace FunctionDetail {

template<bool B, typename T = void>
struct EnableIf {};

template<typename T>
struct EnableIf<true, T> {
	typedef T type;
};

template<typename T>
struct IsFunction {
	static const bool value = false;
};

template<typename Signature>
struct IsFunction<Function<Signature>> {
	static const bool value = true;
};

template<typename T>
struct DecayFunction {
	typedef T type;
};

template<typename R, typename... Args>
struct DecayFunction<R(Args...)> {
	typedef R (*type)(Args...);
};

template<typename T>
using Decay = typename DecayFunction<Common::remove_cv_t<Common::remove_reference_t<T>>>::type;

} // End of namespace FunctionDetail

/**
 * Copyable, type-erased callable which, unlike Std::function, can hold
 * lambdas with captures.
 */
template<typename R, typename... Args>
class Function<R(Args...)> {
public:
	Function() : _callable(nullptr) {}
	Function(decltype(nullptr)) : _callable(nullptr) {}

	template<typename F, typename = typename FunctionDetail::EnableIf<!FunctionDetail::IsFunction<FunctionDetail::Decay<F>>::value>::type>
	Function(F &&f) : _callable(new Callable<FunctionDetail::Decay<F>>(Common::forward<F>(f))) {}

	Function(const Function &other) : _callable(other._callable ? other._callable->clone() : nullptr) {}
	Function(Function &&other) : _callable(other._callable) {
		other._callable = nullptr;
	}

	~Function() {
		delete _callable;
	}

	Function &operator=(const Function &other) {
		if (this != &other) {
			CallableBase *copy = other._callable ? other._callable->clone() : nullptr;
			delete _callable;
			_callable = copy;
		}
		return *this;
	}

	Function &operator=(Function &&other) {
		if (this != &other) {
			delete _callable;
			_callable = other._callable;
			other._callable = nullptr;
		}
		return *this;
	}

	Function &operator=(decltype(nullptr)) {
		delete _callable;
		_callable = nullptr;
		return *this;
	}

	R operator()(Args... args) const {
		if (!_callable)
			error("GK3::Function: calling an empty function");
		return _callable->invoke(Common::forward<Args>(args)...);
	}

	explicit operator bool() const {
		return _callable != nullptr;
	}

	bool operator==(decltype(nullptr)) const {
		return _callable == nullptr;
	}

	bool operator!=(decltype(nullptr)) const {
		return _callable != nullptr;
	}

private:
	struct CallableBase {
		virtual ~CallableBase() {}
		virtual R invoke(Args... args) = 0;
		virtual CallableBase *clone() const = 0;
	};

	template<typename F>
	struct Callable : CallableBase {
		template<typename U>
		explicit Callable(U &&f) : _f(Common::forward<U>(f)) {}

		R invoke(Args... args) override {
			return _f(Common::forward<Args>(args)...);
		}

		CallableBase *clone() const override {
			return new Callable(_f);
		}

		F _f;
	};

	CallableBase *_callable;
};

} // End of namespace GK3

#endif
