/**************************************************************************/
/*  particle_module_stack.h                                               */
/**************************************************************************/
/*                         This file is part of:                          */
/*                      GODOT FPS STUDIO FORK                             */
/**************************************************************************/

#pragma once

#include "core/object/object_id.h"
#include "core/object/ref_counted.h"
#include "core/templates/hash_map.h"
#include "core/templates/vector.h"
#include "scene/gui/box_container.h"

class Button;
class EditorProperty;
class FoldableContainer;
class Label;
class MenuButton;
class Material;
class Mesh;
class OptionButton;
class TextureRect;

// Niagara / Source style module stack for one particle emitter. Each module is
// a card with a curated subset of the emitter's native Godot properties
// (GPUParticles3D + ParticleProcessMaterial, or CPUParticles3D) edited with the
// standard inspector property editors and Undo/Redo.
class ShaderMaterial;

class FPSParticleModuleStack : public VBoxContainer {
	GDCLASS(FPSParticleModuleStack, VBoxContainer);

public:
	enum ModuleID {
		MODULE_EMITTER,
		MODULE_SHAPE,
		MODULE_VELOCITY,
		MODULE_FORCES,
		MODULE_COLOR,
		MODULE_SIZE,
		MODULE_ROTATION,
		MODULE_SUB_UV,
		MODULE_TURBULENCE,
		MODULE_COLLISION,
		MODULE_SUB_EMITTER,
		MODULE_TRAILS,
		MODULE_ATTRACTORS,
		MODULE_RENDER,
		MODULE_EVENT, // Timed event nodes (light, sound, camera shake, decal).
		MODULE_MAX,
	};

	enum Target {
		TARGET_NODE,
		TARGET_PROCESS, // ParticleProcessMaterial for GPU, the node itself for CPU.
		TARGET_MATERIAL, // Draw material (StandardMaterial3D).
		TARGET_MESH, // Draw mesh (QuadMesh etc.).
		TARGET_COUNT,
	};

private:
	struct PropertyRow {
		EditorProperty *editor = nullptr;
		Target target = TARGET_NODE;
		StringName property;
		StringName condition_property;
		Vector<int> condition_values;
		int module = 0;
		// Set for rows that edit an object which is not one of the targets
		// (an attractor node, a custom shader material).
		ObjectID custom_object;
	};

	ObjectID emitter_id;
	Label *header_title = nullptr;
	Label *header_subtitle = nullptr;
	VBoxContainer *cards = nullptr;
	MenuButton *add_module_button = nullptr;
	FoldableContainer *module_cards[MODULE_MAX] = {};
	VBoxContainer *module_contents[MODULE_MAX] = {};
	Control *module_custom_controls[MODULE_MAX] = {};
	ObjectID module_custom_control_ids[MODULE_MAX];
	Vector<PropertyRow> rows;
	Label *custom_shader_note = nullptr;
	Label *empty_label = nullptr;

	// Render module helpers.
	TextureRect *texture_preview = nullptr;
	Label *texture_label = nullptr;
	Button *create_material_button = nullptr;
	Button *generate_texture_button = nullptr;
	Button *edit_texture_button = nullptr;
	Label *collision_size_hint = nullptr;
	Button *collision_fit_button = nullptr;
	OptionButton *sub_emitter_picker = nullptr;
	Label *sub_emitter_warning = nullptr;
	Label *rotation_note = nullptr;
	Label *sub_uv_note = nullptr;

	bool updating = false;

	Object *_get_target(Target p_target) const;
	void _get_targets(Object *r_targets[TARGET_COUNT]) const;
	void _collect_addable_modules(Vector<int> &r_modules) const;
	void _fill_add_menu();
	bool _is_gpu() const;
	bool _has_process_material() const;
	bool _is_module_optional(int p_module) const;
	bool _is_module_active(int p_module) const;
	void _set_module_active(int p_module, bool p_active);
	void _add_meta_row(int p_module, const String &p_key, const String &p_label, Variant::Type p_type, PropertyHint p_hint, const String &p_hint_string);
	void _build_event();
	void _add_row(int p_module, Target p_target, const StringName &p_gpu_property, const StringName &p_cpu_property, const String &p_label, const StringName &p_condition = StringName(), const Vector<int> &p_condition_values = Vector<int>());
	void _add_object_row(int p_module, Object *p_object, const StringName &p_property, const String &p_label, Target p_target, bool p_custom, const StringName &p_condition = StringName(), const Vector<int> &p_condition_values = Vector<int>());
	void _update_facing_notes();
	void _on_create_distortion_material();
	void _on_create_trail_material();
	void _build();
	void _clear();
	void _update_visibility();
	void _update_add_menu();
	void _update_render_card();
	void _on_property_changed(const StringName &p_property, const Variant &p_value, const StringName &p_field, bool p_changing, EditorProperty *p_editor);
	void _on_add_module_selected(int p_id);
	void _on_remove_module_pressed(int p_module);
	void _on_create_material_pressed();
	void _commit_property(Object *p_object, const StringName &p_property, const Variant &p_value, bool p_merge);
	void _history_changed(const StringName &p_property);
	void _on_generate_texture_pressed();
	void _on_bullet_surface_selected(int p_surface);
	void _on_level_collision_pressed();
	void _on_fit_collision_size_pressed();
	void _update_collision_hint();
	void _on_module_menu_id(int p_id, int p_module);
	void _apply_module_preset(int p_module, int p_preset);
	void _copy_module(int p_module);
	void _paste_module(int p_module);
	void _reset_module(int p_module);
	void _on_add_attractor_pressed();
	Node *_get_effect_root() const;
	void _collect_sub_emitter_candidates(Vector<Node *> &r_candidates) const;
	void _update_sub_emitter_card();
	void _on_sub_emitter_selected(int p_index);

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	static String get_module_name(int p_module);
	static Ref<Material> get_draw_material(Node *p_emitter);
	static Ref<Mesh> get_draw_mesh(Node *p_emitter);
	// Releases the shared distortion shader (editor shutdown).
	static void finish();
	// A textured material for a Trail3D (soft edges, HDR, scroll, noise breakup).
	static Ref<ShaderMaterial> create_trail_material(bool p_additive);

	void edit(Node *p_emitter);
	Node *get_edited_emitter() const;
	void refresh_values();
	// Places a plugin-owned control (e.g. curve cards) at the top of a module.
	void set_module_custom_control(int p_module, Control *p_control);

	FPSParticleModuleStack();
};
