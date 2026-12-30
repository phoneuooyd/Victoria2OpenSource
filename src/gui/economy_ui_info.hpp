#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>

#include "dcon_generated.hpp"
#include "economy.hpp"
#include "gui_element_base.hpp"
#include "immediate_mode.hpp"
#include "opengl_wrapper.hpp"
#include "system_state.hpp"
#include "text.hpp"

namespace econ_info {

// Shared information density mode used across both Stage 1 (RGO Report / Local Economy)
// and Stage 2 (Country Trade / World Market).
enum class info_mode : uint8_t {
	beginner = 0,
	advanced = 1
};

inline info_mode& current_mode_ref() noexcept {
	static info_mode mode = info_mode::beginner;
	return mode;
}

inline info_mode get_mode() noexcept {
	return current_mode_ref();
}

inline bool is_advanced_mode() noexcept {
	return current_mode_ref() == info_mode::advanced;
}

inline void set_mode(info_mode m) noexcept {
	current_mode_ref() = m;
}

inline void toggle_mode() noexcept {
	current_mode_ref() = is_advanced_mode() ? info_mode::beginner : info_mode::advanced;
}

// =============================================================================
// Shared Historical Victoria 2 Semantic Color Palette
// Muted, parchment-compatible tones. Never rely on color alone — always pair
// with text, values, icons, or bar indicators.
// =============================================================================
namespace palette {
	// Parchment & frame surfaces
	inline constexpr ogl::color3f parchment_bg{ 0.91f, 0.88f, 0.81f };
	inline constexpr ogl::color3f parchment_alt{ 0.86f, 0.82f, 0.74f };
	inline constexpr ogl::color3f parchment_card{ 0.94f, 0.91f, 0.85f };
	inline constexpr ogl::color3f parchment_hover{ 0.84f, 0.78f, 0.67f };
	inline constexpr ogl::color3f parchment_selected{ 0.88f, 0.80f, 0.59f };
	inline constexpr ogl::color3f parchment_col_hover{ 0.87f, 0.84f, 0.76f };

	// Borders & dividers
	inline constexpr ogl::color3f frame_dark{ 0.25f, 0.18f, 0.12f };
	inline constexpr ogl::color3f frame_bronze{ 0.52f, 0.40f, 0.22f };
	inline constexpr ogl::color3f divider_subtle{ 0.68f, 0.62f, 0.50f };
	inline constexpr ogl::color3f header_band{ 0.80f, 0.74f, 0.63f };
	inline constexpr ogl::color3f header_band_alt{ 0.76f, 0.70f, 0.59f };
	inline constexpr ogl::color3f bar_track{ 0.74f, 0.70f, 0.62f };

	// Semantic economic indicators (muted for parchment readability)
	inline constexpr ogl::color3f positive_bar{ 0.24f, 0.50f, 0.26f };
	inline constexpr ogl::color3f negative_bar{ 0.62f, 0.22f, 0.20f };
	inline constexpr ogl::color3f gold_bar{ 0.68f, 0.53f, 0.20f };
	inline constexpr ogl::color3f overcap_bar{ 0.72f, 0.42f, 0.14f };
	inline constexpr ogl::color3f neutral_bar{ 0.48f, 0.45f, 0.40f };

	// Text colors for cells on parchment backgrounds
	inline constexpr ogl::color3f text_default{ 0.08f, 0.06f, 0.04f };
	inline constexpr ogl::color3f text_positive{ 0.10f, 0.36f, 0.12f };
	inline constexpr ogl::color3f text_negative{ 0.52f, 0.12f, 0.10f };
	inline constexpr ogl::color3f text_gold{ 0.46f, 0.33f, 0.06f };
	inline constexpr ogl::color3f text_overcap{ 0.56f, 0.28f, 0.04f };
	inline constexpr ogl::color3f text_inactive{ 0.44f, 0.41f, 0.37f };
}

// Color helpers for dark tooltip backgrounds (Victoria 2 tooltips are dark)
inline text::text_color tooltip_status_positive() noexcept { return text::text_color::green; }
inline text::text_color tooltip_status_negative() noexcept { return text::text_color::red; }
inline text::text_color tooltip_status_warning() noexcept { return text::text_color::orange; }
inline text::text_color tooltip_status_gold() noexcept { return text::text_color::gold; }
inline text::text_color tooltip_status_inactive() noexcept { return text::text_color::light_grey; }

// =============================================================================
// Shared Rendering Primitives (reusing ogl::render_tinted_rect)
// =============================================================================
inline void draw_rect(sys::state const& state, float x, float y, float w, float h, ogl::color3f c, ui::rotation rot = ui::rotation::upright, bool rtl = false) noexcept {
	if(w <= 0.f || h <= 0.f)
		return;
	ogl::render_tinted_rect(state, x, y, w, h, c.r, c.g, c.b, rot, false, rtl);
}

inline void draw_bordered_panel(sys::state const& state, float x, float y, float w, float h, ogl::color3f bg, ogl::color3f outer_border, ogl::color3f inner_border, ui::rotation rot = ui::rotation::upright, bool rtl = false) noexcept {
	draw_rect(state, x, y, w, h, outer_border, rot, rtl);
	draw_rect(state, x + 2.f, y + 2.f, w - 4.f, h - 4.f, inner_border, rot, rtl);
	draw_rect(state, x + 3.f, y + 3.f, w - 6.f, h - 6.f, bg, rot, rtl);
}

inline void draw_horizontal_bar(
	sys::state const& state,
	float x, float y, float w, float h,
	float ratio,
	ogl::color3f fill_color,
	bool show_overcap_marker = false,
	ui::rotation rot = ui::rotation::upright,
	bool rtl = false
) noexcept {
	if(w <= 0.f || h <= 0.f)
		return;
	draw_rect(state, x, y, w, h, palette::bar_track, rot, rtl);
	float clamped = std::clamp(ratio, 0.f, 1.f);
	if(clamped > 0.f) {
		draw_rect(state, x, y, w * clamped, h, fill_color, rot, rtl);
	}
	if(show_overcap_marker && ratio > 1.001f) {
		// Small crisp end notch indicating value exceeds 100% nominal capacity
		draw_rect(state, x + w - 2.f, y - 1.f, 2.f, h + 2.f, palette::frame_dark, rot, rtl);
	}
}

inline void draw_sort_arrow(sys::state const& state, float cx, float cy, bool ascending, ogl::color3f color, ui::rotation rot = ui::rotation::upright, bool rtl = false) noexcept {
	// Crisp pixel-aligned 3-step triangle (independent of font glyph coverage)
	if(ascending) {
		draw_rect(state, cx - 1.f, cy - 2.f, 2.f, 1.f, color, rot, rtl);
		draw_rect(state, cx - 2.f, cy - 1.f, 4.f, 1.f, color, rot, rtl);
		draw_rect(state, cx - 3.f, cy, 6.f, 1.f, color, rot, rtl);
	} else {
		draw_rect(state, cx - 3.f, cy - 2.f, 6.f, 1.f, color, rot, rtl);
		draw_rect(state, cx - 2.f, cy - 1.f, 4.f, 1.f, color, rot, rtl);
		draw_rect(state, cx - 1.f, cy, 2.f, 1.f, color, rot, rtl);
	}
}

// =============================================================================
// Shared Tooltip Building Helpers (3-Level Contextual Explanations)
// Level 1: Short hover summary (title + concise definition)
// Level 2: Extended explanation (how to interpret, drivers, limitations)
// Level 3: Detailed formula / live variable breakdown (shown in Advanced mode
//          or inside expanded details panel)
// =============================================================================
inline void add_tooltip_title(sys::state& state, text::columnar_layout& contents, std::string_view title_key, std::string_view badge_key = "") noexcept {
	auto box = text::open_layout_box(contents, 0);
	text::add_to_layout_box(state, contents, box, text::produce_simple_string(state, title_key), text::text_color::gold);
	if(!badge_key.empty()) {
		text::add_to_layout_box(state, contents, box, std::string("  ["), text::text_color::light_grey);
		text::add_to_layout_box(state, contents, box, text::produce_simple_string(state, badge_key), text::text_color::light_grey);
		text::add_to_layout_box(state, contents, box, std::string("]"), text::text_color::light_grey);
	}
	text::close_layout_box(contents, box);
}

inline void add_tooltip_text(sys::state& state, text::columnar_layout& contents, std::string_view key, text::text_color color = text::text_color::white, int32_t indent = 0) noexcept {
	auto box = text::open_layout_box(contents, indent);
	text::add_to_layout_box(state, contents, box, text::produce_simple_string(state, key), color);
	text::close_layout_box(contents, box);
}

inline void add_tooltip_raw(sys::state& state, text::columnar_layout& contents, std::string_view str, text::text_color color = text::text_color::white, int32_t indent = 0) noexcept {
	auto box = text::open_layout_box(contents, indent);
	text::add_to_layout_box(state, contents, box, str, color);
	text::close_layout_box(contents, box);
}

inline void add_tooltip_kv(sys::state& state, text::columnar_layout& contents, std::string_view label_key, std::string_view value, text::text_color val_color = text::text_color::gold, int32_t indent = 8) noexcept {
	auto box = text::open_layout_box(contents, indent);
	text::add_to_layout_box(state, contents, box, text::produce_simple_string(state, label_key), text::text_color::white);
	text::add_to_layout_box(state, contents, box, std::string(": "), text::text_color::light_grey);
	text::add_to_layout_box(state, contents, box, value, val_color);
	text::close_layout_box(contents, box);
}

inline void add_tooltip_divider(sys::state& state, text::columnar_layout& contents) noexcept {
	auto box = text::open_layout_box(contents, 0);
	text::add_divider_to_layout_box(state, contents, box);
	text::close_layout_box(contents, box);
}

inline void add_tooltip_section_3level(
	sys::state& state,
	text::columnar_layout& contents,
	std::string_view title_key,
	std::string_view l1_key,
	std::string_view l2_key,
	std::string_view l3_key,
	std::string_view badge_key = ""
) noexcept {
	add_tooltip_title(state, contents, title_key, badge_key);
	if(!l1_key.empty()) {
		add_tooltip_text(state, contents, l1_key, text::text_color::white);
	}
	if(!l2_key.empty()) {
		text::add_line_break_to_layout(state, contents);
		add_tooltip_text(state, contents, l2_key, text::text_color::light_grey);
	}
	if(is_advanced_mode() && !l3_key.empty()) {
		add_tooltip_divider(state, contents);
		add_tooltip_title(state, contents, "econ_ui_formula_heading");
		add_tooltip_text(state, contents, l3_key, text::text_color::yellow, 8);
	}
}

inline std::string get_commodity_name_with_icon(sys::state& state, dcon::commodity_id c) {
	if(!c)
		return "";
	std::string padding = c.index() < 10 ? "0" : "";
	return "@$" + padding + std::to_string(c.index()) + text::get_name_as_string(state, dcon::fatten(state.world, c));
}

// =============================================================================
// Shared Economic Calculations Snapshot (read-only UI view, never modifies sim)
// =============================================================================
struct rgo_efficiency_breakdown {
	float base_amount = 0.f;
	float main_rgo_bonus = 1.f;
	float saturation = 0.f;
	float saturation_bonus = 1.f;
	float throughput_mult = 1.f;
	float output_mult = 1.f;
	float global_boost = 1.f;
	float total = 0.f;
};

inline rgo_efficiency_breakdown compute_rgo_efficiency_breakdown(
	sys::state& state,
	dcon::nation_id n,
	dcon::province_id p,
	dcon::commodity_id c
) noexcept {
	rgo_efficiency_breakdown b{};
	if(!p || !n || !c)
		return b;

	bool is_mine = state.world.commodity_get_is_mine(c);
	b.base_amount = state.world.commodity_get_rgo_amount(c);
	b.main_rgo_bonus = (state.world.province_get_rgo(p) == c) ? state.defines.alice_base_rgo_efficiency_bonus : 1.f;

	float emp = state.world.province_get_rgo_employment_per_good(p, c);
	float max_emp = economy::rgo_max_employment(state, n, p, c);
	b.saturation = std::clamp(emp / (max_emp + 1.f), 0.f, 1.f);
	b.saturation_bonus = 1.f + (1.f - b.saturation);

	float throughput =
		1.0f
		+ state.world.province_get_modifier_values(p, sys::provincial_mod_offsets::local_rgo_throughput)
		+ state.world.nation_get_modifier_values(n, sys::national_mod_offsets::rgo_throughput)
		+ state.world.province_get_modifier_values(p, is_mine ? sys::provincial_mod_offsets::mine_rgo_eff : sys::provincial_mod_offsets::farm_rgo_eff)
		+ state.world.nation_get_modifier_values(n, is_mine ? sys::national_mod_offsets::mine_rgo_eff : sys::national_mod_offsets::farm_rgo_eff);
	b.throughput_mult = std::max(0.5f, throughput);

	float output =
		1.0f
		+ state.world.province_get_modifier_values(p, sys::provincial_mod_offsets::local_rgo_output)
		+ state.world.nation_get_modifier_values(n, sys::national_mod_offsets::rgo_output)
		+ state.world.nation_get_rgo_goods_output(n, c);
	b.output_mult = std::max(0.5f, output);
	b.global_boost = state.defines.alice_rgo_boost;
	b.total = b.base_amount * b.main_rgo_bonus * b.saturation_bonus * b.throughput_mult * b.global_boost * b.output_mult;
	return b;
}

inline float compute_rgo_desired_profit_per_size(sys::state& state, dcon::province_id p, dcon::market_id m, dcon::nation_id n) noexcept {
	if(!p || !m || !n)
		return 0.f;
	auto pops = economy::rgo_relevant_population(state, p, n);
	auto min_wage_factor = economy::pop_min_wage_factor(state, n);
	auto pop_farmer_min_wage = economy::farmer_min_wage(state, m, min_wage_factor);
	auto pop_laborer_min_wage = economy::laborer_min_wage(state, m, min_wage_factor);
	bool is_mine = state.world.commodity_get_is_mine(state.world.province_get_rgo(p));
	auto v = economy::rgo_desired_worker_norm_profit(
		state, p, m, n,
		is_mine ? pop_laborer_min_wage : pop_farmer_min_wage,
		pops.total
	);
	return v * state.defines.alice_rgo_per_size_employment;
}

inline float compute_rgo_expected_profit_per_size(sys::state& state, dcon::province_id p, dcon::market_id m, dcon::nation_id n, dcon::commodity_id c) noexcept {
	if(!p || !m || !n || !c)
		return 0.f;
	return economy::rgo_expected_worker_norm_profit(state, p, m, n, c) * state.defines.alice_rgo_per_size_employment;
}

// =============================================================================
// Formatting helpers
// =============================================================================
inline std::string format_signed_pct(float ratio) {
	std::string s;
	if(ratio > 0.0005f) s += "+";
	s += text::format_percentage(ratio, 1);
	return s;
}

inline std::string format_multiplier(float v) {
	return text::format_float(v, 2) + "x";
}

// =============================================================================
// RGO Local Market Column Header Tooltips (3-level)
// =============================================================================
enum class rgo_col_id : uint8_t {
	name = 0,
	price,
	output,
	gross_revenue,
	expected_per_size,
	desired_min,
	employment_actual,
	employment_max,
	utilization_pct
};

inline void populate_rgo_header_tooltip(sys::state& state, text::columnar_layout& contents, rgo_col_id col) noexcept {
	switch(col) {
	case rgo_col_id::name:
		add_tooltip_section_3level(state, contents,
			"econ_rgo_tt_name_title", "econ_rgo_tt_name_l1", "econ_rgo_tt_name_l2", "econ_rgo_tt_name_l3",
			"rgo_details_header");
		break;
	case rgo_col_id::price:
		add_tooltip_section_3level(state, contents,
			"econ_rgo_tt_price_title", "econ_rgo_tt_price_l1", "econ_rgo_tt_price_l2", "econ_rgo_tt_price_l3",
			"rgo_details_header");
		break;
	case rgo_col_id::output:
		add_tooltip_section_3level(state, contents,
			"econ_rgo_tt_output_title", "econ_rgo_tt_output_l1", "econ_rgo_tt_output_l2", "econ_rgo_tt_output_l3",
			"rgo_details_header");
		break;
	case rgo_col_id::gross_revenue:
		add_tooltip_section_3level(state, contents,
			"econ_rgo_tt_revenue_title", "econ_rgo_tt_revenue_l1", "econ_rgo_tt_revenue_l2", "econ_rgo_tt_revenue_l3",
			"econ_ui_badge_not_net_profit");
		break;
	case rgo_col_id::expected_per_size:
		add_tooltip_section_3level(state, contents,
			"econ_rgo_tt_expected_title", "econ_rgo_tt_expected_l1", "econ_rgo_tt_expected_l2", "econ_rgo_tt_expected_l3",
			"rgo_profits_header");
		break;
	case rgo_col_id::desired_min:
		add_tooltip_section_3level(state, contents,
			"econ_rgo_tt_desired_title", "econ_rgo_tt_desired_l1", "econ_rgo_tt_desired_l2", "econ_rgo_tt_desired_l3",
			"rgo_profits_header");
		break;
	case rgo_col_id::employment_actual:
		add_tooltip_section_3level(state, contents,
			"econ_rgo_tt_emp_title", "econ_rgo_tt_emp_l1", "econ_rgo_tt_emp_l2", "econ_rgo_tt_emp_l3",
			"rgo_employment_header");
		break;
	case rgo_col_id::employment_max:
		add_tooltip_section_3level(state, contents,
			"econ_rgo_tt_max_emp_title", "econ_rgo_tt_max_emp_l1", "econ_rgo_tt_max_emp_l2", "econ_rgo_tt_max_emp_l3",
			"rgo_employment_header");
		break;
	case rgo_col_id::utilization_pct:
		add_tooltip_section_3level(state, contents,
			"econ_rgo_tt_sat_title", "econ_rgo_tt_sat_l1", "econ_rgo_tt_sat_l2", "econ_rgo_tt_sat_l3",
			"econ_ui_badge_capacity_ratio");
		break;
	}
	text::add_line_break_to_layout(state, contents);
	add_tooltip_text(state, contents,
		is_advanced_mode() ? "econ_ui_mode_hint_advanced" : "econ_ui_mode_hint_beginner",
		text::text_color::light_grey);
}

// =============================================================================
// Context-Sensitive Cell Tooltips with Live Province Data (Levels 1-3)
// =============================================================================
inline void populate_rgo_cell_tooltip(
	sys::state& state,
	text::columnar_layout& contents,
	dcon::province_id p,
	dcon::market_id m,
	dcon::nation_id n,
	dcon::commodity_id c,
	rgo_col_id col
) noexcept {
	if(!p || !m || !n || !c)
		return;

	auto comm_name = get_commodity_name_with_icon(state, c);
	bool is_primary = (state.world.province_get_rgo(p) == c);
	float local_price = economy::price(state, m, c);
	float global_price = economy::price(state, c);
	float actual_output = state.world.province_get_rgo_actual_production_per_good(p, c);
	float gross_rev = state.world.province_get_rgo_profit_per_good(p, c);
	float expected_val = compute_rgo_expected_profit_per_size(state, p, m, n, c);
	float desired_val = compute_rgo_desired_profit_per_size(state, p, m, n);
	float emp = state.world.province_get_rgo_employment_per_good(p, c);
	float max_emp = economy::rgo_max_employment(state, n, p, c);
	float util = max_emp > 0.f ? emp / max_emp : 0.f;

	{
		auto box = text::open_layout_box(contents, 0);
		text::add_to_layout_box(state, contents, box, comm_name, text::text_color::gold);
		if(is_primary) {
			text::add_to_layout_box(state, contents, box, std::string("  ["), text::text_color::green);
			text::add_to_layout_box(state, contents, box, text::produce_simple_string(state, "econ_rgo_primary_badge"), text::text_color::green);
			text::add_to_layout_box(state, contents, box, std::string("]"), text::text_color::green);
		}
		text::close_layout_box(contents, box);
	}
	add_tooltip_divider(state, contents);

	switch(col) {
	case rgo_col_id::name:
		add_tooltip_text(state, contents, "econ_rgo_tt_name_l1");
		text::add_line_break_to_layout(state, contents);
		add_tooltip_kv(state, contents, "econ_rgo_tt_price_title", text::format_money(local_price));
		add_tooltip_kv(state, contents, "econ_rgo_tt_output_title", text::format_float(actual_output, 2));
		add_tooltip_kv(state, contents, "econ_rgo_tt_emp_title", text::format_wholenum(int32_t(emp)) + " / " + text::format_wholenum(int32_t(max_emp)));
		add_tooltip_text(state, contents, "econ_rgo_click_for_charts", text::text_color::yellow);
		break;

	case rgo_col_id::price: {
		add_tooltip_text(state, contents, "econ_rgo_tt_price_l1");
		text::add_line_break_to_layout(state, contents);
		add_tooltip_kv(state, contents, "econ_rgo_local_price", text::format_money(local_price));
		add_tooltip_kv(state, contents, "econ_rgo_global_median_price", text::format_money(global_price), text::text_color::white);
		if(global_price > 0.0001f) {
			float diff = (local_price - global_price) / global_price;
			add_tooltip_kv(state, contents, "econ_rgo_price_vs_world", format_signed_pct(diff),
				diff > 0.05f ? tooltip_status_warning() : (diff < -0.05f ? tooltip_status_positive() : text::text_color::white));
		}
		add_tooltip_text(state, contents, "econ_rgo_tt_price_l2", text::text_color::light_grey);
		break;
	}

	case rgo_col_id::output: {
		add_tooltip_text(state, contents, "econ_rgo_tt_output_l1");
		text::add_line_break_to_layout(state, contents);
		add_tooltip_kv(state, contents, "econ_rgo_actual_output_label", text::format_float(actual_output, 2));
		if(is_advanced_mode()) {
			auto eff = compute_rgo_efficiency_breakdown(state, n, p, c);
			add_tooltip_divider(state, contents);
			add_tooltip_title(state, contents, "econ_ui_formula_heading");
			add_tooltip_kv(state, contents, "econ_rgo_eff_base", text::format_float(eff.base_amount, 2), text::text_color::white);
			add_tooltip_kv(state, contents, "econ_rgo_eff_primary_bonus", format_multiplier(eff.main_rgo_bonus), text::text_color::white);
			add_tooltip_kv(state, contents, "econ_rgo_eff_sat_bonus", format_multiplier(eff.saturation_bonus), text::text_color::white);
			add_tooltip_kv(state, contents, "econ_rgo_eff_throughput", format_multiplier(eff.throughput_mult), text::text_color::white);
			add_tooltip_kv(state, contents, "econ_rgo_eff_output_mod", format_multiplier(eff.output_mult), text::text_color::white);
			add_tooltip_text(state, contents, "econ_rgo_tt_output_l3", text::text_color::yellow, 8);
		} else {
			add_tooltip_text(state, contents, "econ_rgo_tt_output_l2", text::text_color::light_grey);
		}
		break;
	}

	case rgo_col_id::gross_revenue:
		add_tooltip_text(state, contents, "econ_rgo_tt_revenue_l1");
		text::add_line_break_to_layout(state, contents);
		add_tooltip_kv(state, contents, "econ_rgo_tt_revenue_title", text::format_money(gross_rev),
			gross_rev > 0.001f ? tooltip_status_positive() : tooltip_status_inactive());
		add_tooltip_kv(state, contents, "econ_rgo_actual_output_label", text::format_float(actual_output, 2), text::text_color::white);
		add_tooltip_kv(state, contents, "econ_rgo_local_price", text::format_money(local_price), text::text_color::white);
		add_tooltip_text(state, contents, "econ_rgo_tt_revenue_l2", text::text_color::orange);
		if(is_advanced_mode()) {
			add_tooltip_divider(state, contents);
			add_tooltip_text(state, contents, "econ_rgo_tt_revenue_l3", text::text_color::yellow, 8);
		}
		break;

	case rgo_col_id::expected_per_size: {
		bool favorable = expected_val >= desired_val && max_emp > 0.f;
		add_tooltip_text(state, contents, "econ_rgo_tt_expected_l1");
		text::add_line_break_to_layout(state, contents);
		add_tooltip_kv(state, contents, "econ_rgo_tt_expected_title", text::format_money(expected_val),
			max_emp <= 0.f ? tooltip_status_inactive() : (favorable ? tooltip_status_positive() : tooltip_status_negative()));
		add_tooltip_kv(state, contents, "econ_rgo_tt_desired_title", text::format_money(desired_val), text::text_color::gold);
		add_tooltip_kv(state, contents, "econ_rgo_status_label",
			text::produce_simple_string(state, max_emp <= 0.f ? "econ_rgo_status_inactive" : (favorable ? "econ_rgo_status_hiring" : "econ_rgo_status_below")),
			max_emp <= 0.f ? tooltip_status_inactive() : (favorable ? tooltip_status_positive() : tooltip_status_negative()));
		if(is_advanced_mode()) {
			add_tooltip_divider(state, contents);
			add_tooltip_text(state, contents, "econ_rgo_tt_expected_l3", text::text_color::yellow, 8);
		} else {
			add_tooltip_text(state, contents, "econ_rgo_tt_expected_l2", text::text_color::light_grey);
		}
		break;
	}

	case rgo_col_id::desired_min:
		add_tooltip_text(state, contents, "econ_rgo_tt_desired_l1");
		text::add_line_break_to_layout(state, contents);
		add_tooltip_kv(state, contents, "econ_rgo_tt_desired_title", text::format_money(desired_val), text::text_color::gold);
		add_tooltip_text(state, contents, "econ_rgo_tt_desired_l2", text::text_color::light_grey);
		if(is_advanced_mode()) {
			add_tooltip_divider(state, contents);
			add_tooltip_text(state, contents, "econ_rgo_tt_desired_l3", text::text_color::yellow, 8);
		}
		break;

	case rgo_col_id::employment_actual:
		add_tooltip_text(state, contents, "econ_rgo_tt_emp_l1");
		text::add_line_break_to_layout(state, contents);
		add_tooltip_kv(state, contents, "econ_rgo_tt_emp_title", text::format_wholenum(int32_t(emp)));
		add_tooltip_kv(state, contents, "econ_rgo_tt_max_emp_title", text::format_wholenum(int32_t(max_emp)), text::text_color::white);
		add_tooltip_text(state, contents, "econ_rgo_tt_emp_l2", text::text_color::light_grey);
		if(is_advanced_mode()) {
			add_tooltip_divider(state, contents);
			add_tooltip_text(state, contents, "econ_rgo_tt_emp_l3", text::text_color::yellow, 8);
		}
		break;

	case rgo_col_id::employment_max: {
		float owner_share = state.world.province_get_landowners_share(p) + state.world.province_get_capitalists_share(p);
		add_tooltip_text(state, contents, "econ_rgo_tt_max_emp_l1");
		text::add_line_break_to_layout(state, contents);
		add_tooltip_kv(state, contents, "econ_rgo_tt_max_emp_title", text::format_wholenum(int32_t(max_emp)));
		add_tooltip_kv(state, contents, "econ_rgo_owner_share", text::format_percentage(owner_share, 1), text::text_color::white);
		add_tooltip_text(state, contents, "econ_rgo_tt_max_emp_l2", text::text_color::light_grey);
		if(is_advanced_mode()) {
			add_tooltip_divider(state, contents);
			add_tooltip_text(state, contents, "econ_rgo_tt_max_emp_l3", text::text_color::yellow, 8);
		}
		break;
	}

	case rgo_col_id::utilization_pct: {
		bool overcap = util > 1.001f;
		add_tooltip_text(state, contents, "econ_rgo_tt_sat_l1");
		text::add_line_break_to_layout(state, contents);
		add_tooltip_kv(state, contents, "econ_rgo_tt_sat_title", text::format_percentage(util, 2),
			max_emp <= 0.f ? tooltip_status_inactive() : (overcap ? tooltip_status_warning() : (util >= 0.8f ? tooltip_status_positive() : text::text_color::gold)));
		if(overcap) {
			add_tooltip_text(state, contents, "econ_rgo_overcap_warning", tooltip_status_warning());
		}
		add_tooltip_text(state, contents, "econ_rgo_tt_sat_l2", text::text_color::light_grey);
		if(is_advanced_mode()) {
			add_tooltip_divider(state, contents);
			add_tooltip_text(state, contents, "econ_rgo_tt_sat_l3", text::text_color::yellow, 8);
		}
		break;
	}
	}
}

// Also reusable for the secondary AUI rgo_report.cpp window
inline void populate_rgo_report_tooltip(
	sys::state& state,
	text::columnar_layout& contents,
	dcon::province_id pid,
	dcon::commodity_id cid,
	std::string_view field_key
) noexcept {
	if(field_key == "employment") {
		add_tooltip_section_3level(state, contents, "econ_rgo_rep_emp_title", "econ_rgo_rep_emp_l1", "econ_rgo_rep_emp_l2", "econ_rgo_rep_emp_l3");
		if(pid && cid) {
			add_tooltip_kv(state, contents, "econ_rgo_rep_emp_title", text::format_wholenum(int32_t(state.world.province_get_rgo_employment_per_good(pid, cid))));
		}
	} else if(field_key == "max_employment") {
		add_tooltip_section_3level(state, contents, "econ_rgo_rep_max_title", "econ_rgo_rep_max_l1", "econ_rgo_rep_max_l2", "econ_rgo_rep_max_l3");
	} else if(field_key == "profit") {
		add_tooltip_section_3level(state, contents, "econ_rgo_rep_income_title", "econ_rgo_rep_income_l1", "econ_rgo_rep_income_l2", "econ_rgo_rep_income_l3", "econ_ui_badge_not_net_profit");
	} else if(field_key == "wage") {
		add_tooltip_section_3level(state, contents, "econ_rgo_rep_wage_title", "econ_rgo_rep_wage_l1", "econ_rgo_rep_wage_l2", "econ_rgo_rep_wage_l3");
	} else if(field_key == "eff") {
		add_tooltip_section_3level(state, contents, "econ_rgo_rep_eff_title", "econ_rgo_rep_eff_l1", "econ_rgo_rep_eff_l2", "econ_rgo_rep_eff_l3");
	} else if(field_key == "eff_spend") {
		add_tooltip_section_3level(state, contents, "econ_rgo_rep_effspend_title", "econ_rgo_rep_effspend_l1", "econ_rgo_rep_effspend_l2", "econ_rgo_rep_effspend_l3");
	} else if(field_key == "output") {
		add_tooltip_section_3level(state, contents, "econ_rgo_tt_output_title", "econ_rgo_tt_output_l1", "econ_rgo_tt_output_l2", "econ_rgo_tt_output_l3");
	}
}

} // namespace econ_info
