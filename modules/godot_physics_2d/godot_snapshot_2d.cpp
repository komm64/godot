/**************************************************************************/
/*  godot_snapshot_2d.cpp                                                 */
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

#include "godot_snapshot_2d.h"

#include "godot_physics_server_2d.h"

/* VALUES */

void GodotSnapshot2D::_raw(void *p_data, int p_size) {
	if (!reading) {
		state.resize(state_pos + p_size);
		memcpy(state.ptrw() + state_pos, p_data, p_size);
	} else if (ok && state_pos + p_size <= state.size()) {
		memcpy(p_data, state.ptr() + state_pos, p_size);
	} else {
		ok = false;
	}
	state_pos += p_size;
}

void GodotSnapshot2D::_value(ObjectID &r_id) {
	if (!reading) {
		owners.push_back(r_id);
	} else if (owners_pos < owners.size()) {
		r_id = ObjectID(owners[owners_pos++]);
	} else {
		ok = false;
	}
}

// One that is not in the space is told by its number.
void GodotSnapshot2D::_value(RID &r_rid) {
	const int *known = orders.getptr(r_rid);
	int order = known ? *known : -1;
	_value(order);
	if (order < 0) {
		uint64_t id = r_rid.get_id();
		_value(id);
		r_rid = RID::from_uint64(id);
	} else {
		ok = ok && objects.has(order);
		r_rid = ok ? objects[order]->get_self() : RID();
	}
}

void GodotSnapshot2D::_value(GodotCollisionObject2D *&r_object) {
	int order = reading ? 0 : r_object->order;
	_value(order);
	ok = ok && objects.has(order);
	if (ok) {
		r_object = objects[order];
	}
}

void GodotSnapshot2D::_value(GodotBody2D *&r_body) {
	GodotCollisionObject2D *object = r_body;
	_value(object);
	ok = ok && object->get_type() == GodotCollisionObject2D::TYPE_BODY;
	if (ok) {
		r_body = static_cast<GodotBody2D *>(object);
	}
}

void GodotSnapshot2D::_value(GodotArea2D *&r_area) {
	GodotCollisionObject2D *object = r_area;
	_value(object);
	ok = ok && object->get_type() == GodotCollisionObject2D::TYPE_AREA;
	if (ok) {
		r_area = static_cast<GodotArea2D *>(object);
	}
}

void GodotSnapshot2D::_value(GodotBody2D::AreaCMP &r_area) {
	_values(r_area.area, r_area.refCount);
}

void GodotSnapshot2D::_value(GodotBody2D::Contact &r_contact) {
	_values(r_contact.local_pos, r_contact.local_normal, r_contact.local_velocity_at_pos, r_contact.depth, r_contact.local_shape,
			r_contact.collider_pos, r_contact.collider_shape, r_contact.collider_instance_id, r_contact.collider,
			r_contact.collider_velocity_at_pos, r_contact.impulse);
}

void GodotSnapshot2D::_value(GodotArea2D::BodyKey &r_key) {
	_values(r_key.rid, r_key.instance_id, r_key.body_shape, r_key.area_shape);
}

void GodotSnapshot2D::_value(GodotBodyPair2D::Contact &r_contact) {
	_values(r_contact.position, r_contact.normal, r_contact.local_A, r_contact.local_B, r_contact.acc_impulse,
			r_contact.acc_normal_impulse, r_contact.acc_tangent_impulse, r_contact.acc_bias_impulse,
			r_contact.acc_bias_impulse_center_of_mass, r_contact.mass_normal, r_contact.mass_tangent, r_contact.bias,
			r_contact.depth, r_contact.active, r_contact.used, r_contact.rA, r_contact.rB, r_contact.bounce);
}

template <typename C>
void GodotSnapshot2D::_items(C &r_items) {
	int count = r_items.size();
	_value(count);
	ok = ok && count >= 0 && (!reading || count <= state.size());
	if (!ok) {
		return;
	}
	r_items.resize(count);
	for (auto &item : r_items) {
		_value(item);
	}
}

/* MEMBERS */

void GodotSnapshot2D::_fields(GodotCollisionObject2D &r_object) {
	_values(r_object.transform, r_object.inv_transform, r_object.pickable, r_object.collision_mask, r_object.collision_layer,
			r_object.collision_priority);
	if (r_object.get_type() == GodotCollisionObject2D::TYPE_BODY) {
		_fields(static_cast<GodotBody2D &>(r_object));
	} else {
		_fields(static_cast<GodotArea2D &>(r_object));
	}
}

void GodotSnapshot2D::_fields(GodotBody2D &r_body) {
	_values(r_body.mode, r_body.biased_linear_velocity, r_body.biased_angular_velocity, r_body.linear_velocity,
			r_body.angular_velocity, r_body.prev_linear_velocity, r_body.prev_angular_velocity, r_body.constant_linear_velocity,
			r_body.constant_angular_velocity, r_body.linear_damp_mode, r_body.angular_damp_mode, r_body.linear_damp,
			r_body.angular_damp, r_body.total_linear_damp, r_body.total_angular_damp, r_body.gravity_scale, r_body.bounce,
			r_body.friction, r_body.mass, r_body._inv_mass, r_body.inertia, r_body._inv_inertia, r_body.center_of_mass_local,
			r_body.center_of_mass, r_body.calculate_inertia, r_body.calculate_center_of_mass, r_body.gravity, r_body.still_time,
			r_body.applied_force, r_body.applied_torque, r_body.constant_force, r_body.constant_torque, r_body.continuous_cd_mode,
			r_body.omit_force_integration, r_body.active, r_body.can_sleep, r_body.first_time_kinematic, r_body.new_transform);
	if (reading) {
		r_body._set_static(r_body.mode == PhysicsServer2D::BODY_MODE_STATIC);
	}
}

void GodotSnapshot2D::_fields(GodotArea2D &r_area) {
	_values(r_area.gravity_override_mode, r_area.linear_damping_override_mode, r_area.angular_damping_override_mode, r_area.gravity,
			r_area.gravity_vector, r_area.gravity_is_point, r_area.gravity_point_unit_distance, r_area.linear_damp,
			r_area.angular_damp, r_area.priority, r_area.monitorable);
	if (reading) {
		r_area._set_static(!r_area.monitorable);
	}
}

void GodotSnapshot2D::_fields(GodotSpace2D &r_space) {
	_values(r_space.solver_iterations, r_space.contact_recycle_radius, r_space.contact_max_separation,
			r_space.contact_max_allowed_penetration, r_space.contact_bias, r_space.constraint_bias,
			r_space.body_linear_velocity_sleep_threshold, r_space.body_angular_velocity_sleep_threshold, r_space.body_time_to_sleep,
			r_space.last_step, r_space.next_order);
}

void GodotSnapshot2D::_fields(GodotJoint2D &r_joint) {
	_values(r_joint.disabled_collisions_between_bodies, r_joint.bias, r_joint.max_bias, r_joint.max_force, r_joint.dynamic_A,
			r_joint.dynamic_B);
	switch (r_joint.get_type()) {
		case PhysicsServer2D::JOINT_TYPE_PIN: {
			GodotPinJoint2D &pin = static_cast<GodotPinJoint2D &>(r_joint);
			_values(pin.M, pin.rA, pin.rB, pin.anchor_A, pin.anchor_B, pin.bias, pin.initial_angle, pin.bias_velocity, pin.jn_max,
					pin.j_acc, pin.i_sum, pin.P, pin.softness, pin.angular_limit_lower, pin.angular_limit_upper,
					pin.motor_target_velocity, pin.is_joint_at_limit, pin.motor_enabled, pin.angular_limit_enabled);
		} break;
		case PhysicsServer2D::JOINT_TYPE_GROOVE: {
			GodotGrooveJoint2D &groove = static_cast<GodotGrooveJoint2D &>(r_joint);
			_values(groove.A_groove_1, groove.A_groove_2, groove.A_groove_normal, groove.B_anchor, groove.jn_acc, groove.gbias,
					groove.jn_max, groove.clamp, groove.xf_normal, groove.rA, groove.rB, groove.k1, groove.k2, groove.correct);
		} break;
		case PhysicsServer2D::JOINT_TYPE_DAMPED_SPRING: {
			GodotDampedSpringJoint2D &spring = static_cast<GodotDampedSpringJoint2D &>(r_joint);
			_values(spring.anchor_A, spring.anchor_B, spring.rest_length, spring.damping, spring.stiffness, spring.rA, spring.rB,
					spring.n, spring.j, spring.n_mass, spring.target_vrn, spring.v_coef);
		} break;
		case PhysicsServer2D::JOINT_TYPE_MAX:
			break;
	}
}

void GodotSnapshot2D::_fields(GodotBodyPair2D &r_pair) {
	_values(r_pair.collide_A, r_pair.collide_B, r_pair.offset_B, r_pair.sep_axis,
			r_pair.contact_count, r_pair.collided, r_pair.check_ccd, r_pair.oneway_disabled, r_pair.report_contacts_only);
	ok = ok && r_pair.contact_count >= 0 && r_pair.contact_count <= GodotBodyPair2D::MAX_CONTACTS;
	for (int i = 0; ok && i < r_pair.contact_count; i++) {
		_value(r_pair.contacts[i]);
	}
}

void GodotSnapshot2D::_fields(GodotAreaPair2D &r_pair) {
	_values(r_pair.colliding, r_pair.has_space_override, r_pair.process_collision, r_pair.body_has_attached_area);
}

void GodotSnapshot2D::_fields(GodotArea2Pair2D &r_pair) {
	_values(r_pair.colliding_a, r_pair.colliding_b,
			r_pair.process_collision_a, r_pair.process_collision_b, r_pair.area_a_monitorable, r_pair.area_b_monitorable);
}

/* SPACE */

HashSet<GodotConstraint2D *> GodotSnapshot2D::_found_constraints() const {
	HashSet<GodotConstraint2D *> ret;
	for (const KeyValue<int, GodotCollisionObject2D *> &E : objects) {
		if (_is_body(E.key)) {
			for (const Pair<GodotConstraint2D *, int> &F : static_cast<const GodotBody2D *>(E.value)->constraint_list) {
				ret.insert(F.first);
			}
		} else {
			for (const KeyValue<Vector4i, GodotConstraint2D *> &F : static_cast<const GodotArea2D *>(E.value)->constraints) {
				ret.insert(F.value);
			}
		}
	}
	return ret;
}

GodotBroadPhase2D::ID GodotSnapshot2D::_broadphase_id(int p_order, int p_shape) const {
	GodotCollisionObject2D *const *object = objects.getptr(p_order);
	return object && p_shape < (*object)->shapes.size() ? (*object)->shapes[p_shape].bpid : 0;
}

// The objects are known by whom they belong to and what they are; those alike, by their order.
void GodotSnapshot2D::_match_objects() {
	struct ByOrder {
		bool operator()(const GodotCollisionObject2D *p_a, const GodotCollisionObject2D *p_b) const { return p_a->order < p_b->order; }
	};
	LocalVector<GodotCollisionObject2D *> found;
	for (GodotCollisionObject2D *object : space->objects) {
		found.push_back(object);
	}
	found.sort_custom<ByOrder>();

	const auto kind_of = [this](const GodotCollisionObject2D *p_object) {
		return Vector2i(p_object->get_type(), p_object == space->area ? -1 : p_object->get_shape_count());
	};
	const auto make_key = [](const Vector2i &p_kind, uint64_t p_owner) {
		return Vector4i(p_kind.x, p_kind.y, p_owner >> 32, p_owner & 0xffffffff);
	};
	Unclaimed<GodotCollisionObject2D> unclaimed;
	for (GodotCollisionObject2D *object : found) {
		unclaimed.add(make_key(kind_of(object), object->instance_id), object);
	}

	uint32_t count = found.size();
	_value(count);
	ok = ok && count == found.size();
	for (uint32_t i = 0; ok && i < count; i++) {
		int order = found[i]->order;
		Vector2i kind = kind_of(found[i]);
		ObjectID owner = found[i]->instance_id;
		_values(order, kind, owner);
		GodotCollisionObject2D *object = unclaimed.take(make_key(kind, owner));
		ok = ok && object;
		if (ok) {
			objects[order] = object;
			orders[object->self] = order;
		}
	}
}

// Gives the objects their saved order. The pairs go, to be made anew under it, and the joints move to their place.
void GodotSnapshot2D::_reorder() {
	for (const KeyValue<int, GodotCollisionObject2D *> &E : objects) {
		E.value->_unregister_shapes();
	}
	for (const KeyValue<int, GodotCollisionObject2D *> &E : objects) {
		E.value->order = E.key;
	}
	for (const KeyValue<int, GodotCollisionObject2D *> &E : objects) {
		if (_is_body(E.key)) {
			GodotBody2D *body = static_cast<GodotBody2D *>(E.value);
			const List<Pair<GodotConstraint2D *, int>> joints(body->constraint_list);
			body->clear_constraint_list();
			for (const Pair<GodotConstraint2D *, int> &F : joints) {
				body->add_constraint(F.first, F.second);
			}
		}
	}
}

void GodotSnapshot2D::_make_pairs(const LocalVector<Vector4i> &p_keys) {
	for (const Vector4i &key : p_keys) {
		if (key.y < 0) {
			continue; // A joint.
		}
		const GodotBroadPhase2D::ID a = _broadphase_id(key.x, key.y);
		const GodotBroadPhase2D::ID b = _broadphase_id(key.z, key.w);
		ok = ok && a && b && key.x != key.z;
		if (!ok) {
			return;
		}
		space->get_broadphase()->restore_pair(a, b);
	}
}

void GodotSnapshot2D::_constraints() {
	LocalVector<Vector4i> keys;
	for (const GodotConstraint2D *constraint : _found_constraints()) {
		keys.push_back(constraint->get_key());
	}
	_items(keys);
	if (reading && ok) {
		_make_pairs(keys);
	}

	Unclaimed<GodotConstraint2D> unclaimed;
	for (GodotConstraint2D *constraint : _found_constraints()) {
		unclaimed.add(constraint->get_key(), constraint);
	}
	for (const Vector4i &key : keys) {
		GodotConstraint2D *constraint = unclaimed.take(key);
		ok = ok && constraint;
		if (!ok) {
			return;
		}
		if (constraint->get_self().is_valid()) {
			_fields(static_cast<GodotJoint2D &>(*constraint));
		} else if (_is_body(key.x) && _is_body(key.z)) {
			_fields(static_cast<GodotBodyPair2D &>(*constraint));
		} else if (_is_body(key.x) || _is_body(key.z)) {
			_fields(static_cast<GodotAreaPair2D &>(*constraint));
		} else {
			_fields(static_cast<GodotArea2Pair2D &>(*constraint));
		}
	}
}

void GodotSnapshot2D::_bounds(GodotCollisionObject2D &r_object) {
	for (int i = 0; i < r_object.shapes.size(); i++) {
		GodotCollisionObject2D::Shape &shape = r_object.shapes.write[i];
		_value(shape.aabb_cache);
		if (shape.disabled) {
			continue;
		}
		Rect2 bounds;
		bool changed = false;
		if (!reading) {
			bounds = space->get_broadphase()->get_bounds(shape.bpid);
			changed = space->get_broadphase()->is_changed(shape.bpid);
		}
		_values(bounds, changed);
		if (reading) {
			shape.bpid = space->get_broadphase()->restore(&r_object, i, bounds, r_object._static, changed);
		}
	}
}

void GodotSnapshot2D::_exceptions(GodotBody2D &r_body) {
	LocalVector<RID> exceptions;
	for (int i = 0; i < r_body.exceptions.size(); i++) {
		exceptions.push_back(r_body.exceptions[i]);
	}
	_items(exceptions);
	if (reading && ok) {
		r_body.exceptions = VSet<RID>();
		for (const RID &exception : exceptions) {
			r_body.exceptions.insert(exception);
		}
	}
}

// What an area has yet to report.
void GodotSnapshot2D::_monitored(HashMap<GodotArea2D::BodyKey, GodotArea2D::BodyState, GodotArea2D::BodyKey> &r_monitored) {
	LocalVector<Pair<GodotArea2D::BodyKey, int>> changes;
	for (const KeyValue<GodotArea2D::BodyKey, GodotArea2D::BodyState> &E : r_monitored) {
		changes.push_back({ E.key, E.value.state });
	}
	_items(changes);
	if (reading && ok) {
		r_monitored.clear();
		for (const Pair<GodotArea2D::BodyKey, int> &E : changes) {
			r_monitored[E.first].state = E.second;
		}
	}
}

void GodotSnapshot2D::_overlaps(GodotCollisionObject2D &r_object) {
	if (r_object.get_type() == GodotCollisionObject2D::TYPE_BODY) {
		GodotBody2D &body = static_cast<GodotBody2D &>(r_object);
		_exceptions(body);
		_items(body.areas);
		_items(body.contacts);
		_value(body.contact_count);
	} else {
		GodotArea2D &area = static_cast<GodotArea2D &>(r_object);
		_monitored(area.monitored_bodies);
		_monitored(area.monitored_areas);
	}
}

template <typename T>
void GodotSnapshot2D::_list(typename SelfList<T>::List &r_list, SelfList<T> T::*p_member) {
	LocalVector<T *> items;
	for (SelfList<T> *E = r_list.first(); E; E = E->next()) {
		items.push_back(E->self());
	}
	_items(items);
	if (reading && ok) {
		r_list.clear();
		for (T *item : items) {
			r_list.add_last(&(item->*p_member));
		}
	}
}

bool GodotSnapshot2D::_space(GodotSpace2D *p_space) {
	space = p_space;
	const int known_format = FORMAT << 8 | sizeof(real_t);
	int format = known_format;
	_value(format);
	ok = ok && format == known_format;
	_match_objects();
	if (!ok) {
		return false;
	}
	if (reading) {
		_reorder();
	}

	_fields(*space);
	for (const KeyValue<int, GodotCollisionObject2D *> &E : objects) {
		_fields(*E.value);
		_bounds(*E.value);
	}
	_constraints();
	for (const KeyValue<int, GodotCollisionObject2D *> &E : objects) {
		_overlaps(*E.value);
	}
	// After the above, which wakes bodies and queues areas.
	_list(space->active_list, &GodotBody2D::active_list);
	_list(space->mass_properties_update_list, &GodotBody2D::mass_properties_update_list);
	_list(space->state_query_list, &GodotBody2D::direct_state_query_list);
	_list(space->monitor_query_list, &GodotArea2D::monitor_query_list);
	_list(space->area_moved_list, &GodotArea2D::moved_list);
	for (const KeyValue<int, GodotCollisionObject2D *> &E : objects) {
		if (_is_body(E.key)) {
			GodotBody2D *body = static_cast<GodotBody2D *>(E.value);
			body->active = body->active_list.in_list();
		}
		if (!ok) {
			E.value->_unregister_shapes();
			E.value->_update_shapes();
		}
	}
	return ok;
}

Dictionary GodotSnapshot2D::get_space(GodotSpace2D *p_space) {
	GodotSnapshot2D snapshot;
	snapshot._space(p_space);
	Dictionary ret;
	ret["owners"] = snapshot.owners;
	ret["state"] = snapshot.state;
	return ret;
}

bool GodotSnapshot2D::set_space(GodotSpace2D *p_space, const PackedInt64Array &p_owners, const PackedByteArray &p_state) {
	return GodotSnapshot2D(p_state, p_owners)._space(p_space);
}

/* ONE OBJECT */

Dictionary GodotSnapshot2D::get_object(GodotCollisionObject2D *p_object) {
	GodotSnapshot2D snapshot;
	snapshot._fields(*p_object);
	Dictionary ret;
	ret["fields"] = snapshot.state;
	ret["instance"] = ObjectDB::get_instance(p_object->get_instance_id());
	ret["canvas_instance"] = ObjectDB::get_instance(p_object->get_canvas_instance_id());
	Array shapes;
	for (const GodotCollisionObject2D::Shape &s : p_object->shapes) {
		shapes.push_back(Array{ s.shape->get_self(), s.xform, s.disabled, s.one_way_collision, s.one_way_collision_margin, s.one_way_collision_direction });
	}
	ret["shapes"] = shapes;
	ret["space"] = p_object->get_space() ? p_object->get_space()->get_self() : RID();

	if (p_object->get_type() == GodotCollisionObject2D::TYPE_AREA) {
		const GodotArea2D *area = static_cast<const GodotArea2D *>(p_object);
		ret["monitor_callback"] = area->monitor_callback;
		ret["area_monitor_callback"] = area->area_monitor_callback;
		return ret;
	}
	const GodotBody2D *body = static_cast<const GodotBody2D *>(p_object);
	ret["state_callback"] = body->body_state_callback;
	if (body->fi_callback_data) {
		ret["force_integration_callback"] = Array{ body->fi_callback_data->callable, body->fi_callback_data->udata };
	}
	Array exceptions;
	for (int i = 0; i < body->exceptions.size(); i++) {
		exceptions.push_back(body->exceptions[i]);
	}
	ret["exceptions"] = exceptions;
	ret["max_contacts_reported"] = body->get_max_contacts_reported();
	return ret;
}

void GodotSnapshot2D::set_object(GodotCollisionObject2D *p_object, const Dictionary &p_state) {
	GodotSnapshot2D(p_state["fields"])._fields(*p_object);
	const Object *instance = p_state["instance"];
	const Object *canvas_instance = p_state["canvas_instance"];
	p_object->set_instance_id(instance ? instance->get_instance_id() : ObjectID());
	p_object->set_canvas_instance_id(canvas_instance ? canvas_instance->get_instance_id() : ObjectID());

	if (p_object->get_type() == GodotCollisionObject2D::TYPE_AREA) {
		GodotArea2D *area = static_cast<GodotArea2D *>(p_object);
		area->monitor_callback = p_state["monitor_callback"];
		area->area_monitor_callback = p_state["area_monitor_callback"];
		return;
	}
	GodotBody2D *body = static_cast<GodotBody2D *>(p_object);
	body->set_state_sync_callback(p_state["state_callback"]);
	if (p_state.has("force_integration_callback")) {
		const Array callback = p_state["force_integration_callback"];
		body->set_force_integration_callback(callback[0], callback[1]);
	}
	for (const Variant &exception : (Array)p_state["exceptions"]) {
		body->add_exception(exception);
	}
	body->set_max_contacts_reported(p_state["max_contacts_reported"]);
}

Dictionary GodotSnapshot2D::get_joint(GodotJoint2D *p_joint) {
	GodotSnapshot2D snapshot;
	snapshot._fields(*p_joint);
	Dictionary ret;
	ret["fields"] = snapshot.state;
	ret["type"] = p_joint->get_type();
	Array bodies;
	for (int i = 0; i < p_joint->get_body_count(); i++) {
		bodies.push_back(p_joint->get_body_ptr()[i]->get_self());
	}
	bodies.resize(2);
	ret["bodies"] = bodies;
	return ret;
}

void GodotSnapshot2D::set_joint(GodotJoint2D *p_joint, const Dictionary &p_state) {
	GodotSnapshot2D(p_state["fields"])._fields(*p_joint);
}

/* SERVER */

Dictionary GodotPhysicsServer2D::snapshot_get_object(RID p_rid) {
	_update_shapes();
	Dictionary ret;
	if (const GodotShape2D *shape = shape_owner.get_or_null(p_rid)) {
		ret["data"] = shape->get_data();
		ret["custom_bias"] = shape->get_custom_bias();
	} else if (GodotBody2D *body = body_owner.get_or_null(p_rid)) {
		ret = GodotSnapshot2D::get_object(body);
	} else if (GodotArea2D *area = area_owner.get_or_null(p_rid)) {
		ret = GodotSnapshot2D::get_object(area);
	} else if (GodotJoint2D *joint = joint_owner.get_or_null(p_rid)) {
		ret = GodotSnapshot2D::get_joint(joint);
	} else if (space_owner.owns(p_rid)) {
		ret["active"] = space_is_active(p_rid);
	}
	return ret;
}

void GodotPhysicsServer2D::snapshot_set_object(RID p_rid, const Dictionary &p_state) {
	if (GodotShape2D *shape = shape_owner.get_or_null(p_rid)) {
		if (p_state["data"].get_type() != Variant::NIL) {
			shape->set_data(p_state["data"]);
		}
		shape->set_custom_bias(p_state["custom_bias"]);
		return;
	}
	if (space_owner.owns(p_rid)) {
		space_set_active(p_rid, p_state["active"]);
		return;
	}
	if (joint_owner.owns(p_rid)) {
		const Array bodies = p_state["bodies"];
		switch ((JointType)(int)p_state["type"]) {
			case JOINT_TYPE_PIN:
				joint_make_pin(p_rid, Vector2(), bodies[0], bodies[1]);
				break;
			case JOINT_TYPE_GROOVE:
				joint_make_groove(p_rid, Vector2(), Vector2(), Vector2(), bodies[0], bodies[1]);
				break;
			case JOINT_TYPE_DAMPED_SPRING:
				joint_make_damped_spring(p_rid, Vector2(), Vector2(), bodies[0], bodies[1]);
				break;
			case JOINT_TYPE_MAX:
				break;
		}
		GodotSnapshot2D::set_joint(joint_owner.get_or_null(p_rid), p_state);
		return;
	}

	GodotCollisionObject2D *object = body_owner.get_or_null(p_rid);
	if (!object) {
		object = area_owner.get_or_null(p_rid);
	}
	ERR_FAIL_NULL(object);
	GodotSnapshot2D::set_object(object, p_state);
	for (const Variant &v : (Array)p_state["shapes"]) {
		const Array s = v;
		GodotShape2D *shape = shape_owner.get_or_null(s[0]);
		ERR_CONTINUE(!shape);
		object->add_shape(shape, s[1], s[2]);
		object->set_shape_as_one_way_collision(object->get_shape_count() - 1, s[3], s[4], s[5]);
	}
	object->set_space(space_owner.get_or_null(p_state["space"]));
}

Dictionary GodotPhysicsServer2D::space_snapshot_get_state(RID p_space) {
	GodotSpace2D *space = space_owner.get_or_null(p_space);
	ERR_FAIL_NULL_V(space, Dictionary());
	ERR_FAIL_COND_V_MSG(space->is_locked(), Dictionary(), "A space can't be saved in the middle of its step.");
	_update_shapes();
	return GodotSnapshot2D::get_space(space);
}

bool GodotPhysicsServer2D::space_snapshot_set_state(RID p_space, const PackedInt64Array &p_owners, const PackedByteArray &p_state) {
	GodotSpace2D *space = space_owner.get_or_null(p_space);
	ERR_FAIL_NULL_V(space, false);
	ERR_FAIL_COND_V_MSG(space->is_locked(), false, "A space can't be loaded in the middle of its step.");
	_update_shapes();
	return GodotSnapshot2D::set_space(space, p_owners, p_state);
}
