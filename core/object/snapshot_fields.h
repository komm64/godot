/**************************************************************************/
/*  snapshot_fields.h                                                     */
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

#include "core/object/object.h"
#include "core/templates/hash_set.h"
#include "core/variant/array.h"
#include "core/variant/dictionary.h"

#include <type_traits>
#include <utility>

// komm64: one field list for a snapshot_get_state() and its snapshot_set_state(),
// so that a field cannot be saved and then forgotten on load, or the other way.
// Saving copies each field into the dictionary; loading copies it back, or
// its default when the key is absent.
class SnapshotFields {
	Dictionary dict;
	bool saving;

public:
	SnapshotFields(const Dictionary &p_dict, bool p_saving) :
			dict(p_dict), saving(p_saving) {}

	bool is_saving() const { return saving; }
	const Dictionary &get_dictionary() const { return dict; }

	template <typename T, typename D = T>
	void field(const char *p_key, T &r_value, const D &p_default = D()) {
		if (saving) {
			dict[p_key] = r_value;
		} else {
			r_value = dict.get(p_key, p_default);
		}
	}

	// An object held by its id, saved as the object.
	void object(const char *p_key, ObjectID &r_id) {
		if (saving) {
			dict[p_key] = r_id.is_valid() ? Variant(ObjectDB::get_instance(r_id)) : Variant();
		} else {
			const Object *o = dict.get(p_key, Variant());
			r_id = o ? o->get_instance_id() : ObjectID();
		}
	}

	// A collider held by id and RID. The RID is saved too when it is not the
	// object's own (a GridMap's octant body); otherwise it is the object's own
	// RID after a load.
	template <typename CollisionObject>
	void collider(const char *p_key, const char *p_rid_key, ObjectID &r_id, RID &r_rid) {
		if (saving) {
			object(p_key, r_id);
			const CollisionObject *co = Object::cast_to<CollisionObject>(ObjectDB::get_instance(r_id));
			if (r_rid.is_valid() && (co == nullptr || co->get_rid() != r_rid)) {
				dict[p_rid_key] = r_rid;
			}
		} else {
			object(p_key, r_id);
			const CollisionObject *co = Object::cast_to<CollisionObject>(ObjectDB::get_instance(r_id));
			r_rid = dict.has(p_rid_key) ? RID(dict[p_rid_key]) : (co ? co->get_rid() : RID());
		}
	}

	// A set of RIDs, left as it is when the key is absent.
	void rids(const char *p_key, HashSet<RID> &r_set) {
		if (saving) {
			Array a;
			for (const RID &rid : r_set) {
				a.push_back(rid);
			}
			dict[p_key] = a;
		} else if (dict.has(p_key)) {
			r_set.clear();
			const Array a = dict[p_key];
			for (const Variant &rid : a) {
				if (rid.get_type() == Variant::RID && RID(rid).is_valid()) {
					r_set.insert(rid);
				}
			}
		}
	}

	// The first r_count items of a list, each a dictionary of its fields:
	// p_each(SnapshotFields &, int index). Loading sets r_count, at most p_max.
	template <typename F>
	void items(const char *p_key, int &r_count, int p_max, F p_each) {
		if (saving) {
			Array a;
			for (int i = 0; i < r_count; i++) {
				SnapshotFields f(Dictionary(), true);
				p_each(f, i);
				a.push_back(f.dict);
			}
			dict[p_key] = a;
		} else {
			const Array a = dict.get(p_key, Array());
			r_count = MIN(a.size(), p_max);
			for (int i = 0; i < r_count; i++) {
				SnapshotFields f(a[i], false);
				p_each(f, i);
			}
		}
	}

	// A list (Vector, LocalVector) of items, each a dictionary of its fields:
	// p_each(SnapshotFields &, Item &). Loading makes the list again.
	template <typename List, typename F>
	void list(const char *p_key, List &r_list, F p_each) {
		using Item = std::remove_cv_t<std::remove_reference_t<decltype(std::as_const(r_list)[0])>>;
		if (saving) {
			Array a;
			for (const Item &item : std::as_const(r_list)) {
				SnapshotFields f(Dictionary(), true);
				p_each(f, const_cast<Item &>(item));
				a.push_back(f.dict);
			}
			dict[p_key] = a;
		} else {
			r_list.clear();
			const Array a = dict.get(p_key, Array());
			for (const Variant &v : a) {
				Item item;
				SnapshotFields f(v, false);
				p_each(f, item);
				r_list.push_back(item);
			}
		}
	}

	// Saves p_fields(SnapshotFields &) of p_self, a const object: only read.
	template <typename T>
	static Dictionary save(const T *p_self, void (T::*p_fields)(SnapshotFields &)) {
		SnapshotFields f(Dictionary(), true);
		(const_cast<T *>(p_self)->*p_fields)(f);
		return f.dict;
	}

	// Loads p_fields from p_state[p_key]; false when it is absent or empty.
	template <typename T>
	static bool load(T *p_self, void (T::*p_fields)(SnapshotFields &), const Dictionary &p_state, const char *p_key) {
		const Dictionary d = p_state.get(p_key, Dictionary());
		if (d.is_empty()) {
			return false;
		}
		SnapshotFields f(d, false);
		(p_self->*p_fields)(f);
		return true;
	}
};
