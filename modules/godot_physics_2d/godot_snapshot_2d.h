/**************************************************************************/
/*  godot_snapshot_2d.h                                                   */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#pragma once

#include "godot_area_2d.h"
#include "godot_area_pair_2d.h"
#include "godot_body_2d.h"
#include "godot_body_pair_2d.h"
#include "godot_joints_2d.h"
#include "godot_space_2d.h"

#include "core/templates/local_vector.h"

// What the engine holds between two steps, as bytes. Reading and writing are the same walk over the same members:
// each value is written to the bytes, or taken from them, so every member is named once.
class GodotSnapshot2D {
	static constexpr int FORMAT = 1;

	// Those waiting for the saved one with the same key, oldest first.
	template <typename T>
	struct Unclaimed {
		HashMap<Vector4i, List<T *>> by_key;

		void add(const Vector4i &p_key, T *p_item) { by_key[p_key].push_back(p_item); }
		T *take(const Vector4i &p_key) {
			List<T *> *items = by_key.getptr(p_key);
			if (!items || items->is_empty()) {
				return nullptr;
			}
			T *item = items->front()->get();
			items->pop_front();
			return item;
		}
	};

	const bool reading;
	bool ok = true; // False once the bytes turned out to be of something else.
	PackedByteArray state;
	int state_pos = 0;
	PackedInt64Array owners; // Every instance ID met, in order: the IDs are others after a load.
	int owners_pos = 0;

	GodotSpace2D *space = nullptr;
	HashMap<int, GodotCollisionObject2D *> objects; // By their order, which is what the bytes tell them by.
	HashMap<RID, int> orders;

	/* VALUES */

	void _raw(void *p_data, int p_size);

	template <typename T>
	void _value(T &r_value) {
		static_assert(std::is_trivially_copyable_v<T> && !std::is_pointer_v<T>);
		_raw(&r_value, sizeof(T));
	}
	void _value(ObjectID &r_id);
	void _value(RID &r_rid);
	void _value(GodotCollisionObject2D *&r_object);
	void _value(GodotBody2D *&r_body);
	void _value(GodotArea2D *&r_area);
	void _value(GodotBody2D::AreaCMP &r_area);
	void _value(GodotBody2D::Contact &r_contact);
	void _value(GodotArea2D::BodyKey &r_key);
	void _value(GodotBodyPair2D::Contact &r_contact);
	template <typename F, typename S>
	void _value(Pair<F, S> &r_pair) { _values(r_pair.first, r_pair.second); }

	template <typename... T>
	void _values(T &...r_values) { (_value(r_values), ...); }
	template <typename C>
	void _items(C &r_items);

	/* MEMBERS */

	void _fields(GodotCollisionObject2D &r_object);
	void _fields(GodotBody2D &r_body);
	void _fields(GodotArea2D &r_area);
	void _fields(GodotSpace2D &r_space);
	void _fields(GodotJoint2D &r_joint);
	void _fields(GodotBodyPair2D &r_pair);
	void _fields(GodotAreaPair2D &r_pair);
	void _fields(GodotArea2Pair2D &r_pair);

	/* SPACE */

	HashSet<GodotConstraint2D *> _found_constraints() const;
	GodotBroadPhase2D::ID _broadphase_id(int p_order, int p_shape) const;
	bool _is_body(int p_order) const { return objects[p_order]->get_type() == GodotCollisionObject2D::TYPE_BODY; }

	void _match_objects();
	void _reorder();
	void _make_pairs(const LocalVector<Vector4i> &p_keys);
	void _constraints();
	void _bounds(GodotCollisionObject2D &r_object);
	void _exceptions(GodotBody2D &r_body);
	void _overlaps(GodotCollisionObject2D &r_object);
	void _monitored(HashMap<GodotArea2D::BodyKey, GodotArea2D::BodyState, GodotArea2D::BodyKey> &r_monitored);
	template <typename T>
	void _list(typename SelfList<T>::List &r_list, SelfList<T> T::*p_member);
	bool _space(GodotSpace2D *p_space);

	GodotSnapshot2D() :
			reading(false) {}
	GodotSnapshot2D(const PackedByteArray &p_state, const PackedInt64Array &p_owners = PackedInt64Array()) :
			reading(true), state(p_state), owners(p_owners) {}

public:
	static Dictionary get_space(GodotSpace2D *p_space);
	// False if the space does not hold what the saved one held.
	static bool set_space(GodotSpace2D *p_space, const PackedInt64Array &p_owners, const PackedByteArray &p_state);

	// An object by itself, for one a script made: instances and RIDs are given as such, and what its space holds
	// about it is left out.
	static Dictionary get_object(GodotCollisionObject2D *p_object);
	// The shapes and the space are the caller's to set.
	static void set_object(GodotCollisionObject2D *p_object, const Dictionary &p_state);
	static Dictionary get_joint(GodotJoint2D *p_joint);
	static void set_joint(GodotJoint2D *p_joint, const Dictionary &p_state);
};
