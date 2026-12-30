#pragma once

#include "dcon_generated.hpp"
#include "demographics.hpp"
#include "gui_element_types.hpp"
#include "gui_common_elements.hpp"
#include "economy_ui_info.hpp"
#include "gui_graphics.hpp"
#include "gui_population_window.hpp"
#include "nations.hpp"
#include "province.hpp"
#include "system_state.hpp"
#include "text.hpp"
#include "gui_production_window.hpp"
#include "gui_build_unit_large_window.hpp"
#include "province_templates.hpp"
#include "nations_templates.hpp"

namespace ui {


class land_rally_point : public button_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		frame = (state.world.province_get_land_rally_point(retrieve<dcon::province_id>(state, parent))) ? 1 : 0;
		disabled = state.world.province_get_nation_from_province_ownership(p) != state.local_player_nation;
	}
	void button_action(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		command::set_rally_point(state, state.local_player_nation, p, false, !state.world.province_get_land_rally_point(p));
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "rally_point_enable_info");
	}
};

class naval_rally_point : public button_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		frame = state.world.province_get_naval_rally_point(p) ? 1 : 0;
		disabled = !(state.world.province_get_is_coast(p)) || state.world.province_get_nation_from_province_ownership(p) != state.local_player_nation;
	}
	void button_action(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		command::set_rally_point(state, state.local_player_nation, p, true, !state.world.province_get_naval_rally_point(p));
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "rally_point_enable_info");
	}
};

class merge_rally_point : public button_element_base {
public:
	void on_create(sys::state& state) noexcept override {
		button_element_base::on_create(state);
		disabled = true;
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "alice_merge_rally_point_why");
	}
};

class province_liferating : public progress_bar {
public:

	void on_update(sys::state& state) noexcept override {
		auto prov_id = retrieve<dcon::province_id>(state, parent);
		progress = state.world.province_get_life_rating(prov_id) / 100.f;
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		dcon::province_id prov_id = retrieve<dcon::province_id>(state, parent);

		text::add_line(state, contents, "provinceview_liferating", text::variable_type::value, int64_t(state.world.province_get_life_rating(prov_id)));
		text::add_line_break_to_layout(state, contents);
		text::add_line(state, contents, "col_liferate_techs");
		for(auto i : state.world.in_invention) {
			auto mod = i.get_modifier();
			for(uint32_t j = 0; j < sys::national_modifier_definition::modifier_definition_size; j++) {
				if(mod.get_national_values().offsets[j] == sys::national_mod_offsets::colonial_life_rating) {
					auto box = text::open_layout_box(contents);
					text::add_to_layout_box(state, contents, box, i.get_name(), state.world.nation_get_active_inventions(state.local_player_nation, i) ? text::text_color::green : text::text_color::red);

					dcon::technology_id containing_tech;
					auto lim_trigger_k = i.get_limit();
					trigger::recurse_over_triggers(state.trigger_data.data() + state.trigger_data_indices[lim_trigger_k.index() + 1],
						[&](uint16_t* tval) {
							if((tval[0] & trigger::code_mask) == trigger::technology)
								containing_tech = trigger::payload(tval[1]).tech_id;
						});

					if(containing_tech) {
						text::add_to_layout_box(state, contents, box, std::string_view{ " (" });
						text::add_to_layout_box(state, contents, box, state.world.technology_get_name(containing_tech), state.world.nation_get_active_technologies(state.local_player_nation, containing_tech) ? text::text_color::green : text::text_color::red);
						text::add_to_layout_box(state, contents, box, std::string_view{ ")" });
					}
					text::close_layout_box(contents, box);
					break;
				}
			}
		}
	}
};

class province_population : public province_population_text {
public:
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto box = text::open_layout_box(contents, 0);
		text::localised_format_box(state, contents, box, std::string_view("provinceview_totalpop"));
		text::close_layout_box(contents, box);
	}
};

class province_rgo : public image_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto fat_id = dcon::fatten(state.world, retrieve<dcon::province_id>(state, parent));
		frame = fat_id.get_rgo().get_icon();
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto prov = retrieve<dcon::province_id>(state, parent);
		auto rgo = state.world.province_get_rgo(prov);
		text::add_line(state, contents, state.world.commodity_get_name(rgo));
	}
};

class province_close_button : public generic_close_button {
public:
	void button_action(sys::state& state) noexcept override {
		state.map_state.set_selected_province(dcon::province_id{});
		generic_close_button::button_action(state);
	}
};

class province_pop_button : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		dcon::province_id province_id = retrieve<dcon::province_id>(state, parent);
		if(state.ui_state.population_subwindow != nullptr) {
			Cyto::Any fl_payload = pop_list_filter(province_id);
			state.ui_state.population_subwindow->impl_set(state, fl_payload);
			if(state.ui_state.topbar_subwindow != nullptr)
				state.ui_state.topbar_subwindow->set_visible(state, false);
			state.ui_state.topbar_subwindow = state.ui_state.population_subwindow;
			state.ui_state.population_subwindow->set_visible(state, true);
			state.ui_state.root->move_child_to_front(state.ui_state.population_subwindow);
			// ui_state.population_subwindow->impl_get(*this, fl_payload);
		}
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		dcon::province_id province_id = retrieve<dcon::province_id>(state, parent);
		text::substitution_map sub_map;
		text::add_to_substitution_map(sub_map, text::variable_type::loc, state.world.province_get_name(province_id));
		auto box = text::open_layout_box(contents, 0);
		text::localised_format_box(state, contents, box, std::string_view("pw_open_popscreen"), sub_map);
		text::close_layout_box(contents, box);
	}
};

class province_terrain_image : public opaque_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		dcon::province_id province_id = retrieve<dcon::province_id>(state, parent);
		auto fat_id = dcon::fatten(state.world, province_id);
		auto terrain_id = fat_id.get_terrain().id;
		auto terrain_image = state.province_definitions.terrain_to_gfx_map[terrain_id];
		if(base_data.get_element_type() == element_type::image) {
			base_data.data.image.gfx_object = terrain_image;
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t t, text::columnar_layout& contents) noexcept override {
		dcon::province_id province_id = retrieve<dcon::province_id>(state, parent);
		auto fat_id = dcon::fatten(state.world, province_id);
		//terrain
		if(auto name = fat_id.get_terrain().get_name(); name) {
			auto box = text::open_layout_box(contents, 0);
			text::add_to_layout_box(state, contents, box, text::produce_simple_string(state, name), text::text_color::yellow);
			text::close_layout_box(contents, box);
		}
		if(auto mod_id = fat_id.get_terrain().id; mod_id) {
			modifier_description(state, contents, mod_id);
		}
		//climate
		if(auto name = fat_id.get_climate().get_name(); name) {
			auto box = text::open_layout_box(contents, 0);
			text::add_to_layout_box(state, contents, box, text::produce_simple_string(state, name), text::text_color::yellow);
			text::close_layout_box(contents, box);
		}
		if(auto mod_id = fat_id.get_climate().id; mod_id) {
			modifier_description(state, contents, mod_id);
		}
		//continent
		if(auto name = fat_id.get_continent().get_name(); name) {
			auto box = text::open_layout_box(contents, 0);
			text::add_to_layout_box(state, contents, box, text::produce_simple_string(state, name), text::text_color::yellow);
			text::close_layout_box(contents, box);
		}
		if(auto mod_id = fat_id.get_continent().id; mod_id) {
			modifier_description(state, contents, mod_id);
		}
	}
};

class province_flashpoint_indicator : public image_element_base {
public:
	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		auto prov = retrieve<dcon::province_id>(state, parent);
		if(state.world.state_instance_get_flashpoint_tag(state.world.province_get_state_membership(prov))) {
			image_element_base::render(state, x, y);
		} else {
			// no flashpoint
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t t, text::columnar_layout& contents) noexcept override {
		dcon::province_id prov = retrieve<dcon::province_id>(state, parent);
		if(!state.world.state_instance_get_flashpoint_tag(state.world.province_get_state_membership(prov)))
			return;

		text::substitution_map sub_map{};
		text::add_to_substitution_map(sub_map, text::variable_type::value, text::fp_two_places{ state.world.state_instance_get_flashpoint_tension(state.world.province_get_state_membership(prov)) });
		auto box = text::open_layout_box(contents, 0);
		text::localised_format_box(state, contents, box, std::string_view("flashpoint_tension"), sub_map);
		text::close_layout_box(contents, box);
	}
};

class province_controller_flag : public flag_button {
public:
	dcon::national_identity_id get_current_nation(sys::state& state) noexcept override {
		if(parent) {
			dcon::province_id province_id = retrieve<dcon::province_id>(state, parent);
			auto fat_id = dcon::fatten(state.world, province_id);
			return state.world.nation_get_identity_from_identity_holder(fat_id.get_province_control_as_province().get_nation().id);
		}
		return dcon::national_identity_id{};
	}

	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		dcon::province_id province_id = retrieve<dcon::province_id>(state, parent);
		auto prov_fat = dcon::fatten(state.world, province_id);
		auto controller = prov_fat.get_province_control_as_province().get_nation();
		auto rebel_faction = prov_fat.get_province_rebel_control_as_province().get_rebel_faction();
		if(!controller && !rebel_faction)
			return;
		flag_button::render(state, x, y);
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		dcon::province_id province_id = retrieve<dcon::province_id>(state, parent);
		auto prov_fat = dcon::fatten(state.world, province_id);
		auto controller = prov_fat.get_province_control_as_province().get_nation();
		auto rebel_faction = prov_fat.get_province_rebel_control_as_province().get_rebel_faction();
		if(!controller && !rebel_faction)
			return;
		auto box = text::open_layout_box(contents, 0);
		text::localised_format_box(state, contents, box, std::string_view("pv_controller"));
		text::add_space_to_layout_box(state, contents, box);
		if(controller) {
			text::add_to_layout_box(state, contents, box, text::get_name(state, controller));
		} else {
			text::add_to_layout_box(state, contents, box, rebel::rebel_name(state, rebel_faction));
		}
		text::close_layout_box(contents, box);
	}
};

class province_national_focus_button : public right_click_button_element_base {
public:
	int32_t get_icon_frame(sys::state& state) noexcept {
		auto content = retrieve<dcon::state_instance_id>(state, parent);
		if(state.world.state_instance_get_nation_from_flashpoint_focus(content) == state.local_player_nation)
			return state.world.national_focus_get_icon(state.national_definitions.flashpoint_focus) - 1;
		return bool(state.world.state_instance_get_owner_focus(content).id)
			? state.world.state_instance_get_owner_focus(content).get_icon() - 1
			: 0;
	}

	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<dcon::state_instance_id>(state, parent);
		disabled = true;
		for(auto nfid : state.world.in_national_focus) {
			disabled = command::can_set_national_focus(state, state.local_player_nation, content, nfid) ? false : disabled;
		}
		if(state.world.state_instance_get_nation_from_flashpoint_focus(content) == state.local_player_nation)
			disabled = false;
		frame = get_icon_frame(state);
	}

	void button_action(sys::state& state) noexcept override;
	void button_right_action(sys::state& state) noexcept override {
		auto content = retrieve<dcon::state_instance_id>(state, parent);
		command::set_national_focus(state, state.local_player_nation, content, dcon::national_focus_id{});
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto box = text::open_layout_box(contents, 0);

		auto sid = retrieve<dcon::state_instance_id>(state, parent);
		auto fat_si = dcon::fatten(state.world, sid);
		text::add_to_layout_box(state, contents, box, sid);
		text::add_line_break_to_layout_box(state, contents, box);
		auto content = state.world.state_instance_get_owner_focus(sid);
		if(bool(content)) {
			auto fat_nf = dcon::fatten(state.world, content);
			text::add_to_layout_box(state, contents, box, state.world.national_focus_get_name(content), text::substitution_map{});
			text::add_line_break_to_layout_box(state, contents, box);
			auto color = text::text_color::white;
			if(fat_nf.get_promotion_type()) {
				//Is the NF not optimal? Recolor it
				if(fat_nf.get_promotion_type() == state.culture_definitions.clergy) {
					if((fat_si.get_demographics(demographics::to_key(state, fat_nf.get_promotion_type())) / fat_si.get_demographics(demographics::total)) > state.defines.max_clergy_for_literacy) {
						color = text::text_color::red;
					}
				} else if(fat_nf.get_promotion_type() == state.culture_definitions.bureaucrat) {
					if(province::state_admin_efficiency(state, fat_si.id) > state.defines.max_bureaucracy_percentage) {
						color = text::text_color::red;
					}
				}
				auto full_str = text::format_percentage(fat_si.get_demographics(demographics::to_key(state, fat_nf.get_promotion_type())) / fat_si.get_demographics(demographics::total));
				text::add_to_layout_box(state, contents, box, std::string_view(full_str), color);
			}
		}
		text::close_layout_box(contents, box);
		if(auto mid = state.world.national_focus_get_modifier(content);  mid) {
			modifier_description(state, contents, mid, 15);
		}
		text::add_line(state, contents, "alice_nf_controls");
	}
};


class province_modifier_icon : public image_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		sys::dated_modifier mod = retrieve< sys::dated_modifier>(state, parent);
		if(mod.mod_id) {
			frame = state.world.modifier_get_icon(mod.mod_id) - 1;
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		sys::dated_modifier mod = retrieve< sys::dated_modifier>(state, parent);
		if(mod.mod_id) {
			auto p = retrieve<dcon::province_id>(state, parent);
			auto n = state.world.province_get_nation_from_province_ownership(p);
			auto box = text::open_layout_box(contents, 0);
			text::add_to_layout_box(state, contents, box, state.world.modifier_get_name(mod.mod_id), text::text_color::yellow);
			text::add_line_break_to_layout_box(state, contents, box);
			if(auto desc = state.world.modifier_get_desc(mod.mod_id); state.key_is_localized(desc)) {
				text::substitution_map sub{};
				text::add_to_substitution_map(sub, text::variable_type::country, n);
				text::add_to_substitution_map(sub, text::variable_type::country_adj, text::get_adjective(state, n));
				text::add_to_substitution_map(sub, text::variable_type::capital, state.world.nation_get_capital(n));
				text::add_to_substitution_map(sub, text::variable_type::continentname, state.world.modifier_get_name(state.world.province_get_continent(state.world.nation_get_capital(n))));
				text::add_to_substitution_map(sub, text::variable_type::provincename, p);
				text::add_to_layout_box(state, contents, box, desc, sub);
			}
			text::close_layout_box(contents, box);
			modifier_description(state, contents, mod.mod_id, 15);
		}
		if(mod.expiration) {
			text::add_line(state, contents, "expires_on", text::variable_type::date, mod.expiration);
		}
	}
};

class province_modifier_win : public window_element_base {
public:
	sys::dated_modifier mod;

	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "modifier") {
			return make_element_by_type<province_modifier_icon>(state, id);
		} else {
			return nullptr;
		}
	}

	message_result get(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<sys::dated_modifier>()) {
			payload.emplace<sys::dated_modifier>(mod);
			return message_result::consumed;
		}
		return message_result::unseen;
	}

};

class province_modifiers : public overlapping_listbox_element_base<province_modifier_win, sys::dated_modifier> {
public:
	std::string_view get_row_element_name() override {
		return "prov_state_modifier";
	}
	void update_subwindow(sys::state& state, province_modifier_win& subwindow, sys::dated_modifier content) override {
		subwindow.mod = content;
	}
	void on_update(sys::state& state) noexcept override {
		row_contents.clear();

		auto prov = retrieve<dcon::province_id>(state, parent);
		if(prov) {
			for(auto mods : state.world.province_get_current_modifiers(prov)) {
				row_contents.push_back(mods);
			}
		}
		update(state);
	}
};

class province_move_capital_button : public button_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		disabled = !command::can_move_capital(state, state.local_player_nation, p);
	}

	void button_action(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		command::move_capital(state, state.local_player_nation, p);
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t t, text::columnar_layout& contents) noexcept override {
		auto source = state.local_player_nation;
		auto p = retrieve<dcon::province_id>(state, parent);
		text::add_line(state, contents, "alice_mvcap_1");
		text::add_line_with_condition(state, contents, "alice_mvcap_2", !(state.current_crisis != sys::crisis_type::none));
		text::add_line_with_condition(state, contents, "alice_mvcap_3", !(state.world.nation_get_is_at_war(source)));
		text::add_line_with_condition(state, contents, "alice_mvcap_4", !(state.world.nation_get_capital(source) == p));
		text::add_line_with_condition(state, contents, "alice_mvcap_5", !(state.world.province_get_is_colonial(p)));
		text::add_line_with_condition(state, contents, "alice_mvcap_6", !(state.world.province_get_continent(state.world.nation_get_capital(source)) != state.world.province_get_continent(p)));
		text::add_line_with_condition(state, contents, "alice_mvcap_7", !(nations::nation_accepts_culture(state, source, state.world.province_get_dominant_culture(p)) == false));
		text::add_line_with_condition(state, contents, "alice_mvcap_8", !(state.world.province_get_siege_progress(p) > 0.f));
		text::add_line_with_condition(state, contents, "alice_mvcap_9", !(state.world.province_get_siege_progress(state.world.nation_get_capital(source)) > 0.f));
		text::add_line_with_condition(state, contents, "alice_mvcap_10", !(state.world.province_get_nation_from_province_ownership(p) != source));
		text::add_line_with_condition(state, contents, "alice_mvcap_11", !(state.world.province_get_nation_from_province_control(p) != source));
		text::add_line_with_condition(state, contents, "alice_mvcap_12", !(state.world.province_get_is_owner_core(p) == false));
	}
};

struct deportation_campaign_toggle_signal { };
struct deportation_campaign_open_signal { };

enum class deportation_province_mode : uint8_t { none = 0, source = 1, destination = 2 };

inline sys::deportation_campaign const* deportation_find_campaign_for_state(sys::state& state, dcon::state_definition_id source_state) {
	if(!state.local_player_nation || !source_state)
		return nullptr;
	auto it = std::find_if(state.deportation_campaigns.begin(), state.deportation_campaigns.end(), [&](auto const& c) {
		return c.owner == state.local_player_nation && c.source_state == source_state;
	});
	return it == state.deportation_campaigns.end() ? nullptr : &*it;
}

inline void add_deportation_cost_tooltip(sys::state& state, text::columnar_layout& contents, demographics::deportation_estimate const& e, sys::deportation_campaign const* campaign);

inline bool deportation_is_province_source(sys::state& state, dcon::province_id p) {
	if(!p || !state.local_player_nation)
		return false;
	auto sd = state.world.province_get_state_from_abstract_state_membership(p);
	auto campaign = deportation_find_campaign_for_state(state, sd);
	return campaign && std::find(campaign->source_provinces.begin(), campaign->source_provinces.end(), p) != campaign->source_provinces.end();
}

inline bool deportation_is_province_destination(sys::state& state, dcon::province_id p) {
	if(!p || !state.local_player_nation)
		return false;
	if(std::find(state.deportation_draft_destinations_ui.begin(), state.deportation_draft_destinations_ui.end(), p) != state.deportation_draft_destinations_ui.end())
		return true;
	for(auto const& c : state.deportation_campaigns) {
		if(c.owner == state.local_player_nation && std::find(c.destination_provinces.begin(), c.destination_provinces.end(), p) != c.destination_provinces.end())
			return true;
	}
	return false;
}

inline deportation_province_mode deportation_get_province_mode(sys::state& state, dcon::province_id p) {
	if(deportation_is_province_destination(state, p))
		return deportation_province_mode::destination;
	if(deportation_is_province_source(state, p))
		return deportation_province_mode::source;
	return deportation_province_mode::none;
}

inline int32_t deportation_get_received_count(sys::state& state, dcon::province_id p) {
	if(!p || size_t(p.index()) >= state.deportation_received_by_province.size())
		return 0;
	return state.deportation_received_by_province[size_t(p.index())];
}

inline dcon::state_definition_id deportation_active_source_state(sys::state& state, dcon::province_id fallback_province) {
	if(fallback_province && deportation_is_province_source(state, fallback_province))
		return state.world.province_get_state_from_abstract_state_membership(fallback_province);
	if(state.deportation_source_state_ui) {
		auto it = std::find_if(state.deportation_campaigns.begin(), state.deportation_campaigns.end(), [&](auto const& c) {
			return c.owner == state.local_player_nation && c.source_state == state.deportation_source_state_ui;
		});
		if(it != state.deportation_campaigns.end())
			return it->source_state;
		return state.deportation_source_state_ui;
	}
	if(fallback_province)
		return state.world.province_get_state_from_abstract_state_membership(fallback_province);
	return dcon::state_definition_id{};
}

inline std::vector<dcon::pop_type_id> deportation_pop_types_for_state(sys::state& state, dcon::state_definition_id source_state, dcon::culture_id culture_filter) {
	std::vector<dcon::pop_type_id> result;
	result.push_back(dcon::pop_type_id{}); // index 0 = All
	if(!source_state || !state.local_player_nation)
		return result;
	auto campaign = deportation_find_campaign_for_state(state, source_state);
	auto collect = [&](dcon::province_id source) {
		for(auto location : state.world.province_get_pop_location(source)) {
			auto pop = location.get_pop();
			if(culture_filter && pop.get_culture() != culture_filter)
				continue;
			auto pt = pop.get_poptype().id;
			if(pt && std::find(result.begin(), result.end(), pt) == result.end())
				result.push_back(pt);
		}
	};
	if(campaign && !campaign->source_provinces.empty()) {
		for(auto source : campaign->source_provinces)
			collect(source);
	} else {
		for(auto member : state.world.state_definition_get_abstract_state_membership(source_state))
			collect(member.get_province().id);
	}
	if(result.size() > 1)
		std::sort(result.begin() + 1, result.end(), [](auto a, auto b) { return a.index() < b.index(); });
	return result;
}

inline std::vector<dcon::religion_id> deportation_religions_for_state(sys::state& state, dcon::state_definition_id source_state, dcon::culture_id culture_filter) {
	std::vector<dcon::religion_id> result;
	result.push_back(dcon::religion_id{}); // index 0 = All
	if(!source_state || !state.local_player_nation)
		return result;
	auto campaign = deportation_find_campaign_for_state(state, source_state);
	auto collect = [&](dcon::province_id source) {
		for(auto location : state.world.province_get_pop_location(source)) {
			auto pop = location.get_pop();
			if(culture_filter && pop.get_culture() != culture_filter)
				continue;
			auto rel = pop.get_religion().id;
			if(rel && std::find(result.begin(), result.end(), rel) == result.end())
				result.push_back(rel);
		}
	};
	if(campaign && !campaign->source_provinces.empty()) {
		for(auto source : campaign->source_provinces)
			collect(source);
	} else {
		for(auto member : state.world.state_definition_get_abstract_state_membership(source_state))
			collect(member.get_province().id);
	}
	if(result.size() > 1)
		std::sort(result.begin() + 1, result.end(), [](auto a, auto b) { return a.index() < b.index(); });
	return result;
}

inline std::vector<dcon::culture_id> deportation_cultures_for_state(sys::state& state, dcon::state_definition_id source_state, uint8_t category) {
	std::vector<dcon::culture_id> result;
	if(!source_state || !state.local_player_nation)
		return result;
	auto campaign = deportation_find_campaign_for_state(state, source_state);
	std::vector<dcon::culture_id> present;
	if(campaign && !campaign->source_provinces.empty()) {
		for(auto source : campaign->source_provinces) {
			for(auto location : state.world.province_get_pop_location(source)) {
				auto culture = location.get_pop().get_culture();
				if(culture && std::find(present.begin(), present.end(), culture) == present.end())
					present.push_back(culture);
			}
		}
	} else {
		for(auto source_membership : state.world.state_definition_get_abstract_state_membership(source_state)) {
			auto source = source_membership.get_province();
			for(auto location : state.world.province_get_pop_location(source)) {
				auto culture = location.get_pop().get_culture();
				if(culture && std::find(present.begin(), present.end(), culture) == present.end())
					present.push_back(culture);
			}
		}
	}
	std::sort(present.begin(), present.end(), [](auto a, auto b) { return a.index() < b.index(); });
	auto primary = state.world.nation_get_primary_culture(state.local_player_nation);
	for(auto culture : present) {
		bool is_primary = culture == primary;
		bool is_accepted = state.world.nation_get_accepted_cultures(state.local_player_nation, culture);
		if((category == 0 && is_primary) || (category == 1 && is_accepted && !is_primary)
				|| (category == 2 && !is_primary && !is_accepted))
			result.push_back(culture);
	}
	return result;
}

class deportation_static_tooltip_icon : public image_element_base {
public:
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t, int32_t, text::columnar_layout& contents) noexcept override {
		auto name = state.to_string_view(base_data.name);
		if(name == "deportation_source_icon_native")
			text::add_line(state, contents, "DEPORTATION_SELECT_SOURCE");
		else if(name == "deportation_destination_icon_native")
			text::add_line(state, contents, "DEPORTATION_SELECT_GOAL");
	}
};

class deportation_source_checkbox : public checkbox_button {
public:
	bool is_active(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		return deportation_is_province_source(state, p);
	}
	void on_update(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		if(!p || !state.local_player_nation || deportation_is_province_destination(state, p)) {
			disabled = true;
			return;
		}
		auto sd = state.world.province_get_state_from_abstract_state_membership(p);
		disabled = !command::can_configure_deportation_campaign(state, state.local_player_nation, sd,
			command::deportation_config_action::toggle_source, p, {}, int32_t(state.deportation_culture_category));
	}
	void button_action(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		if(!p || !state.local_player_nation || disabled)
			return;
		auto sd = state.world.province_get_state_from_abstract_state_membership(p);
		if(!command::can_configure_deportation_campaign(state, state.local_player_nation, sd,
				command::deportation_config_action::toggle_source, p, {}, int32_t(state.deportation_culture_category)))
			return;
		bool was_selected = is_active(state);
		command::configure_deportation_campaign(state, state.local_player_nation, sd,
			command::deportation_config_action::toggle_source, p, {}, int32_t(state.deportation_culture_category));
		if(!was_selected) {
			state.deportation_source_state_ui = sd;
			for(auto dest : state.deportation_draft_destinations_ui) {
				if(command::can_configure_deportation_campaign(state, state.local_player_nation, sd,
						command::deportation_config_action::toggle_destination, dest, {}, 0)) {
					command::configure_deportation_campaign(state, state.local_player_nation, sd,
						command::deportation_config_action::toggle_destination, dest, {}, 0);
				}
			}
			state.deportation_draft_destinations_ui.clear();
		} else {
			auto campaign = deportation_find_campaign_for_state(state, sd);
			if(campaign && campaign->source_provinces.size() <= 1 && state.deportation_source_state_ui == sd)
				state.deportation_source_state_ui = {};
		}
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t, int32_t, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "deportation_source_toggle_native_tooltip");
		auto p = retrieve<dcon::province_id>(state, parent);
		if(p) {
			text::add_line(state, contents, is_active(state) ? "DEPORTATION_SOURCE_SELECTED" : "DEPORTATION_SOURCE_NOT_SELECTED");
		}
	}
};

class deportation_destination_checkbox : public checkbox_button {
private:
	dcon::state_definition_id get_target_campaign_state(sys::state& state) const noexcept {
		if(state.deportation_source_state_ui) {
			auto campaign = deportation_find_campaign_for_state(state, state.deportation_source_state_ui);
			if(campaign && !campaign->source_provinces.empty())
				return campaign->source_state;
		}
		for(auto const& c : state.deportation_campaigns) {
			if(c.owner == state.local_player_nation && !c.source_provinces.empty())
				return c.source_state;
		}
		return dcon::state_definition_id{};
	}
public:
	bool is_active(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		return deportation_is_province_destination(state, p);
	}
	void on_update(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		if(!p || !state.local_player_nation || deportation_is_province_source(state, p)) {
			disabled = true;
			return;
		}
		auto owner = state.world.province_get_nation_from_province_ownership(p);
		auto subject = owner ? state.world.nation_get_overlord_as_subject(owner) : dcon::overlord_id{};
		disabled = owner != state.local_player_nation && (!subject || state.world.overlord_get_ruler(subject) != state.local_player_nation);
	}
	void button_action(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		if(!p || !state.local_player_nation || disabled)
			return;
		if(deportation_is_province_destination(state, p)) {
			auto it = std::find(state.deportation_draft_destinations_ui.begin(), state.deportation_draft_destinations_ui.end(), p);
			if(it != state.deportation_draft_destinations_ui.end())
				state.deportation_draft_destinations_ui.erase(it);
			for(auto const& c : state.deportation_campaigns) {
				if(c.owner == state.local_player_nation
						&& std::find(c.destination_provinces.begin(), c.destination_provinces.end(), p) != c.destination_provinces.end()
						&& command::can_configure_deportation_campaign(state, state.local_player_nation, c.source_state,
							command::deportation_config_action::toggle_destination, p, {}, 0)) {
					command::configure_deportation_campaign(state, state.local_player_nation, c.source_state,
						command::deportation_config_action::toggle_destination, p, {}, 0);
				}
			}
			return;
		}
		auto target_state = get_target_campaign_state(state);
		if(target_state) {
			if(command::can_configure_deportation_campaign(state, state.local_player_nation, target_state,
					command::deportation_config_action::toggle_destination, p, {}, 0)) {
				command::configure_deportation_campaign(state, state.local_player_nation, target_state,
					command::deportation_config_action::toggle_destination, p, {}, 0);
			}
			return;
		}
		if(state.deportation_draft_destinations_ui.size() < 64)
			state.deportation_draft_destinations_ui.push_back(p);
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t, int32_t, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "deportation_destination_toggle_native_tooltip");
		auto target_state = get_target_campaign_state(state);
		if(target_state) {
			auto box = text::open_layout_box(contents);
			text::add_to_layout_box(state, contents, box, text::produce_simple_string(state, "DEPORTATION_EDITING_STATE") + ": "
				+ text::produce_simple_string(state, state.world.state_definition_get_name(target_state)));
			text::close_layout_box(contents, box);
		} else {
			text::add_line(state, contents, "DEPORTATION_DRAFT_DESTS_INFO");
		}
		text::add_line(state, contents, is_active(state) ? "DEPORTATION_DEST_SELECTED" : "DEPORTATION_DEST_NOT_SELECTED");
	}
};

class deportation_campaign_open_button : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		if(state.ui_state.province_window) {
			Cyto::Any payload = deportation_campaign_toggle_signal{};
			state.ui_state.province_window->impl_set(state, payload);
		}
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t, int32_t, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "DEPORTATION_WINDOW_OPEN");
	}
};

class deportation_stop_button : public button_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		disabled = !state.local_player_nation;
	}
	void button_action(sys::state& state) noexcept override {
		if(!state.local_player_nation)
			return;
		command::stop_deportation_campaigns(state, state.local_player_nation);
		state.deportation_draft_destinations_ui.clear();
		state.deportation_source_state_ui = {};
		state.deportation_editor_state_ui = {};
		state.deportation_editor_sources_ui.clear();
		state.deportation_editor_culture_ui = {};
		state.deportation_draft_culture_ui = {};
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t, int32_t, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "DEPORTATION_STOP");
		text::add_line(state, contents, "DEPORTATION_STOP_TOOLTIP");
	}
};

class deportation_start_button : public button_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto source_state = deportation_active_source_state(state, province);
		disabled = !state.local_player_nation || !source_state
			|| !command::can_configure_deportation_campaign(state, state.local_player_nation, source_state,
				command::deportation_config_action::start_campaign, {}, {}, 0);
	}
	void button_action(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto source_state = deportation_active_source_state(state, province);
		if(state.local_player_nation && source_state
				&& command::can_configure_deportation_campaign(state, state.local_player_nation, source_state,
					command::deportation_config_action::start_campaign, {}, {}, 0)) {
			command::configure_deportation_campaign(state, state.local_player_nation, source_state,
				command::deportation_config_action::start_campaign, {}, {}, 0);
		}
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t, int32_t, text::columnar_layout& contents) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto source_state = deportation_active_source_state(state, province);
		auto const* campaign = deportation_find_campaign_for_state(state, source_state);
		if(!campaign) {
			text::add_line(state, contents, "DEPORTATION_COST_NO_CAMPAIGN");
			return;
		}
		if(campaign->active) {
			text::add_line(state, contents, "DEPORTATION_START_ALREADY_ACTIVE");
			return;
		}
		text::add_line(state, contents, "DEPORTATION_START_HEADER");
		auto e = demographics::estimate_deportation_campaign(state, *campaign);
		add_deportation_cost_tooltip(state, contents, e, campaign);
	}
};

class province_window_header : public window_element_base {
private:
	fixed_pop_type_icon* slave_icon = nullptr;
	province_colony_button* colony_button = nullptr;

public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "state_name") {
			return make_element_by_type<province_state_name_text>(state, id);
		} else if(name == "province_name") {
			return make_element_by_type<generic_name_text<dcon::province_id>>(state, id);
		} else if(name == "prov_terrain") {
			return make_element_by_type<province_terrain_image>(state, id);
		} else if(name == "province_modifiers") {
			return make_element_by_type<province_modifiers>(state, id);
		} else if(name == "slave_state_icon") {
			auto ptr = make_element_by_type<fixed_pop_type_icon>(state, id);
			slave_icon = ptr.get();
			ptr->set_type(state, state.culture_definitions.slaves);
			return ptr;
		} else if(name == "admin_icon") {
			auto ptr = make_element_by_type<fixed_pop_type_icon>(state, id);
			ptr->set_type(state, state.culture_definitions.bureaucrat);
			return ptr;
		} else if(name == "owner_icon") {
			auto ptr = make_element_by_type<fixed_pop_type_icon>(state, id);
			ptr->set_type(state, state.culture_definitions.aristocrat);
			return ptr;
		} else if(name == "controller_flag") {
			return make_element_by_type<province_controller_flag>(state, id);
		} else if(name == "flashpoint_indicator") {
			return make_element_by_type<province_flashpoint_indicator>(state, id);
		} else if(name == "occupation_progress") {
			return make_element_by_type<invisible_element>(state, id);
		} else if(name == "occupation_icon") {
			return make_element_by_type<invisible_element>(state, id);
		} else if(name == "occupation_flag") {
			return make_element_by_type<invisible_element>(state, id);
		} else if(name == "colony_button") {
			auto btn = make_element_by_type<province_colony_button>(state, id);
			colony_button = btn.get();
			return btn;
		} else if(name == "alice_move_capital") {
			return make_element_by_type<province_move_capital_button>(state, id);
		} else if(name == "national_focus") {
			return make_element_by_type<province_national_focus_button>(state, id);
		} else if(name == "admin_efficiency") {
			return make_element_by_type<state_admin_efficiency_text>(state, id);
		} else if(name == "owner_presence") {
			return make_element_by_type<state_aristocrat_presence_text>(state, id);
		} else if(name == "liferating") {
			return make_element_by_type<province_liferating>(state, id);
		} else if(name == "deportation_campaign_open_native") {
			return make_element_by_type<deportation_campaign_open_button>(state, id);
		} else {
			return nullptr;
		}
	}

	void on_update(sys::state& state) noexcept override {
		dcon::province_id prov_id = retrieve<dcon::province_id>(state, parent);
		dcon::province_fat_id fat_id = dcon::fatten(state.world, prov_id);
		colony_button->set_visible(state, fat_id.get_is_colonial());
		slave_icon->set_visible(state, fat_id.get_is_slave());
	}
};

class province_send_diplomat_button : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		state.open_diplomacy(retrieve<dcon::nation_id>(state, parent));
	}
};

class province_core_flags : public overlapping_flags_box {
private:
	void populate(sys::state& state, dcon::province_id prov_id) {
		row_contents.clear();
		auto fat_id = dcon::fatten(state.world, prov_id);
		fat_id.for_each_core_as_province([&](dcon::core_id core_id) {
			auto core_fat_id = dcon::fatten(state.world, core_id);
			auto identity = core_fat_id.get_identity();
			row_contents.push_back(identity.id);
		});
		update(state);
	}

public:
	void on_update(sys::state& state) noexcept override {
		populate(state, retrieve<dcon::province_id>(state, parent));
	}
};

template<economy::province_building_type Value>
class province_building_icon : public image_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto prov_id = retrieve<dcon::province_id>(state, parent);
		auto fat_id = dcon::fatten(state.world, prov_id);
		frame = fat_id.get_building_level(uint8_t(Value));
	}
};
template<economy::province_building_type Value>
class province_building_expand_button : public button_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		disabled = !command::can_begin_province_building_construction(state, state.local_player_nation, content, Value);
	}

	void button_action(sys::state& state) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		command::begin_province_building_construction(state, state.local_player_nation, content, Value);
	}
	virtual void button_shift_action(sys::state& state) noexcept override {
		if constexpr(Value == economy::province_building_type::naval_base) {
			button_action(state);
		} else {
			auto pid = retrieve<dcon::province_id>(state, parent);
			auto si = state.world.province_get_state_membership(pid);
			if(si) {
				province::for_each_province_in_state_instance(state, si, [&](dcon::province_id p) {
					if(command::can_begin_province_building_construction(state, state.local_player_nation, p, Value))
						command::begin_province_building_construction(state, state.local_player_nation, p, Value);
				});
			}
		}
	}
	virtual void button_shift_right_action(sys::state& state) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		auto within_nation = state.world.province_get_nation_from_province_ownership(content);
		for(auto p : state.world.nation_get_province_ownership(within_nation)) {
			if(command::can_begin_province_building_construction(state, state.local_player_nation, p.get_province(), Value))
				command::begin_province_building_construction(state, state.local_player_nation, p.get_province(), Value);
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto id = retrieve<dcon::province_id>(state, parent);

		int32_t current_lvl = state.world.province_get_building_level(id, uint8_t(Value));
		int32_t max_local_lvl = state.world.nation_get_max_building_level(state.local_player_nation, uint8_t(Value));
		if constexpr(Value == economy::province_building_type::fort) {
			text::add_line_with_condition(state, contents, "fort_build_tt_1", state.world.province_get_nation_from_province_control(id) == state.local_player_nation);
			text::add_line_with_condition(state, contents, "fort_build_tt_2", !military::province_is_under_siege(state, id));

			int32_t min_build = int32_t(state.world.province_get_modifier_values(id, sys::provincial_mod_offsets::min_build_fort));
			text::add_line_with_condition(state, contents, "fort_build_tt_3", (max_local_lvl - current_lvl - min_build > 0), text::variable_type::x, int64_t(current_lvl), text::variable_type::n, int64_t(min_build), text::variable_type::y, int64_t(max_local_lvl));

		} else if constexpr(Value == economy::province_building_type::naval_base) {
			text::add_line_with_condition(state, contents, "fort_build_tt_1", state.world.province_get_nation_from_province_control(id) == state.local_player_nation);
			text::add_line_with_condition(state, contents, "fort_build_tt_2", !military::province_is_under_siege(state, id));
			text::add_line_with_condition(state, contents, "nb_build_tt_1", state.world.province_get_is_coast(id));

			int32_t min_build = int32_t(state.world.province_get_modifier_values(id, sys::provincial_mod_offsets::min_build_naval_base));

			auto si = state.world.province_get_state_membership(id);
			text::add_line_with_condition(state, contents, "nb_build_tt_2", current_lvl > 0 || !si.get_naval_base_is_taken());

			text::add_line_with_condition(state, contents, "fort_build_tt_3", (max_local_lvl - current_lvl - min_build > 0), text::variable_type::x, int64_t(current_lvl), text::variable_type::n, int64_t(min_build), text::variable_type::y, int64_t(max_local_lvl));

		} else {
			text::add_line_with_condition(state, contents, "fort_build_tt_1", state.world.province_get_nation_from_province_control(id) == state.local_player_nation);
			text::add_line_with_condition(state, contents, "fort_build_tt_2", !military::province_is_under_siege(state, id));

			auto rules = state.world.nation_get_combined_issue_rules(state.local_player_nation);
			text::add_line_with_condition(state, contents, "rr_build_tt_1", (rules & issue_rule::build_railway) != 0);

			int32_t min_build = 0;
			if constexpr(Value == economy::province_building_type::railroad) {
				min_build = int32_t(state.world.province_get_modifier_values(id, sys::provincial_mod_offsets::min_build_railroad));
			} else if constexpr(Value == economy::province_building_type::bank) {
				min_build = int32_t(state.world.province_get_modifier_values(id, sys::provincial_mod_offsets::min_build_bank));
			} else if constexpr(Value == economy::province_building_type::university) {
				min_build = int32_t(state.world.province_get_modifier_values(id, sys::provincial_mod_offsets::min_build_university));
			}
			text::add_line_with_condition(state, contents, "fort_build_tt_3", (max_local_lvl - current_lvl - min_build > 0), text::variable_type::x, int64_t(current_lvl), text::variable_type::n, int64_t(min_build), text::variable_type::y, int64_t(max_local_lvl));
		}
		modifier_description(state, contents, state.economy_definitions.building_definitions[uint8_t(Value)].province_modifier);
		text::add_line(state, contents, "alice_province_building_build");
	}
};

template<economy::province_building_type Value>
class province_building_progress : public progress_bar {
public:
	void on_create(sys::state& state) noexcept override {
		progress_bar::on_create(state);
		base_data.position.y -= 2;
	}

	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		progress = economy::province_building_construction(state, content, Value).progress;
	}


	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto prov = retrieve<dcon::province_id>(state, parent);

		for(auto pb_con : state.world.province_get_province_building_construction(prov)) {
			if(pb_con.get_type() == uint8_t(Value)) {
				auto& goods = state.economy_definitions.building_definitions[int32_t(Value)].cost;
				auto& cgoods = pb_con.get_purchased_goods();

				float admin_eff = state.world.nation_get_administrative_efficiency(pb_con.get_nation());
				float admin_cost_factor = pb_con.get_is_pop_project() ? 1.0f :  2.0f - admin_eff;

				for(uint32_t i = 0; i < economy::commodity_set::set_size; ++i) {
					if(goods.commodity_type[i]) {
						auto box = text::open_layout_box(contents, 0);

						auto cid = goods.commodity_type[i];
						std::string padding = cid.index() < 10 ? "0" : "";
						std::string description = "@$" + padding + std::to_string(cid.index());
						text::add_unparsed_text_to_layout_box(state, contents, box, description);

						text::add_to_layout_box(state, contents, box, state.world.commodity_get_name(goods.commodity_type[i]));
						text::add_to_layout_box(state, contents, box, std::string_view{ ": " });
						text::add_to_layout_box(state, contents, box, text::fp_one_place{ cgoods.commodity_amounts[i] });
						text::add_to_layout_box(state, contents, box, std::string_view{ " / " });
						text::add_to_layout_box(state, contents, box, text::fp_one_place{ goods.commodity_amounts[i] * admin_cost_factor });
						text::close_layout_box(contents, box);
					}
				}

				return;
			}
		}
	}
};

template<economy::province_building_type Value>
class province_building_window : public window_element_base {
	button_element_base* expand_button = nullptr;
	image_element_base* under_construction_icon = nullptr;
	element_base* building_progress = nullptr;
	element_base* expanding_text = nullptr;

	std::string get_icon_name() noexcept {
		switch(Value) {
		case economy::province_building_type::fort:
			return "build_icon0";
		case economy::province_building_type::naval_base:
			return "build_icon1";
		case economy::province_building_type::railroad:
			return "build_icon2";
		case economy::province_building_type::bank:
			return "build_icon3";
		case economy::province_building_type::university:
			return "build_icon4";
		default:
			return "build_icon0";
		}
	}

	bool is_being_built(sys::state& state, dcon::province_id id) noexcept {
		for(auto pb : state.world.province_get_province_building_construction(id))
			if(economy::province_building_type(pb.get_type()) == Value)
				return true;
		return false;
	}

public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == get_icon_name()) {
			return make_element_by_type<province_building_icon<Value>>(state, id);
		} else if(name == "underconstruction_icon") {
			auto ptr = make_element_by_type<image_element_base>(state, id);
			under_construction_icon = ptr.get();
			return ptr;
		} else if(name == "building_progress") {
			auto ptr = make_element_by_type<province_building_progress<Value>>(state, id);
			building_progress = ptr.get();
			return ptr;
		} else if(name == "expand_text") {
			auto ptr = make_element_by_type<simple_text_element_base>(state, id);
			expanding_text = ptr.get();
			return ptr;
		} else if(name == "expand") {
			auto ptr = make_element_by_type<province_building_expand_button<Value>>(state, id);
			expand_button = ptr.get();
			return ptr;
		} else if(name == "description") {
			auto ptr = make_element_by_type<simple_text_element_base>(state, id);
			ptr->set_text(state, text::produce_simple_string(state, economy::province_building_type_get_name(Value)));
			return ptr;
		} else if(name.substr(0, 10) == "build_icon") {
			return make_element_by_type<invisible_element>(state, id);
		} else {
			return nullptr;
		}
	}

	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		expand_button->set_visible(state, !is_being_built(state, content));
		under_construction_icon->set_visible(state, is_being_built(state, content));
		building_progress->set_visible(state, is_being_built(state, content));
		expanding_text->set_visible(state, is_being_built(state, content));
	}
};

//
// Selector
//
class province_selector_button : public button_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		disabled = !command::can_toggle_select_province(state, state.local_player_nation, p);

		bool found = false;
		for(auto m : state.world.province_get_current_modifiers(p)) {
			if(m.mod_id == state.economy_definitions.selector_modifier) {
				found = true;
				break;
			}
		}

		if(found) {
			set_button_text(state, text::produce_simple_string(state, "on"));
		} else {
			set_button_text(state, text::produce_simple_string(state, "off"));
		}
	}
	void button_action(sys::state& state) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		command::toggle_select_province(state, state.local_player_nation, content);
	}
	virtual void button_shift_action(sys::state& state) noexcept override {
		auto pid = retrieve<dcon::province_id>(state, parent);
		auto si = state.world.province_get_state_membership(pid);
		if(si) {
			province::for_each_province_in_state_instance(state, si, [&](dcon::province_id p) {
				command::toggle_select_province(state, state.local_player_nation, p);
			});
		}
	}
};
class province_selector_image : public image_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		frame = 0;
		for(auto m : state.world.province_get_current_modifiers(p)) {
			if(m.mod_id == state.economy_definitions.selector_modifier) {
				frame = 1;
				break;
			}
		}
	}
};
class province_selector_window : public window_element_base {
public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "underconstruction_icon"
		|| name == "building_progress"
		|| name == "expand_text") {
			return make_element_by_type<invisible_element>(state, id);
		} else if(name == "expand") {
			return make_element_by_type<province_selector_button>(state, id);
		} else if(name == "description") {
			auto ptr = make_element_by_type<simple_text_element_base>(state, id);
			ptr->set_text(state, text::produce_simple_string(state, "province_selector"));
			return ptr;
		} else if(name.substr(0, 10) == "build_icon") {
			int32_t value = name[10] - '0';
			int32_t num_buildings = 0;
			for(auto& def : state.economy_definitions.building_definitions) {
				if(def.defined)
					num_buildings++;
			}
			if(value == num_buildings) {
				return make_element_by_type<province_selector_image>(state, id);
			}
			return make_element_by_type<invisible_element>(state, id);
		} else {
			return nullptr;
		}
	}
};

//
// Immigrator
//
class province_immigrator_button : public button_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		disabled = !command::can_toggle_immigrator_province(state, state.local_player_nation, p);

		bool found = false;
		for(auto m : state.world.province_get_current_modifiers(p)) {
			if(m.mod_id == state.economy_definitions.immigrator_modifier) {
				found = true;
				break;
			}
		}

		if(found) {
			set_button_text(state, text::produce_simple_string(state, "on"));
		} else {
			set_button_text(state, text::produce_simple_string(state, "off"));
		}
	}
	void button_action(sys::state& state) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		command::toggle_immigrator_province(state, state.local_player_nation, content);
	}
	virtual void button_shift_action(sys::state& state) noexcept override {
		auto pid = retrieve<dcon::province_id>(state, parent);
		auto si = state.world.province_get_state_membership(pid);
		if(si) {
			province::for_each_province_in_state_instance(state, si, [&](dcon::province_id p) {
				command::toggle_immigrator_province(state, state.local_player_nation, p);
			});
		}
	}
};
class province_immigrator_image : public image_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		frame = 0;
		for(auto m : state.world.province_get_current_modifiers(p)) {
			if(m.mod_id == state.economy_definitions.immigrator_modifier) {
				frame = 1;
				break;
			}
		}
	}
};
class province_immigrator_window : public window_element_base {
public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "underconstruction_icon"
		|| name == "building_progress"
		|| name == "expand_text") {
			return make_element_by_type<invisible_element>(state, id);
		} else if(name == "expand") {
			return make_element_by_type<province_immigrator_button>(state, id);
		} else if(name == "description") {
			auto ptr = make_element_by_type<simple_text_element_base>(state, id);
			ptr->set_text(state, text::produce_simple_string(state, "province_immigrator"));
			return ptr;
		} else if(name.substr(0, 10) == "build_icon") {
			int32_t value = name[10] - '0';
			int32_t num_buildings = 0;
			for(auto& def : state.economy_definitions.building_definitions) {
				if(def.defined)
					num_buildings++;
			}
			if(value == num_buildings + 1) {
				return make_element_by_type<province_immigrator_image>(state, id);
			}
			return make_element_by_type<invisible_element>(state, id);
		} else {
			return nullptr;
		}
	}
};

class province_invest_railroad_button : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		command::begin_province_building_construction(state, state.local_player_nation, content, economy::province_building_type::railroad);
	}
	virtual void button_shift_action(sys::state& state) noexcept override {
		auto pid = retrieve<dcon::province_id>(state, parent);
		auto si = state.world.province_get_state_membership(pid);
		if(si) {
			province::for_each_province_in_state_instance(state, si, [&](dcon::province_id p) {
				command::begin_province_building_construction(state, state.local_player_nation, p, economy::province_building_type::railroad);
			});
		}
	}
	virtual void button_shift_right_action(sys::state& state) noexcept override {
		auto pid = retrieve<dcon::province_id>(state, parent);
		auto n = state.world.province_get_nation_from_province_ownership(pid);
		for(auto p : state.world.nation_get_province_ownership(n)) {
			command::begin_province_building_construction(state, state.local_player_nation, p.get_province(), economy::province_building_type::railroad);
		}
	}
	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		disabled = !command::can_begin_province_building_construction(state, state.local_player_nation, content,
				economy::province_building_type::railroad);
	}
};

class province_country_flag_button : public flag_button {
public:
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
};

template<economy::province_building_type Value>
class province_view_foreign_building_icon : public province_building_icon<Value> {
public:
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto box = text::open_layout_box(contents, 0);
		switch(Value) {
		case economy::province_building_type::railroad:
			text::localised_format_box(state, contents, box, std::string_view("pv_railroad"));
			break;
		case economy::province_building_type::fort:
			text::localised_format_box(state, contents, box, std::string_view("pv_fort"));
			break;
		case economy::province_building_type::naval_base:
			text::localised_format_box(state, contents, box, std::string_view("pv_navalbase"));
			break;
		case economy::province_building_type::bank:
			text::localised_format_box(state, contents, box, std::string_view("pv_bank"));
			break;
		case economy::province_building_type::university:
			text::localised_format_box(state, contents, box, std::string_view("pv_university"));
			break;
		default:
			break;
		}
		text::close_layout_box(contents, box);
	}
};

class province_invest_factory_button : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		if(content) {
			open_build_foreign_factory(state, state.world.province_get_state_membership(content));
		}

	}

	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		disabled = true;

		if(!content)
			return;

		for(auto ft : state.world.in_factory_type) {
			if(command::can_begin_factory_building_construction(state, state.local_player_nation,
				state.world.province_get_state_membership(content), ft, false)) {

				disabled = false;
				return;
			}
		}
	}
};

class province_supply_limit_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province_id = retrieve<dcon::province_id>(state, parent);
		auto supply = int32_t(military::peacetime_attrition_limit(state, state.local_player_nation, province_id));
		set_text(state, std::to_string(supply));
	}

	// TODO: needs an explanation of where the value comes from
};

class rr_investment_progress : public progress_bar {
public:
	void on_update(sys::state& state) noexcept override {
		auto prov = retrieve<dcon::province_id>(state, parent);
		progress = economy::province_building_construction(state, prov, economy::province_building_type::railroad).progress;
	}
};

class rr_invest_inwdow : public window_element_base {
public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "building_progress") {
			return make_element_by_type<rr_investment_progress>(state, id);
		} else {
			return nullptr;
		}
	}
	void impl_render(sys::state& state, int32_t x, int32_t y) noexcept override {
		auto prov = retrieve<dcon::province_id>(state, parent);
		if(province::has_railroads_being_built(state, prov)) {
			window_element_base::impl_render(state, x, y);
		}
	}
	message_result test_mouse(sys::state& state, int32_t x, int32_t y, mouse_probe_type type) noexcept override {
		auto prov = retrieve<dcon::province_id>(state, parent);
		if(province::has_railroads_being_built(state, prov))
			return window_element_base::test_mouse(state, x, y, type);
		return message_result::unseen;
	}
};

class province_view_foreign_details : public window_element_base {
private:
	province_country_flag_button* country_flag_button = nullptr;
	culture_piechart<dcon::province_id>* culture_chart = nullptr;
	ideology_piechart<dcon::province_id>* ideology_chart = nullptr;
	workforce_piechart<dcon::province_id>* workforce_chart = nullptr;

public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "country_name") {
			return make_element_by_type<generic_name_text<dcon::nation_id>>(state, id);
		} else if(name == "country_flag") {
			auto ptr = make_element_by_type<province_country_flag_button>(state, id);
			country_flag_button = ptr.get();
			return ptr;
		} else if(name == "country_gov") {
			return make_element_by_type<nation_government_type_text>(state, id);
		} else if(name == "country_party") {
			return make_element_by_type<nation_ruling_party_text>(state, id);
		} else if(name == "country_prestige") {
			return make_element_by_type<nation_prestige_text>(state, id);
		} else if(name == "country_economic") {
			return make_element_by_type<nation_industry_score_text>(state, id);
		} else if(name == "country_military") {
			return make_element_by_type<nation_military_score_text>(state, id);
		} else if(name == "country_total") {
			return make_element_by_type<nation_total_score_text>(state, id);
		} else if(name == "selected_prestige_rank") {
			return make_element_by_type<nation_prestige_rank_text>(state, id);
		} else if(name == "selected_industry_rank") {
			return make_element_by_type<nation_industry_rank_text>(state, id);
		} else if(name == "selected_military_rank") {
			return make_element_by_type<nation_military_rank_text>(state, id);
		} else if(name == "selected_total_rank") {
			return make_element_by_type<nation_rank_text>(state, id);
		} else if(name == "country_status") {
			return make_element_by_type<nation_status_text>(state, id);
		} else if(name == "country_flag_overlay") {
			return make_element_by_type<nation_flag_frame>(state, id);
		} else if(name == "total_population") {
			return make_element_by_type<province_population>(state, id);
		} else if(name == "sphere_label") {
			return make_element_by_type<nation_sphere_list_label>(state, id);
		} else if(name == "puppet_label") {
			return make_element_by_type<nation_puppet_list_label>(state, id);
		} else if(name == "our_relation") {
			return make_element_by_type<nation_player_relations_text>(state, id);
		} else if(name == "workforce_chart") {
			auto ptr = make_element_by_type<workforce_piechart<dcon::province_id>>(state, id);
			workforce_chart = ptr.get();
			return ptr;
		} else if(name == "ideology_chart") {
			auto ptr = make_element_by_type<ideology_piechart<dcon::province_id>>(state, id);
			ideology_chart = ptr.get();
			return ptr;
		} else if(name == "culture_chart") {
			auto ptr = make_element_by_type<culture_piechart<dcon::province_id>>(state, id);
			culture_chart = ptr.get();
			return ptr;
		} else if(name == "goods_type") {
			return make_element_by_type<province_rgo>(state, id);
		} else if(name == "build_icon_fort") {
			return make_element_by_type<province_view_foreign_building_icon<economy::province_building_type::fort>>(state, id);
		} else if(name == "build_icon_navalbase") {
			return make_element_by_type<province_view_foreign_building_icon<economy::province_building_type::naval_base>>(state, id);
		} else if(name == "build_icon_infra") {
			return make_element_by_type<province_view_foreign_building_icon<economy::province_building_type::railroad>>(state, id);
		} else if(name == "build_icon_bank") {
			return make_element_by_type<province_view_foreign_building_icon<economy::province_building_type::bank>>(state, id);
		} else if(name == "build_icon_university") {
			return make_element_by_type<province_view_foreign_building_icon<economy::province_building_type::university>>(state, id);
		} else if(name == "infra_progress_win") {
			return make_element_by_type<rr_invest_inwdow>(state, id);
		} else if(name == "invest_build_infra") {
			return make_element_by_type<province_invest_railroad_button>(state, id);
		} else if(name == "invest_factory_button") {
			return make_element_by_type<province_invest_factory_button>(state, id);
		} else if(name == "sphere_targets") {
			return make_element_by_type<overlapping_sphere_flags>(state, id);
		} else if(name == "puppet_targets") {
			return make_element_by_type<overlapping_puppet_flags>(state, id);
		} else if(name == "allied_targets") {
			return make_element_by_type<overlapping_ally_flags>(state, id);
		} else if(name == "war_targets") {
			return make_element_by_type<overlapping_enemy_flags>(state, id);
		} else if(name == "send_diplomat") {
			return make_element_by_type<province_send_diplomat_button>(state, id);
		} else if(name == "core_icons") {
			return make_element_by_type<province_core_flags>(state, id);
		} else if(name == "supply_limit") {
			return make_element_by_type<province_supply_limit_text>(state, id);
		} else if (name == "selected_military_icon") {
			auto ptr = make_element_by_type<military_score_icon>(state, id);
			return ptr;
		} else if(name == "rallypoint_checkbox") {
			return make_element_by_type<land_rally_point>(state, id);
		} else if(name == "rallypoint_checkbox_naval") {
			return make_element_by_type<naval_rally_point>(state, id);
		} else if(name == "rallypoint_merge_checkbox" || name == "rallypoint_merge_checkbox_naval") {
			return make_element_by_type<merge_rally_point>(state, id);
		} else {
			return nullptr;
		}
	}

	void on_update(sys::state& state) noexcept override {
		auto prov_id = retrieve<dcon::province_id>(state, parent);
		dcon::province_fat_id fat_id = dcon::fatten(state.world, prov_id);
		auto nation_id = fat_id.get_nation_from_province_ownership();
		if(!bool(nation_id) || nation_id.id == state.local_player_nation) {
			set_visible(state, false);
		} else {
			country_flag_button->impl_on_update(state);
			culture_chart->impl_on_update(state);
			workforce_chart->impl_on_update(state);
			ideology_chart->impl_on_update(state);
			set_visible(state, true);
		}
	}
};

void province_owner_rgo_draw_tooltip(sys::state& state, text::columnar_layout& contents, dcon::province_id prov_id) noexcept;

class province_owner_rgo : public province_rgo {
public:
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto prov_id = retrieve<dcon::province_id>(state, parent);
		province_owner_rgo_draw_tooltip(state, contents, prov_id);
	}
};

class province_owner_income_text : public province_income_text {
public:
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto prov_id = retrieve<dcon::province_id>(state, parent);
		province_owner_rgo_draw_tooltip(state, contents, prov_id);
	}
};

class province_owner_goods_produced_text : public province_goods_produced_text {
public:
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto prov_id = retrieve<dcon::province_id>(state, parent);
		province_owner_rgo_draw_tooltip(state, contents, prov_id);
	}
};

class province_rgo_employment_progress_icon : public opaque_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto max_emp = province::land_maximum_employment(state, province);
		auto employment_ratio = province::land_employment(state, province) / (max_emp + 1.f);
		frame = int32_t(10.f * employment_ratio);
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto prov_id = retrieve<dcon::province_id>(state, parent);
		auto owner = state.world.province_get_nation_from_province_ownership(prov_id);
		auto max_emp = province::land_maximum_employment(state, prov_id);
		auto employment_ratio = province::land_employment(state, prov_id) / (max_emp + 1.f);

		auto box = text::open_layout_box(contents);
		text::add_to_layout_box(state, contents, box, int64_t(std::ceil(employment_ratio * max_emp)));
		text::add_to_layout_box(state, contents, box, std::string_view{" / "});
		text::add_to_layout_box(state, contents, box, int64_t(std::ceil(max_emp)));

		text::close_layout_box(contents, box);
	}
};

class province_crime_icon : public image_element_base {
public:
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void on_update(sys::state& state) noexcept override {
		auto prov_id = retrieve<dcon::province_id>(state, parent);
		auto fat_id = dcon::fatten(state.world, prov_id);
		frame = fat_id.get_crime().index() + 1;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto crime = state.world.province_get_crime(province);
		if(crime) {
			modifier_description(state, contents, state.culture_definitions.crimes[crime].modifier);
		}
	}
};

class province_crime_name_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province_id = retrieve<dcon::province_id>(state, parent);
		auto fat_id = dcon::fatten(state.world, province_id);
		auto crime_id = fat_id.get_crime();
		if(crime_id) {
			set_text(state, text::produce_simple_string(state, state.culture_definitions.crimes[crime_id].name));
		} else {
			set_text(state, "");
		}
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto crime = state.world.province_get_crime(province);
		if(crime) {
			modifier_description(state, contents, state.culture_definitions.crimes[crime].modifier);
		}
	}
};

class province_crime_fighting_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province_id = retrieve<dcon::province_id>(state, parent);
		set_text(state, text::format_percentage(province::crime_fighting_efficiency(state, province_id), 1));
	}

	/*
	// TODO: explain where the value comes from
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		auto box = text::open_layout_box(contents, 0);
		text::localised_single_sub_box(state, contents, box, std::string_view("provinceview_crimefight"), text::variable_type::value, text::fp_one_place{province::crime_fighting_efficiency(state, content) * 100});
		text::close_layout_box(contents, box);
	}
	*/

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		ui::active_modifiers_description(state, contents, state.world.province_control_get_nation(state.world.province_get_province_control_as_province(content)), 0, sys::national_mod_offsets::administrative_efficiency_modifier, true);
	}
};

class province_rebel_percent_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province_id = retrieve<dcon::province_id>(state, parent);
		set_text(state, text::format_float(province::revolt_risk(state, province_id), 2));
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		text::add_line(state, contents, "avg_mil_on_map", text::variable_type::value, text::fp_one_place{ province::revolt_risk(state, content) });
		ui::active_modifiers_description(state, contents, state.world.province_control_get_nation(state.world.province_get_province_control_as_province(content)), 0, sys::national_mod_offsets::core_pop_militancy_modifier, true);
		ui::active_modifiers_description(state, contents, state.world.province_control_get_nation(state.world.province_get_province_control_as_province(content)), 0, sys::national_mod_offsets::global_pop_militancy_modifier, true);
		ui::active_modifiers_description(state, contents, state.world.province_control_get_nation(state.world.province_get_province_control_as_province(content)), 0, sys::national_mod_offsets::non_accepted_pop_militancy_modifier, true);
	}
};

class province_rgo_employment_percent_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province_id = retrieve<dcon::province_id>(state, parent);
		set_text(state, text::format_percentage(state.world.province_get_rgo_employment(province_id), 1));
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		ui::active_modifiers_description(state, contents, content, 0, sys::provincial_mod_offsets::farm_rgo_eff, true);
		ui::active_modifiers_description(state, contents, content, 0, sys::provincial_mod_offsets::farm_rgo_size, true);
		ui::active_modifiers_description(state, contents, content, 0, sys::provincial_mod_offsets::mine_rgo_eff, true);
		ui::active_modifiers_description(state, contents, content, 0, sys::provincial_mod_offsets::mine_rgo_size, true);
		ui::active_modifiers_description(state, contents, content, 0, sys::provincial_mod_offsets::local_rgo_input, true);
		ui::active_modifiers_description(state, contents, content, 0, sys::provincial_mod_offsets::local_rgo_output, true);
		ui::active_modifiers_description(state, contents, content, 0, sys::provincial_mod_offsets::local_rgo_throughput, true);
		ui::active_modifiers_description(state, contents, state.world.province_control_get_nation(state.world.province_get_province_control_as_province(content)), 0, sys::national_mod_offsets::rgo_input, true);
		ui::active_modifiers_description(state, contents, state.world.province_control_get_nation(state.world.province_get_province_control_as_province(content)), 0, sys::national_mod_offsets::rgo_output, true);
		ui::active_modifiers_description(state, contents, state.world.province_control_get_nation(state.world.province_get_province_control_as_province(content)), 0, sys::national_mod_offsets::rgo_throughput, true);
		ui::active_modifiers_description(state, contents, state.world.province_control_get_nation(state.world.province_get_province_control_as_province(content)), 0, sys::national_mod_offsets::farm_rgo_eff, true);
		ui::active_modifiers_description(state, contents, state.world.province_control_get_nation(state.world.province_get_province_control_as_province(content)), 0, sys::national_mod_offsets::farm_rgo_size, true);
		ui::active_modifiers_description(state, contents, state.world.province_control_get_nation(state.world.province_get_province_control_as_province(content)), 0, sys::national_mod_offsets::mine_rgo_eff, true);
		ui::active_modifiers_description(state, contents, state.world.province_control_get_nation(state.world.province_get_province_control_as_province(content)), 0, sys::national_mod_offsets::mine_rgo_size, true);
	}
};

class province_migration_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province_id = retrieve<dcon::province_id>(state, parent);
		auto migration = state.world.province_get_daily_net_migration(province_id);
		auto immigration = state.world.province_get_daily_net_immigration(province_id);
		set_text(state, text::prettify(int32_t(migration - immigration)));
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		ui::active_modifiers_description(state, contents, content, 0, sys::provincial_mod_offsets::immigrant_attract, true);
		ui::active_modifiers_description(state, contents, content, 0, sys::provincial_mod_offsets::immigrant_push, true);
		if(state.world.province_get_is_colonial(content)) {
			ui::active_modifiers_description(state, contents, state.world.province_control_get_nation(state.world.province_get_province_control_as_province(content)), 0, sys::national_mod_offsets::colonial_migration, true);
		}
		ui::active_modifiers_description(state, contents, state.world.province_control_get_nation(state.world.province_get_province_control_as_province(content)), 0, sys::national_mod_offsets::global_immigrant_attract, true);
	}
};

class province_pop_growth_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province_id = retrieve<dcon::province_id>(state, parent);
		set_text(state, text::prettify(int32_t(demographics::get_monthly_pop_increase(state, province_id))));
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		ui::active_modifiers_description(state, contents, content, 0, sys::provincial_mod_offsets::population_growth, true);
		ui::active_modifiers_description(state, contents, state.world.province_control_get_nation(state.world.province_get_province_control_as_province(content)), 0, sys::national_mod_offsets::pop_growth, true);
	}
};

class province_army_size_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province_id = retrieve<dcon::province_id>(state, parent);
		auto built = military::regiments_created_from_province(state, province_id);
		auto max_possible = military::regiments_max_possible_from_province(state, province_id);
		set_text(state, text::format_ratio(built, max_possible));
	}
};

class province_view_statistics : public window_element_base {
private:
	culture_piechart<dcon::province_id>* culture_chart = nullptr;
	ideology_piechart<dcon::province_id>* ideology_chart = nullptr;
	workforce_piechart<dcon::province_id>* workforce_chart = nullptr;

public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "goods_type") {
			return make_element_by_type<province_owner_rgo>(state, id);
		} else if(name == "open_popscreen") {
			return make_element_by_type<province_pop_button>(state, id);
		} else if(name == "total_population") {
			return make_element_by_type<province_population>(state, id);
		} else if(name == "workforce_chart") {
			auto ptr = make_element_by_type<workforce_piechart<dcon::province_id>>(state, id);
			workforce_chart = ptr.get();
			return ptr;
		} else if(name == "ideology_chart") {
			auto ptr = make_element_by_type<ideology_piechart<dcon::province_id>>(state, id);
			ideology_chart = ptr.get();
			return ptr;
		} else if(name == "culture_chart") {
			auto ptr = make_element_by_type<culture_piechart<dcon::province_id>>(state, id);
			culture_chart = ptr.get();
			return ptr;
		} else if(name == "core_icons") {
			return make_element_by_type<province_core_flags>(state, id);
		} else if(name == "supply_limit") {
			return make_element_by_type<province_supply_limit_text>(state, id);
		} else if(name == "crime_icon") {
			return make_element_by_type<province_crime_icon>(state, id);
		} else if(name == "crime_name") {
			return make_element_by_type<province_crime_name_text>(state, id);
		} else if(name == "crimefight_percent") {
			return make_element_by_type<province_crime_fighting_text>(state, id);
		} else if(name == "rebel_percent") {
			return make_element_by_type<province_rebel_percent_text>(state, id);
		} else if(name == "employment_ratio") {
			return make_element_by_type<province_rgo_employment_progress_icon>(state, id);
		} else if(name == "rgo_population") {
			return make_element_by_type<province_rgo_workers_text>(state, id);
		} else if(name == "rgo_percent") {
			return make_element_by_type<province_rgo_employment_percent_text>(state, id);
		} else if(name == "produced") {
			return make_element_by_type<province_owner_goods_produced_text>(state, id);
		} else if(name == "income") {
			return make_element_by_type<province_owner_income_text>(state, id);
		} else if(name == "growth") {
			return make_element_by_type<province_pop_growth_text>(state, id);
		} else if(name == "migration") {
			return make_element_by_type<province_migration_text>(state, id);
		} else if(name == "build_factory_button") {
			return make_element_by_type<province_build_new_factory>(state, id);
		} else {
			return nullptr;
		}
	}

	void on_update(sys::state& state) noexcept override {
		auto prov_id = retrieve<dcon::province_id>(state, parent);
		dcon::province_fat_id fat_id = dcon::fatten(state.world, prov_id);
		auto nation_id = fat_id.get_nation_from_province_ownership();
		if(bool(nation_id) && nation_id.id == state.local_player_nation) {
			culture_chart->impl_on_update(state);
			workforce_chart->impl_on_update(state);
			ideology_chart->impl_on_update(state);
			set_visible(state, true);
		} else {
			set_visible(state, false);
		}
	}
};

class province_army_progress : public progress_bar {
public:
	void on_update(sys::state& state) noexcept override {
		progress = 0.f;
		float amount = 0.f;
		float total = 0.f;
		auto p = retrieve<dcon::province_id>(state, parent);
		for(auto pop : dcon::fatten(state.world, p).get_pop_location()) {
			if(pop.get_pop().get_poptype() == state.culture_definitions.soldiers) {
				auto lcs = pop.get_pop().get_province_land_construction();
				for(const auto lc : lcs) {
					auto& base_cost = state.military_definitions.unit_base_definitions[lc.get_type()].build_cost;
					auto& current_purchased = lc.get_purchased_goods();
					for(uint32_t i = 0; i < economy::commodity_set::set_size; ++i) {
						if(base_cost.commodity_type[i]) {
							amount += current_purchased.commodity_amounts[i];
							total += base_cost.commodity_amounts[i];
						} else {
							break;
						}
					}
				}
			}
		}
		if(total > 0.f) {
			progress = amount / total;
		}
	}
};
class province_navy_progress : public progress_bar {
public:
	void on_update(sys::state& state) noexcept override {
		progress = 0.f;
		float amount = 0.f;
		float total = 0.f;
		auto p = retrieve<dcon::province_id>(state, parent);
		auto ncs = state.world.province_get_province_naval_construction(p);
		for(auto nc : ncs) {
			auto& base_cost = state.military_definitions.unit_base_definitions[nc.get_type()].build_cost;
			auto& current_purchased = nc.get_purchased_goods();
			for(uint32_t i = 0; i < economy::commodity_set::set_size; ++i) {
				if(base_cost.commodity_type[i]) {
					amount += current_purchased.commodity_amounts[i];
					total += base_cost.commodity_amounts[i];
				} else {
					break;
				}
			}
		}
		if(total > 0.f) {
			progress = amount / total;
		}
	}
};

class province_army_progress_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		float amount = 0.f;
		float total = 0.f;
		auto p = retrieve<dcon::province_id>(state, parent);
		for(auto pop : dcon::fatten(state.world, p).get_pop_location()) {
			if(pop.get_pop().get_poptype() == state.culture_definitions.soldiers) {
				auto lcs = pop.get_pop().get_province_land_construction();
				for(const auto lc : lcs) {
					auto& base_cost = state.military_definitions.unit_base_definitions[lc.get_type()].build_cost;
					auto& current_purchased = lc.get_purchased_goods();
					for(uint32_t i = 0; i < economy::commodity_set::set_size; ++i) {
						if(base_cost.commodity_type[i]) {
							amount += current_purchased.commodity_amounts[i];
							total += base_cost.commodity_amounts[i];
						} else {
							break;
						}
					}
				}
			}
		}
		set_text(state, text::format_percentage(total > 0.f ? amount / total : 0.f));
	}
};
class province_navy_progress_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		float amount = 0.f;
		float total = 0.f;
		auto p = retrieve<dcon::province_id>(state, parent);
		auto ncs = state.world.province_get_province_naval_construction(p);
		for(auto nc : ncs) {
			auto& base_cost = state.military_definitions.unit_base_definitions[nc.get_type()].build_cost;
			auto& current_purchased = nc.get_purchased_goods();
			for(uint32_t i = 0; i < economy::commodity_set::set_size; ++i) {
				if(base_cost.commodity_type[i]) {
					amount += current_purchased.commodity_amounts[i];
					total += base_cost.commodity_amounts[i];
				} else {
					break;
				}
			}
		}
		set_text(state, text::format_percentage(total > 0.f ? amount / total : 0.f));
	}
};


template<typename T>
class province_build_unit : public button_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		disabled = true;
		//
		auto p = retrieve<dcon::province_id>(state, parent);
		for(uint8_t i = 2; i < state.military_definitions.unit_base_definitions.size(); i++) {
			auto utid = dcon::unit_type_id(i);
			auto const& def = state.military_definitions.unit_base_definitions[utid];
			if(!def.active && !state.world.nation_get_active_unit(state.local_player_nation, utid))
				continue;
			if(def.is_land != std::is_same_v<T, dcon::army_id>)
				continue;
			if constexpr(std::is_same_v<T, dcon::army_id>) {
				for(const auto c : state.world.in_culture) {
					if(command::can_start_land_unit_construction(state, state.local_player_nation, p, c, utid)) {
						for(auto pl : state.world.province_get_pop_location_as_province(p)) {
							if(pl.get_pop().get_culture() == c) {
								if(pl.get_pop().get_poptype() == state.culture_definitions.soldiers && state.world.pop_get_size(pl.get_pop()) >= state.defines.pop_min_size_for_regiment) {
									disabled = false;
									break;
								}
							}
						}
					} else {
						//not disabled when there are constructions
						for(auto pl : state.world.province_get_pop_location_as_province(p)) {
							auto lc = pl.get_pop().get_province_land_construction();
							if(lc.begin() != lc.end()) {
								disabled = false;
								break;
							}
						}
					}
					if(!disabled)
						break;
				}
			} else {
				disabled = !command::can_start_naval_unit_construction(state, state.local_player_nation, p, utid);
			}
			if(!disabled)
				break;
		}
	}

	void button_action(sys::state& state) noexcept override {
		if(state.ui_state.build_province_unit_window) {
			state.ui_state.build_province_unit_window->set_visible(state, true);
			Cyto::Any payload = Cyto::any_cast<T>(T{});
			state.ui_state.build_province_unit_window->impl_get(state, payload);
		}
	}
};

class province_view_buildings : public window_element_base {
public:
	void on_create(sys::state& state) noexcept override {
		window_element_base::on_create(state);
		int16_t y_offset = 1;
		{
			auto ptr = make_element_by_type<province_building_window<economy::province_building_type::fort>>(state, "building");
			ptr->base_data.position.y = y_offset;
			y_offset += 35;
			add_child_to_front(std::move(ptr));
		}
		{
			auto ptr = make_element_by_type<province_building_window<economy::province_building_type::naval_base>>(state, "building");
			ptr->base_data.position.y = y_offset;
			y_offset += 35;
			add_child_to_front(std::move(ptr));
		}
		{
			auto ptr = make_element_by_type<province_building_window<economy::province_building_type::railroad>>(state, "building");
			ptr->base_data.position.y = y_offset;
			y_offset += 35;
			add_child_to_front(std::move(ptr));
		}
		if(state.economy_definitions.building_definitions[int32_t(economy::province_building_type::bank)].defined) {
			auto ptr = make_element_by_type<province_building_window<economy::province_building_type::bank>>(state, "building");
			ptr->base_data.position.y = y_offset;
			y_offset += 35;
			add_child_to_front(std::move(ptr));
		}
		if(state.economy_definitions.building_definitions[int32_t(economy::province_building_type::university)].defined) {
			auto ptr = make_element_by_type<province_building_window<economy::province_building_type::university>>(state, "building");
			ptr->base_data.position.y = y_offset;
			y_offset += 35;
			add_child_to_front(std::move(ptr));
		}
		if(bool(state.economy_definitions.selector_modifier)) {
			auto ptr = make_element_by_type<province_selector_window>(state, "building");
			ptr->base_data.position.y = y_offset;
			y_offset += 35;
			add_child_to_front(std::move(ptr));
		}
		if(bool(state.economy_definitions.immigrator_modifier)) {
			auto ptr = make_element_by_type<province_immigrator_window>(state, "building");
			ptr->base_data.position.y = y_offset;
			y_offset += 35;
			add_child_to_front(std::move(ptr));
		}
	}

	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "army_size") {
			return make_element_by_type<province_army_size_text>(state, id);
		} else if(name == "army_progress") {
			return make_element_by_type<province_army_progress>(state, id);
		} else if(name == "navy_progress") {
			return make_element_by_type<province_navy_progress>(state, id);
		} else if(name == "rallypoint_checkbox") {
			return make_element_by_type<land_rally_point>(state, id);
		} else if(name == "rallypoint_checkbox_naval") {
			return make_element_by_type<naval_rally_point>(state, id);
		} else if(name == "rallypoint_merge_checkbox" || name == "rallypoint_merge_checkbox_naval") {
			return make_element_by_type<merge_rally_point>(state, id);
		} else if(name == "build_army") {
			return make_element_by_type<province_build_unit<dcon::army_id>>(state, id);
		} else if(name == "build_navy") {
			return make_element_by_type<province_build_unit<dcon::navy_id>>(state, id);
		} else if(name == "army_text") {
			return make_element_by_type<province_army_progress_text>(state, id);
		} else if(name == "navy_text") {
			return make_element_by_type<province_navy_progress_text>(state, id);
		} else {
			return nullptr;
		}
	}

	void on_update(sys::state& state) noexcept override {
		auto prov_id = retrieve<dcon::province_id>(state, parent);
		dcon::province_fat_id fat_id = dcon::fatten(state.world, prov_id);
		auto nation_id = fat_id.get_nation_from_province_ownership();
		if(bool(nation_id) && nation_id.id == state.local_player_nation) {
			set_visible(state, true);
		} else {
			set_visible(state, false);
		}
	}
};

class province_protectorate_button : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		command::finish_colonization(state, state.local_player_nation, content);
		state.ui_state.province_window->set_visible(state, false);
		state.map_state.set_selected_province(dcon::province_id{});
	}

	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		disabled = !command::can_finish_colonization(state, state.local_player_nation, content);
	}
};

class province_withdraw_button : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		command::abandon_colony(state, state.local_player_nation, content);
	}

	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		disabled = !command::can_abandon_colony(state, state.local_player_nation, content);
	}
};

class colony_invest_button : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		command::invest_in_colony(state, state.local_player_nation, content);
	}

	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<dcon::province_id>(state, parent);
		disabled = !command::can_invest_in_colony(state, state.local_player_nation, content);
	}

	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto sdef = state.world.province_get_state_from_abstract_state_membership(province);
		auto col = retrieve<dcon::colonization_id>(state, parent);

		if(!province::is_colonizing(state, state.local_player_nation, sdef)) {
			text::add_line(state, contents, "col_start_title");
			text::add_line_break_to_layout(state, contents);

			text::add_line_with_condition(state, contents, "col_start_1", state.world.state_definition_get_colonization_stage(sdef) <= uint8_t(1));
			text::add_line_with_condition(state, contents, "col_start_2", state.world.nation_get_rank(state.local_player_nation) <= uint16_t(state.defines.colonial_rank), text::variable_type::x, uint16_t(state.defines.colonial_rank));
			text::add_line_with_condition(state, contents, "col_start_3", state.crisis_colony != sdef);

			bool war_participant = false;
			for(auto par : state.world.war_get_war_participant(state.crisis_war)) {
				if(par.get_nation() == state.local_player_nation)
					war_participant = true;
			}
			text::add_line_with_condition(state, contents, "col_start_4", !war_participant);

			float max_life_rating = -1.0f;
			for(auto p : state.world.state_definition_get_abstract_state_membership(sdef)) {
				if(!p.get_province().get_nation_from_province_ownership()) {
					max_life_rating = std::max(max_life_rating, float(p.get_province().get_life_rating()));
				}
			}

			text::add_line_with_condition(state, contents, "col_start_5",
				state.defines.colonial_liferating + state.world.nation_get_modifier_values(state.local_player_nation, sys::national_mod_offsets::colonial_life_rating) <= max_life_rating,
				text::variable_type::x, int64_t(state.defines.colonial_liferating + state.world.nation_get_modifier_values(state.local_player_nation, sys::national_mod_offsets::colonial_life_rating)),
				text::variable_type::y, int64_t(max_life_rating));
			text::add_line(state, contents, "col_start_6", text::variable_type::x, int64_t(state.defines.colonial_liferating), 15);
			active_modifiers_description(state, contents, state.local_player_nation, 15, sys::national_mod_offsets::colonial_life_rating, false);

			auto colonizers = state.world.state_definition_get_colonization(sdef);
			auto num_colonizers = colonizers.end() - colonizers.begin();

			text::add_line_with_condition(state, contents, "col_start_7", num_colonizers < 4);

			bool adjacent = [&]() {
				for(auto p : state.world.state_definition_get_abstract_state_membership(sdef)) {
					if(!p.get_province().get_nation_from_province_ownership()) {
						for(auto adj : p.get_province().get_province_adjacency()) {
							auto indx = adj.get_connected_provinces(0) != p.get_province() ? 0 : 1;
							auto o = adj.get_connected_provinces(indx).get_nation_from_province_ownership();
							if(o == state.local_player_nation)
								return true;
							if(o.get_overlord_as_subject().get_ruler() == state.local_player_nation)
								return true;
						}
					}
				}
				return false;
			}();

			bool reachable_by_sea = false;

			dcon::province_id coastal_target = [&]() {
				for(auto p : state.world.state_definition_get_abstract_state_membership(sdef)) {
					if(!p.get_province().get_nation_from_province_ownership()) {
						if(p.get_province().get_is_coast())
							return p.get_province().id;
					}
				}
				return dcon::province_id{};
			}();

			if(!adjacent && coastal_target && state.world.nation_get_central_ports(state.local_player_nation) != 0) {
				for(auto p : state.world.nation_get_province_ownership(state.local_player_nation)) {
					if(auto nb_level = p.get_province().get_building_level(uint8_t(economy::province_building_type::naval_base)); nb_level > 0 && p.get_province().get_nation_from_province_control() == state.local_player_nation) {
						if(province::direct_distance(state, p.get_province(), coastal_target) <= province::world_circumference * 0.075f * nb_level) {
							reachable_by_sea = true;
							break;
						}
					}
				}
			}

			text::add_line_with_condition(state, contents, "col_start_8", adjacent || reachable_by_sea);

			auto free_points = nations::free_colonial_points(state, state.local_player_nation);
			auto required_points = int32_t(state.defines.colonization_interest_cost_initial + (adjacent ? state.defines.colonization_interest_cost_neighbor_modifier : 0.0f));

			text::add_line_with_condition(state, contents, "col_start_9", free_points > required_points, text::variable_type::x, required_points);
		} else {
			text::add_line(state, contents, "col_invest_title");
			text::add_line_break_to_layout(state, contents);

			text::add_line_with_condition(state, contents, "col_invest_1", state.world.nation_get_rank(state.local_player_nation) <= uint16_t(state.defines.colonial_rank), text::variable_type::x, uint16_t(state.defines.colonial_rank));

			text::add_line_with_condition(state, contents, "col_invest_2", state.crisis_colony != sdef);

			bool war_participant = false;
			for(auto par : state.world.war_get_war_participant(state.crisis_war)) {
				if(par.get_nation() == state.local_player_nation)
					war_participant = true;
			}
			text::add_line_with_condition(state, contents, "col_invest_3", !war_participant);

			auto crange = state.world.state_definition_get_colonization(sdef);
			auto last_investment = state.world.colonization_get_last_investment(col);

			if(crange.end() - crange.begin() <= 1) { // no competition
				text::add_line_break_to_layout(state, contents);
				text::add_line(state, contents, "col_invest_4", text::variable_type::x, last_investment + int32_t(state.defines.colonization_days_for_initial_investment));
			} else {
				text::add_line_with_condition(state, contents, "col_invest_5", last_investment + int32_t(state.defines.colonization_days_between_investment) <= state.current_date,
					text::variable_type::x, int32_t(state.defines.colonization_days_between_investment),
					text::variable_type::y, last_investment + int32_t(state.defines.colonization_days_between_investment));

				auto free_points = nations::free_colonial_points(state, state.local_player_nation);
				int32_t point_cost = 0;
				if(state.world.state_definition_get_colonization_stage(sdef) == 1) {
					point_cost = int32_t(state.defines.colonization_interest_cost);
				} else if(state.world.colonization_get_level(col) <= 4) {
					point_cost = int32_t(state.defines.colonization_influence_cost);
				} else {
					point_cost = int32_t(state.defines.colonization_extra_guard_cost * (state.world.colonization_get_level(col) - 4) + state.defines.colonization_influence_cost);
				}

				text::add_line_with_condition(state, contents, "col_invest_6", free_points >= point_cost, text::variable_type::x, point_cost);
			}
		}
	}
};

class level_entry : public listbox_row_element_base<int8_t> {
private:
	image_element_base* progressicon = nullptr;
	button_element_base* investbutton = nullptr;
public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "progress_icon") {
			auto ptr = make_element_by_type<image_element_base>(state, id);
			progressicon = ptr.get();
			return ptr;
		} else if(name == "progress_button") {
			auto ptr = make_element_by_type<colony_invest_button>(state, id);
			investbutton = ptr.get();
			return ptr;
		} else {
			return nullptr;
		}
	}

	void on_update(sys::state& state) noexcept override {
		if(content >= 0) {
			progressicon->frame = content;
			investbutton->set_visible(state, false);
			progressicon->set_visible(state, true);
		} else {
			investbutton->frame = -(content + 1);
			investbutton->set_visible(state, true);
			progressicon->set_visible(state, false);
		}
	}
};

class colonisation_listbox : public overlapping_listbox_element_base<level_entry, int8_t> {
protected:
	std::string_view get_row_element_name() override {
		return "level_entry";
	}

public:
	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<dcon::colonization_id>(state, parent);

		row_contents.clear();

		if(!content) {
			row_contents.push_back(int8_t(-1));
		} else {
			auto province = retrieve<dcon::province_id>(state, parent);
			auto stage = state.world.state_definition_get_colonization_stage(state.world.province_get_state_from_abstract_state_membership(province));

			auto fat_colony = dcon::fatten(state.world, content);

			if(stage == 3) {
				row_contents.push_back(int8_t(0));
				row_contents.push_back(int8_t(1));
				row_contents.push_back(int8_t(2));
				row_contents.push_back(int8_t(3));
				row_contents.push_back(int8_t(4));
			} else if(fat_colony.get_colonizer() == state.local_player_nation) {
				int8_t i = 0;
				for(; i < 4 && i < int32_t(fat_colony.get_level()); ++i) {
					row_contents.push_back(i);
				}
				row_contents.push_back(int8_t(-(i + 1)));
			} else {
				for(int8_t i = 0; i < 5 && i < int32_t(fat_colony.get_level()); ++i) {
					row_contents.push_back(i);
				}
			}
		}
		update(state);
	}
};

class colonization_level_number : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto col = retrieve<dcon::colonization_id>(state, parent);
		auto level = state.world.colonization_get_level(col);
		if(level < 5)
			set_text(state, "");
		else
			set_text(state, std::to_string(level - 4));
	}
};

class colonist_entry : public listbox_row_element_base<dcon::colonization_id> {
public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "controller_flag") {
			return make_element_by_type<flag_button>(state, id);
		} else if(name == "levels") {
			return make_element_by_type<colonisation_listbox>(state, id);
		} else if(name == "progress_counter") {
			return make_element_by_type<colonization_level_number>(state, id);
		} else {
			return nullptr;
		}
	}

	message_result get(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<dcon::national_identity_id>()) {
			if(content)
				payload.emplace<dcon::national_identity_id>(dcon::fatten(state.world, content).get_colonizer().get_identity_from_identity_holder().id);
			else
				payload.emplace<dcon::national_identity_id>(state.world.nation_get_identity_from_identity_holder(state.local_player_nation));
			return message_result::consumed;
		}
		return listbox_row_element_base<dcon::colonization_id>::get(state, payload);
	}
};

class colonist_listbox : public listbox_element_base<colonist_entry, dcon::colonization_id> {
protected:
	std::string_view get_row_element_name() override {
		return "colonist_item";
	}

public:
	void on_update(sys::state& state) noexcept override {

		auto prov = retrieve<dcon::province_id>(state, parent);
		auto fat_def = dcon::fatten(state.world, state.world.province_get_state_from_abstract_state_membership(prov));

		row_contents.clear();

		bool found_player = false;
		int32_t existing_colonizers = 0;
		for(auto colony : fat_def.get_colonization()) {
			if(colony.get_colonizer().id == state.local_player_nation) {
				found_player = true;
			}
			row_contents.push_back(colony.id);
			++existing_colonizers;
		}

		if(!found_player && (existing_colonizers == 0 || (fat_def.get_colonization_stage() == 1 && existing_colonizers < 4))) {
			row_contents.push_back(dcon::colonization_id{});
		}

		update(state);
	}
};

class province_colonisation_temperature : public progress_bar {
public:
	void on_update(sys::state& state) noexcept override {
		auto content = retrieve<dcon::state_instance_id>(state, parent);
		progress = dcon::fatten(state.world, content).get_definition().get_colonization_temperature();
	}
};

class province_window_colony : public window_element_base {
private:
	simple_text_element_base* population_box = nullptr;
	culture_piechart<dcon::province_id>* culture_chart = nullptr;

public:
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "total_population") {
			auto ptr = make_element_by_type<simple_text_element_base>(state, id);
			population_box = ptr.get();
			return ptr;
		} else if(name == "culture_chart") {
			auto ptr = make_element_by_type<culture_piechart<dcon::province_id>>(state, id);
			culture_chart = ptr.get();
			return ptr;
		} else if(name == "goods_type") {
			return make_element_by_type<province_rgo>(state, id);
		} else if(name == "colonize_button") {
			return make_element_by_type<province_protectorate_button>(state, id);
		} else if(name == "withdraw_button") {
			return make_element_by_type<province_withdraw_button>(state, id);
		} else if(name == "colonist_list") {
			return make_element_by_type<colonist_listbox>(state, id);
		} else if(name == "crisis_temperature") {
			return make_element_by_type<province_colonisation_temperature>(state, id);
		} else if(name == "rallypoint_checkbox") {
			return make_element_by_type<land_rally_point>(state, id);
		} else if(name == "rallypoint_checkbox_naval") {
			return make_element_by_type<naval_rally_point>(state, id);
		} else if(name == "rallypoint_merge_checkbox" || name == "rallypoint_merge_checkbox_naval") {
			return make_element_by_type<merge_rally_point>(state, id);
		} else {
			return nullptr;
		}
	}

	void on_update(sys::state& state) noexcept override {
		auto prov_id = retrieve<dcon::province_id>(state, parent);
		dcon::province_fat_id fat_id = dcon::fatten(state.world, prov_id);
		auto nation_id = fat_id.get_nation_from_province_ownership();
		if(bool(nation_id)) {
			set_visible(state, false);
		} else {
			auto total_pop = state.world.province_get_demographics(prov_id, demographics::total);
			population_box->set_text(state, text::prettify(int32_t(total_pop)));
			culture_chart->on_update(state);
			set_visible(state, true);
		}
	}
};


inline table::column<dcon::trade_route_id> trade_route_0 = {
	.sortable = true,
	.header = "route_origin",
	.compare = [](sys::state& state, element_base* container, dcon::trade_route_id a, dcon::trade_route_id b) {
		return a.index() < b.index();
	},
	.view = [](sys::state& state, element_base* container, dcon::trade_route_id item) {

		auto sid = retrieve<dcon::state_instance_id>(state, container);
		auto nid = state.world.state_instance_get_nation_from_state_ownership(sid);
		auto niid = state.world.nation_get_identity_from_identity_holder(nid);
		auto ii = state.world.national_identity_get_identifying_int(niid);
		auto tag = nations::int_to_tag(ii);
		auto prefix = "@" + tag;

		return prefix + text::get_name_as_string(
			state,
			state.world.state_instance_get_capital(sid)
		);
	},
	.cell_definition_string = "thin_cell_name",
	.header_definition_string = "thin_cell_name"
};

inline table::column<dcon::trade_route_id> trade_route_1 = {
	.sortable = true,
	.header = "route_target",
	.compare = [](sys::state& state, element_base* container, dcon::trade_route_id a, dcon::trade_route_id b) {

		auto local_market = retrieve<dcon::market_id>(state, container);
		int32_t index_a = 0;
		if(local_market == dcon::fatten(state.world, a).get_connected_markets(index_a)) {
			index_a = 1;
		}
		int32_t index_b = 0;
		if(local_market == dcon::fatten(state.world, b).get_connected_markets(index_b)) {
			index_b = 1;
		}

		auto value_a = text::get_name_as_string(
			state,
			dcon::fatten(state.world, a).get_connected_markets(index_a).get_zone_from_local_market().get_capital()
		);
		auto value_b = text::get_name_as_string(
			state,
			dcon::fatten(state.world, b).get_connected_markets(index_b).get_zone_from_local_market().get_capital()
		);

		if(value_a != value_b)
			return value_a > value_b;
		else
			return a.index() < b.index();
	},
	.view = [](sys::state& state, element_base* container, dcon::trade_route_id item) {
		auto local_market = retrieve<dcon::market_id>(state, container);
		int32_t index = 0;
		if(local_market == dcon::fatten(state.world, item).get_connected_markets(index)) {
			index = 1;
		}

		auto sid = dcon::fatten(state.world, item).get_connected_markets(index).get_zone_from_local_market();
		auto nid = state.world.state_instance_get_nation_from_state_ownership(sid);
		auto niid = state.world.nation_get_identity_from_identity_holder(nid);
		auto ii = state.world.national_identity_get_identifying_int(niid);
		auto tag = nations::int_to_tag(ii);
		auto prefix = "@" + tag;

		return prefix + text::get_name_as_string(
			state,
			sid.get_capital()
		);
	},
	.cell_definition_string = "thin_cell_name",
	.header_definition_string = "thin_cell_name"
};

inline table::column<dcon::trade_route_id> trade_route_2 = {
	.sortable = true,
	.header = "price_origin",
	.compare = [](sys::state& state, element_base* container, dcon::trade_route_id a, dcon::trade_route_id b) {
		return a.index() < b.index();
	},
	.view = [](sys::state& state, element_base* container, dcon::trade_route_id item) {
		return text::format_money(
			dcon::fatten(state.world, retrieve<dcon::market_id>(state, container))
			.get_price(retrieve<dcon::commodity_id>(state, container))
		);
	}
};

inline table::column<dcon::trade_route_id> trade_route_3 = {
	.sortable = true,
	.header = "price_target",
	.compare = [](sys::state& state, element_base* container, dcon::trade_route_id a, dcon::trade_route_id b) {
		auto local_market = retrieve<dcon::market_id>(state, container);
		int32_t index_a = 0;
		if(local_market == dcon::fatten(state.world, a).get_connected_markets(index_a)) {
			index_a = 1;
		}
		int32_t index_b = 0;
		if(local_market == dcon::fatten(state.world, b).get_connected_markets(index_b)) {
			index_b = 1;
		}

		auto value_a = dcon::fatten(state.world, a).get_connected_markets(index_a).get_price(retrieve<dcon::commodity_id>(state, container));
		auto value_b = dcon::fatten(state.world, b).get_connected_markets(index_b).get_price(retrieve<dcon::commodity_id>(state, container));

		if(value_a != value_b)
			return value_a > value_b;
		else
			return a.index() < b.index();
	},
	.view = [](sys::state& state, element_base* container, dcon::trade_route_id item) {
		auto local_market = retrieve<dcon::market_id>(state, container);
		int32_t index = 0;
		if(local_market == dcon::fatten(state.world, item).get_connected_markets(index)) {
			index = 1;
		}

		return text::format_money(
			dcon::fatten(state.world, item)
			.get_connected_markets(index).get_price(retrieve<dcon::commodity_id>(state, container))
		);
	}
};

inline table::column<dcon::trade_route_id> trade_route_4 = {
	.sortable = true,
	.header = "trade_distance",
	.compare = [](sys::state& state, element_base* container, dcon::trade_route_id a, dcon::trade_route_id b) {
		auto value_a = dcon::fatten(state.world, a).get_distance();
		auto value_b = dcon::fatten(state.world, b).get_distance();

		if(value_a != value_b)
			return value_a > value_b;
		else
			return a.index() < b.index();
	},
	.view = [](sys::state& state, element_base* container, dcon::trade_route_id item) {
		return text::format_float(dcon::fatten(state.world, item).get_distance());
	}
};

inline table::column<dcon::trade_route_id> trade_route_5 = {
	.sortable = true,
	.header = "desired_volume",
	.compare = [](sys::state& state, element_base* container, dcon::trade_route_id a, dcon::trade_route_id b) {
		auto local_market = retrieve<dcon::market_id>(state, container);
		int32_t index_a = 0;
		if(local_market == dcon::fatten(state.world, a).get_connected_markets(index_a)) {
			index_a = 1;
		}
		int32_t index_b = 0;
		if(local_market == dcon::fatten(state.world, b).get_connected_markets(index_b)) {
			index_b = 1;
		}


		auto value_a = dcon::fatten(state.world, a).get_volume(retrieve<dcon::commodity_id>(state, container)) * ((float)index_a - 0.5f);
		auto value_b = dcon::fatten(state.world, b).get_volume(retrieve<dcon::commodity_id>(state, container)) * ((float)index_b - 0.5f);

		if(value_a != value_b)
			return value_a > value_b;
		else
			return a.index() < b.index();
	},
	.view = [](sys::state& state, element_base* container, dcon::trade_route_id item) {
		auto local_market = retrieve<dcon::market_id>(state, container);
		int32_t index = 0;
		if(local_market == dcon::fatten(state.world, item).get_connected_markets(index)) {
			index = 1;
		}

		return text::format_float(dcon::fatten(state.world, item).get_volume(retrieve<dcon::commodity_id>(state, container)) * (float(index) - 0.5f) * 2.f);
	}
};

inline table::column<dcon::trade_route_id> trade_route_6 = {
	.sortable = true,
	.header = "max_throughput",
	.compare = [](sys::state& state, element_base* container, dcon::trade_route_id a, dcon::trade_route_id b) {
		auto value_a = std::min(
			dcon::fatten(state.world, a).get_connected_markets(0).get_max_throughput(),
			dcon::fatten(state.world, a).get_connected_markets(1).get_max_throughput()
		);
		auto value_b = std::min(
			dcon::fatten(state.world, b).get_connected_markets(0).get_max_throughput(),
			dcon::fatten(state.world, b).get_connected_markets(1).get_max_throughput()
		);

		if(value_a != value_b)
			return value_a > value_b;
		else
			return a.index() < b.index();
	},
	.view = [](sys::state& state, element_base* container, dcon::trade_route_id item) {
		return text::format_float(std::min(
			dcon::fatten(state.world, item).get_connected_markets(0).get_max_throughput(),
			dcon::fatten(state.world, item).get_connected_markets(1).get_max_throughput()
		));
	}
};

float trade_route_profit(sys::state& state, dcon::market_id from, dcon::trade_route_id route, dcon::commodity_id c);

inline table::column<dcon::trade_route_id> trade_route_7 = {
	.sortable = true,
	.header = "trade_margin",
	.compare = [](sys::state& state, element_base* container, dcon::trade_route_id a, dcon::trade_route_id b) {
		auto local_market = retrieve<dcon::market_id>(state, container);

		auto value_a = trade_route_profit(state, local_market, a, retrieve<dcon::commodity_id>(state, container));
		auto value_b = trade_route_profit(state, local_market, b, retrieve<dcon::commodity_id>(state, container));

		if(value_a != value_b)
			return value_a > value_b;
		else
			return a.index() < b.index();
	},
	.view = [](sys::state& state, element_base* container, dcon::trade_route_id item) {
		auto local_market = retrieve<dcon::market_id>(state, container);
		return text::format_percentage(trade_route_profit(state, local_market, item, retrieve<dcon::commodity_id>(state, container)));
	}
};

inline void rgo_populate_cell_tt(sys::state& state, ui::element_base* container, text::columnar_layout& contents, dcon::commodity_id id, econ_info::rgo_col_id col) {
	auto p = retrieve<dcon::province_id>(state, container);
	auto n = state.world.province_get_nation_from_province_ownership(p);
	auto si = retrieve<dcon::state_instance_id>(state, container);
	auto m = state.world.state_instance_get_market_from_local_market(si);
	econ_info::populate_rgo_cell_tooltip(state, contents, p, m, n, id, col);
}

inline table::column<dcon::commodity_id> rgo_name = {
	.sortable = true,
	.header = "trade_good_name_header",
	.compare = [](sys::state& state, element_base* container, dcon::commodity_id a, dcon::commodity_id b) {
		auto value_a = text::get_name_as_string(state, dcon::fatten(state.world, a));
		auto value_b = text::get_name_as_string(state, dcon::fatten(state.world, b));
		if(value_a != value_b)
			return value_a > value_b;
		else
			return a.index() < b.index();
	},
	.view = [](sys::state& state, element_base* container, dcon::commodity_id item) {
		std::string padding = item.index() < 10 ? "0" : "";
		std::string description = "@$" + padding + std::to_string(item.index());
		return description + text::get_name_as_string(state, dcon::fatten(state.world, item));
	},
	.update_cell_tooltip = [](sys::state& state, element_base* container, text::columnar_layout& contents, const dcon::commodity_id& id, std::string) {
		rgo_populate_cell_tt(state, container, contents, id, econ_info::rgo_col_id::name);
	},
	.update_header_tooltip = [](sys::state& state, text::columnar_layout& contents, std::string const&) {
		econ_info::populate_rgo_header_tooltip(state, contents, econ_info::rgo_col_id::name);
	},
	.align = text::alignment::left,
	.width_override = 140,
	.cell_definition_string = "thin_cell_name",
	.header_definition_string = "thin_cell_name",
	.has_tooltip = true
};

inline table::column<dcon::commodity_id> rgo_price = {
	.sortable = true,
	.header = "price",
	.compare = [](sys::state& state, element_base* container, dcon::commodity_id a, dcon::commodity_id b) {
		auto si = retrieve<dcon::state_instance_id>(state, container);
		auto m = state.world.state_instance_get_market_from_local_market(si);
		auto av = economy::price(state, m, a);
		auto bv = economy::price(state, m, b);
		if(av != bv)
			return av > bv;
		else
			return a.index() < b.index();
	},
	.view = [](sys::state& state, element_base* container, dcon::commodity_id id) {
		auto si = retrieve<dcon::state_instance_id>(state, container);
		auto m = state.world.state_instance_get_market_from_local_market(si);
		return text::format_money(economy::price(state, m, id));
	},
	.update_cell_tooltip = [](sys::state& state, element_base* container, text::columnar_layout& contents, const dcon::commodity_id& id, std::string) {
		rgo_populate_cell_tt(state, container, contents, id, econ_info::rgo_col_id::price);
	},
	.update_header_tooltip = [](sys::state& state, text::columnar_layout& contents, std::string const&) {
		econ_info::populate_rgo_header_tooltip(state, contents, econ_info::rgo_col_id::price);
	},
	.text_color = [](sys::state& state, element_base* container, const dcon::commodity_id& id) {
		auto si = retrieve<dcon::state_instance_id>(state, container);
		auto m = state.world.state_instance_get_market_from_local_market(si);
		float local_p = economy::price(state, m, id);
		float world_p = economy::price(state, id);
		if(world_p > 0.0001f) {
			float diff = (local_p - world_p) / world_p;
			if(diff > 0.10f) return econ_info::palette::text_overcap;
			if(diff < -0.10f) return econ_info::palette::text_positive;
		}
		return econ_info::palette::text_default;
	},
	.align = text::alignment::right,
	.width_override = 62,
	.has_tooltip = true
};

inline table::column<dcon::commodity_id> rgo_amount = {
	.sortable = true,
	.header = "rgo_output",
	.compare = [](sys::state& state, element_base* container, dcon::commodity_id a, dcon::commodity_id b) {
		auto p = retrieve<dcon::province_id>(state, container);
		auto av = state.world.province_get_rgo_actual_production_per_good(p, a);
		auto bv = state.world.province_get_rgo_actual_production_per_good(p, b);
		if(av != bv)
			return av > bv;
		else
			return a.index() < b.index();
	},
	.view = [](sys::state& state, element_base* container, dcon::commodity_id id) {
		auto p = retrieve<dcon::province_id>(state, container);
		return text::format_float(state.world.province_get_rgo_actual_production_per_good(p, id));
	},
	.update_cell_tooltip = [](sys::state& state, element_base* container, text::columnar_layout& contents, const dcon::commodity_id& id, std::string) {
		rgo_populate_cell_tt(state, container, contents, id, econ_info::rgo_col_id::output);
	},
	.update_header_tooltip = [](sys::state& state, text::columnar_layout& contents, std::string const&) {
		econ_info::populate_rgo_header_tooltip(state, contents, econ_info::rgo_col_id::output);
	},
	.text_color = [](sys::state& state, element_base* container, const dcon::commodity_id& id) {
		auto p = retrieve<dcon::province_id>(state, container);
		float val = state.world.province_get_rgo_actual_production_per_good(p, id);
		return val > 0.001f ? econ_info::palette::text_default : econ_info::palette::text_inactive;
	},
	.align = text::alignment::right,
	.width_override = 58,
	.has_tooltip = true
};

inline table::column<dcon::commodity_id> rgo_profit = {
	.sortable = true,
	.header = "rgo_profit",
	.compare = [](sys::state& state, element_base* container, dcon::commodity_id a, dcon::commodity_id b) {
		auto p = retrieve<dcon::province_id>(state, container);
		auto av = state.world.province_get_rgo_profit_per_good(p, a);
		auto bv = state.world.province_get_rgo_profit_per_good(p, b);
		if(av != bv)
			return av > bv;
		else
			return a.index() < b.index();
	},
	.view = [](sys::state& state, element_base* container, dcon::commodity_id id) {
		auto p = retrieve<dcon::province_id>(state, container);
		return text::format_money(state.world.province_get_rgo_profit_per_good(p, id));
	},
	.update_cell_tooltip = [](sys::state& state, element_base* container, text::columnar_layout& contents, const dcon::commodity_id& id, std::string) {
		rgo_populate_cell_tt(state, container, contents, id, econ_info::rgo_col_id::gross_revenue);
	},
	.update_header_tooltip = [](sys::state& state, text::columnar_layout& contents, std::string const&) {
		econ_info::populate_rgo_header_tooltip(state, contents, econ_info::rgo_col_id::gross_revenue);
	},
	.text_color = [](sys::state& state, element_base* container, const dcon::commodity_id& id) {
		auto p = retrieve<dcon::province_id>(state, container);
		float val = state.world.province_get_rgo_profit_per_good(p, id);
		return val > 0.001f ? econ_info::palette::text_positive : econ_info::palette::text_inactive;
	},
	.align = text::alignment::right,
	.width_override = 66,
	.has_tooltip = true
};

inline table::column<dcon::commodity_id> rgo_expected_profit = {
	.sortable = true,
	.header = "rgo_expected_profit",
	.compare = [](sys::state& state, element_base* container, dcon::commodity_id a, dcon::commodity_id b) {
		auto p = retrieve<dcon::province_id>(state, container);
		auto n = state.world.province_get_nation_from_province_ownership(p);
		auto si = retrieve<dcon::state_instance_id>(state, container);
		auto m = state.world.state_instance_get_market_from_local_market(si);
		auto av = economy::rgo_expected_worker_norm_profit(state, p, m, n, a);
		auto bv = economy::rgo_expected_worker_norm_profit(state, p, m, n, b);
		if(av != bv)
			return av > bv;
		else
			return a.index() < b.index();
	},
	.view = [](sys::state& state, element_base* container, dcon::commodity_id id) {
		auto p = retrieve<dcon::province_id>(state, container);
		auto n = state.world.province_get_nation_from_province_ownership(p);
		auto si = retrieve<dcon::state_instance_id>(state, container);
		auto m = state.world.state_instance_get_market_from_local_market(si);
		return text::format_money(econ_info::compute_rgo_expected_profit_per_size(state, p, m, n, id));
	},
	.update_cell_tooltip = [](sys::state& state, element_base* container, text::columnar_layout& contents, const dcon::commodity_id& id, std::string) {
		rgo_populate_cell_tt(state, container, contents, id, econ_info::rgo_col_id::expected_per_size);
	},
	.update_header_tooltip = [](sys::state& state, text::columnar_layout& contents, std::string const&) {
		econ_info::populate_rgo_header_tooltip(state, contents, econ_info::rgo_col_id::expected_per_size);
	},
	.text_color = [](sys::state& state, element_base* container, const dcon::commodity_id& id) {
		auto p = retrieve<dcon::province_id>(state, container);
		auto n = state.world.province_get_nation_from_province_ownership(p);
		auto si = retrieve<dcon::state_instance_id>(state, container);
		auto m = state.world.state_instance_get_market_from_local_market(si);
		float max_emp = economy::rgo_max_employment(state, n, p, id);
		if(max_emp <= 0.f) return econ_info::palette::text_inactive;
		float expected_v = econ_info::compute_rgo_expected_profit_per_size(state, p, m, n, id);
		float desired_v = econ_info::compute_rgo_desired_profit_per_size(state, p, m, n);
		return expected_v >= desired_v ? econ_info::palette::text_positive : econ_info::palette::text_negative;
	},
	.align = text::alignment::right,
	.width_override = 66,
	.has_tooltip = true
};

inline table::column<dcon::commodity_id> rgo_desired_profit = {
	.sortable = true,
	.header = "rgo_desired_profit",
	.compare = [](sys::state& state, element_base* container, dcon::commodity_id a, dcon::commodity_id b) {
		// Desired hiring threshold is identical across all RGO goods in a province;
		// keep deterministic commodity index order on ties.
		return a.index() < b.index();
	},
	.view = [](sys::state& state, element_base* container, dcon::commodity_id) {
		auto p = retrieve<dcon::province_id>(state, container);
		auto n = state.world.province_get_nation_from_province_ownership(p);
		auto si = retrieve<dcon::state_instance_id>(state, container);
		auto m = state.world.state_instance_get_market_from_local_market(si);
		return text::format_money(econ_info::compute_rgo_desired_profit_per_size(state, p, m, n));
	},
	.update_cell_tooltip = [](sys::state& state, element_base* container, text::columnar_layout& contents, const dcon::commodity_id& id, std::string) {
		rgo_populate_cell_tt(state, container, contents, id, econ_info::rgo_col_id::desired_min);
	},
	.update_header_tooltip = [](sys::state& state, text::columnar_layout& contents, std::string const&) {
		econ_info::populate_rgo_header_tooltip(state, contents, econ_info::rgo_col_id::desired_min);
	},
	.text_color = [](sys::state&, element_base*, const dcon::commodity_id&) {
		return econ_info::palette::text_gold;
	},
	.align = text::alignment::right,
	.width_override = 62,
	.has_tooltip = true
};

inline table::column<dcon::commodity_id> rgo_employment = {
	.sortable = true,
	.header = "rgo_employment",
	.compare = [](sys::state& state, element_base* container, dcon::commodity_id a, dcon::commodity_id b) {
		auto p = retrieve<dcon::province_id>(state, container);
		auto av = state.world.province_get_rgo_employment_per_good(p, a);
		auto bv = state.world.province_get_rgo_employment_per_good(p, b);
		if(av != bv)
			return av > bv;
		else
			return a.index() < b.index();
	},
	.view = [](sys::state& state, element_base* container, dcon::commodity_id id) {
		auto p = retrieve<dcon::province_id>(state, container);
		return text::format_wholenum(int32_t(state.world.province_get_rgo_employment_per_good(p, id)));
	},
	.update_cell_tooltip = [](sys::state& state, element_base* container, text::columnar_layout& contents, const dcon::commodity_id& id, std::string) {
		rgo_populate_cell_tt(state, container, contents, id, econ_info::rgo_col_id::employment_actual);
	},
	.update_header_tooltip = [](sys::state& state, text::columnar_layout& contents, std::string const&) {
		econ_info::populate_rgo_header_tooltip(state, contents, econ_info::rgo_col_id::employment_actual);
	},
	.text_color = [](sys::state& state, element_base* container, const dcon::commodity_id& id) {
		auto p = retrieve<dcon::province_id>(state, container);
		float val = state.world.province_get_rgo_employment_per_good(p, id);
		return val > 0.5f ? econ_info::palette::text_default : econ_info::palette::text_inactive;
	},
	.align = text::alignment::right,
	.width_override = 64,
	.has_tooltip = true
};

inline table::column<dcon::commodity_id> rgo_max_employment = {
	.sortable = true,
	.header = "rgo_max_employment",
	.compare = [](sys::state& state, element_base* container, dcon::commodity_id a, dcon::commodity_id b) {
		auto p = retrieve<dcon::province_id>(state, container);
		auto n = state.world.province_get_nation_from_province_ownership(p);
		auto av = economy::rgo_max_employment(state, n, p, a);
		auto bv = economy::rgo_max_employment(state, n, p, b);
		if(av != bv)
			return av > bv;
		else
			return a.index() < b.index();
	},
	.view = [](sys::state& state, element_base* container, dcon::commodity_id id) {
		auto p = retrieve<dcon::province_id>(state, container);
		auto n = state.world.province_get_nation_from_province_ownership(p);
		return text::format_wholenum(int32_t(economy::rgo_max_employment(state, n, p, id)));
	},
	.update_cell_tooltip = [](sys::state& state, element_base* container, text::columnar_layout& contents, const dcon::commodity_id& id, std::string) {
		rgo_populate_cell_tt(state, container, contents, id, econ_info::rgo_col_id::employment_max);
	},
	.update_header_tooltip = [](sys::state& state, text::columnar_layout& contents, std::string const&) {
		econ_info::populate_rgo_header_tooltip(state, contents, econ_info::rgo_col_id::employment_max);
	},
	.text_color = [](sys::state& state, element_base* container, const dcon::commodity_id& id) {
		auto p = retrieve<dcon::province_id>(state, container);
		auto n = state.world.province_get_nation_from_province_ownership(p);
		float val = economy::rgo_max_employment(state, n, p, id);
		return val > 0.5f ? econ_info::palette::text_default : econ_info::palette::text_inactive;
	},
	.align = text::alignment::right,
	.width_override = 64,
	.has_tooltip = true
};

inline table::column<dcon::commodity_id> rgo_saturation = {
	.sortable = true,
	.header = "rgo_saturation",
	.compare = [](sys::state& state, element_base* container, dcon::commodity_id a, dcon::commodity_id b) {
		auto p = retrieve<dcon::province_id>(state, container);
		auto n = state.world.province_get_nation_from_province_ownership(p);
		auto ae = economy::rgo_max_employment(state, n, p, a);
		auto be = economy::rgo_max_employment(state, n, p, b);
		auto av = state.world.province_get_rgo_employment_per_good(p, a);
		auto bv = state.world.province_get_rgo_employment_per_good(p, b);
		auto ar = ae > 0.f ? av / ae : 0.f;
		auto br = be > 0.f ? bv / be : 0.f;
		if(ar != br)
			return ar > br;
		else
			return a.index() < b.index();
	},
	.view = [](sys::state& state, element_base* container, dcon::commodity_id id) {
		auto p = retrieve<dcon::province_id>(state, container);
		auto n = state.world.province_get_nation_from_province_ownership(p);
		auto e = economy::rgo_max_employment(state, n, p, id);
		auto v = state.world.province_get_rgo_employment_per_good(p, id);
		auto r = e > 0.f ? v / e : 0.f;
		return text::format_percentage(r);
	},
	.update_cell_tooltip = [](sys::state& state, element_base* container, text::columnar_layout& contents, const dcon::commodity_id& id, std::string) {
		rgo_populate_cell_tt(state, container, contents, id, econ_info::rgo_col_id::utilization_pct);
	},
	.update_header_tooltip = [](sys::state& state, text::columnar_layout& contents, std::string const&) {
		econ_info::populate_rgo_header_tooltip(state, contents, econ_info::rgo_col_id::utilization_pct);
	},
	.text_color = [](sys::state& state, element_base* container, const dcon::commodity_id& id) {
		auto p = retrieve<dcon::province_id>(state, container);
		auto n = state.world.province_get_nation_from_province_ownership(p);
		float e = economy::rgo_max_employment(state, n, p, id);
		float v = state.world.province_get_rgo_employment_per_good(p, id);
		if(e <= 0.f || v <= 0.f) return econ_info::palette::text_inactive;
		float r = v / e;
		if(r > 1.001f) return econ_info::palette::text_overcap;
		if(r >= 0.80f) return econ_info::palette::text_positive;
		return econ_info::palette::text_gold;
	},
	.bar_ratio = [](sys::state& state, element_base* container, const dcon::commodity_id& id) {
		auto p = retrieve<dcon::province_id>(state, container);
		auto n = state.world.province_get_nation_from_province_ownership(p);
		float e = economy::rgo_max_employment(state, n, p, id);
		float v = state.world.province_get_rgo_employment_per_good(p, id);
		return e > 0.f ? (v / e) : 0.f;
	},
	.bar_color = [](sys::state& state, element_base* container, const dcon::commodity_id& id) {
		auto p = retrieve<dcon::province_id>(state, container);
		auto n = state.world.province_get_nation_from_province_ownership(p);
		float e = economy::rgo_max_employment(state, n, p, id);
		float v = state.world.province_get_rgo_employment_per_good(p, id);
		float r = e > 0.f ? (v / e) : 0.f;
		if(r > 1.001f) return econ_info::palette::overcap_bar;
		if(r >= 0.80f) return econ_info::palette::positive_bar;
		if(r > 0.001f) return econ_info::palette::gold_bar;
		return econ_info::palette::neutral_bar;
	},
	.bar_overcap_marker = true,
	.align = text::alignment::right,
	.width_override = 68,
	.has_tooltip = true
};

struct province_economy_toggle_signal { };

class deportation_campaign_selection_status : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		size_t source_count = 0;
		size_t dest_count = state.deportation_draft_destinations_ui.size();
		bool any_running = false;
		for(auto const& c : state.deportation_campaigns) {
			if(c.owner != state.local_player_nation)
				continue;
			source_count += c.source_provinces.size();
			dest_count += c.destination_provinces.size();
			if(c.active && c.remaining_people > 0 && c.daily_rate > 0 && c.culture
					&& !c.source_provinces.empty() && !c.destination_provinces.empty())
				any_running = true;
		}
		auto text_line = text::produce_simple_string(state, "DEPORTATION_SOURCES_COUNT") + ": " + std::to_string(source_count)
			+ " | " + text::produce_simple_string(state, "DEPORTATION_DESTS_COUNT") + ": " + std::to_string(dest_count)
			+ " | " + text::produce_simple_string(state, any_running ? "DEPORTATION_STATUS_RUNNING" : "DEPORTATION_STATUS_WAITING");
		set_text(state, text_line);
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t, int32_t, text::columnar_layout& contents) noexcept override {
		std::vector<dcon::province_id> all_sources;
		std::vector<dcon::province_id> all_dests;
		for(auto const& c : state.deportation_campaigns) {
			if(c.owner != state.local_player_nation)
				continue;
			for(auto sp : c.source_provinces) {
				if(std::find(all_sources.begin(), all_sources.end(), sp) == all_sources.end())
					all_sources.push_back(sp);
			}
			for(auto dp : c.destination_provinces) {
				if(std::find(all_dests.begin(), all_dests.end(), dp) == all_dests.end())
					all_dests.push_back(dp);
			}
		}
		{
			auto box = text::open_layout_box(contents);
			text::add_to_layout_box(state, contents, box, text::produce_simple_string(state, "DEPORTATION_SOURCES_LIST") + ":", text::text_color::gold);
			text::close_layout_box(contents, box);
		}
		if(all_sources.empty()) {
			text::add_line(state, contents, "DEPORTATION_NONE");
		} else {
			for(auto sp : all_sources) {
				auto box = text::open_layout_box(contents);
				text::add_to_layout_box(state, contents, box, std::string("- ") + text::produce_simple_string(state, state.world.province_get_name(sp)));
				text::close_layout_box(contents, box);
			}
		}
		text::add_line_break_to_layout(state, contents);
		{
			auto box = text::open_layout_box(contents);
			text::add_to_layout_box(state, contents, box, text::produce_simple_string(state, "DEPORTATION_DESTS_LIST") + ":", text::text_color::gold);
			text::close_layout_box(contents, box);
		}
		if(all_dests.empty() && state.deportation_draft_destinations_ui.empty()) {
			text::add_line(state, contents, "DEPORTATION_NONE");
		} else {
			for(auto dp : all_dests) {
				auto box = text::open_layout_box(contents);
				text::add_to_layout_box(state, contents, box, std::string("- ") + text::produce_simple_string(state, state.world.province_get_name(dp)));
				text::close_layout_box(contents, box);
			}
			auto pending_tag = text::produce_simple_string(state, "DEPORTATION_PENDING_TAG");
			for(auto dp : state.deportation_draft_destinations_ui) {
				if(std::find(all_dests.begin(), all_dests.end(), dp) != all_dests.end())
					continue;
				auto box = text::open_layout_box(contents);
				text::add_to_layout_box(state, contents, box, std::string("- ") + text::produce_simple_string(state, state.world.province_get_name(dp)) + " (" + pending_tag + ")");
				text::close_layout_box(contents, box);
			}
		}
	}
};

class deportation_slider_value_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto source_state = deportation_active_source_state(state, province);
		auto campaign = deportation_find_campaign_for_state(state, source_state);
		auto name = state.to_string_view(base_data.name);
		if(name == "campaign_daily_value_native") {
			set_text(state, std::to_string(campaign ? campaign->daily_rate : 0));
		} else if(name == "campaign_remaining_value_native") {
			set_text(state, std::to_string(campaign ? campaign->remaining_people : 0));
		} else if(name == "campaign_pop_type_value_native") {
			if(campaign && campaign->pop_type)
				set_text(state, text::produce_simple_string(state, state.world.pop_type_get_name(campaign->pop_type)));
			else
				set_text(state, text::produce_simple_string(state, "DEPORTATION_ALL_FILTER"));
		} else if(name == "campaign_religion_value_native") {
			if(campaign && campaign->religion)
				set_text(state, text::produce_simple_string(state, state.world.religion_get_name(campaign->religion)));
			else
				set_text(state, text::produce_simple_string(state, "DEPORTATION_ALL_FILTER"));
		} else {
			if(campaign && campaign->culture)
				set_text(state, text::produce_simple_string(state, state.world.culture_get_name(campaign->culture)));
			else
				set_text(state, "-");
		}
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t, int32_t, text::columnar_layout& contents) noexcept override {
		auto name = state.to_string_view(base_data.name);
		if(name == "campaign_daily_value_native") {
			text::add_line(state, contents, "DEPORTATION_DAILY_TOOLTIP");
			text::add_line(state, contents, "DEPORTATION_DAILY_MAX_HINT");
		} else if(name == "campaign_remaining_value_native") {
			text::add_line(state, contents, "DEPORTATION_REMAINING_TOOLTIP");
		} else if(name == "campaign_pop_type_value_native") {
			text::add_line(state, contents, "DEPORTATION_POP_TYPE_TOOLTIP");
		} else if(name == "campaign_religion_value_native") {
			text::add_line(state, contents, "DEPORTATION_RELIGION_TOOLTIP");
		} else {
			text::add_line(state, contents, "DEPORTATION_CULTURE_TOOLTIP");
		}
		auto box = text::open_layout_box(contents);
		text::add_to_layout_box(state, contents, box, get_text(state));
		text::close_layout_box(contents, box);
	}
};

class deportation_category_button : public button_element_base {
private:
	uint8_t get_category(sys::state& state) const noexcept {
		auto name = state.to_string_view(base_data.name);
		if(name == "deportation_category_accepted_native")
			return 1;
		if(name == "deportation_category_nonaccepted_native")
			return 2;
		return 0;
	}
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		if(deportation_get_province_mode(state, province) != deportation_province_mode::source) {
			disabled = true;
			return;
		}
		auto source_state = deportation_active_source_state(state, province);
		auto category = get_category(state);
		disabled = deportation_cultures_for_state(state, source_state, category).empty();
	}
	void button_action(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		if(deportation_get_province_mode(state, province) != deportation_province_mode::source)
			return;
		auto source_state = deportation_active_source_state(state, province);
		auto category = get_category(state);
		state.deportation_culture_category = category;
		auto cultures = deportation_cultures_for_state(state, source_state, category);
		if(!cultures.empty() && state.local_player_nation && source_state
				&& command::can_configure_deportation_campaign(state, state.local_player_nation, source_state,
					command::deportation_config_action::set_culture, {}, cultures.front(), 0)) {
			command::configure_deportation_campaign(state, state.local_player_nation, source_state,
				command::deportation_config_action::set_culture, {}, cultures.front(), 0);
		}
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t, int32_t, text::columnar_layout& contents) noexcept override {
		auto category = get_category(state);
		if(category == 0)
			text::add_line(state, contents, "deportation_category_primary_native_tooltip");
		else if(category == 1)
			text::add_line(state, contents, "deportation_category_accepted_native_tooltip");
		else
			text::add_line(state, contents, "deportation_category_nonaccepted_native_tooltip");
	}
};

class deportation_campaign_state_context : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		if(province) {
			auto sd = state.world.province_get_state_from_abstract_state_membership(province);
			auto prov_name = text::produce_simple_string(state, state.world.province_get_name(province));
			auto state_name = sd ? text::produce_simple_string(state, state.world.state_definition_get_name(sd)) : std::string("-");
			set_text(state, prov_name + " (" + state_name + ")");
		} else {
			set_text(state, "-");
		}
	}
};

class deportation_received_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto received = deportation_get_received_count(state, province);
		set_text(state, text::produce_simple_string(state, "DEPORTATION_RECEIVED_COUNT") + ": " + std::to_string(received));
	}
};

class deportation_campaign_close_button : public button_element_base {
public:
	void render(sys::state&, int32_t, int32_t) noexcept override {
		// Use the built-in red X circle from the panel background texture.
	}
	void button_action(sys::state& state) noexcept override {
		if(parent)
			parent->set_visible(state, false);
	}
};

enum class deportation_tab : uint8_t {
	deportations = 0,
	movement_control = 1,
	crime_control = 2
};

inline void add_deportation_cost_tooltip(sys::state& state, text::columnar_layout& contents, demographics::deportation_estimate const& e, sys::deportation_campaign const* campaign) {
	text::add_line(state, contents, "DEPORTATION_COST_HEADER");
	text::add_line(state, contents, "DEPORTATION_COST_MONEY_DAILY", text::variable_type::x, text::format_float(e.daily_money, 0));
	text::add_line(state, contents, "DEPORTATION_COST_MONEY_TOTAL", text::variable_type::x, text::format_float(e.total_money + e.admin_fee, 0));
	if(e.admin_fee_pending)
		text::add_line(state, contents, "DEPORTATION_COST_ADMIN", text::variable_type::x, text::format_float(e.admin_fee, 0));
	text::add_line(state, contents, "DEPORTATION_COST_INFAMY_TOTAL", text::variable_type::x, text::format_float(e.total_infamy, 2));
	text::add_line(state, contents, "DEPORTATION_COST_CONSCIOUSNESS");
	text::add_line(state, contents, "DEPORTATION_COST_MILITANCY_SOURCE");
	text::add_line(state, contents, "DEPORTATION_COST_MILITANCY_DEST");
	text::add_line(state, contents, "DEPORTATION_COST_RULING_PARTY");
	if(e.transport_days_max > 0) {
		text::add_line(state, contents, "DEPORTATION_COST_TRANSPORT_DAYS",
			text::variable_type::x, e.transport_days_min,
			text::variable_type::y, e.transport_days_max);
		text::add_line(state, contents, "DEPORTATION_COST_MORTALITY", text::variable_type::x, text::format_float(e.expected_deaths_total, 0));
	}
	if(!e.has_sources)
		text::add_line(state, contents, "DEPORTATION_COST_NO_SOURCE");
	text::add_line(state, contents, "DEPORTATION_COST_WORKFORCE", text::variable_type::x, text::format_float(e.workforce_loss_percent, 1));
	if(e.condemnation_events_remaining > 0)
		text::add_line(state, contents, "DEPORTATION_COST_CONDEMNATION", text::variable_type::x, e.condemnation_events_remaining);
	if(e.in_transit_people > 0)
		text::add_line(state, contents, "DEPORTATION_COST_IN_TRANSIT", text::variable_type::x, e.in_transit_people);
	if(campaign && campaign->stalled_no_funds)
		text::add_line(state, contents, "DEPORTATION_COST_NO_FUNDS");
	else if(!e.has_funds_today)
		text::add_line(state, contents, e.admin_fee_pending ? "DEPORTATION_COST_NO_ADMIN_FUNDS" : "DEPORTATION_COST_NO_FUNDS");
	if(!e.has_destinations)
		text::add_line(state, contents, "DEPORTATION_COST_NO_DEST");
	if(!e.has_valid_pops)
		text::add_line(state, contents, "DEPORTATION_COST_NO_POPS");
}

class deportation_cost_info_text : public button_element_base {
public:
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto sd = deportation_active_source_state(state, province);
		auto const* campaign = deportation_find_campaign_for_state(state, sd);
		if(!campaign) {
			text::add_line(state, contents, "DEPORTATION_COST_NO_CAMPAIGN");
			return;
		}
		auto e = demographics::estimate_deportation_campaign(state, *campaign);
		add_deportation_cost_tooltip(state, contents, e, campaign);
	}
	void button_action(sys::state& state) noexcept override { }
};

class deportation_filter_checkbox : public checkbox_button {
public:
	bool is_rebel = false;
	bool is_active(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto sd = deportation_active_source_state(state, province);
		auto const* campaign = deportation_find_campaign_for_state(state, sd);
		if(!campaign)
			return false;
		return is_rebel ? campaign->only_rebel_members : campaign->only_nationalist_members;
	}
	void button_action(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto sd = deportation_active_source_state(state, province);
		if(!sd)
			return;
		auto const* campaign = deportation_find_campaign_for_state(state, sd);
		bool next = campaign ? !(is_rebel ? campaign->only_rebel_members : campaign->only_nationalist_members) : true;
		auto act = is_rebel ? command::deportation_config_action::set_only_rebel : command::deportation_config_action::set_only_nationalist;
		command::configure_deportation_campaign(state, state.local_player_nation, sd, act, {}, {}, next ? 1 : 0);
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "DEPORTATION_ONLY_ORGS_TOOLTIP");
	}
};

inline void movement_sync_draft(sys::state& state, dcon::province_id province) {
	if(state.movement_control_draft_province_ui != province) {
		state.movement_control_draft_province_ui = province;
		state.movement_control_draft_pending_ui = false;
	}
	auto const* c = demographics::find_movement_control(state, province);
	uint8_t active = c ? c->policy : uint8_t(sys::movement_policy::none);
	if(state.movement_control_draft_pending_ui && state.movement_control_draft_policy_ui == active)
		state.movement_control_draft_pending_ui = false;
	if(!state.movement_control_draft_pending_ui)
		state.movement_control_draft_policy_ui = active;
}

inline bool movement_control_usable(sys::state& state, dcon::province_id province) noexcept {
	auto owner = state.world.province_get_nation_from_province_ownership(province);
	return demographics::movement_control_in_domain(state, state.local_player_nation, owner)
		&& !bool(state.world.province_get_rebel_faction_from_province_rebel_control(province));
}

inline bool movement_exemptions_editable(sys::state& state, dcon::province_id province) noexcept {
	movement_sync_draft(state, province);
	if(!movement_control_usable(state, province) || state.movement_control_draft_pending_ui)
		return false;
	auto const* c = demographics::find_movement_control(state, province);
	return c && c->policy != uint8_t(sys::movement_policy::none) && c->policy != uint8_t(sys::movement_policy::lockdown);
}

inline void add_movement_exempt_tooltip(sys::state& state, text::columnar_layout& contents, dcon::province_id province) noexcept {
	movement_sync_draft(state, province);
	if(!movement_control_usable(state, province)) {
		text::add_line(state, contents, "MOVEMENT_NOT_DOMAIN");
		return;
	}
	auto const* c = demographics::find_movement_control(state, province);
	if(state.movement_control_draft_pending_ui) {
		text::add_line(state, contents, "MOVEMENT_EXEMPT_PENDING");
		return;
	}
	if(!c || c->policy == uint8_t(sys::movement_policy::none)) {
		text::add_line(state, contents, "MOVEMENT_EXEMPT_NO_CONTROL");
		return;
	}
	if(c->policy == uint8_t(sys::movement_policy::lockdown)) {
		text::add_line(state, contents, "MOVEMENT_EXEMPT_LOCKDOWN");
	}
}

class movement_policy_button : public button_element_base {
public:
	sys::movement_policy target = sys::movement_policy::none;
	dcon::gfx_object_id default_image;
	void on_create(sys::state& state) noexcept override {
		button_element_base::on_create(state);
		default_image = base_data.data.button.button_image;
	}
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		movement_sync_draft(state, province);
		disabled = !movement_control_usable(state, province);
		uint8_t shown = state.movement_control_draft_pending_ui
			? state.movement_control_draft_policy_ui
			: ([] (sys::state& s, dcon::province_id p) {
				auto const* ctrl = demographics::find_movement_control(s, p);
				return ctrl ? ctrl->policy : uint8_t(sys::movement_policy::none);
			})(state, province);
		bool selected = shown == uint8_t(target);
		frame = selected ? 1 : 0;
		if(state.deportation_active_button_gfx_ui)
			base_data.data.button.button_image = selected ? state.deportation_active_button_gfx_ui : default_image;
	}
	void button_action(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		movement_sync_draft(state, province);
		if(!movement_control_usable(state, province))
			return;
		state.movement_control_draft_policy_ui = uint8_t(target);
		auto const* c = demographics::find_movement_control(state, province);
		uint8_t active = c ? c->policy : uint8_t(sys::movement_policy::none);
		state.movement_control_draft_pending_ui = (state.movement_control_draft_policy_ui != active);
		if(parent)
			parent->impl_on_update(state);
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		if(target == sys::movement_policy::none)
			text::add_line(state, contents, "MOVEMENT_POLICY_NONE_TOOLTIP");
		else if(target == sys::movement_policy::curfew)
			text::add_line(state, contents, "MOVEMENT_POLICY_CURFEW_TOOLTIP");
		else if(target == sys::movement_policy::quarantine)
			text::add_line(state, contents, "MOVEMENT_POLICY_QUARANTINE_TOOLTIP");
		else
			text::add_line(state, contents, "MOVEMENT_POLICY_LOCKDOWN_TOOLTIP");
	}
};

class movement_start_button : public button_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		movement_sync_draft(state, province);
		disabled = !state.local_player_nation || !movement_control_usable(state, province)
			|| !state.movement_control_draft_pending_ui
			|| !command::can_configure_movement_control(state, state.local_player_nation, province,
				command::movement_control_action::set_policy, int32_t(state.movement_control_draft_policy_ui));
	}
	void button_action(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		movement_sync_draft(state, province);
		if(!state.local_player_nation || !movement_control_usable(state, province) || !state.movement_control_draft_pending_ui)
			return;
		uint8_t target = state.movement_control_draft_policy_ui;
		if(command::can_configure_movement_control(state, state.local_player_nation, province,
				command::movement_control_action::set_policy, int32_t(target))) {
			command::configure_movement_control(state, state.local_player_nation, province,
				command::movement_control_action::set_policy, int32_t(target));
		}
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		movement_sync_draft(state, province);
		if(!movement_control_usable(state, province)) {
			auto owner = state.world.province_get_nation_from_province_ownership(province);
			text::add_line(state, contents, demographics::movement_control_in_domain(state, state.local_player_nation, owner)
				? "MOVEMENT_START_REBEL" : "MOVEMENT_START_NOT_DOMAIN");
			return;
		}
		if(!state.movement_control_draft_pending_ui) {
			text::add_line(state, contents, "MOVEMENT_START_ALREADY_ACTIVE");
			return;
		}
		uint8_t target = state.movement_control_draft_policy_ui;
		if(target == uint8_t(sys::movement_policy::none)) {
			text::add_line(state, contents, "MOVEMENT_START_HEADER");
			text::add_line(state, contents, "MOVEMENT_START_NONE");
			return;
		}
		text::add_line(state, contents, "MOVEMENT_START_HEADER");
		if(target == uint8_t(sys::movement_policy::curfew))
			text::add_line(state, contents, "MOVEMENT_POLICY_CURFEW_TOOLTIP");
		else if(target == uint8_t(sys::movement_policy::quarantine))
			text::add_line(state, contents, "MOVEMENT_POLICY_QUARANTINE_TOOLTIP");
		else
			text::add_line(state, contents, "MOVEMENT_POLICY_LOCKDOWN_TOOLTIP");
		text::add_line(state, contents, "MOVEMENT_START_EXEMPT_NOTE");
	}
};

class movement_status_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto owner = state.world.province_get_nation_from_province_ownership(province);
		if(!demographics::movement_control_in_domain(state, state.local_player_nation, owner)) {
			set_text(state, text::produce_simple_string(state, "MOVEMENT_NOT_DOMAIN"));
			return;
		}
		movement_sync_draft(state, province);
		if(state.movement_control_draft_pending_ui) {
			set_text(state, text::produce_simple_string(state, "MOVEMENT_STATUS_PENDING"));
			return;
		}
		auto const* c = demographics::find_movement_control(state, province);
		auto policy = c ? sys::movement_policy(c->policy) : sys::movement_policy::none;
		if(policy == sys::movement_policy::curfew)
			set_text(state, text::produce_simple_string(state, "MOVEMENT_STATUS_CURFEW"));
		else if(policy == sys::movement_policy::quarantine)
			set_text(state, text::produce_simple_string(state, "MOVEMENT_STATUS_QUARANTINE"));
		else if(policy == sys::movement_policy::lockdown)
			set_text(state, text::produce_simple_string(state, "MOVEMENT_STATUS_LOCKDOWN"));
		else
			set_text(state, text::produce_simple_string(state, "MOVEMENT_STATUS_NONE"));
	}
};

class movement_filter_value_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto const* c = demographics::find_movement_control(state, province);
		auto name = state.to_string_view(base_data.name);
		if(!c) {
			set_text(state, name == "movement_mil_value_native" ? "-" : text::produce_simple_string(state, "MOVEMENT_ANY"));
			return;
		}
		if(name == "movement_mil_value_native") {
			set_text(state, c->exempt_militancy == 0 ? "-" : (">" + std::to_string(c->exempt_militancy)));
		} else if(name == "movement_culture_value_native") {
			set_text(state, c->exempt_culture ? text::produce_simple_string(state, state.world.culture_get_name(c->exempt_culture)) : text::produce_simple_string(state, "MOVEMENT_ANY"));
		} else if(name == "movement_religion_value_native") {
			set_text(state, c->exempt_religion ? text::produce_simple_string(state, state.world.religion_get_name(c->exempt_religion)) : text::produce_simple_string(state, "MOVEMENT_ANY"));
		}
	}
};

class movement_exempt_checkbox : public checkbox_button {
public:
	bool is_rebel = false;
	bool is_active(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto const* c = demographics::find_movement_control(state, province);
		if(!c)
			return false;
		return is_rebel ? c->exempt_rebel : c->exempt_nationalist;
	}
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		disabled = !state.local_player_nation || !movement_exemptions_editable(state, province);
		checkbox_button::on_update(state);
	}
	void button_action(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		if(!state.local_player_nation || !movement_exemptions_editable(state, province))
			return;
		auto const* c = demographics::find_movement_control(state, province);
		if(!c)
			return;
		bool next = !(is_rebel ? c->exempt_rebel : c->exempt_nationalist);
		auto act = is_rebel ? command::movement_control_action::toggle_exempt_rebel : command::movement_control_action::toggle_exempt_nationalist;
		command::configure_movement_control(state, state.local_player_nation, province, act, next ? 1 : 0);
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return tooltip_behavior::variable_tooltip;
	}
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		add_movement_exempt_tooltip(state, contents, province);
		if(!movement_exemptions_editable(state, province))
			return;
		text::add_line(state, contents, is_rebel ? "MOVEMENT_EXEMPT_REBEL_TOOLTIP" : "MOVEMENT_EXEMPT_NATIONALIST_TOOLTIP");
	}
};

class movement_clear_button : public button_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		movement_sync_draft(state, province);
		disabled = !state.local_player_nation || !movement_control_usable(state, province)
			|| (!demographics::find_movement_control(state, province) && !state.movement_control_draft_pending_ui);
	}
	void button_action(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		if(!state.local_player_nation || !movement_control_usable(state, province))
			return;
		command::configure_movement_control(state, state.local_player_nation, province, command::movement_control_action::clear_control, 0);
		state.movement_control_draft_policy_ui = uint8_t(sys::movement_policy::none);
		state.movement_control_draft_pending_ui = false;
	}
};

class crime_current_name_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto owner = state.world.province_get_nation_from_province_ownership(province);
		if(!demographics::movement_control_in_domain(state, state.local_player_nation, owner)) {
			set_text(state, text::produce_simple_string(state, "CRIME_NOT_DOMAIN"));
			return;
		}
		auto crime = state.world.province_get_crime(province);
		if(!crime) {
			set_text(state, text::produce_simple_string(state, "CRIME_NONE"));
		} else {
			set_text(state, text::produce_simple_string(state, state.culture_definitions.crimes[crime].name));
		}
	}
};

class crime_fighting_percent_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		float pct = province::crime_fighting_efficiency(state, province) * 100.0f;
		set_text(state, text::format_float(pct, 1) + "%");
	}
};

class crime_admin_share_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		float pct = demographics::province_bureaucrat_share(state, province) * 100.0f;
		set_text(state, text::format_float(pct, 2) + "% / 2.0%");
	}
};

class crime_admin_level_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto const* entry = demographics::find_crime_control(state, province);
		int32_t lvl = entry ? entry->admin_level : 0;
		set_text(state, std::to_string(lvl) + "/10 (+" + std::to_string(lvl * 2) + "%)");
	}
};

class crime_invest_button : public button_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		disabled = !command::can_perform_public_safety_action(state, state.local_player_nation, province, command::public_safety_action::invest_admin, {});
	}
	void button_action(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		command::perform_public_safety_action(state, state.local_player_nation, province, command::public_safety_action::invest_admin, {});
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override { return tooltip_behavior::variable_tooltip; }
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto const* entry = demographics::find_crime_control(state, province);
		int32_t lvl = entry ? entry->admin_level : 0;
		text::add_line(state, contents, "CRIME_INVEST_STORY");
		if(entry && entry->admin_invest_cooldown_days > 0) {
			text::add_line(state, contents, "CRIME_INVEST_COOLDOWN", text::variable_type::x, int32_t(entry->admin_invest_cooldown_days));
			return;
		}
		if(lvl >= sys::public_safety_balance::admin_level_max) {
			text::add_line(state, contents, "COMMON_MAX_LEVEL");
			return;
		}
		float cost = sys::public_safety_balance::admin_cost_base * float(lvl + 1);
		text::add_line(state, contents, "CRIME_INVEST_TOOLTIP", text::variable_type::x, text::format_float(cost, 0));
		if(state.world.nation_get_stockpiles(state.local_player_nation, economy::money) < cost)
			text::add_line(state, contents, "COMMON_NO_FUNDS");
	}
};

class crime_invest_status_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto const* entry = demographics::find_crime_control(state, province);
		if(entry && entry->admin_invest_cooldown_days > 0)
			set_text(state, text::produce_simple_string(state, "CRIME_INVEST_STATUS_COOLDOWN"));
		else
			set_text(state, text::produce_simple_string(state, "CRIME_INVEST_STATUS_READY"));
	}
};

class crime_operation_button : public button_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		disabled = !command::can_perform_public_safety_action(state, state.local_player_nation, province, command::public_safety_action::run_crime_operation, {});
	}
	void button_action(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		command::perform_public_safety_action(state, state.local_player_nation, province, command::public_safety_action::run_crime_operation, {});
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override { return tooltip_behavior::variable_tooltip; }
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		text::add_line(state, contents, "CRIME_OPERATION_STORY");
		text::add_line(state, contents, "CRIME_OPERATION_TOOLTIP");
		if(demographics::province_bureaucrat_share(state, province) < sys::public_safety_balance::bureaucrat_share_required)
			text::add_line(state, contents, "CRIME_OPERATION_NO_ADMIN");
		if(state.world.nation_get_stockpiles(state.local_player_nation, economy::money) < sys::public_safety_balance::crime_operation_cost)
			text::add_line(state, contents, "COMMON_NO_FUNDS");
		if(auto const* entry = demographics::find_crime_control(state, province)) {
			if(entry->operation_cooldown_days > 0)
				text::add_line(state, contents, "CRIME_OPERATION_COOLDOWN", text::variable_type::x, int32_t(entry->operation_cooldown_days));
		}
	}
};

class crime_start_button : public crime_operation_button {
public:
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		text::add_line(state, contents, "CRIME_START_HEADER");
		crime_operation_button::update_tooltip(state, x, y, contents);
	}
};

class crime_operation_status_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto const* entry = demographics::find_crime_control(state, province);
		if(!entry || (entry->operation_bonus_days == 0 && entry->operation_cooldown_days == 0)) {
			set_text(state, "-");
			return;
		}
		std::string s;
		if(entry->operation_bonus_days > 0)
			s += "+15% (" + std::to_string(entry->operation_bonus_days) + "d)";
		if(entry->operation_cooldown_days > 0) {
			if(!s.empty()) s += " ";
			s += "CD: " + std::to_string(entry->operation_cooldown_days) + "d";
		}
		set_text(state, s);
	}
};

class crime_rebel_nav_button : public button_element_base {
public:
	int32_t delta = 1;
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto factions = demographics::rebel_factions_in_province(state, province);
		disabled = factions.size() <= 1;
	}
	void button_action(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto factions = demographics::rebel_factions_in_province(state, province);
		if(factions.empty()) {
			state.public_safety_rebel_ui = {};
			return;
		}
		auto it = std::find(factions.begin(), factions.end(), state.public_safety_rebel_ui);
		int32_t idx = (it == factions.end()) ? 0 : int32_t(std::distance(factions.begin(), it));
		idx = (idx + delta + int32_t(factions.size())) % int32_t(factions.size());
		state.public_safety_rebel_ui = factions[idx];
		if(parent) parent->impl_on_update(state);
	}
};

class crime_rebel_name_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto factions = demographics::rebel_factions_in_province(state, province);
		if(factions.empty()) {
			state.public_safety_rebel_ui = {};
			set_text(state, text::produce_simple_string(state, "CRIME_REBEL_NONE"));
			return;
		}
		if(std::find(factions.begin(), factions.end(), state.public_safety_rebel_ui) == factions.end())
			state.public_safety_rebel_ui = factions.front();
		auto rf = state.public_safety_rebel_ui;
		auto type = state.world.rebel_faction_get_type(rf);
		set_text(state, type ? text::produce_simple_string(state, state.world.rebel_type_get_name(type)) : text::produce_simple_string(state, "CRIME_REBEL_NONE"));
	}
};

class crime_rebel_stats_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto rf = state.public_safety_rebel_ui;
		if(!rf) {
			set_text(state, "-");
			return;
		}
		float org = state.world.rebel_faction_get_organization(rf) * 100.0f;
		float members = 0.0f;
		for(auto pl : state.world.province_get_pop_location(province)) {
			auto pop = pl.get_pop();
			if(state.world.pop_get_rebel_faction_from_pop_rebellion_membership(pop.id) == rf)
				members += pop.get_size();
		}
		set_text(state, text::produce_simple_string(state, "CRIME_REBEL_ORG") + " " + text::format_float(org, 0) + "%  "
			+ text::produce_simple_string(state, "CRIME_REBEL_MEMBERS") + " " + text::prettify(int64_t(members)));
	}
};

class crime_rebel_op_button : public button_element_base {
public:
	bool is_arrests = false;
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto act = is_arrests ? command::public_safety_action::run_rebel_arrests : command::public_safety_action::run_rebel_infiltration;
		disabled = !command::can_perform_public_safety_action(state, state.local_player_nation, province, act, state.public_safety_rebel_ui);
	}
	void button_action(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto act = is_arrests ? command::public_safety_action::run_rebel_arrests : command::public_safety_action::run_rebel_infiltration;
		command::perform_public_safety_action(state, state.local_player_nation, province, act, state.public_safety_rebel_ui);
	}
	tooltip_behavior has_tooltip(sys::state& state) noexcept override { return tooltip_behavior::variable_tooltip; }
	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		text::add_line(state, contents, "CRIME_REBEL_OP_TOOLTIP");
		if(demographics::province_bureaucrat_share(state, province) < sys::public_safety_balance::bureaucrat_share_required)
			text::add_line(state, contents, "CRIME_OPERATION_NO_ADMIN");
		float cost = is_arrests ? sys::public_safety_balance::rebel_arrests_cost : sys::public_safety_balance::rebel_infiltration_cost;
		if(state.world.nation_get_stockpiles(state.local_player_nation, economy::money) < cost)
			text::add_line(state, contents, "COMMON_NO_FUNDS");
		if(auto const* cd = demographics::find_rebel_cooldown(state, province, state.public_safety_rebel_ui, is_arrests ? 1 : 0)) {
			if(cd->cooldown_days > 0)
				text::add_line(state, contents, "COMMON_COOLDOWN_DAYS", text::variable_type::x, int32_t(cd->cooldown_days));
		}
	}
};

class crime_rebel_cooldown_text : public simple_text_element_base {
public:
	void on_update(sys::state& state) noexcept override {
		auto province = retrieve<dcon::province_id>(state, parent);
		auto rf = state.public_safety_rebel_ui;
		if(!rf) {
			set_text(state, "-");
			return;
		}
		auto const* c0 = demographics::find_rebel_cooldown(state, province, rf, 0);
		auto const* c1 = demographics::find_rebel_cooldown(state, province, rf, 1);
		int32_t d0 = c0 ? c0->cooldown_days : 0;
		int32_t d1 = c1 ? c1->cooldown_days : 0;
		set_text(state, std::to_string(d0) + "d / " + std::to_string(d1) + "d");
	}
};

class deportation_campaign_window : public generic_tabbed_window<deportation_tab> {
private:
	element_base* received_text = nullptr;
	std::vector<element_base*> tab1_controls;
	std::vector<element_base*> tab2_controls;
	std::vector<element_base*> tab3_controls;
	bool has_saved_position = false;
	int16_t saved_pos_x = 0;
	int16_t saved_pos_y = 0;

	static bool is_global_control(std::string_view name) noexcept {
		return name == "campaign_background"
			|| name == "deportation_active_button_style"
			|| name == "close_button"
			|| name == "deportation_tab_deportations_native"
			|| name == "deportation_tab_movement_native"
			|| name == "deportation_tab_crime_native"
			|| name == "deportation_cost_info_native"
			|| name == "campaign_province_context_native"
			|| name == "campaign_selection_status_native";
	}
	static bool is_source_only_control(std::string_view name) noexcept {
		return name == "campaign_culture_slider_label"
			|| name == "campaign_pop_type_slider_label"
			|| name == "campaign_religion_slider_label"
			|| name == "campaign_daily_slider_label"
			|| name == "campaign_total_slider_label"
			|| name == "campaign_culture_value_native"
			|| name == "campaign_pop_type_value_native"
			|| name == "campaign_religion_value_native"
			|| name == "campaign_daily_value_native"
			|| name == "campaign_remaining_value_native"
			|| name == "deportation_culture_slider_native"
			|| name == "deportation_pop_type_slider_native"
			|| name == "deportation_religion_slider_native"
			|| name == "deportation_daily_slider_native"
			|| name == "deportation_total_slider_native"
			|| name == "deportation_filter_nationalist_native"
			|| name == "deportation_filter_nationalist_label"
			|| name == "deportation_filter_rebel_native"
			|| name == "deportation_filter_rebel_label"
			|| name == "deportation_category_primary_native"
			|| name == "deportation_category_accepted_native"
			|| name == "deportation_category_nonaccepted_native";
	}
public:
	class tab_button : public button_element_base {
	public:
		deportation_tab target = deportation_tab::deportations;
		int16_t base_y = 0;
		dcon::gfx_object_id default_image;
		void on_create(sys::state& state) noexcept override {
			button_element_base::on_create(state);
			base_y = base_data.position.y;
			default_image = base_data.data.button.button_image;
		}
		void on_update(sys::state& state) noexcept override {
			bool active = parent && static_cast<deportation_campaign_window*>(parent)->active_tab == target;
			frame = active ? 1 : 0;
			disabled = false;
			if(state.deportation_active_button_gfx_ui)
				base_data.data.button.button_image = active ? state.deportation_active_button_gfx_ui : default_image;
		}
		void button_action(sys::state& state) noexcept override {
			if(parent) {
				auto* w = static_cast<deportation_campaign_window*>(parent);
				if(w->active_tab == target)
					return;
				w->active_tab = target;
				parent->impl_on_update(state);
			}
		}
	};

	void on_create(sys::state& state) noexcept override {
		generic_tabbed_window<deportation_tab>::on_create(state);
		active_tab = deportation_tab::deportations;
		tab1_controls.clear();
		tab2_controls.clear();
		tab3_controls.clear();
		for(auto& c : children) {
			auto name = state.to_string_view(c->base_data.name);
			if(name == "deportation_active_button_style") {
				state.deportation_active_button_gfx_ui = c->base_data.data.image.gfx_object;
				c->set_visible(state, false);
				continue;
			}
			if(is_global_control(name))
				continue;
			if(name.starts_with("movement_"))
				tab2_controls.push_back(c.get());
			else if(name.starts_with("crime_"))
				tab3_controls.push_back(c.get());
			else
				tab1_controls.push_back(c.get());
		}
	}
	void on_drag(sys::state& state, int32_t oldx, int32_t oldy, int32_t x, int32_t y, sys::key_modifiers mods) noexcept override {
		window_element_base::on_drag(state, oldx, oldy, x, y, mods);
		saved_pos_x = base_data.position.x;
		saved_pos_y = base_data.position.y;
		has_saved_position = true;
	}
	void on_update(sys::state& state) noexcept override {
		if(has_saved_position) {
			base_data.position.x = saved_pos_x;
			base_data.position.y = saved_pos_y;
		}
		bool t1 = (active_tab == deportation_tab::deportations);
		bool t2 = (active_tab == deportation_tab::movement_control);
		bool t3 = (active_tab == deportation_tab::crime_control);
		for(auto* e : tab1_controls) e->set_visible(state, t1);
		for(auto* e : tab2_controls) e->set_visible(state, t2);
		for(auto* e : tab3_controls) e->set_visible(state, t3);

		if(t1) {
			auto province = retrieve<dcon::province_id>(state, parent);
			auto mode = deportation_get_province_mode(state, province);
			bool is_dest = (mode == deportation_province_mode::destination);
			bool show_sliders = !is_dest;
			if(received_text)
				received_text->set_visible(state, is_dest);
			for(auto* e : tab1_controls) {
				auto name = state.to_string_view(e->base_data.name);
				if(is_source_only_control(name))
					e->set_visible(state, show_sliders);
			}
		}
	}
	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "campaign_background")
			return make_element_by_type<draggable_target>(state, id);
		if(name == "close_button")
			return make_element_by_type<deportation_campaign_close_button>(state, id);
		if(name == "deportation_tab_deportations_native") {
			auto ptr = make_element_by_type<tab_button>(state, id);
			ptr->target = deportation_tab::deportations;
			return ptr;
		}
		if(name == "deportation_tab_movement_native") {
			auto ptr = make_element_by_type<tab_button>(state, id);
			ptr->target = deportation_tab::movement_control;
			return ptr;
		}
		if(name == "deportation_tab_crime_native") {
			auto ptr = make_element_by_type<tab_button>(state, id);
			ptr->target = deportation_tab::crime_control;
			return ptr;
		}
		if(name == "deportation_cost_info_native")
			return make_element_by_type<deportation_cost_info_text>(state, id);
		if(name == "campaign_selection_status_native")
			return make_element_by_type<deportation_campaign_selection_status>(state, id);
		if(name == "campaign_province_context_native")
			return make_element_by_type<deportation_campaign_state_context>(state, id);
		if(name == "campaign_deported_received_native") {
			auto ptr = make_element_by_type<deportation_received_text>(state, id);
			received_text = ptr.get();
			ptr->set_visible(state, false);
			return ptr;
		}
		if(name == "deportation_source_icon_native" || name == "deportation_destination_icon_native")
			return make_element_by_type<deportation_static_tooltip_icon>(state, id);
		if(name == "deportation_source_toggle_native")
			return make_element_by_type<deportation_source_checkbox>(state, id);
		if(name == "deportation_destination_toggle_native")
			return make_element_by_type<deportation_destination_checkbox>(state, id);
		if(name == "deportation_filter_nationalist_native") {
			auto ptr = make_element_by_type<deportation_filter_checkbox>(state, id);
			ptr->is_rebel = false;
			return ptr;
		}
		if(name == "deportation_filter_rebel_native") {
			auto ptr = make_element_by_type<deportation_filter_checkbox>(state, id);
			ptr->is_rebel = true;
			return ptr;
		}
		if(name == "deportation_stop_native")
			return make_element_by_type<deportation_stop_button>(state, id);
		if(name == "deportation_start_native")
			return make_element_by_type<deportation_start_button>(state, id);
		if(name == "campaign_culture_value_native" || name == "campaign_pop_type_value_native"
				|| name == "campaign_religion_value_native" || name == "campaign_daily_value_native"
				|| name == "campaign_remaining_value_native")
			return make_element_by_type<deportation_slider_value_text>(state, id);
		if(name == "deportation_category_primary_native" || name == "deportation_category_accepted_native"
				|| name == "deportation_category_nonaccepted_native")
			return make_element_by_type<deportation_category_button>(state, id);
		if(name == "movement_policy_none_native") {
			auto ptr = make_element_by_type<movement_policy_button>(state, id);
			ptr->target = sys::movement_policy::none;
			return ptr;
		}
		if(name == "movement_policy_curfew_native") {
			auto ptr = make_element_by_type<movement_policy_button>(state, id);
			ptr->target = sys::movement_policy::curfew;
			return ptr;
		}
		if(name == "movement_policy_quarantine_native") {
			auto ptr = make_element_by_type<movement_policy_button>(state, id);
			ptr->target = sys::movement_policy::quarantine;
			return ptr;
		}
		if(name == "movement_policy_lockdown_native") {
			auto ptr = make_element_by_type<movement_policy_button>(state, id);
			ptr->target = sys::movement_policy::lockdown;
			return ptr;
		}
		if(name == "movement_status_native")
			return make_element_by_type<movement_status_text>(state, id);
		if(name == "movement_mil_value_native" || name == "movement_culture_value_native" || name == "movement_religion_value_native")
			return make_element_by_type<movement_filter_value_text>(state, id);
		if(name == "movement_exempt_nationalist_native") {
			auto ptr = make_element_by_type<movement_exempt_checkbox>(state, id);
			ptr->is_rebel = false;
			return ptr;
		}
		if(name == "movement_exempt_rebel_native") {
			auto ptr = make_element_by_type<movement_exempt_checkbox>(state, id);
			ptr->is_rebel = true;
			return ptr;
		}
		if(name == "movement_start_native")
			return make_element_by_type<movement_start_button>(state, id);
		if(name == "movement_clear_native")
			return make_element_by_type<movement_clear_button>(state, id);
		if(name == "crime_invest_status_native")
			return make_element_by_type<crime_invest_status_text>(state, id);
		if(name == "crime_start_native")
			return make_element_by_type<crime_start_button>(state, id);
		if(name == "crime_current_name_native")
			return make_element_by_type<crime_current_name_text>(state, id);
		if(name == "crime_fighting_percent_native")
			return make_element_by_type<crime_fighting_percent_text>(state, id);
		if(name == "crime_admin_share_native")
			return make_element_by_type<crime_admin_share_text>(state, id);
		if(name == "crime_admin_level_native")
			return make_element_by_type<crime_admin_level_text>(state, id);
		if(name == "crime_invest_native")
			return make_element_by_type<crime_invest_button>(state, id);
		if(name == "crime_operation_native")
			return make_element_by_type<crime_operation_button>(state, id);
		if(name == "crime_operation_status_native")
			return make_element_by_type<crime_operation_status_text>(state, id);
		if(name == "crime_rebel_prev_native") {
			auto ptr = make_element_by_type<crime_rebel_nav_button>(state, id);
			ptr->delta = -1;
			return ptr;
		}
		if(name == "crime_rebel_next_native") {
			auto ptr = make_element_by_type<crime_rebel_nav_button>(state, id);
			ptr->delta = 1;
			return ptr;
		}
		if(name == "crime_rebel_name_native")
			return make_element_by_type<crime_rebel_name_text>(state, id);
		if(name == "crime_rebel_stats_native")
			return make_element_by_type<crime_rebel_stats_text>(state, id);
		if(name == "crime_rebel_infiltration_native") {
			auto ptr = make_element_by_type<crime_rebel_op_button>(state, id);
			ptr->is_arrests = false;
			return ptr;
		}
		if(name == "crime_rebel_arrests_native") {
			auto ptr = make_element_by_type<crime_rebel_op_button>(state, id);
			ptr->is_arrests = true;
			return ptr;
		}
		if(name == "crime_rebel_cooldown_native")
			return make_element_by_type<crime_rebel_cooldown_text>(state, id);
		return nullptr;
	}
	message_result get(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<dcon::province_id>() && parent) {
			return parent->impl_get(state, payload);
		}
		return message_result::unseen;
	}
};

class economy_data_toggle : public button_element_base {
public:
	void button_action(sys::state& state) noexcept override {
		send<province_economy_toggle_signal>(state, parent, { });
	}
};

struct rgo_mode_toggle_signal { };
struct rgo_side_panel_toggle_signal { };
struct rgo_trade_routes_toggle_signal { };
struct rgo_side_panel_close_signal { };

// Compact styled parchment/bronze action button used in the RGO header strip & side panel
class rgo_styled_button : public element_base {
public:
	std::string label;
	std::string tooltip_key;
	bool active = false;
	std::function<void(sys::state&, rgo_styled_button*)> on_click;

	text::layout text_layout;
	std::string cached_label;
	uint16_t font_handle = 0;

	void on_create(sys::state& state) noexcept override {
		element_base::on_create(state);
		font_handle = text::name_into_font_id(state, "garamond_14");
	}

	void set_label(sys::state& state, std::string const& s) noexcept {
		if(s == cached_label)
			return;
		cached_label = s;
		label = s;
		text_layout.contents.clear();
		text_layout.number_of_lines = 0;
		text::single_line_layout sl{
			text_layout,
			text::layout_parameters{ 2, 0, int16_t(std::max(1, base_data.size.x - 4)), int16_t(base_data.size.y), font_handle, 0, text::alignment::center, text::text_color::black, true, true },
			state.world.locale_get_native_rtl(state.font_collection.get_current_locale()) ? text::layout_base::rtl_status::rtl : text::layout_base::rtl_status::ltr
		};
		sl.add_text(state, cached_label);
	}

	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		auto rtl = state.world.locale_get_native_rtl(state.font_collection.get_current_locale());
		bool hovered = (this == state.ui_state.under_mouse);
		auto bg = active ? econ_info::palette::parchment_selected
			: (hovered ? econ_info::palette::parchment_hover : econ_info::palette::header_band);
		econ_info::draw_bordered_panel(state, float(x), float(y), float(base_data.size.x), float(base_data.size.y),
			bg, econ_info::palette::frame_dark, econ_info::palette::frame_bronze, base_data.get_rotation(), rtl);
		if(!text_layout.contents.empty()) {
			auto linesz = state.font_collection.line_height(state, font_handle);
			float ycentered = (float(base_data.size.y) - linesz) * 0.5f;
			auto cmod = ui::get_color_modification(hovered, false, true);
			for(auto& t : text_layout.contents) {
				ui::render_text_chunk(state, t, float(x) + t.x, float(y) + ycentered, font_handle, econ_info::palette::text_default, cmod);
			}
		}
	}

	message_result test_mouse(sys::state&, int32_t, int32_t, mouse_probe_type type) noexcept override {
		if(type == mouse_probe_type::click || type == mouse_probe_type::tooltip)
			return message_result::consumed;
		return message_result::unseen;
	}

	message_result on_lbutton_down(sys::state& state, int32_t, int32_t, sys::key_modifiers) noexcept override {
		sound::play_interface_sound(state, sound::get_click_sound(state), state.user_settings.interface_volume * state.user_settings.master_volume);
		if(on_click)
			on_click(state, this);
		return message_result::consumed;
	}

	tooltip_behavior has_tooltip(sys::state&) noexcept override {
		return tooltip_key.empty() ? tooltip_behavior::no_tooltip : tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t, int32_t, text::columnar_layout& contents) noexcept override {
		if(!tooltip_key.empty()) {
			econ_info::add_tooltip_text(state, contents, tooltip_key, text::text_color::white);
		}
	}
};

// Helper to draw a crisp single-line label anywhere inside a custom parchment card
inline void rgo_draw_text_line(
	sys::state& state,
	float x, float y, int16_t w,
	std::string_view str,
	uint16_t font_handle,
	ogl::color3f color,
	text::alignment align = text::alignment::left
) noexcept {
	text::layout lay;
	bool rtl = state.world.locale_get_native_rtl(state.font_collection.get_current_locale());
	text::single_line_layout sl{
		lay,
		text::layout_parameters{ 0, 0, w, 20, font_handle, 0, align, text::text_color::black, true, true },
		rtl ? text::layout_base::rtl_status::rtl : text::layout_base::rtl_status::ltr
	};
	sl.add_text(state, str);
	for(auto& t : lay.contents) {
		ui::render_text_chunk(state, t, x + t.x, y, font_handle, color, ogl::color_modification::none);
	}
}

// Draws subtle group header bands and bronze underlines behind table_rgo_headers
class rgo_group_header_band : public element_base {
public:
	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		auto rtl = state.world.locale_get_native_rtl(state.font_collection.get_current_locale());
		// Group 1: RGO Overview (cols 0..2 -> x=22..282, w=260)
		econ_info::draw_rect(state, float(x + 22), float(y + 32), 259.f, 22.f, econ_info::palette::header_band, base_data.get_rotation(), rtl);
		econ_info::draw_rect(state, float(x + 22), float(y + 52), 259.f, 2.f, econ_info::palette::frame_bronze, base_data.get_rotation(), rtl);
		// Group 2: Revenue & Threshold (cols 3..5 -> x=282..476, w=194)
		econ_info::draw_rect(state, float(x + 282), float(y + 32), 193.f, 22.f, econ_info::palette::header_band_alt, base_data.get_rotation(), rtl);
		econ_info::draw_rect(state, float(x + 282), float(y + 52), 193.f, 2.f, econ_info::palette::frame_bronze, base_data.get_rotation(), rtl);
		// Group 3: Employment (cols 6..8 -> x=476..672, w=196)
		econ_info::draw_rect(state, float(x + 476), float(y + 32), 196.f, 22.f, econ_info::palette::header_band, base_data.get_rotation(), rtl);
		econ_info::draw_rect(state, float(x + 476), float(y + 52), 196.f, 2.f, econ_info::palette::frame_bronze, base_data.get_rotation(), rtl);
	}
};

// Compact bottom legend bar for semantic colors + click-for-charts hint
class rgo_footer_legend_bar : public element_base {
	uint16_t font_handle = 0;
public:
	void on_create(sys::state& state) noexcept override {
		element_base::on_create(state);
		font_handle = text::name_into_font_id(state, "garamond_12");
	}

	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		auto rtl = state.world.locale_get_native_rtl(state.font_collection.get_current_locale());
		econ_info::draw_rect(state, float(x), float(y), float(base_data.size.x), float(base_data.size.y),
			econ_info::palette::parchment_alt, base_data.get_rotation(), rtl);
		econ_info::draw_rect(state, float(x), float(y), float(base_data.size.x), 1.f,
			econ_info::palette::frame_bronze, base_data.get_rotation(), rtl);

		float cy = float(y) + 6.f;
		float sx = float(x) + 8.f;
		auto draw_item = [&](ogl::color3f swatch, std::string_view key, int16_t w) {
			econ_info::draw_rect(state, sx, cy + 4.f, 8.f, 8.f, swatch, base_data.get_rotation(), rtl);
			rgo_draw_text_line(state, sx + 12.f, cy, w, text::produce_simple_string(state, key), font_handle, econ_info::palette::text_default);
			sx += float(w) + 16.f;
		};
		draw_item(econ_info::palette::positive_bar, "econ_rgo_legend_favorable", 96);
		draw_item(econ_info::palette::negative_bar, "econ_rgo_legend_below", 74);
		draw_item(econ_info::palette::overcap_bar, "econ_rgo_legend_overcap", 78);
		draw_item(econ_info::palette::neutral_bar, "econ_rgo_legend_inactive", 60);

		rgo_draw_text_line(state, float(x + base_data.size.x - 196), cy, 188,
			text::produce_simple_string(state, "econ_rgo_click_for_charts"),
			font_handle, econ_info::palette::text_gold, text::alignment::right);
	}
};

// Separate adjacent pop-out side window with real charts & economic breakdown
// (positioned right beside local_economy_view so it never obscures the RGO table)
class rgo_charts_side_window : public window_element_base {
	ui::line_graph* price_graph = nullptr;
	rgo_styled_button* close_btn = nullptr;
	rgo_styled_button* trade_routes_btn = nullptr;

	uint16_t font_title = 0;
	uint16_t font_section = 0;
	uint16_t font_body = 0;
	uint16_t font_small = 0;

	// Cached snapshot updated in on_update() — avoids heavy work inside render()
	dcon::commodity_id cached_cid{};
	dcon::province_id cached_pid{};
	std::string cached_comm_name;
	bool cached_is_primary = false;
	float cached_local_price = 0.f;
	float cached_world_price = 0.f;
	float cached_hist_min = 0.f;
	float cached_hist_max = 0.f;
	float cached_emp = 0.f;
	float cached_max_emp = 0.f;
	float cached_owner_share = 0.f;
	float cached_output = 0.f;
	float cached_gross_rev = 0.f;
	float cached_expected = 0.f;
	float cached_desired = 0.f;
	econ_info::rgo_efficiency_breakdown cached_eff{};

public:
	bool trade_routes_open = false;

	void on_create(sys::state& state) noexcept override {
		window_element_base::on_create(state);
		font_title = text::name_into_font_id(state, "vic_18_black");
		font_section = text::name_into_font_id(state, "garamond_14");
		font_body = text::name_into_font_id(state, "garamond_14");
		font_small = text::name_into_font_id(state, "garamond_12");

		// Close button [X]
		{
			auto btn = std::make_unique<rgo_styled_button>();
			btn->base_data.position = ui::xy_pair{ int16_t(base_data.size.x - 28), 8 };
			btn->base_data.size = ui::xy_pair{ 20, 20 };
			btn->tooltip_key = "close";
			btn->on_click = [](sys::state& st, rgo_styled_button* self) {
				if(self->parent && self->parent->parent) {
					send<rgo_side_panel_close_signal>(st, self->parent->parent, {});
				}
			};
			btn->on_create(state);
			btn->set_label(state, "X");
			close_btn = btn.get();
			add_child_to_front(std::move(btn));
		}

		// Trade Routes toggle button at the bottom of the side window
		{
			auto btn = std::make_unique<rgo_styled_button>();
			btn->base_data.position = ui::xy_pair{ 12, int16_t(base_data.size.y - 34) };
			btn->base_data.size = ui::xy_pair{ int16_t(base_data.size.x - 24), 22 };
			btn->tooltip_key = "econ_rgo_trade_routes_tt";
			btn->on_click = [](sys::state& st, rgo_styled_button* self) {
				if(self->parent && self->parent->parent) {
					send<rgo_trade_routes_toggle_signal>(st, self->parent->parent, {});
				}
			};
			btn->on_create(state);
			btn->set_label(state, text::produce_simple_string(state, "econ_rgo_show_trade_routes"));
			trade_routes_btn = btn.get();
			add_child_to_front(std::move(btn));
		}

		// Reuse Project Alice's existing 32-sample line_graph widget for global price history
		{
			auto lg = std::make_unique<ui::line_graph>(32);
			lg->base_data.position = ui::xy_pair{ 20, 118 };
			lg->base_data.size = ui::xy_pair{ int16_t(base_data.size.x - 40), 58 };
			lg->is_coloured = true;
			lg->r = 0.42f;
			lg->g = 0.28f;
			lg->b = 0.10f;
			lg->on_create(state);
			price_graph = lg.get();
			add_child_to_front(std::move(lg));
		}
	}

	void on_update(sys::state& state) noexcept override {
		auto p = retrieve<dcon::province_id>(state, parent);
		auto si = retrieve<dcon::state_instance_id>(state, parent);
		auto m = state.world.state_instance_get_market_from_local_market(si);
		auto n = state.world.province_get_nation_from_province_ownership(p);
		auto cid = state.selected_trade_good;

		cached_pid = p;
		cached_cid = cid;

		if(trade_routes_btn) {
			trade_routes_btn->active = trade_routes_open;
			trade_routes_btn->set_label(state, text::produce_simple_string(state,
				trade_routes_open ? "econ_rgo_hide_trade_routes" : "econ_rgo_show_trade_routes"));
		}

		if(!cid || !p || !m || !n) {
			if(price_graph) price_graph->set_visible(state, false);
			return;
		}

		cached_comm_name = econ_info::get_commodity_name_with_icon(state, cid);
		cached_is_primary = (state.world.province_get_rgo(p) == cid);
		cached_local_price = economy::price(state, m, cid);
		cached_world_price = economy::price(state, cid);
		cached_emp = state.world.province_get_rgo_employment_per_good(p, cid);
		cached_max_emp = economy::rgo_max_employment(state, n, p, cid);
		cached_owner_share = state.world.province_get_landowners_share(p) + state.world.province_get_capitalists_share(p);
		cached_output = state.world.province_get_rgo_actual_production_per_good(p, cid);
		cached_gross_rev = state.world.province_get_rgo_profit_per_good(p, cid);
		cached_expected = econ_info::compute_rgo_expected_profit_per_size(state, p, m, n, cid);
		cached_desired = econ_info::compute_rgo_desired_profit_per_size(state, p, m, n);
		cached_eff = econ_info::compute_rgo_efficiency_breakdown(state, n, p, cid);

		if(price_graph) {
			price_graph->set_visible(state, true);
			std::vector<float> datapoints(32);
			auto newest_index = economy::most_recent_price_record_index(state);
			float min_p = state.world.commodity_get_price_record(cid, newest_index);
			float max_p = min_p;
			for(uint32_t i = 0; i < 32; ++i) {
				float val = state.world.commodity_get_price_record(
					cid, (newest_index + i + economy::price_history_length - 32) % economy::price_history_length);
				datapoints[i] = val;
				min_p = std::min(min_p, val);
				max_p = std::max(max_p, val);
			}
			cached_hist_min = min_p;
			cached_hist_max = max_p;
			price_graph->set_data_points(state, datapoints, min_p, max_p);
		}
	}

	message_result test_mouse(sys::state&, int32_t, int32_t, mouse_probe_type type) noexcept override {
		if(type == mouse_probe_type::click || type == mouse_probe_type::tooltip || type == mouse_probe_type::scroll)
			return message_result::consumed;
		return message_result::unseen;
	}

	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		auto rtl = state.world.locale_get_native_rtl(state.font_collection.get_current_locale());
		float w = float(base_data.size.x);
		float h = float(base_data.size.y);
		int16_t cw = int16_t(base_data.size.x - 24);

		// Outer parchment panel frame
		econ_info::draw_bordered_panel(state, float(x), float(y), w, h,
			econ_info::palette::parchment_bg, econ_info::palette::frame_dark, econ_info::palette::frame_bronze,
			base_data.get_rotation(), rtl);

		// Title bar band
		econ_info::draw_rect(state, float(x + 3), float(y + 3), w - 6.f, 30.f, econ_info::palette::header_band, base_data.get_rotation(), rtl);
		econ_info::draw_rect(state, float(x + 3), float(y + 33), w - 6.f, 1.f, econ_info::palette::frame_bronze, base_data.get_rotation(), rtl);

		if(!cached_cid || !cached_pid) {
			rgo_draw_text_line(state, float(x + 12), float(y + 10), cw - 28,
				text::produce_simple_string(state, "econ_rgo_side_title"), font_title, econ_info::palette::text_default);
			rgo_draw_text_line(state, float(x + 16), float(y + 80), cw - 8,
				text::produce_simple_string(state, "econ_rgo_select_good_prompt"), font_body, econ_info::palette::text_inactive, text::alignment::center);
			window_element_base::render(state, x, y);
			return;
		}

		// Header commodity name + Primary tag
		std::string title_text = cached_comm_name;
		if(cached_is_primary) {
			title_text += "  [" + text::produce_simple_string(state, "econ_rgo_primary_badge") + "]";
		}
		rgo_draw_text_line(state, float(x + 12), float(y + 9), cw - 26, title_text, font_title, econ_info::palette::text_default);

		// ---- Card 1: Price Comparison (y=40..84) ----
		float cy = float(y + 40);
		econ_info::draw_bordered_panel(state, float(x + 10), cy, w - 20.f, 44.f,
			econ_info::palette::parchment_card, econ_info::palette::divider_subtle, econ_info::palette::parchment_bg, base_data.get_rotation(), rtl);
		rgo_draw_text_line(state, float(x + 18), cy + 5.f, 130,
			text::produce_simple_string(state, "econ_rgo_local_price"), font_small, econ_info::palette::text_inactive);
		rgo_draw_text_line(state, float(x + 18), cy + 20.f, 110,
			text::format_money(cached_local_price), font_body, econ_info::palette::text_default);

		rgo_draw_text_line(state, float(x + 122), cy + 5.f, 120,
			text::produce_simple_string(state, "econ_rgo_global_median_price"), font_small, econ_info::palette::text_inactive);
		rgo_draw_text_line(state, float(x + 122), cy + 20.f, 110,
			text::format_money(cached_world_price), font_body, econ_info::palette::text_default);

		if(cached_world_price > 0.0001f) {
			float diff = (cached_local_price - cached_world_price) / cached_world_price;
			auto dc = diff > 0.05f ? econ_info::palette::text_overcap : (diff < -0.05f ? econ_info::palette::text_positive : econ_info::palette::text_default);
			rgo_draw_text_line(state, float(x + 236), cy + 5.f, 80,
				text::produce_simple_string(state, "econ_rgo_price_diff_short"), font_small, econ_info::palette::text_inactive, text::alignment::right);
			rgo_draw_text_line(state, float(x + 236), cy + 20.f, 80,
				econ_info::format_signed_pct(diff), font_body, dc, text::alignment::right);
		}

		// ---- Card 2: Global Price History Chart (32 samples, y=90..198) ----
		cy = float(y + 90);
		econ_info::draw_bordered_panel(state, float(x + 10), cy, w - 20.f, 108.f,
			econ_info::palette::parchment_card, econ_info::palette::divider_subtle, econ_info::palette::parchment_bg, base_data.get_rotation(), rtl);
		rgo_draw_text_line(state, float(x + 18), cy + 6.f, cw - 12,
			text::produce_simple_string(state, "econ_rgo_price_history_title"), font_section, econ_info::palette::text_default);
		// Plot backdrop rectangle behind the line_graph
		econ_info::draw_rect(state, float(x + 18), cy + 26.f, w - 36.f, 62.f, econ_info::palette::parchment_alt, base_data.get_rotation(), rtl);
		// High / Low labels
		rgo_draw_text_line(state, float(x + 18), cy + 89.f, 140,
			text::produce_simple_string(state, "econ_rgo_hist_low") + ": " + text::format_money(cached_hist_min),
			font_small, econ_info::palette::text_inactive);
		rgo_draw_text_line(state, float(x + 170), cy + 89.f, 148,
			text::produce_simple_string(state, "econ_rgo_hist_high") + ": " + text::format_money(cached_hist_max),
			font_small, econ_info::palette::text_inactive, text::alignment::right);

		// ---- Card 3: Employment vs Capacity Bar (y=204..264) ----
		cy = float(y + 204);
		float util = cached_max_emp > 0.f ? (cached_emp / cached_max_emp) : 0.f;
		bool overcap = util > 1.001f;
		auto bar_col = overcap ? econ_info::palette::overcap_bar
			: (util >= 0.80f ? econ_info::palette::positive_bar
			: (util > 0.001f ? econ_info::palette::gold_bar : econ_info::palette::neutral_bar));
		econ_info::draw_bordered_panel(state, float(x + 10), cy, w - 20.f, 60.f,
			econ_info::palette::parchment_card, econ_info::palette::divider_subtle, econ_info::palette::parchment_bg, base_data.get_rotation(), rtl);
		rgo_draw_text_line(state, float(x + 18), cy + 6.f, 180,
			text::produce_simple_string(state, "econ_rgo_side_emp_title"), font_section, econ_info::palette::text_default);
		rgo_draw_text_line(state, float(x + 190), cy + 6.f, 128,
			text::format_percentage(util, 1) + (overcap ? " (!)" : ""), font_section,
			overcap ? econ_info::palette::text_overcap : econ_info::palette::text_default, text::alignment::right);
		econ_info::draw_horizontal_bar(state, float(x + 18), cy + 25.f, w - 36.f, 11.f, util, bar_col, true, base_data.get_rotation(), rtl);
		rgo_draw_text_line(state, float(x + 18), cy + 40.f, 190,
			text::format_wholenum(int32_t(cached_emp)) + " / " + text::format_wholenum(int32_t(cached_max_emp)),
			font_small, econ_info::palette::text_default);
		rgo_draw_text_line(state, float(x + 180), cy + 40.f, 138,
			text::produce_simple_string(state, "econ_rgo_owner_share") + ": " + text::format_percentage(cached_owner_share, 0),
			font_small, econ_info::palette::text_inactive, text::alignment::right);

		// ---- Card 4: Revenue vs Hiring Threshold (paired bars, y=270..366) ----
		cy = float(y + 270);
		econ_info::draw_bordered_panel(state, float(x + 10), cy, w - 20.f, 96.f,
			econ_info::palette::parchment_card, econ_info::palette::divider_subtle, econ_info::palette::parchment_bg, base_data.get_rotation(), rtl);
		bool active = cached_max_emp > 0.f;
		bool favorable = active && cached_expected >= cached_desired;
		auto st_col = !active ? econ_info::palette::text_inactive
			: (favorable ? econ_info::palette::text_positive : econ_info::palette::text_negative);
		rgo_draw_text_line(state, float(x + 18), cy + 6.f, 180,
			text::produce_simple_string(state, "econ_rgo_side_rev_title"), font_section, econ_info::palette::text_default);
		rgo_draw_text_line(state, float(x + 185), cy + 6.f, 133,
			text::produce_simple_string(state, !active ? "econ_rgo_status_inactive" : (favorable ? "econ_rgo_status_hiring" : "econ_rgo_status_below")),
			font_small, st_col, text::alignment::right);

		float scale_max = std::max({ cached_expected, cached_desired, 0.001f });
		// Expected bar
		rgo_draw_text_line(state, float(x + 18), cy + 25.f, 130,
			text::produce_simple_string(state, "econ_rgo_tt_expected_title"), font_small, econ_info::palette::text_default);
		rgo_draw_text_line(state, float(x + 210), cy + 25.f, 108,
			text::format_money(cached_expected), font_small, st_col, text::alignment::right);
		econ_info::draw_horizontal_bar(state, float(x + 18), cy + 39.f, w - 36.f, 8.f,
			cached_expected / scale_max, !active ? econ_info::palette::neutral_bar : (favorable ? econ_info::palette::positive_bar : econ_info::palette::negative_bar),
			false, base_data.get_rotation(), rtl);
		// Min Threshold bar
		rgo_draw_text_line(state, float(x + 18), cy + 50.f, 130,
			text::produce_simple_string(state, "econ_rgo_tt_desired_title"), font_small, econ_info::palette::text_gold);
		rgo_draw_text_line(state, float(x + 210), cy + 50.f, 108,
			text::format_money(cached_desired), font_small, econ_info::palette::text_gold, text::alignment::right);
		econ_info::draw_horizontal_bar(state, float(x + 18), cy + 64.f, w - 36.f, 8.f,
			cached_desired / scale_max, econ_info::palette::gold_bar, false, base_data.get_rotation(), rtl);

		// Output & Gross Revenue line (explicitly NOT net profit)
		rgo_draw_text_line(state, float(x + 18), cy + 77.f, 150,
			text::produce_simple_string(state, "econ_rgo_actual_output_label") + ": " + text::format_float(cached_output, 2),
			font_small, econ_info::palette::text_default);
		rgo_draw_text_line(state, float(x + 170), cy + 77.f, 148,
			text::produce_simple_string(state, "econ_rgo_gross_rev_short") + ": " + text::format_money(cached_gross_rev),
			font_small, cached_gross_rev > 0.001f ? econ_info::palette::text_positive : econ_info::palette::text_inactive, text::alignment::right);

		// ---- Card 5: RGO Efficiency Breakdown (y=372..460) ----
		cy = float(y + 372);
		econ_info::draw_bordered_panel(state, float(x + 10), cy, w - 20.f, 88.f,
			econ_info::palette::parchment_card, econ_info::palette::divider_subtle, econ_info::palette::parchment_bg, base_data.get_rotation(), rtl);
		rgo_draw_text_line(state, float(x + 18), cy + 6.f, 190,
			text::produce_simple_string(state, "econ_rgo_side_eff_title"), font_section, econ_info::palette::text_default);
		rgo_draw_text_line(state, float(x + 210), cy + 6.f, 108,
			text::format_float(cached_eff.total, 2), font_section, econ_info::palette::text_gold, text::alignment::right);

		rgo_draw_text_line(state, float(x + 18), cy + 25.f, 150,
			text::produce_simple_string(state, "econ_rgo_eff_base") + ": " + text::format_float(cached_eff.base_amount, 2),
			font_small, econ_info::palette::text_default);
		rgo_draw_text_line(state, float(x + 170), cy + 25.f, 148,
			text::produce_simple_string(state, "econ_rgo_eff_primary_bonus") + ": " + econ_info::format_multiplier(cached_eff.main_rgo_bonus),
			font_small, cached_eff.main_rgo_bonus > 1.01f ? econ_info::palette::text_positive : econ_info::palette::text_inactive, text::alignment::right);

		rgo_draw_text_line(state, float(x + 18), cy + 40.f, 150,
			text::produce_simple_string(state, "econ_rgo_eff_sat_bonus") + ": " + econ_info::format_multiplier(cached_eff.saturation_bonus),
			font_small, econ_info::palette::text_default);
		rgo_draw_text_line(state, float(x + 170), cy + 40.f, 148,
			text::produce_simple_string(state, "econ_rgo_eff_throughput") + ": " + econ_info::format_multiplier(cached_eff.throughput_mult),
			font_small, econ_info::palette::text_default, text::alignment::right);

		rgo_draw_text_line(state, float(x + 18), cy + 55.f, 150,
			text::produce_simple_string(state, "econ_rgo_eff_output_mod") + ": " + econ_info::format_multiplier(cached_eff.output_mult),
			font_small, econ_info::palette::text_default);
		rgo_draw_text_line(state, float(x + 170), cy + 55.f, 148,
			text::produce_simple_string(state, "econ_rgo_eff_global_boost") + ": " + econ_info::format_multiplier(cached_eff.global_boost),
			font_small, econ_info::palette::text_inactive, text::alignment::right);

		rgo_draw_text_line(state, float(x + 18), cy + 70.f, cw - 12,
			text::produce_simple_string(state, econ_info::is_advanced_mode() ? "econ_rgo_side_formula_adv" : "econ_rgo_side_note_basic"),
			font_small, econ_info::palette::text_inactive);

		// ---- Info strip above Trade Routes button (y=466..506) ----
		cy = float(y + 466);
		econ_info::draw_bordered_panel(state, float(x + 10), cy, w - 20.f, 40.f,
			econ_info::palette::parchment_alt, econ_info::palette::divider_subtle, econ_info::palette::parchment_alt, base_data.get_rotation(), rtl);
		rgo_draw_text_line(state, float(x + 18), cy + 5.f, cw - 12,
			text::produce_simple_string(state, econ_info::is_advanced_mode() ? "econ_rgo_side_mode_adv_label" : "econ_rgo_side_mode_basic_label"),
			font_small, econ_info::palette::text_gold);
		rgo_draw_text_line(state, float(x + 18), cy + 20.f, cw - 12,
			text::produce_simple_string(state, "econ_rgo_side_disclaimer"),
			font_small, econ_info::palette::text_inactive);

		window_element_base::render(state, x, y);
	}
};

class province_economy_window : public window_element_base {

public:
	table::display<dcon::commodity_id>* rgo_table = nullptr;
	table::display<dcon::trade_route_id>* trade_table = nullptr;
	image_element_base* rgo_bg = nullptr;
	image_element_base* trade_routes_bg = nullptr;
	window_element_base* rgo_headers = nullptr;
	rgo_charts_side_window* charts_side_win = nullptr;
	rgo_group_header_band* group_band = nullptr;
	rgo_footer_legend_bar* footer_legend = nullptr;
	rgo_styled_button* mode_btn = nullptr;
	rgo_styled_button* side_toggle_btn = nullptr;

	bool side_panel_visible = false;
	bool trade_routes_visible = false;

	void on_create(sys::state& state) noexcept override {
		window_element_base::on_create(state);

		// Group header bands drawn underneath the table_rgo_headers text labels
		if(rgo_headers) {
			auto band = std::make_unique<rgo_group_header_band>();
			band->base_data.position = ui::xy_pair{ 0, 0 };
			band->base_data.size = ui::xy_pair{ 710, 56 };
			group_band = band.get();
			rgo_headers->add_child_to_back(std::move(band));
		}

		// Compact bottom legend bar
		{
			auto leg = std::make_unique<rgo_footer_legend_bar>();
			leg->base_data.position = ui::xy_pair{ 22, 508 };
			leg->base_data.size = ui::xy_pair{ 676, 26 };
			leg->on_create(state);
			footer_legend = leg.get();
			add_child_to_front(std::move(leg));
		}

		// Shared Beginner / Advanced information mode toggle button
		{
			auto btn = std::make_unique<rgo_styled_button>();
			btn->base_data.position = ui::xy_pair{ 22, 8 };
			btn->base_data.size = ui::xy_pair{ 118, 20 };
			btn->tooltip_key = "econ_ui_mode_toggle_tt";
			btn->on_click = [](sys::state& st, rgo_styled_button* self) {
				if(self->parent) {
					send<rgo_mode_toggle_signal>(st, self->parent, {});
				}
			};
			btn->on_create(state);
			mode_btn = btn.get();
			add_child_to_front(std::move(btn));
		}

		// Adjacent Charts & Details side window toggle button
		{
			auto btn = std::make_unique<rgo_styled_button>();
			btn->base_data.position = ui::xy_pair{ 558, 8 };
			btn->base_data.size = ui::xy_pair{ 140, 20 };
			btn->tooltip_key = "econ_rgo_side_toggle_tt";
			btn->on_click = [](sys::state& st, rgo_styled_button* self) {
				if(self->parent) {
					send<rgo_side_panel_toggle_signal>(st, self->parent, {});
				}
			};
			btn->on_create(state);
			side_toggle_btn = btn.get();
			add_child_to_front(std::move(btn));
		}

		// Separate adjacent Charts & Details side window (x=712, right next to bg-700-547)
		{
			auto side = std::make_unique<rgo_charts_side_window>();
			side->base_data.position = ui::xy_pair{ 712, 0 };
			side->base_data.size = ui::xy_pair{ 340, 547 };
			side->on_create(state);
			side->set_visible(state, false);
			charts_side_win = side.get();
			add_child_to_front(std::move(side));
		}

		// Keep trade routes hidden until explicitly toggled from the side panel
		if(trade_table) trade_table->set_visible(state, false);
		if(trade_routes_bg) trade_routes_bg->set_visible(state, false);
		sync_header_buttons(state);
	}

	void sync_header_buttons(sys::state& state) noexcept {
		if(mode_btn) {
			mode_btn->active = econ_info::is_advanced_mode();
			mode_btn->set_label(state, text::produce_simple_string(state,
				econ_info::is_advanced_mode() ? "econ_ui_mode_adv" : "econ_ui_mode_basic"));
		}
		if(side_toggle_btn) {
			side_toggle_btn->active = side_panel_visible;
			side_toggle_btn->set_label(state, text::produce_simple_string(state,
				side_panel_visible ? "econ_rgo_hide_charts" : "econ_rgo_open_charts"));
		}
	}

	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "toggle-economy-province") {
			return make_element_by_type<economy_data_toggle>(state, id);
		} else if(name == "table_rgo_data") {
			std::vector<table::column<dcon::commodity_id>> columns = {
				rgo_name, rgo_price, rgo_amount, rgo_profit, rgo_expected_profit,
				rgo_desired_profit, rgo_employment, rgo_max_employment, rgo_saturation
			};
			// Group separators after Output (col 2) and Min Target (col 5)
			auto ptr = make_element_by_type<table::display<dcon::commodity_id>>(
				state,
				id,
				std::string("table_body"),
				columns,
				true,
				std::vector<uint8_t>{ 2, 5 }
			);

			rgo_table = ptr.get();
			rgo_table->is_row_selected = [](sys::state& st, ui::element_base*, const dcon::commodity_id& a) {
				return st.selected_trade_good == a;
			};
			rgo_table->row_callback = [](sys::state& state, ui::element_base* container, const dcon::commodity_id a) {
				if(container && container->parent) {
					auto* econ_win = static_cast<province_economy_window*>(container->parent);
					if(state.selected_trade_good == a && econ_win->side_panel_visible) {
						state.selected_trade_good = { };
						econ_win->side_panel_visible = false;
						econ_win->trade_routes_visible = false;
					} else {
						state.selected_trade_good = a;
						econ_win->side_panel_visible = true;
					}
					econ_win->sync_header_buttons(state);
				}
				state.update_trade_flow.store(true, std::memory_order::release);
				if(state.ui_state.province_window) {
					state.ui_state.province_window->impl_on_update(state);
				}
			};
			state.world.for_each_commodity([&](dcon::commodity_id id) {
				rgo_table->content.data.push_back(id);
			});
			rgo_table->set_visible(state, true);
			return ptr;
		} else if(name == "table_trade_route_data") {
			std::vector<table::column<dcon::trade_route_id>> columns = {
				trade_route_0, trade_route_1, trade_route_2,
				trade_route_3, trade_route_4, trade_route_5,
				trade_route_6, trade_route_7
			};

			auto ptr = make_element_by_type<table::display<dcon::trade_route_id>>(
				state,
				id,
				std::string("table_body"),
				columns
			);

			trade_table = ptr.get();
			trade_table->set_visible(state, false);

			// On click - change selected province to the target of the row
			trade_table->row_callback = [](sys::state& state, ui::element_base* container, const dcon::trade_route_id t) {
				auto origin = state.world.trade_route_get_connected_markets(t, 0);
				auto target = state.world.trade_route_get_connected_markets(t, 1);

				auto s_origin = state.world.market_get_zone_from_local_market(origin);
				auto s_target = state.world.market_get_zone_from_local_market(target);

				auto p_origin = state.world.state_instance_get_capital(s_origin);
				auto p_target = state.world.state_instance_get_capital(s_target);

				auto selected_province = state.map_state.get_selected_province();
				if(selected_province) {
					auto selected_province_state = state.world.province_get_state_membership(selected_province);

					if(selected_province_state != s_origin) {
						state.map_state.set_selected_province(p_origin);
					} else if(selected_province_state != s_target) {
						state.map_state.set_selected_province(p_target);
					}
				}

				state.map_state.center_map_on_province(state, state.map_state.get_selected_province());
				state.update_trade_flow.store(true, std::memory_order::release);

				if(state.ui_state.province_window) {
					state.ui_state.province_window->impl_on_update(state);
				}
			};
			return ptr;
		} else if(name == "trade_route_background") {
			auto ptr = make_element_by_type<image_element_base>(state, id);
			trade_routes_bg = ptr.get();
			trade_routes_bg->set_visible(state, false);
			return ptr;
		} else if(name == "background") {
			auto ptr = make_element_by_type<image_element_base>(state, id);
			rgo_bg = ptr.get();
			rgo_bg->set_visible(state, true);
			return ptr;
		} else if(name == "table_rgo_headers") {
			auto ptr = make_element_by_type<window_element_base>(state, id);
			rgo_headers = ptr.get();
			rgo_headers->set_visible(state, true);
			return ptr;
		}
		return nullptr;
	}

	void on_update(sys::state& state) noexcept override {
		auto si = retrieve<dcon::state_instance_id>(state, parent);
		auto m = state.world.state_instance_get_market_from_local_market(si);

		sync_header_buttons(state);

		bool main_visible = rgo_bg && rgo_bg->is_visible();
		if(charts_side_win) {
			charts_side_win->trade_routes_open = trade_routes_visible;
			charts_side_win->set_visible(state, main_visible && side_panel_visible);
			if(main_visible && side_panel_visible) {
				charts_side_win->impl_on_update(state);
			}
		}

		if(trade_table) {
			trade_table->content.data.clear();
			bool show_routes = main_visible && trade_routes_visible && bool(state.selected_trade_good);
			if(show_routes) {
				state.world.market_for_each_trade_route_as_connected_markets(m, [&](auto route) {
					trade_table->content.data.push_back(route);
				});
			}
			trade_table->set_visible(state, show_routes);
			if(trade_routes_bg)
				trade_routes_bg->set_visible(state, show_routes);
		}
	}

	message_result get(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<province_economy_toggle_signal>()) {
			bool show = !(rgo_bg && rgo_bg->is_visible());
			if(rgo_table) rgo_table->set_visible(state, show);
			if(rgo_bg) rgo_bg->set_visible(state, show);
			if(rgo_headers) rgo_headers->set_visible(state, show);
			if(footer_legend) footer_legend->set_visible(state, show);
			if(mode_btn) mode_btn->set_visible(state, show);
			if(side_toggle_btn) side_toggle_btn->set_visible(state, show);
			if(charts_side_win) charts_side_win->set_visible(state, show && side_panel_visible);
			if(!show) {
				trade_routes_visible = false;
				if(trade_table) trade_table->set_visible(state, false);
				if(trade_routes_bg) trade_routes_bg->set_visible(state, false);
			}
			return message_result::consumed;
		} else if(payload.holds_type<rgo_mode_toggle_signal>()) {
			econ_info::toggle_mode();
			state.ui_state.last_tooltip = nullptr;
			sync_header_buttons(state);
			if(charts_side_win && charts_side_win->is_visible())
				charts_side_win->impl_on_update(state);
			return message_result::consumed;
		} else if(payload.holds_type<rgo_side_panel_toggle_signal>()) {
			side_panel_visible = !side_panel_visible;
			if(!side_panel_visible)
				trade_routes_visible = false;
			if(!state.selected_trade_good && side_panel_visible && rgo_table && !rgo_table->content.data.empty()) {
				// Auto-pick the province's primary RGO so the user immediately sees real charts
				auto p = retrieve<dcon::province_id>(state, parent);
				auto primary = p ? state.world.province_get_rgo(p) : dcon::commodity_id{};
				state.selected_trade_good = primary ? primary : rgo_table->content.data.front();
			}
			sync_header_buttons(state);
			on_update(state);
			return message_result::consumed;
		} else if(payload.holds_type<rgo_side_panel_close_signal>()) {
			side_panel_visible = false;
			trade_routes_visible = false;
			sync_header_buttons(state);
			on_update(state);
			return message_result::consumed;
		} else if(payload.holds_type<rgo_trade_routes_toggle_signal>()) {
			trade_routes_visible = !trade_routes_visible;
			on_update(state);
			return message_result::consumed;
		}
		return message_result::unseen;
	}
};

class province_view_window : public window_element_base {
private:
	dcon::province_id active_province{};
	province_window_header* header_window = nullptr;
	province_view_foreign_details* foreign_details_window = nullptr;
	province_view_statistics* local_details_window = nullptr;
	province_view_buildings* local_buildings_window = nullptr;
	province_window_colony* colony_window = nullptr;
	province_economy_window* economy_window = nullptr;
	element_base* nf_win = nullptr;
	deportation_campaign_window* deportation_window = nullptr;

public:
	void on_create(sys::state& state) noexcept override {
		window_element_base::on_create(state);
		state.ui_state.province_window = this;
		set_visible(state, false);
		//
		auto ptr = make_element_by_type<build_unit_province_window>(state, "build_unit_view");
		state.ui_state.build_province_unit_window = ptr.get();
		add_child_to_front(std::move(ptr));
	}

	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == "close_button") {
			return make_element_by_type<province_close_button>(state, id);
		} else if(name == "background") {
			return make_element_by_type<draggable_target>(state, id);
		} else if(name == "province_view_header") {
			auto ptr = make_element_by_type<province_window_header>(state, id);
			header_window = ptr.get();
			return ptr;
		} else if(name == "province_other") {
			auto ptr = make_element_by_type<province_view_foreign_details>(state, id);
			ptr->set_visible(state, false);
			foreign_details_window = ptr.get();
			return ptr;
		} else if(name == "province_colony") {
			auto ptr = make_element_by_type<province_window_colony>(state, id);
			ptr->set_visible(state, false);
			colony_window = ptr.get();
			return ptr;
		} else if(name == "province_statistics") {
			auto ptr = make_element_by_type<province_view_statistics>(state, id);
			local_details_window = ptr.get();
			ptr->set_visible(state, false);
			return ptr;
		} else if(name == "province_buildings") {
			auto ptr = make_element_by_type<province_view_buildings>(state, id);
			local_buildings_window = ptr.get();
			ptr->set_visible(state, false);
			return ptr;
		} else if(name == "national_focus_window") {
			auto ptr = make_element_by_type<national_focus_window>(state, id);
			ptr->set_visible(state, false);
			nf_win = ptr.get();
			return ptr;
		} else if(name == "local_economy_view") {
			auto ptr = make_element_by_type<province_economy_window>(state, id);
			economy_window = ptr.get();
			return ptr;
		} else if(name == "deportation_campaign_window_native") {
			auto ptr = make_element_by_type<deportation_campaign_window>(state, id);
			deportation_window = ptr.get();
			ptr->set_visible(state, false);
			return ptr;
		} else {
			return nullptr;
		}
	}

	message_result get(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<dcon::province_id>()) {
			payload.emplace<dcon::province_id>(active_province);
			return message_result::consumed;
		} else if(payload.holds_type<dcon::nation_id>()) {
			dcon::nation_id nid = dcon::fatten(state.world, active_province).get_nation_from_province_ownership();
			payload.emplace<dcon::nation_id>(nid);
			return message_result::consumed;
		} else if(payload.holds_type<dcon::state_instance_id>()) {
			dcon::state_instance_id sid = dcon::fatten(state.world, active_province).get_state_membership();
			payload.emplace<dcon::state_instance_id>(sid);
			return message_result::consumed;
		} else if(payload.holds_type<dcon::commodity_id>()) {
			payload.emplace<dcon::commodity_id>(state.selected_trade_good);
			return message_result::consumed;
		} else if(payload.holds_type<dcon::market_id>()) {
			dcon::market_id mid = dcon::fatten(state.world, active_province).get_state_membership().get_market_from_local_market();
			payload.emplace<dcon::market_id>(mid);
			return message_result::consumed;
		}
		return message_result::unseen;
	}

	message_result set(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<deportation_campaign_toggle_signal>() && deportation_window) {
			bool show = !deportation_window->is_visible();
			if(show && active_province && !state.deportation_source_state_ui)
				state.deportation_source_state_ui = state.world.province_get_state_from_abstract_state_membership(active_province);
			deportation_window->set_visible(state, show);
			deportation_window->impl_on_update(state);
			return message_result::consumed;
		}
		if(payload.holds_type<deportation_campaign_open_signal>() && deportation_window) {
			deportation_window->set_visible(state, true);
			deportation_window->impl_on_update(state);
			return message_result::consumed;
		}
		return message_result::unseen;
	}

	void set_active_province(sys::state& state, dcon::province_id map_province) {
		if(bool(map_province)) {
			active_province = map_province;
			bool has_pinned_campaign = false;
			if(state.deportation_source_state_ui) {
				auto it = std::find_if(state.deportation_campaigns.begin(), state.deportation_campaigns.end(), [&](auto const& c) {
					return c.owner == state.local_player_nation && c.source_state == state.deportation_source_state_ui && !c.source_provinces.empty();
				});
				has_pinned_campaign = it != state.deportation_campaigns.end();
			}
			if(!has_pinned_campaign && (!deportation_window || !deportation_window->is_visible()))
				state.deportation_source_state_ui = state.world.province_get_state_from_abstract_state_membership(map_province);
			if(!is_visible())
				set_visible(state, true);
			else
				impl_on_update(state);
		} else {
			set_visible(state, false);
		}
	}

	void on_update(sys::state& state) noexcept override {
		header_window->impl_on_update(state);
		foreign_details_window->impl_on_update(state);
		local_details_window->impl_on_update(state);
		local_buildings_window->impl_on_update(state);
		colony_window->impl_on_update(state);
		economy_window->impl_on_update(state);
		if(deportation_window)
			deportation_window->impl_on_update(state);

		active_province = state.map_state.get_selected_province();
		bool has_pinned_campaign = false;
		if(state.deportation_source_state_ui) {
			auto it = std::find_if(state.deportation_campaigns.begin(), state.deportation_campaigns.end(), [&](auto const& c) {
				return c.owner == state.local_player_nation && c.source_state == state.deportation_source_state_ui && !c.source_provinces.empty();
			});
			has_pinned_campaign = it != state.deportation_campaigns.end();
		}
		if(active_province && !has_pinned_campaign && (!deportation_window || !deportation_window->is_visible()))
			state.deportation_source_state_ui = state.world.province_get_state_from_abstract_state_membership(active_province);

		//Hide unit builder if not our province
		auto n = state.world.province_get_nation_from_province_ownership(active_province);
		if(state.ui_state.build_province_unit_window && state.ui_state.build_province_unit_window->is_visible() && n != state.local_player_nation) {
			state.ui_state.build_province_unit_window->set_visible(state, false);
		}
	}

	friend class province_national_focus_button;
};

} // namespace ui
