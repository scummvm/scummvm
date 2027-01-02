/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// TypeInfo provides information about a type and dynamic ways to perform operations on the type.
// Supported operations:
//  1) Retrieving a unique type ID that is persistent across compiles, runs, and versions of the program.
//  2) Retrieve the type name as a string.
//  3) Check and navigate a type's inheritance hierarchy.
//  4) Check a type's registered variables and even modify the variables on an instance.
//  5) Check a type's registered functions and even call a function on an instance.
//  6) Create new instances of a type dynamically.
//
#ifndef GK3_ENGINE_RTTI_TYPEINFO_H
#define GK3_ENGINE_RTTI_TYPEINFO_H

#include "common/str.h"
#include "common/array.h"

#include "gk3/Engine/RTTI/TypeId.h"
#include "gk3/Engine/RTTI/VariableInfo.h"

// Dynamic creation of an instance via TypeInfo requires a guaranteed available constructor.
// Default constructor could work, but is ambiguous (and what if its used for some other purpose?).
// Instead, we define a special constructor (via a unique DynamicCtor argument) that is used specifically for dynamic creation.
namespace GK3 {

struct DynamicCtor {};

// Returns a new type ID that is unique within this run of the program (used by templated types).
TypeId GenerateUniqueTypeId();

// A macro that hides the complex syntax of calling a member function pointer on an instance.
// Recommended by the C++ FAQ: https://isocpp.org/wiki/faq/pointers-to-members
#define CALL_MEMBER_FN(PObject, PMemberFuncPtr) ((PObject).*(PMemberFuncPtr))

// Abstract base class for TypeInfo.
// Not *exactly* an interface (it has data), but close enough.
class GTypeInfo {
public:
	GTypeInfo(const char *typeName, TypeId typeId);
	virtual ~GTypeInfo() = default;

	bool operator==(const GTypeInfo &other) const { return other.mTypeId == mTypeId; }

	// Type
	const char *GetTypeName() const { return mTypeName; }
	TypeId GetTypeId() const { return mTypeId; }

	// Type Hierarchy
	virtual GTypeInfo *GetBaseType() const = 0;
	virtual bool IsTypeOf(TypeId typeId) const = 0;

	// Type Instances
	virtual void *New() const = 0;
	template<typename T>
	T *New() { return static_cast<T *>(New()); }

	// Type Variables
	void AddVariable(VariableType type, const char *name, size_t offset) { mVariables.emplace_back(type, name, offset); }
	Common::Array<VariableInfo> &GetVariables() { return mVariables; }
	VariableInfo *GetVariableByName(const char *name);

private:
	// The name of the type.
	const char *mTypeName = nullptr;

	// A unique numeric identifier for this type.
	TypeId mTypeId = 0;

	// Registered variables for this type.
	Common::Array<VariableInfo> mVariables;
};

// A "concrete" TypeInfo. All types create instances of this class, though some manipulation happens via the base class.
template<typename TClass, typename TBase>
class TypeInfo : public GTypeInfo {
public:
	TypeInfo(const char *typeName, TypeId typeId) : GTypeInfo(typeName, typeId) {
		// NOTE: The type's InitTypeInfo function is called by the type's GetStaticTypeInfo function (see TYPEINFO_INIT).
	}

	// Type Hierarchy
	GTypeInfo *GetBaseType() const override {
		// If the base class is the "no base class" placeholder, return null to indicate we DON'T have a base type.
		if (TBase::GetStaticTypeInfo().GetTypeId() == NO_BASE_CLASS_TYPE_ID) {
			return nullptr;
		}
		return &TBase::GetStaticTypeInfo();
	}
	bool IsTypeOf(TypeId typeId) const override { return typeId == GetTypeId() || (GetTypeId() != NO_BASE_CLASS_TYPE_ID && TBase::GetStaticTypeInfo().IsTypeOf(typeId)); }

	// Type Instances
	void *New() const override { return new TClass(DynamicCtor()); }
	TClass *New() { return static_cast<TClass *>(New()); }

	// Type Functions
	typedef void (TClass::*MemberFunc)(); // use typedef and template to define function ptr type that is a member of this type.
	void AddFunction(const char *name, MemberFunc func) { mFunctions.emplace_back(name, func); }
	template<typename TRet, typename... Args>
	TRet CallFunction(const char *name, TClass *instance, Args &&...args) {
		// Find the function and call it.
		for (Function &function : mFunctions) {
			if (strcmp(function.name, name) == 0) {
				// Need to convert general "TClass void* function" into correct function signature before calling.
				// FORTUNATELY...C++ templates DO support this...via some pretty involved syntax...
				TRet (TClass::*func)(Args...) = (TRet (TClass::*)(Args...))function.func;
				return static_cast<TRet>(CALL_MEMBER_FN(*instance, func)(args...));
			}
		}
		return TRet();
	}

private:
	// Registered functions for this type.
	// All functions are stored essentially as "void*", so they need to be converted to the correct signature before calling them.
	// There is no checking, so calling a function pointer with the wrong signature will probably crash your program!
	struct Function {
		const char *name = nullptr;
		MemberFunc func = nullptr;
		Function(const char *functionName, MemberFunc memberFunc) : name(functionName), func(memberFunc) {}
	};
	Common::Array<Function> mFunctions;

	// All instances of this type.
	// Common::Array<TClass*> mInstances;
};

//=======================
// PLACEHOLDER BASE CLASS
//=======================
// Acts as a "stand-in" base class when no base class is needed.
// This reduces logic variants needed in the TypeInfo class (if we can just assume all classes have a base class).
class NoBaseClass {
public:
	static TypeInfo<NoBaseClass, NoBaseClass> &GetStaticTypeInfo();
	static void InitTypeInfo();
	NoBaseClass(DynamicCtor ctor) {}
};

//================
// TYPE INFO MACROS
//================
// Macros for generating boilerplate related to TypeInfos.
// A macro is helpful to ensure consistent naming and to generate any needed functions.
#define INTERNAL_TYPEINFO_CORE(PClass, PBaseClass)            \
public:                                                       \
	typedef TypeInfo<PClass, PBaseClass> TypeInfoType;        \
	static TypeInfo<PClass, PBaseClass> &GetStaticTypeInfo(); \
	static void InitTypeInfo();

#define INTERNAL_TYPEINFO_MEMBERFUNCS_STATIC()                                        \
	static const char *StaticTypeName() { return GetStaticTypeInfo().GetTypeName(); } \
	static TypeId StaticTypeId() { return GetStaticTypeInfo().GetTypeId(); }

// Expects GetTypeInfo() to be declared by the including macro, since only that function differs (plain, virtual or override).
#define INTERNAL_TYPEINFO_MEMBERFUNCS()                                                    \
	const char *GetTypeName() { return GetTypeInfo().GetTypeName(); }                      \
	TypeId GetTypeId() { return GetTypeInfo().GetTypeId(); }                               \
	template<typename pClass>                                                              \
	bool IsA() { return GetTypeInfo().IsTypeOf(pClass::GetStaticTypeInfo().GetTypeId()); } \
	INTERNAL_TYPEINFO_MEMBERFUNCS_STATIC()

// For basic classes with no inheritance. No polymorphism.
#define TYPEINFO(PClass)                                     \
	INTERNAL_TYPEINFO_CORE(PClass, NoBaseClass)              \
	GTypeInfo &GetTypeInfo() { return GetStaticTypeInfo(); } \
	INTERNAL_TYPEINFO_MEMBERFUNCS()                          \
	PClass(DynamicCtor ctor) {}

// For base classes with inheritance hierarchies. Polymorphism included (GetTypeInfo is virtual).
#define TYPEINFO_BASE(PClass)                                        \
	INTERNAL_TYPEINFO_CORE(PClass, NoBaseClass)                      \
	virtual GTypeInfo &GetTypeInfo() { return GetStaticTypeInfo(); } \
	INTERNAL_TYPEINFO_MEMBERFUNCS()                                  \
	PClass(DynamicCtor ctor) {}

// For subclasses in inheritance hierarchies. Polymorphic, and calls base class's special constructor.
#define TYPEINFO_SUB(PClass, PBaseClass)                              \
	INTERNAL_TYPEINFO_CORE(PClass, PBaseClass)                        \
	GTypeInfo &GetTypeInfo() override { return GetStaticTypeInfo(); } \
	INTERNAL_TYPEINFO_MEMBERFUNCS()                                   \
	PClass(DynamicCtor ctor) : PBaseClass(ctor) {}

// Add this in cpp/impl to define the static TypeInfo accessor and start the InitTypeInfo static function.
// The TypeInfo is a function-local static (rather than a global) so it is created on first use, avoiding global constructors.
// InitTypeInfo runs once, right after the TypeInfo is created. It may call GetStaticTypeInfo (see TYPEINFO_VAR).
#define TYPEINFO_INIT(PClass, PBaseClass, PTypeId)                      \
	TypeInfo<PClass, PBaseClass> &PClass::GetStaticTypeInfo() {         \
		static TypeInfo<PClass, PBaseClass> typeInfo(#PClass, PTypeId); \
		static bool initialized = false;                                \
		if (!initialized) {                                             \
			initialized = true;                                         \
			InitTypeInfo();                                             \
		}                                                               \
		return typeInfo;                                                \
	}                                                                   \
	void PClass::InitTypeInfo()

// A variant used for templatized types in the type hierarchy.
// Each instantiation gets a unique, generated type ID (not stable between runs or builds).
#define TYPEINFO_INIT_TEMPLATE(PClass, PBaseClass)                                        \
	template<typename T>                                                                  \
	TypeInfo<PClass<T>, PBaseClass> &PClass<T>::GetStaticTypeInfo() {                     \
		static TypeInfo<PClass<T>, PBaseClass> typeInfo(#PClass, GenerateUniqueTypeId()); \
		return typeInfo;                                                                  \
	}                                                                                     \
	template<typename T>                                                                  \
	void PClass<T>::InitTypeInfo() {}

// Use this to register a variable to the type's TypeInfo.
// The offset is computed from a fake, non-null base address instead of offsetof, which is not allowed for non-standard-layout types.
#define TYPEINFO_VAR(PClass, PType, PVar) GetStaticTypeInfo().AddVariable(PType, #PVar, \
																		  (size_t)((const char *)&reinterpret_cast<const PClass *>(0x1000)->PVar - (const char *)0x1000))

// Use this to register a function to the type's TypeInfo.
#define TYPEINFO_FUNC(PClass, PFunc) GetStaticTypeInfo().AddFunction(#PFunc, (PClass::TypeInfoType::MemberFunc) & PClass::PFunc)

//================
// TYPE INFO HELPER MACROS
//================
// Macros for easy access to type info accessors and queries.
#define IS_CHILD_TYPE(PInst1, PInst2) (PInst1).GetTypeInfo().IsTypeOf((PInst2).GetTypeInfo().GetTypeId())
#define IS_SAME_TYPE(PInst1, PInst2) ((PInst1).GetTypeInfo() == (PInst2).GetTypeInfo())

} // namespace GK3

#endif
