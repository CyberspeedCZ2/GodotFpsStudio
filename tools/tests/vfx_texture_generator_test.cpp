// Standalone regression test. From the repository root:
// c++ -std=c++17 -O2 tools/tests/vfx_texture_generator_test.cpp engine/editor/fps_studio/vfx_texture_generator.cpp -o /tmp/vfx-test && /tmp/vfx-test
#include "../../engine/editor/fps_studio/vfx_texture_generator.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <set>
#include <vector>

using namespace VFXTextureGenerator;
using Pixels = std::vector<uint8_t>;

static Pixels render(const Settings &p_settings, int p_size, int p_batch) {
	Pixels bytes(p_size * p_size * 4);
	for (int y = 0; y < p_size; y += p_batch) {
		render_rows_rgba8(p_settings, p_size, bytes.data(), y, std::min(y + p_batch, p_size));
	}
	return bytes;
}

static void check_type(const TypeInfo &p_type) {
	constexpr int size = 41; // Includes a one-row final batch.
	Settings settings;
	settings.type = p_type.id;
	settings.time = 0.37f;
	settings.life = 0.37f;
	settings.tiling = p_type.supports_tiling;
	apply_type_defaults(settings);
	const Pixels color = render(settings, size, size);
	assert(color == render(settings, size, 8));
	for (const char *key : { "curl", "embers", "erosion" }) {
		const int index = find_param(&p_type, key);
		if (index >= 0) {
			Settings disabled = settings;
			disabled.params[index] = 0.0f;
			assert(color != render(disabled, size, size));
		}
	}
	if (p_type.id == TYPE_EXPLOSION || p_type.id == TYPE_EXPLOSION_RING) {
		Settings end = settings;
		end.life = 1.0f;
		end.params[find_param(&p_type, "lifecycle")] = 1.0f;
		const Pixels last = render(end, size, 8);
		for (size_t i = 3; i < last.size(); i += 4) {
			assert(last[i] == 0);
		}
	}
	Settings glow = settings;
	glow.output_emission = true;
	const Pixels emission = render(glow, size, size);
	if (settings.type == TYPE_FIRE || settings.type == TYPE_EXPLOSION || settings.type == TYPE_EXPLOSION_RING) {
		assert(color != emission);
		bool lit = false;
		for (size_t i = 0; i < emission.size(); i += 4) {
			lit |= emission[i] > 0;
		}
		assert(lit);
		if (settings.type != TYPE_FIRE) {
			glow.params[find_param(&p_type, "temperature")] = 0.0f;
			const Pixels cold = render(glow, size, size);
			for (size_t i = 0; i < cold.size(); i += 4) {
				assert(cold[i] == 0 && cold[i + 1] == 0 && cold[i + 2] == 0);
			}
		}
	}
	settings.output_normal = has_height_normal(settings.type);
	const Pixels normal = render(settings, size, size);
	Pixels batch_color(color.size()), batch_normal(color.size()), batch_emission(color.size());
	CompanionMaps maps = { batch_color.data(), batch_emission.data() };
	for (int y = 0; y < size; y += 8) {
		render_rows_rgba8(settings, size, batch_normal.data(), y, std::min(y + 8, size), maps);
	}
	assert(batch_color == color);
	assert(batch_emission == emission);
	assert(batch_normal == normal);
	for (size_t i = 3; i < color.size(); i += 4) {
		assert(color[i] == emission[i] && color[i] == normal[i]);
	}
	if (!settings.output_normal) {
		return;
	}
	assert(normal == render(settings, size, 8));
	std::vector<float> samples(size * size * 4);
	render_rows(settings, size, samples.data(), 0, size);
	int slopes = 0;
	for (int i = 0; i < size * size; ++i) {
		const int p = i * 4;
		assert(normal[p + 3] == color[p + 3]);
		for (int k = 0; k < 4; ++k) {
			const float value = samples[p + k];
			assert(std::isfinite(value) && value >= 0.0f && value <= 1.0f);
			assert(std::abs(value * 255.0f - normal[p + k]) <= 0.501f);
		}
		const float x = samples[p] * 2 - 1;
		const float y = samples[p + 1] * 2 - 1;
		const float z = samples[p + 2] * 2 - 1;
		assert(z >= 0 && std::abs(x * x + y * y + z * z - 1) < 0.0001f);
		if (color[p + 3] > 30 && std::abs(x) + std::abs(y) > 0.008f) {
			slopes++;
		}
		if (p_type.volumetric && (i % size == 0 || i % size == size - 1 || i < size || i >= size * (size - 1))) {
			assert(color[p + 3] == 0);
		}
	}
	assert(slopes > 0);
	settings.normal_strength = 0.5f;
	assert(normal != render(settings, size, size));
}

static void check_variants(int p_type, int p_columns, int p_rows) {
	Settings settings;
	settings.type = p_type;
	apply_type_defaults(settings);
	if (p_type == TYPE_WATER_SPLASH) {
		settings.params[0] = float(p_columns);
		settings.params[1] = float(p_rows);
	}
	std::set<Pixels> unique;
	const int count = p_rows * p_columns;
	for (int i = 0; i < count; ++i) {
		settings.frame_index = i;
		settings.life = float(i) / float(count - 1);
		unique.insert(render(settings, 64, 8));
	}
	assert(int(unique.size()) == count);
}

static void check_bubble_reflections() {
	constexpr int size = 128;
	Settings settings;
	settings.type = TYPE_UNDERWATER_BUBBLE;
	apply_type_defaults(settings);
	const TypeInfo *info = get_type_info(settings.type);
	settings.params[find_param(info, "wobble")] = 0.0f;
	settings.params[find_param(info, "light_angle")] = 90.0f;
	const Pixels thin = render(settings, size, 8);
	// A clear equator and centre, with separate upper and lower glints.
	for (int x = 0; x < size; ++x) {
		assert(thin[(size / 2 * size + x) * 4 + 3] < 20);
	}
	auto bright_pixels = [](const Pixels &p_image, int p_half) {
		int count = 0;
		for (int i = p_half * size * size / 2; i < (p_half + 1) * size * size / 2; ++i) {
			count += p_image[4 * i + 3] > 80;
		}
		return count;
	};
	settings.params[find_param(info, "rim_width")] = 0.18f;
	const Pixels wide = render(settings, size, 8);
	for (int half = 0; half < 2; ++half) {
		assert(bright_pixels(thin, half) > 0);
		assert(bright_pixels(wide, half) > bright_pixels(thin, half));
	}
	settings.params[find_param(info, "wobble")] = 1.0f;
	for (int i = 0; i < 16; ++i) {
		settings.frame_index = i;
		const Pixels cell = render(settings, size, 8);
		for (int j = 0; j < size; ++j) {
			for (int offset : { j, size * (size - 1) + j, size * j, size * j + size - 1 }) {
				assert(cell[4 * offset + 3] == 0);
			}
		}
	}
}

static void check_impact_surfaces() {
	constexpr int size = 128;
	const TypeInfo *info = get_type_info(TYPE_BULLET_HOLE);
	const int cracks = find_param(info, "cracks");
	const int depth = find_param(info, "depth");
	const int angle = find_param(info, "obliquity");
	assert(cracks >= 0 && depth >= 0 && angle >= 0);
	std::set<Pixels> looks;
	for (int surface = 0; surface < SURFACE_COUNT; surface++) {
		Settings settings;
		apply_impact_surface(settings, surface);
		assert(settings.params[find_param(info, "surface")] == surface);
		assert(settings.params[cracks] == 0.0f);
		const Pixels color = render(settings, size, size);
		assert(looks.insert(color).second);
		assert(color[(size / 2 * size + size / 2) * 4 + 3] == 255);
		Settings changed = settings;
		changed.seed++;
		assert(color != render(changed, size, 8));
		changed = settings;
		changed.params[cracks] = 9;
		assert(color != render(changed, size, 8));
		changed.params[angle] = 1.0f;
		changed.rotation_degrees = 43;
		const Pixels rotated = render(changed, size, 8);
		for (int i = 0; i < size * size; ++i) {
			if (i % size == 0 || i % size == size - 1 || i < size || i >= size * (size - 1)) {
				assert(rotated[4 * i + 3] == 0);
			}
		}
		settings.output_normal = true;
		const Pixels normal = render(settings, size, 8);
		settings.params[depth] = 0;
		const Pixels flat = render(settings, size, size);
		assert(normal != flat);
		for (int i = 0; i < size * size * 4; i += 4) {
			assert(normal[i + 3] == color[i + 3]);
			assert(flat[i] == 128 && flat[i + 1] == 128 && flat[i + 2] == 255);
		}
	}
}

static void check_fire_loop() {
	Settings settings;
	settings.type = TYPE_FIRE;
	apply_type_defaults(settings);
	settings.params[find_param(get_type_info(TYPE_FIRE), "bed")] = 1.0f;
	settings.loop_duration = 64.0f / 30.0f;
	settings.time = 0.0f;
	const Pixels first = render(settings, 64, 8);
	Pixels previous = first;
	int total = 0;
	for (int frame = 1; frame <= 64; frame++) {
		settings.time = settings.loop_duration * frame / 64;
		Pixels current = render(settings, 64, 8);
		int change = 0;
		for (size_t i = 3; i < first.size(); i += 4) {
			change += std::abs(int(current[i]) - int(previous[i]));
		}
		assert(change > 0);
		if (frame == 64) {
			assert(current == first);
			assert(change < 2 * total / 63); // No large jump across the seam.
		}
		total += change;
		previous.swap(current);
	}
}

int main() {
	check_fire_loop();
	check_bubble_reflections();
	check_impact_surfaces();
	for (int i = 0; i < get_type_count(); ++i) {
		const TypeInfo &type = *get_type_info_by_index(i);
		std::printf("Checking %s\n", type.name);
		check_type(type);
	}
	check_variants(TYPE_DEBRIS, 8, 8);
	check_variants(TYPE_WATER_SPLASH, 8, 8);
	check_variants(TYPE_WATER_SPLASH, 8, 4);
	check_variants(TYPE_UNDERWATER_BUBBLE, 4, 4);
	std::puts("VFX texture generator OK");
}
