/**************************************************************************/
/*  particle_impact_table.cpp                                             */
/**************************************************************************/
/*                         This file is part of:                          */
/*                      GODOT FPS STUDIO FORK                             */
/**************************************************************************/

#include "particle_impact_table.h"

#include "core/object/class_db.h"
#include "core/variant/typed_array.h"
#include "scene/3d/particle_effect_3d.h"
#include "scene/3d/physics/rigid_body_3d.h"
#include "scene/main/node.h"
#include "scene/resources/packed_scene.h"
#include "scene/resources/physics_material.h"

void ParticleImpactTable::set_effects(const Dictionary &p_effects) {
	effects = p_effects;
	emit_changed();
}

Dictionary ParticleImpactTable::get_effects() const {
	return effects;
}

void ParticleImpactTable::set_default_effect(const Ref<PackedScene> &p_effect) {
	default_effect = p_effect;
	emit_changed();
}

Ref<PackedScene> ParticleImpactTable::get_default_effect() const {
	return default_effect;
}

void ParticleImpactTable::set_random_roll(bool p_enable) {
	random_roll = p_enable;
}

bool ParticleImpactTable::is_random_roll() const {
	return random_roll;
}

void ParticleImpactTable::set_surface_offset(real_t p_offset) {
	surface_offset = p_offset;
}

real_t ParticleImpactTable::get_surface_offset() const {
	return surface_offset;
}

void ParticleImpactTable::set_effect(const StringName &p_surface, const Ref<PackedScene> &p_effect) {
	// Keys typed in the inspector may be String or StringName; keep one entry.
	for (const Variant &key : effects.keys()) {
		if (String(key) == String(p_surface)) {
			effects.erase(key);
		}
	}
	if (p_effect.is_valid()) {
		effects[p_surface] = p_effect;
	}
	emit_changed();
}

Ref<PackedScene> ParticleImpactTable::_find_effect(const String &p_surface) const {
	if (p_surface.is_empty()) {
		return Ref<PackedScene>();
	}
	for (const KeyValue<Variant, Variant> &entry : effects) {
		if (String(entry.key).to_lower() == p_surface.to_lower()) {
			return entry.value;
		}
	}
	return Ref<PackedScene>();
}

Variant ParticleImpactTable::_find_entry(const Dictionary &p_table, const String &p_surface) const {
	if (p_surface.is_empty()) {
		return Variant();
	}
	for (const KeyValue<Variant, Variant> &entry : p_table) {
		if (String(entry.key).to_lower() == p_surface.to_lower()) {
			return entry.value;
		}
	}
	return Variant();
}

void ParticleImpactTable::set_tints(const Dictionary &p_tints) {
	tints = p_tints;
	emit_changed();
}

Dictionary ParticleImpactTable::get_tints() const {
	return tints;
}

void ParticleImpactTable::set_scales(const Dictionary &p_scales) {
	scales = p_scales;
	emit_changed();
}

Dictionary ParticleImpactTable::get_scales() const {
	return scales;
}

Color ParticleImpactTable::get_surface_tint(const StringName &p_surface) const {
	const Variant tint = _find_entry(tints, p_surface);
	return tint.get_type() == Variant::COLOR ? Color(tint) : Color(1, 1, 1, 1);
}

real_t ParticleImpactTable::get_surface_scale(const StringName &p_surface) const {
	const Variant scale = _find_entry(scales, p_surface);
	return (scale.get_type() == Variant::FLOAT || scale.get_type() == Variant::INT) ? real_t(double(scale)) : real_t(1.0);
}

Ref<PackedScene> ParticleImpactTable::get_effect(const StringName &p_surface) const {
	const Ref<PackedScene> effect = _find_effect(p_surface);
	if (effect.is_null()) {
		return default_effect;
	}
	// One of the surface's looks at random: its effect or one of the variants.
	const Variant extra = _find_entry(variants, p_surface);
	if (extra.get_type() == Variant::ARRAY) {
		const Array list = extra;
		const int pick = Math::random(0, list.size());
		if (pick < list.size()) {
			const Ref<PackedScene> variant = list[pick];
			if (variant.is_valid()) {
				return variant;
			}
		}
	}
	return effect;
}

void ParticleImpactTable::set_variants(const Dictionary &p_variants) {
	variants = p_variants;
	emit_changed();
}

Dictionary ParticleImpactTable::get_variants() const {
	return variants;
}

void ParticleImpactTable::set_reflect_amount(real_t p_amount) {
	reflect_amount = CLAMP(p_amount, real_t(0.0), real_t(1.0));
}

real_t ParticleImpactTable::get_reflect_amount() const {
	return reflect_amount;
}

void ParticleImpactTable::set_inherit_body_velocity(bool p_enable) {
	inherit_body_velocity = p_enable;
}

bool ParticleImpactTable::is_inheriting_body_velocity() const {
	return inherit_body_velocity;
}

StringName ParticleImpactTable::get_surface(Object *p_collider) const {
	Node *node = Object::cast_to<Node>(p_collider);
	if (!node) {
		return StringName();
	}
	// 1. "surface" metadata on the collider or a near ancestor (a body under a
	//    prop scene, a CSG child under a tagged CSG root...).
	Node *current = node;
	for (int i = 0; i < 4 && current; i++) {
		if (current->has_meta(SURFACE_META)) {
			return StringName(String(current->get_meta(SURFACE_META)));
		}
		current = current->get_parent();
	}
	// 2. The body's PhysicsMaterial: its "surface" metadata, else its name.
	const Ref<PhysicsMaterial> material = node->get("physics_material_override");
	if (material.is_valid()) {
		if (material->has_meta(SURFACE_META)) {
			return StringName(String(material->get_meta(SURFACE_META)));
		}
		if (!material->get_name().is_empty()) {
			return StringName(material->get_name());
		}
	}
	// 3. A group named like one of the table's surfaces.
	current = node;
	for (int i = 0; i < 4 && current; i++) {
		for (const Variant &key : effects.keys()) {
			const StringName surface = String(key);
			if (current->is_in_group(surface)) {
				return surface;
			}
		}
		current = current->get_parent();
	}
	return StringName();
}

ParticleEffect3D *ParticleImpactTable::spawn(Node *p_parent, const Vector3 &p_position, const Vector3 &p_normal, Object *p_collider, const Color &p_tint, real_t p_scale, const Vector3 &p_direction) const {
	ERR_FAIL_NULL_V(p_parent, nullptr);
	const StringName surface = get_surface(p_collider);
	const Ref<PackedScene> scene = get_effect(surface);
	if (scene.is_null()) {
		return nullptr;
	}
	// +Y along the normal; a random roll around it varies decals and debris.
	const Vector3 up = p_normal.is_zero_approx() ? Vector3(0, 1, 0) : p_normal.normalized();
	const Vector3 helper = Math::abs(up.y) < 0.99 ? Vector3(0, 1, 0) : Vector3(1, 0, 0);
	Vector3 x_axis = helper.cross(up).normalized();
	if (random_roll) {
		x_axis = x_axis.rotated(up, Math::randf() * Math::TAU);
	}
	const Vector3 z_axis = x_axis.cross(up).normalized();
	const Basis basis(x_axis, up, z_axis);
	ParticleEffect3D *effect = ParticleEffect3D::spawn(scene, p_parent, Transform3D(basis, p_position + up * surface_offset), get_surface_tint(surface) * p_tint, get_surface_scale(surface) * p_scale);
	if (effect && reflect_amount > 0.0 && !p_direction.is_zero_approx()) {
		// A shot at an angle throws its debris towards where it would bounce,
		// not straight out of the wall. The effect itself (and its decal) stays
		// on the normal; only the emitters lean, and never flatter than ~25
		// degrees over the surface.
		const Vector3 incoming = p_direction.normalized();
		const Vector3 bounce = incoming - up * (2.0 * incoming.dot(up));
		Vector3 lean = up.lerp(bounce, reflect_amount).normalized();
		if (lean.dot(up) < 0.42) {
			const Vector3 along = (lean - up * lean.dot(up)).normalized();
			lean = (up * 0.42 + along * 0.9075).normalized();
		}
		if (incoming.dot(up) < 0.0) { // From the front of the surface only.
			effect->set_emission_direction(lean);
		}
	}
	// Debris of a hit on a moving prop (a swinging plank, a rolling barrel)
	// goes along with the spot that was hit, spin included (Godot 4.8).
	if (effect && inherit_body_velocity) {
		if (const RigidBody3D *body = Object::cast_to<RigidBody3D>(p_collider)) {
			if (!body->is_sleeping() && !body->is_freeze_enabled()) {
				effect->set_inherited_velocity(body->get_velocity_at_position(p_position));
			}
		}
	}
	return effect;
}

ParticleEffect3D *ParticleImpactTable::spawn_from_hit(Node *p_parent, const Dictionary &p_hit, const Color &p_tint, real_t p_scale, const Vector3 &p_direction) const {
	if (p_hit.is_empty() || !p_hit.has("position")) {
		return nullptr;
	}
	Object *collider = p_hit.get("collider", Variant());
	return spawn(p_parent, p_hit["position"], p_hit.get("normal", Vector3(0, 1, 0)), collider, p_tint, p_scale, p_direction);
}

TypedArray<PackedScene> ParticleImpactTable::get_all_effects() const {
	TypedArray<PackedScene> result;
	for (const KeyValue<Variant, Variant> &entry : effects) {
		const Ref<PackedScene> scene = entry.value;
		if (scene.is_valid() && !result.has(scene)) {
			result.push_back(scene);
		}
	}
	for (const KeyValue<Variant, Variant> &entry : variants) {
		if (entry.value.get_type() != Variant::ARRAY) {
			continue;
		}
		const Array list = entry.value;
		for (int i = 0; i < list.size(); i++) {
			const Ref<PackedScene> scene = list[i];
			if (scene.is_valid() && !result.has(scene)) {
				result.push_back(scene);
			}
		}
	}
	if (default_effect.is_valid() && !result.has(default_effect)) {
		result.push_back(default_effect);
	}
	return result;
}

void ParticleImpactTable::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_effects", "effects"), &ParticleImpactTable::set_effects);
	ClassDB::bind_method(D_METHOD("get_effects"), &ParticleImpactTable::get_effects);
	ClassDB::bind_method(D_METHOD("set_default_effect", "effect"), &ParticleImpactTable::set_default_effect);
	ClassDB::bind_method(D_METHOD("get_default_effect"), &ParticleImpactTable::get_default_effect);
	ClassDB::bind_method(D_METHOD("set_random_roll", "enable"), &ParticleImpactTable::set_random_roll);
	ClassDB::bind_method(D_METHOD("is_random_roll"), &ParticleImpactTable::is_random_roll);
	ClassDB::bind_method(D_METHOD("set_surface_offset", "offset"), &ParticleImpactTable::set_surface_offset);
	ClassDB::bind_method(D_METHOD("get_surface_offset"), &ParticleImpactTable::get_surface_offset);
	ClassDB::bind_method(D_METHOD("set_effect", "surface", "effect"), &ParticleImpactTable::set_effect);
	ClassDB::bind_method(D_METHOD("get_effect", "surface"), &ParticleImpactTable::get_effect);
	ClassDB::bind_method(D_METHOD("get_surface", "collider"), &ParticleImpactTable::get_surface);
	ClassDB::bind_method(D_METHOD("spawn", "parent", "position", "normal", "collider", "tint", "scale", "direction"), &ParticleImpactTable::spawn, DEFVAL(Variant()), DEFVAL(Color(1, 1, 1, 1)), DEFVAL(1.0), DEFVAL(Vector3()));
	ClassDB::bind_method(D_METHOD("spawn_from_hit", "parent", "hit", "tint", "scale", "direction"), &ParticleImpactTable::spawn_from_hit, DEFVAL(Color(1, 1, 1, 1)), DEFVAL(1.0), DEFVAL(Vector3()));
	ClassDB::bind_method(D_METHOD("set_variants", "variants"), &ParticleImpactTable::set_variants);
	ClassDB::bind_method(D_METHOD("get_variants"), &ParticleImpactTable::get_variants);
	ClassDB::bind_method(D_METHOD("set_reflect_amount", "amount"), &ParticleImpactTable::set_reflect_amount);
	ClassDB::bind_method(D_METHOD("get_reflect_amount"), &ParticleImpactTable::get_reflect_amount);
	ClassDB::bind_method(D_METHOD("set_inherit_body_velocity", "enable"), &ParticleImpactTable::set_inherit_body_velocity);
	ClassDB::bind_method(D_METHOD("is_inheriting_body_velocity"), &ParticleImpactTable::is_inheriting_body_velocity);
	ClassDB::bind_method(D_METHOD("set_tints", "tints"), &ParticleImpactTable::set_tints);
	ClassDB::bind_method(D_METHOD("get_tints"), &ParticleImpactTable::get_tints);
	ClassDB::bind_method(D_METHOD("set_scales", "scales"), &ParticleImpactTable::set_scales);
	ClassDB::bind_method(D_METHOD("get_scales"), &ParticleImpactTable::get_scales);
	ClassDB::bind_method(D_METHOD("get_surface_tint", "surface"), &ParticleImpactTable::get_surface_tint);
	ClassDB::bind_method(D_METHOD("get_surface_scale", "surface"), &ParticleImpactTable::get_surface_scale);
	ClassDB::bind_method(D_METHOD("get_all_effects"), &ParticleImpactTable::get_all_effects);

	ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "effects", PROPERTY_HINT_DICTIONARY_TYPE, "StringName;PackedScene"), "set_effects", "get_effects");
	ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "variants", PROPERTY_HINT_DICTIONARY_TYPE, "StringName;Array"), "set_variants", "get_variants");
	ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "tints", PROPERTY_HINT_DICTIONARY_TYPE, "StringName;Color"), "set_tints", "get_tints");
	ADD_PROPERTY(PropertyInfo(Variant::DICTIONARY, "scales", PROPERTY_HINT_DICTIONARY_TYPE, "StringName;float"), "set_scales", "get_scales");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "default_effect", PROPERTY_HINT_RESOURCE_TYPE, "PackedScene"), "set_default_effect", "get_default_effect");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "random_roll"), "set_random_roll", "is_random_roll");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "reflect_amount", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_reflect_amount", "get_reflect_amount");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "inherit_body_velocity"), "set_inherit_body_velocity", "is_inheriting_body_velocity");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "surface_offset", PROPERTY_HINT_RANGE, "0,0.2,0.001,suffix:m"), "set_surface_offset", "get_surface_offset");
}
