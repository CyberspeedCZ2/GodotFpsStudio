# Editor checks of the workspaces. Copy this folder to addons/particle_editor_test in a COPY
# of the game project, enable it in project.godot and run:
#   HOME=<scratch>/home godot --headless --editor --language en --path <game copy>
# Prints "ED OK n/n" and quits, or lists the failed checks.
@tool
extends EditorPlugin

const OUT := "res://_particle_editor_test/"
# FPSParticlePresets::PRESET_MAX in engine/editor/fps_studio/particle_presets.h.
const PRESET_COUNT := 32
# Trail3D presets (PRESET_TRACER_TRAIL...PRESET_ENERGY_SWIRL) and the Add menu id of a Trail track.
const TRAIL_PRESETS := [25, 26, 27, 28]
const ADD_TRAIL_ID := 209
var passed := 0
var failed: Array[String] = []
var screens: Array = []


func check(ok: bool, what: String) -> void:
	if ok:
		passed += 1
	else:
		failed.append(what)
		print("ED FAIL: ", what)


func frames(n: int) -> void:
	for i in n:
		await get_tree().process_frame


func _enter_tree() -> void:
	main_screen_changed.connect(func(n): screens.append(n))
	_run.call_deferred()


# Also internal children (the Particle preview lives in them).
func _all(type: String, node: Node = null, out: Array = []) -> Array:
	if node == null:
		node = get_tree().root
		out = []
	if node.is_class(type):
		out.append(node)
	for child in node.get_children(true):
		_all(type, child, out)
	return out


func _find(type: String) -> Array:
	return get_tree().root.find_children("*", type, true, false)


func _main_tabs() -> Dictionary:
	var out := {}
	var main: TabContainer = _find("EditorMainScreen")[0]
	for i in main.get_tab_count():
		out[String(main.get_tab_control(i).name)] = main.get_tab_title(i)
	out["_current"] = String(main.get_current_tab_control().name)
	return out


func _run() -> void:
	# The editor loads its layout (and the saved workspace tab) after the first file scan.
	await frames(10)
	for i in 1200:
		if not EditorInterface.get_resource_filesystem().is_scanning():
			break
		await get_tree().process_frame
	await frames(120)
	# --- workspaces ---------------------------------------------------------
	check(_find("EditorMainScreen").size() == 1, "main screen exists")
	check(_main_tabs()["_current"] == "3D", "the editor starts in Level (is %s)" % _main_tabs()["_current"])
	var tabs := _main_tabs()
	check(tabs.get("3D") == "Level", "3D tab is labelled Level (%s)" % tabs.get("3D"))
	check(tabs.get("Script") == "Code", "Script tab is labelled Code (%s)" % tabs.get("Script"))
	check(tabs.has("Model") and tabs.has("Particle"), "Model and Particle tabs exist")
	check(not tabs.has("Game"), "Game tab is hidden (the game runs in Level)")
	screens.clear()
	for screen in ["Particle", "Model", "Script", "3D"]:
		EditorInterface.set_main_screen_editor(screen)
		await frames(5)
		check(_main_tabs()["_current"] == screen, "switch to %s (is %s)" % [screen, _main_tabs()["_current"]])
	check(screens == ["Particle", "Model", "Script", "3D"], "main_screen_changed reports the names %s" % str(screens))
	var model_screens := _find("SceneImportSettingsScreen")
	check(model_screens.size() == 1 and not model_screens[0].is_visible_in_tree(), "Model screen hidden outside its tab")

	# --- every preset bakes, opens and plays in the preview -------------------
	var plugins := _find("FPSStudioParticleEditorPlugin")
	check(plugins.size() == 1, "particle plugin found")
	if plugins.is_empty():
		_finish()
		return
	var plugin = plugins[0]
	EditorInterface.set_main_screen_editor("Particle")
	await frames(5)
	DirAccess.make_dir_recursive_absolute(OUT)
	var baked: Array[String] = []
	for preset in PRESET_COUNT:
		var path := OUT + "preset_%02d.tscn" % preset
		if plugin.bake_preset_scene(preset, path) == OK:
			baked.append(path)
	check(baked.size() == PRESET_COUNT, "all presets bake (%d)" % baked.size())
	var materials := ["concrete", "metal", "wood", "brick", "plaster", "stone"]
	var table_path := OUT + "impacts_%d.tres" % Time.get_ticks_usec()
	var result = plugin.bake_impact_table(table_path, false)
	check(result == OK, "bake impact table")
	if result == OK:
		check(plugin.bake_impact_table(table_path, false) == ERR_ALREADY_EXISTS, "protect existing impact scenes")
		var impacts := load(table_path) as ParticleImpactTable
		check(impacts != null and impacts.effects.size() == materials.size(), "load six material presets")
		if impacts:
			check(impacts.get_effect("unknown") == impacts.get_effect("concrete"), "concrete fallback")
			for key in materials:
				var selected := impacts.get_effect(key.to_upper())
				check(selected != null and selected.resource_path.ends_with("/" + key + ".tscn"), "route impact " + key)
				if selected:
					var root = selected.instantiate()
					var hole := root.get_node_or_null("BulletHole") as Decal
					check(hole != null and hole.texture_albedo != null and hole.texture_normal != null and hole.texture_emission == null, key + " has color and normal only")
					if hole and hole.texture_normal:
						var cfg := ConfigFile.new()
						check(cfg.load(hole.texture_normal.resource_path + ".import") == OK and cfg.get_value("params", "compress/normal_map") == 1, key + " linear normal import")
						check(cfg.load(hole.texture_albedo.resource_path.get_basename() + ".vfx.cfg") == OK and cfg.get_value("params", "cracks") == 0, key + " starts without radial cracks")
					root.free()
	for path in baked:
		var scene: PackedScene = ResourceLoader.load(path, "", ResourceLoader.CACHE_MODE_IGNORE)
		var instance = scene.instantiate() if scene else null
		check(instance is ParticleEffect3D and instance.get_child_count() > 0, path.get_file() + " is an effect with tracks")
		if instance:
			if instance.name == &"Explosion":
				var flash := instance.get_node("Flash") as GPUParticles3D
				var flash_mat := flash.draw_pass_1.material as BaseMaterial3D
				check(flash.position.y > 0 and flash_mat.proximity_fade_enabled and flash_mat.proximity_fade_distance > 0, "explosion flash fades into the ground")
				var wave := instance.get_node("Shockwave") as GPUParticles3D
				var plane := wave.draw_pass_1 as PlaneMesh
				var wave_mat := plane.material as BaseMaterial3D
				check(wave.position.y > 0 and plane.orientation == PlaneMesh.FACE_Y and wave_mat.billboard_mode == BaseMaterial3D.BILLBOARD_DISABLED, "shockwave expands along the surface")
			if instance.name == &"SmokePlume":
				var smoke := instance.get_node("Smoke") as GPUParticles3D
				var plume := smoke.process_material as ParticleProcessMaterial
				check(smoke.preprocess >= smoke.lifetime and smoke.amount / smoke.lifetime >= 15.0, "smoke column starts full and emits continuously")
				var influence := plume.turbulence_influence_over_life as CurveTexture
				check(influence != null and influence.curve.sample(0.0) < influence.curve.sample(0.6), "plume turbulence builds away from the source")
			if instance.name == &"Fire":
				var flames := instance.get_node_or_null("Flames") as GPUParticles3D
				check(flames != null and flames.amount == 1 and flames.local_coords and not flames.one_shot, "one anchored fire source")
				if flames:
					var process := flames.process_material as ParticleProcessMaterial
					check(process != null and process.gravity == Vector3.ZERO and process.initial_velocity_max == 0.0, "flame sheet stays at its source")
					var quad := flames.draw_pass_1 as QuadMesh
					var mat := quad.material as BaseMaterial3D if quad else null
					check(mat != null and mat.particles_anim_enabled and mat.particles_anim_loop and mat.particles_anim_blend, "fire animates a blended loop")
					if mat:
						check(mat.particles_anim_h_frames * mat.particles_anim_v_frames == 64 and mat.billboard_keep_scale, "64 fire frames at particle scale")
			instance.free()
	for path in [baked[0], baked[baked.size() / 2], baked[baked.size() - 1]] if baked.size() > 2 else baked:
		plugin.open_effect(path)
		await frames(30)
		check(_main_tabs()["_current"] == "Particle", "stays in Particle after opening " + path.get_file())

	# --- Logic tab: node graph and shader code editors ------------------------
	var vs_path := OUT + "logic_graph.tscn"
	var code_path := OUT + "logic_code.tscn"
	_make_logic_scene(vs_path, true)
	_make_logic_scene(code_path, false)
	for step in [[vs_path, true, false], [code_path, false, true], [vs_path, true, false], [baked[0] if not baked.is_empty() else code_path, false, baked.is_empty()]]:
		plugin.open_effect(step[0])
		await frames(40)
		var graph := _find("VisualShaderEditor")
		var code := _find("ShaderTextEditor")
		check((not graph.is_empty() and graph[0].visible) == step[1], "graph editor shown=%s for %s" % [step[1], String(step[0]).get_file()])
		check((not code.is_empty() and code[0].visible) == step[2], "code editor shown=%s for %s" % [step[2], String(step[0]).get_file()])
	var code_edits: Array = _find("ShaderTextEditor")[0].find_children("*", "CodeEdit", true, false) if not _find("ShaderTextEditor").is_empty() else []
	check(not code_edits.is_empty() and code_edits[0].text.contains("shader_type particles"), "code editor holds the shader source")

	# --- trails: presets, Add > Trail, its card and the preview ---------------
	# Last: adding a track leaves the effect with unsaved changes (Open asks first).
	for preset in TRAIL_PRESETS:
		if preset >= baked.size():
			check(false, "trail preset %d baked" % preset)
			continue
		var trail_scene: PackedScene = ResourceLoader.load(baked[preset], "", ResourceLoader.CACHE_MODE_IGNORE)
		var trail_effect = trail_scene.instantiate()
		check(trail_effect.find_children("*", "Trail3D", false, false).size() > 0, "%s has Trail3D tracks" % baked[preset].get_file())
		trail_effect.free()
	plugin.open_effect(baked[26]) # Debris Trails: eight flying copies per track.
	await frames(60)
	var flying := _all("Trail3D").filter(func(t): return t.is_inside_tree() and t.get_current_length() > 0.05)
	check(flying.size() >= 2, "preview draws flying trails (%d)" % flying.size())
	var add_menus := _find("MenuButton").filter(func(m): return m.text == "Add" and m.get_popup().get_item_index(ADD_TRAIL_ID) >= 0)
	check(add_menus.size() == 1, "Add menu offers Trail")
	if add_menus.size() == 1:
		add_menus[0].get_popup().id_pressed.emit(ADD_TRAIL_ID)
		await frames(30)
		var listed := false
		for tree in _find("Tree"):
			var item: TreeItem = tree.get_root().get_first_child() if tree.get_root() else null
			while item:
				if tree.columns > 1 and item.get_text(1) == "Trail" and item.get_text(0).begins_with("Trail"):
					listed = true
				item = item.get_next()
		check(listed, "new Trail track is listed")
		var cards := _find("FoldableContainer").filter(func(c): return c.title == "Trail" and c.is_visible_in_tree())
		check(cards.size() == 1, "Trail card shown in the module stack")
		var create := _find("Button").filter(func(b): return b.text == "Create Textured Trail Material" and b.is_visible_in_tree())
		check(create.size() == 1, "Create Textured Trail Material button")
		if create.size() == 1:
			create[0].pressed.emit()
			await frames(10)
			var custom := _all("Trail3D").filter(func(t): return t.is_inside_tree() and t.material_mode == 2 and t.material != null and String(t.material.shader.code).contains("breakup_texture"))
			var modes := _all("Trail3D").filter(func(t): return t.is_inside_tree() and t.name == "Trail").map(func(t): return [t.material_mode, t.material != null])
			check(custom.size() >= 1, "trail material created (custom mode with the trail shader) %s" % str(modes))
		await frames(60)
		var new_trails := _all("Trail3D").filter(func(t): return t.is_inside_tree() and t.name == "Trail" and t.get_current_length() > 0.05)
		check(new_trails.size() >= 1, "new trail flies in the preview")

	# --- back to Level with a scene --------------------------------------------
	EditorInterface.set_main_screen_editor("3D")
	await frames(10)
	check(_main_tabs()["_current"] == "3D", "back in Level")
	check(_find("Node3DEditorViewport").size() >= 1, "Level viewports exist")
	_finish()


func _make_logic_scene(path: String, visual: bool) -> void:
	var root := ParticleEffect3D.new()
	root.name = "Logic"
	var emitter := GPUParticles3D.new()
	emitter.name = "Emitter"
	var material := ShaderMaterial.new()
	if visual:
		var shader := VisualShader.new()
		shader.set_mode(Shader.MODE_PARTICLES)
		material.shader = shader
	else:
		var shader := Shader.new()
		shader.code = "shader_type particles;\nvoid start() {\n\tVELOCITY = vec3(0.0, 1.0, 0.0);\n}\nvoid process() {\n}\n"
		material.shader = shader
	emitter.process_material = material
	emitter.draw_pass_1 = QuadMesh.new()
	root.add_child(emitter)
	emitter.owner = root
	var scene := PackedScene.new()
	scene.pack(root)
	check(ResourceSaver.save(scene, path) == OK, "save " + path.get_file())
	root.free()


func _finish() -> void:
	print("ED %s %d/%d" % ["OK" if failed.is_empty() else "FAILED", passed, passed + failed.size()])
	get_tree().quit(0 if failed.is_empty() else 1)
