/**************************************************************************/
/*  particle_effect_3d.h                                                  */
/**************************************************************************/
/*                         This file is part of:                          */
/*                      GODOT FPS STUDIO FORK                             */
/**************************************************************************/

#pragma once

#include "core/templates/hash_map.h"
#include "core/templates/local_vector.h"
#include "scene/3d/node_3d.h"
#include "core/math/face3.h"
#include "scene/resources/curve.h"
#include "scene/resources/texture.h"

class GPUParticles3D;

class PackedScene;

// Root node of a reusable particle effect authored in the Particle workspace.
// It owns the timing of its emitters (start delay and emission duration,
// stored as metadata on each GPUParticles3D / CPUParticles3D descendant),
// plays the effect on demand, reports when it has finished and can free
// itself, which makes one-shot effects (impacts, explosions, muzzle flashes)
// easy to trigger from game code.
class ParticleEffect3D : public Node3D {
	GDCLASS(ParticleEffect3D, Node3D);

public:
	static constexpr const char *META_DELAY = "particle_effect_delay";
	static constexpr const char *META_DURATION = "particle_effect_duration";
	static constexpr const char *META_CURVE = "particle_effect_curve"; // Curve: light intensity over its duration.
	static constexpr const char *META_FLICKER = "particle_effect_flicker"; // 0..1 random light flicker.
	static constexpr const char *META_FADE = "particle_effect_fade"; // 0..1 part of a decal's duration used to fade out.
	static constexpr const char *META_PITCH_RANDOM = "particle_effect_pitch_random"; // 0..1 random sound pitch.
	static constexpr const char *META_KEEP_WORLD = "particle_effect_keep_world"; // bool: the emitter stays in world space when the effect plays in local space (smoke of a muzzle flash).
	// Speed the emitter was authored with, kept while the effect (or the
	// Particle preview) drives its speed_scale.
	static constexpr const char *META_AUTHORED_SPEED = "_authored_speed_scale";
	static constexpr const char *META_WIND = "particle_effect_wind"; // float: how much of the level's wind pushes this emitter (0 = none).
	// Dictionary property -> parameter name: at play the property is multiplied
	// by that effect parameter ("amount_ratio", "process/initial_velocity_max"...).
	static constexpr const char *META_PARAMETER_LINKS = "particle_effect_parameter_links";
	// Trail3D tracks: the trail head flies from where it is authored (in its
	// parent's space) while the trail emits. Seeds and counts are per play.
	static constexpr const char *META_TRAIL_VELOCITY = "particle_effect_trail_velocity"; // Vector3, m/s.
	static constexpr const char *META_TRAIL_SPREAD = "particle_effect_trail_spread"; // Degrees of random cone around the velocity.
	static constexpr const char *META_TRAIL_SPEED_RANDOM = "particle_effect_trail_speed_random"; // 0..1 of the speed.
	static constexpr const char *META_TRAIL_GRAVITY = "particle_effect_trail_gravity"; // Vector3, m/s^2.
	static constexpr const char *META_TRAIL_DRAG = "particle_effect_trail_drag"; // 1/s, slows the flight.
	static constexpr const char *META_TRAIL_ORBIT = "particle_effect_trail_orbit"; // Degrees/s around the parent's Y axis.
	static constexpr const char *META_TRAIL_COUNT = "particle_effect_trail_count"; // Copies flying at once (1..32); orbiting copies spread evenly around the circle.
	static constexpr const char *META_TRAIL_SEED = "particle_effect_trail_seed"; // int; 0 = a new random flight each play. Trails with the same seed fly the same way.
	static constexpr const char *META_TRAIL_TO_TARGET = "particle_effect_trail_to_target"; // bool: flies at set_target_position() and stops there (tracers).
	static constexpr const char *META_TRAIL_PREVIEW_SEED = "_fps_trail_seed"; // Seed the Particle preview gives trails without their own.

	enum EventKind {
		EVENT_NONE,
		EVENT_LIGHT,
		EVENT_SOUND,
		EVENT_CAMERA_SHAKE,
		EVENT_DECAL,
		EVENT_DAMAGE,
		EVENT_SPAWN, // EffectSpawner3D: plays another effect or instantiates a scene.
		EVENT_BEAM, // EffectBeam3D: fades in and out over its duration, like a light.
		EVENT_SPLATTER, // SplatterDecals3D: decals where drops land.
		EVENT_SCREEN_FLASH, // ScreenFlash3D.
		EVENT_TRAIL, // Trail3D: emits over its window and may fly (META_TRAIL_*).
	};

private:
	struct EmitterState {
		ObjectID id;
		double delay = 0.0;
		double duration = 0.0;
		double lifetime = 1.0;
		bool one_shot = false;
		double visual_end = -1.0; // Cached at play(); -1 when the emitter runs forever.
		bool started = false;
		bool ended = false;
	};

	struct EventState {
		ObjectID id;
		EventKind kind = EVENT_NONE;
		double delay = 0.0;
		double duration = 0.0; // <= 0: continuous.
		bool started = false;
		// Metadata cached at play() so _update_events() does no lookups per frame.
		Ref<Curve> curve;
		real_t flicker = 0.0;
		double fade = 0.5;
		real_t pitch_random = 0.0;
		real_t last_value = -1.0; // Last light energy / decal alpha written (skip unchanged).
		bool cancelled = false; // stop() came before its start: a light / decal that never shows.
		double fade_from = -1.0; // stop() fades a continuous light / decal out from this time...
		double fade_length = 0.0; // ...over this many seconds.
		// Trails.
		double tail = 0.0; // Seconds the trail stays visible after it stops emitting.
		bool trail_moves = false;
		bool trail_to_target = false;
		Vector3 trail_velocity; // This play's start velocity (spread and speed applied).
		Vector3 trail_gravity;
		real_t trail_drag = 0.0;
		real_t trail_orbit = 0.0; // Radians/s.
		real_t trail_phase = 0.0; // Radians: copies of an orbiting trail spread around the circle.
		ObjectID trail_source; // Copies (META_TRAIL_COUNT) follow the authored trail's node.
		double trail_end = -1.0; // When the trail stopped emitting (window end, arrival, stop()).
	};
	struct EventBase {
		real_t energy = 1.0;
		real_t alpha = 1.0;
		real_t pitch = 1.0;
		Transform3D transform; // Trails: where the head starts.
		Transform3D placed; // Where the effect last put the trail (anything else moved it).
		real_t transparency = 0.0;
		bool emitting = true;
	};

	bool autoplay = true;
	bool looping = false;
	bool auto_free = false;
	double speed_scale = 1.0;
	bool collide_with_level = true;
	uint32_t level_collision_mask = 1;
	ObjectID level_collision_id;
	AABB level_collision_region;
	bool level_collision_retry = false;
	bool level_collision_pending = false;
	AABB level_collision_pending_region;
	bool editor_preview = false;
	HashMap<ObjectID, int> editor_saved_fps;
	ObjectID pool_scene_id; // Set by spawn(): finished instances return to this scene's pool.
	int priority = 0;
	int max_instances = 0; // Playing copies of the same scene at once; 0 = no limit.
	real_t cull_distance = 0.0;
	bool local_space = false;
	bool local_space_from_attach = false;
	Color tint = Color(1, 1, 1, 1);
	real_t effect_scale = 1.0;
	Color spawn_tint = Color(1, 1, 1, 1); // Set by spawn() for this play only.
	real_t spawn_scale = 1.0;
	bool budget_active = false; // In the list of effects counted by the budget.
	bool culled = false; // Skipped by distance or budget; finishes next frame.
	bool resumable = false; // Looping or continuous: a skipped / recycled one waits and starts again.
	bool resuming = false; // play() from the wait: takes a free slot only, recycles nobody.
	bool suppress_instant_events = false; // seek(): sounds, shakes, damage and spawns before the seek time stay silent.
	bool paused = false;
	real_t lod_distance = 0.0;
	Dictionary parameters; // Authored defaults, name -> number.
	Dictionary play_parameters; // Values set for this play (set_parameter()).
	Vector3 emission_direction; // World direction the emitters' +Y is turned to; zero = authored.
	Vector3 inherited_velocity;
	Vector3 target_position;
	bool has_target = false;
	uint64_t trail_play_seed = 0;
	HashMap<ObjectID, LocalVector<ObjectID>> trail_copies; // Authored trail -> its internal copies.
	real_t lod_amount = 0.35;
	double lod_elapsed = 0.0;
	uint64_t play_serial = 0; // Play order, oldest effects are recycled first.

	bool playing = false;
	bool stopping = false;
	bool play_pending = false;
	double elapsed = 0.0;
	double stop_time = 0.0;
	double stop_end = 0.0; // When a stopped effect is done (live particles and running events).
	LocalVector<EmitterState> emitters;
	LocalVector<EventState> events;
	HashMap<ObjectID, EventBase> event_bases;

	void _collect_emitters(Node *p_node);
	void _drop_sub_emitter_targets();
	void _update_events();
	void _collect_trail(Node *p_trail, const EventState &p_event);
	void _setup_trail_flight(EventState &r_event, Node *p_trail, uint64_t p_seed);
	Vector3 _get_trail_offset(const EventState &p_event, double p_time, bool &r_arrived) const;
	void _place_trail(const EventState &p_event, double p_local);
	void _advance_trails(double p_delta);
	void _rebuild_trails(double p_time);
	void _free_trail_copies();
	static void _set_emitter_emitting(Node *p_emitter, bool p_emitting, bool p_restart);
	double _get_max_lifetime() const;
	void _update(double p_delta);
	void _finish();
	void _silence();
	void _stop_looping_sounds();
	void _skip_play();
	bool _should_skip_play();
	void _budget_remove();
	void _enforce_max_instances();
	void _force_finish();
	void _suspend();
	void _apply_speed_scale();
	void _apply_amount_scale();
	void _apply_emission_direction();
	void _apply_inherited_velocity();
	static bool _has_pending_damage(const LocalVector<EventState> &p_events);
	void _play_pending();
	void _apply_overrides();
	void _restore_editor_preview();
	void _ensure_editor_level_collision(Node *p_root, uint32_t p_mask);
	static bool _prepare_level_collision_faces(Node *p_root, const Vector<Face3> &p_faces);
	bool _release_to_pool();
	static ParticleEffect3D *_take_from_pool(const Ref<PackedScene> &p_scene);
	static ParticleEffect3D *_instantiate_pooled(const Ref<PackedScene> &p_scene, Node *p_parent);
	bool _get_level_collision_region(AABB &r_region) const;
	void _update_level_collision();
	void _set_level_collision(const AABB &p_region, const Ref<Texture3D> &p_texture);

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	void set_autoplay(bool p_autoplay);
	bool is_autoplay() const;
	void set_looping(bool p_looping);
	bool is_looping() const;
	void set_auto_free(bool p_auto_free);
	bool is_auto_free() const;
	void set_speed_scale(double p_speed_scale);
	double get_speed_scale() const;
	void set_collide_with_level(bool p_enable);
	bool is_colliding_with_level() const;
	void set_level_collision_mask(uint32_t p_mask);
	uint32_t get_level_collision_mask() const;
	// Budget: higher priority effects recycle lower ones when the project
	// setting rendering/particle_effects/max_active_effects is reached.
	void set_priority(int p_priority);
	int get_priority() const;
	// At most this many copies of the same effect scene play at once (bullet
	// holes, casings' impacts...); a new one ends the oldest. 0 = no limit.
	void set_max_instances(int p_max);
	int get_max_instances() const;
	// Not played (finishes at once) when the camera is farther away; 0 = always.
	void set_cull_distance(real_t p_distance);
	real_t get_cull_distance() const;
	// Emitters simulate in the effect's space (local_coords), so an effect
	// attached to a moving node (a weapon muzzle) moves its particles with it.
	void set_local_space(bool p_enable);
	bool is_local_space() const;
	// Freezes the effect in place (timeline, particles, sounds). Game only.
	void set_paused(bool p_paused);
	bool is_paused() const;
	// Farther from the camera than this, GPU emitters release fewer particles,
	// down to lod_amount of them at twice the distance. 0 = off.
	void set_lod_distance(real_t p_distance);
	real_t get_lod_distance() const;
	void set_lod_amount(real_t p_amount);
	real_t get_lod_amount() const;
	// Named numbers the game can set per play; tracks link their properties
	// to them (META_PARAMETER_LINKS), which multiplies the authored value.
	void set_parameters(const Dictionary &p_parameters);
	Dictionary get_parameters() const;
	void set_parameter(const StringName &p_name, double p_value);
	double get_parameter(const StringName &p_name) const;
	// Aims every beam of the effect at a point in world space; trails with
	// Fly to Target head there and stop on arrival (bullet tracers).
	void set_target_position(const Vector3 &p_position);
	// Seconds a trail track (Trail3D) stays visible after it stops emitting.
	static double get_trail_tail(const Node *p_trail);
	// Where a trail track's head is p_time seconds into its flight, in its
	// parent's space, flying along its authored velocity (no spread, no
	// target). For editor previews of the flight path.
	static Vector3 get_trail_flight_position(const Node *p_trail, double p_time);
	static Vector3 compute_trail_offset(const Vector3 &p_start, const Vector3 &p_velocity, const Vector3 &p_gravity, real_t p_drag, real_t p_orbit, real_t p_time, real_t p_phase = 0.0);
	// Turns the emitters so their +Y points along this world direction (the
	// way debris flies off a surface hit at an angle); lights and decals stay.
	// Zero gives the authored directions back. For this play only.
	void set_emission_direction(const Vector3 &p_direction);
	Vector3 get_emission_direction() const;
	// Velocity of what the effect comes from; emitters with Inherit Velocity
	// add their share of it to their particles. For this play only.
	void set_inherited_velocity(const Vector3 &p_velocity);
	Vector3 get_inherited_velocity() const;
	// Wind of the level, in m/s^2 on emitters that take it (META_WIND).
	static void set_wind(const Vector3 &p_wind);
	static Vector3 get_wind();
	// Authored speed of an emitter (not what the effect or the preview set on top).
	static double get_emitter_speed(const Node *p_emitter);
	static int get_active_effect_count();
	// Per-play look: tint multiplies emitter, light and decal colors, scale
	// multiplies sizes, speeds, emission shapes and event radii. Applied at
	// play() in a running game on local copies of the materials, so shared
	// resources are untouched and white / 1.0 restores the authored effect.
	void set_tint(const Color &p_tint);
	Color get_tint() const;
	void set_effect_scale(real_t p_scale);
	real_t get_effect_scale() const;
	// Bakes the static physics shapes around the effect into a transient
	// GPUParticlesCollisionSDF3D, so emitters with collision bounce off walls
	// without hand-placed particle colliders. Called by play() at runtime.
	void update_level_collision();
	// Main thread completion of a background level collision bake.
	static void _level_collision_bake_done(int64_t p_bake);
	// Frees shared level collision bakes (call when the level geometry changed).
	static void clear_level_collision_cache();
	// Bakes the static collision of the whole level under p_root into shared
	// SDF tiles on worker threads (nodes under p_root, not saved). Effects use
	// them once ready instead of baking their own. Returns false when no
	// static collision was found. Done automatically by the first colliding
	// effect in a running game; call it at level load to have it ready sooner.
	static bool prepare_level_collision(Node *p_root, uint32_t p_mask = 0xFFFFFFFF);
	static bool is_level_collision_ready(const Node *p_in_world);
	static void _level_tile_baked(int64_t p_bake);
	static void _attach_level_manager(ObjectID p_root, ObjectID p_manager);

	void play();
	// Plays the effect inside the editor (Level viewport) with level collision,
	// restoring every animated value afterwards so the scene is not modified.
	void editor_preview_play();
	void editor_preview_stop();
	bool is_editor_previewing() const;
	void stop();
	void restart();
	// Restarts and fast-forwards the effect to p_time (used by editor scrubbing).
	void seek(double p_time);
	bool is_playing() const;
	double get_elapsed_time() const;
	// Seconds until every particle has died, or -1 if an emitter runs forever.
	double get_total_duration() const;

	PackedStringArray get_configuration_warnings() const override;

	static bool is_emitter(const Node *p_node);
	// True for visible GPU emitters whose process material collides
	// (collision_mode, or a shader that reads COLLIDED).
	static bool emitter_uses_collision(const Node *p_node);
	// Raises fixed_fps so one simulation step moves less than the collider
	// shell plus the particle size (stops fast particles tunnelling through walls).
	static void apply_collision_substeps(GPUParticles3D *p_gpu, real_t p_shell);
	// A collision_base_size (collision radius) that matches the drawn particle.
	static real_t get_suggested_collision_size(const GPUParticles3D *p_gpu);
	static EventKind get_event_kind(const Node *p_node);
	// Nodes shown as tracks on the effect timeline (emitters and timed events).
	static bool is_track(const Node *p_node);
	static void get_track_window(const Node *p_node, double &r_start, double &r_active_end, double &r_visual_end);
	static void set_emitter_delay(Node *p_emitter, double p_delay);
	static double get_emitter_delay(const Node *p_emitter);
	static void set_emitter_duration(Node *p_emitter, double p_duration);
	static double get_emitter_duration(const Node *p_emitter);
	// Start time and end of emission for one emitter; end is -1 when infinite.
	static void get_emitter_window(const Node *p_emitter, double &r_start, double &r_emission_end, double &r_visual_end);

	// Instantiates p_scene under p_parent at p_transform, plays it and frees
	// it when finished. Returns the new effect (nullptr if the scene root is
	// not a ParticleEffect3D).
	// Finished spawned effects are hidden and reused by later spawn() calls of
	// the same scene (up to 64 waiting per scene), so rapid fire does not
	// instantiate a scene per shot.
	// p_tint and p_scale multiply the effect's own tint / effect_scale for
	// this play (a pooled instance played again without them looks authored).
	static ParticleEffect3D *spawn(const Ref<PackedScene> &p_scene, Node *p_parent, const Transform3D &p_transform, const Color &p_tint = Color(1, 1, 1, 1), real_t p_scale = 1.0);
	// Like spawn(), but p_transform is local to p_parent (e.g. a muzzle
	// Marker3D) and the emitters simulate in local space, so the effect follows
	// the parent while it plays.
	static ParticleEffect3D *spawn_attached(const Ref<PackedScene> &p_scene, Node3D *p_parent, const Transform3D &p_local_transform = Transform3D(), const Color &p_tint = Color(1, 1, 1, 1), real_t p_scale = 1.0);
	// Creates p_count hidden instances in advance (e.g. at level load).
	static int prewarm(const Ref<PackedScene> &p_scene, Node *p_parent, int p_count);
	static int get_pooled_count(const Ref<PackedScene> &p_scene);
	static void clear_pool();

	ParticleEffect3D();
};
