#pragma once

#include <algorithm>
#include <vector>
#include <string>
#include <functional>
#include "gui_common_elements.hpp"
#include "gui_element_types.hpp"
#include "economy_ui_info.hpp"

namespace table {

enum column_type {
	button,
	text,
};

enum sort_order {
	undefined,
	ascending,
	descending
};

inline sort_order toggle_sort_order(const sort_order order) {
	switch(order) {
	case sort_order::undefined:
		return sort_order::ascending;
	case sort_order::ascending:
		return sort_order::descending;
	case sort_order::descending:
		return sort_order::ascending;
	default:
		return sort_order::ascending;
	}
}

struct sort_data {
	sort_order order;
	uint8_t sorted_index;
};

template<typename item_type>
void tooltip_fallback (sys::state& state, text::columnar_layout& contents, const item_type& a, std::string fallback) {
	auto box = text::open_layout_box(contents, 0);
	text::localised_format_box(state, contents, box, std::string_view(fallback));
	text::close_layout_box(contents, box);
}

template<typename item_type>
struct column {
	bool sortable = true;
	std::string header = "???";
	std::function<bool(sys::state& state, ui::element_base* container, const item_type & a, const item_type & b)> compare;
	std::function<std::string(sys::state& state, ui::element_base* container, const item_type& a)> view;
	std::function<void(
		sys::state& state,
		text::columnar_layout& contents,
		const item_type& a,
		std::string fallback
	)> update_tooltip = tooltip_fallback<item_type>;
	std::function<void(
		sys::state& state,
		ui::element_base* container,
		text::columnar_layout& contents,
		const item_type& a,
		std::string fallback
	)> update_cell_tooltip = nullptr;
	std::function<void(
		sys::state& state,
		text::columnar_layout& contents,
		std::string const& header_key
	)> update_header_tooltip = nullptr;
	std::function<ogl::color3f(sys::state& state, ui::element_base* container, const item_type& a)> text_color = nullptr;
	std::function<float(sys::state& state, ui::element_base* container, const item_type& a)> bar_ratio = nullptr;
	std::function<ogl::color3f(sys::state& state, ui::element_base* container, const item_type& a)> bar_color = nullptr;
	bool bar_overcap_marker = false;
	text::alignment align = text::alignment::center;
	int16_t width_override = 0;
	std::string cell_definition_string="thin_cell_number";
	std::string header_definition_string="thin_cell_number";
	bool has_tooltip = false;
};

template<typename item_type>
struct data {
	std::vector<column<item_type>> columns;
	std::vector<sort_data> sort_priority;
	std::vector<item_type> data;

	void toggle_sort_column_by_index(uint8_t column_index) {
		if(!columns[column_index].sortable) {
			return;
		}

		uint8_t offset = 0;
		bool offset_found = false;
		sort_order current_order = sort_order::undefined;
		for(uint8_t i = 0; i < sort_priority.size(); i++) {
			if(sort_priority[i].sorted_index == column_index) {
				offset_found = true;
				offset = i;
				current_order = sort_priority[i].order;
			}
		}

		if(offset_found) {
			auto begin = sort_priority.begin();
			sort_priority.erase(begin + offset);
		}

		sort_data new_sort_data = {};
		new_sort_data.order = toggle_sort_order(current_order);
		new_sort_data.sorted_index = column_index;
		sort_priority.push_back(new_sort_data);
	}

	void update_rows_order(sys::state& state, ui::element_base* container) {
		for(auto& order : sort_priority) {
			if(order.order == sort_order::ascending) {
				sys::merge_sort(
					data.begin(),
					data.end(),
					[&](const item_type& a, const item_type& b) {
						return columns[order.sorted_index].compare(state, container, a, b);
					}
				);
			} else {
				sys::merge_sort(
					data.begin(),
					data.end(),
					[&](const item_type& a, const item_type& b) {
						return columns[order.sorted_index].compare(state, container, b, a);
					}
				);
			}
		}
	}
};

struct sort_signal {
	uint8_t column;
};

struct table_header_tooltip_signal {
	text::columnar_layout* tooltip_layout;
	uint8_t column;
};

struct table_query_sort_state_signal {
	uint8_t column;
	sort_order order = sort_order::undefined;
	bool is_primary = false;
};

template<typename item_type>
class sort_button : public ui::button_element_base {
public:
	uint8_t column;
	std::string name;
	text::alignment align = text::alignment::center;
	bool styled = false;

	sort_button(uint8_t in_column, std::string in_name, text::alignment in_align = text::alignment::center, bool in_styled = false)
		: column(in_column), name(std::move(in_name)), align(in_align), styled(in_styled) { }

	void set_aligned_text(sys::state& state, std::string const& new_text) {
		if(new_text != cached_text) {
			cached_text = new_text;
			internal_layout.contents.clear();
			internal_layout.number_of_lines = 0;
			int16_t pad = (align == text::alignment::center) ? 0 : 4;
			int16_t avail = std::max<int16_t>(1, static_cast<int16_t>(base_data.size.x - pad * 2));
			text::single_line_layout sl{ internal_layout, text::layout_parameters{ pad, 0, avail, static_cast<int16_t>(base_data.size.y),
						base_data.data.button.font_handle, 0, align, black_text ? text::text_color::black : text::text_color::white, true, true },
				state.world.locale_get_native_rtl(state.font_collection.get_current_locale()) ? text::layout_base::rtl_status::rtl : text::layout_base::rtl_status::ltr };
			sl.add_text(state, cached_text);
		}
	}

	void button_action(sys::state& state) noexcept override {
		sort_signal signal = { };
		signal.column = column;
		send(state, parent, signal);
	}

	ui::tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return ui::tooltip_behavior::variable_tooltip;
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		table_header_tooltip_signal sig{};
		sig.column = column;
		sig.tooltip_layout = &contents;
		send<table_header_tooltip_signal>(state, parent, sig);
	}

	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		auto rtl = state.world.locale_get_native_rtl(state.font_collection.get_current_locale());
		table_query_sort_state_signal sort_q{};
		sort_q.column = column;
		sort_q = send_and_retrieve<table_query_sort_state_signal>(state, parent, sort_q);

		if(styled) {
			bool hovered = (this == state.ui_state.under_mouse);
			auto bg = hovered ? econ_info::palette::parchment_hover : econ_info::palette::header_band;
			econ_info::draw_rect(state, float(x), float(y), float(base_data.size.x), float(base_data.size.y), bg, base_data.get_rotation(), rtl);
			econ_info::draw_rect(state, float(x), float(y + base_data.size.y - 1), float(base_data.size.x), 1.f,
				sort_q.is_primary ? econ_info::palette::frame_bronze : econ_info::palette::divider_subtle, base_data.get_rotation(), rtl);
		}

		ui::button_element_base::render(state, x, y);

		if(sort_q.order != sort_order::undefined) {
			float cx = float(x + base_data.size.x - 6);
			if(align == text::alignment::left) {
				cx = float(x + base_data.size.x - 8);
			} else if(align == text::alignment::right) {
				cx = float(x + 6);
			}
			float cy = float(y) + float(base_data.size.y) * 0.5f;
			econ_info::draw_sort_arrow(state, cx, cy, sort_q.order == sort_order::ascending,
				sort_q.is_primary ? econ_info::palette::frame_dark : econ_info::palette::frame_bronze,
				base_data.get_rotation(), rtl);
		}
	}
};

struct table_cell_visual {
	bool has_custom_color = false;
	ogl::color3f custom_color{ 0.f, 0.f, 0.f };
	bool has_bar = false;
	float bar_ratio = 0.f;
	ogl::color3f bar_color{ 0.f, 0.f, 0.f };
	bool bar_overcap = false;
};

template<typename item_type>
struct table_signal {
	uint8_t column;
	uint8_t row;
	std::string text_to_set;
	bool is_hovered = false;
	table_cell_visual* visual = nullptr;
};

struct table_signal_cell_hover {
	uint8_t column;
	uint8_t row;
};

struct table_signal_cell_click {
	uint8_t column;
	uint8_t row;
};

struct table_signal_scroll {
	float scroll_amount;
};

struct table_has_tooltip_signal {
	bool has_tooltip = false;
	uint8_t column;
};

struct table_tooltip_callback_signal {
	text::columnar_layout* tooltip_layout;
	uint8_t column;
	uint8_t row;
};

template<typename item_type>
class entry : public ui::button_element_base {
public:
	uint8_t column;
	uint8_t row;
	bool is_hovered = false;
	text::alignment align = text::alignment::center;
	bool has_custom_color = false;
	ogl::color3f custom_color{ 0.f, 0.f, 0.f };
	bool has_bar = false;
	float bar_ratio = 0.f;
	ogl::color3f bar_color{ 0.f, 0.f, 0.f };
	bool bar_overcap = false;

	entry(uint8_t in_row, uint8_t in_column, text::alignment in_align = text::alignment::center)
		: column(in_column), row(in_row), align(in_align) { }

	void set_aligned_text(sys::state& state, std::string const& new_text) {
		if(new_text != cached_text) {
			cached_text = new_text;
			internal_layout.contents.clear();
			internal_layout.number_of_lines = 0;
			int16_t pad = (align == text::alignment::center) ? 0 : 4;
			int16_t avail = std::max<int16_t>(1, static_cast<int16_t>(base_data.size.x - pad * 2));
			text::single_line_layout sl{ internal_layout, text::layout_parameters{ pad, 0, avail, static_cast<int16_t>(base_data.size.y),
						base_data.data.button.font_handle, 0, align, black_text ? text::text_color::black : text::text_color::white, true, true },
				state.world.locale_get_native_rtl(state.font_collection.get_current_locale()) ? text::layout_base::rtl_status::rtl : text::layout_base::rtl_status::ltr };
			sl.add_text(state, cached_text);
		}
	}

	void on_update(sys::state& state) noexcept override {
		table_cell_visual vis{};
		table_signal<item_type> signal{ };
		signal.column = column;
		signal.row = row;
		signal.visual = &vis;
		auto response = send_and_retrieve<table_signal<item_type>>(state, parent, signal);
		set_aligned_text(state, response.text_to_set);
		has_custom_color = vis.has_custom_color;
		custom_color = vis.custom_color;
		has_bar = vis.has_bar;
		bar_ratio = vis.bar_ratio;
		bar_color = vis.bar_color;
		bar_overcap = vis.bar_overcap;
	}

	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		auto rtl = state.world.locale_get_native_rtl(state.font_collection.get_current_locale());
		if(has_bar && base_data.size.x > 8) {
			float bar_h = 2.f;
			float bar_y = float(y + base_data.size.y) - bar_h - 1.f;
			econ_info::draw_horizontal_bar(state, float(x + 4), bar_y, float(base_data.size.x - 8), bar_h,
				bar_ratio, bar_color, bar_overcap, base_data.get_rotation(), rtl);
		}

		if(!has_custom_color) {
			ui::button_element_base::render(state, x, y);
			return;
		}

		ui::image_element_base::render(state, x, y);
		if(internal_layout.contents.empty())
			return;
		auto linesz = state.font_collection.line_height(state, base_data.data.button.font_handle);
		if(linesz == 0.f)
			return;
		auto ycentered = (base_data.size.y - linesz) / 2 - (has_bar ? 1.f : 0.f);
		auto cmod = ui::get_color_modification(this == state.ui_state.under_mouse, disabled, interactable);
		for(auto& t : internal_layout.contents) {
			ui::render_text_chunk(state, t, float(x) + t.x, float(y) + ycentered, base_data.data.button.font_handle, custom_color, cmod);
		}
	}

	virtual ui::message_result on_mouse_move(sys::state& state, int32_t x, int32_t y, sys::key_modifiers mods) noexcept override {
		auto result = ui::button_element_base::on_mouse_move(state, x, y, mods);

		table_signal_cell_hover signal = { };
		signal.column = column;
		signal.row = row;

		send<table_signal_cell_hover>(state, parent, signal);
		return result;
	}

	void button_action(sys::state& state) noexcept override {
		table_signal_cell_click signal = { };
		signal.column = column;
		signal.row = row;

		send<table_signal_cell_click>(state, parent, signal);
	}

	ui::message_result test_mouse(sys::state& state, int32_t x, int32_t y, ui::mouse_probe_type t) noexcept override {
		return ui::message_result::consumed;
	}

	ui::message_result on_scroll(sys::state& state, int32_t x, int32_t y, float amount, sys::key_modifiers mods) noexcept override {
		table_signal_scroll signal{ };
		signal.scroll_amount = amount;
		send<table_signal_scroll>(state, parent, signal);

		return ui::message_result::consumed;
	}

	ui::tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		table_has_tooltip_signal signal = { };
		signal.column = column;
		signal = send_and_retrieve<table_has_tooltip_signal>(state, parent, signal);
		if(signal.has_tooltip) {
			return ui::tooltip_behavior::variable_tooltip;
		} else {
			return ui::tooltip_behavior::no_tooltip;
		}
	}

	void update_tooltip(sys::state& state, int32_t x, int32_t y, text::columnar_layout& contents) noexcept override {
		table_tooltip_callback_signal signal { };
		signal.row = row;
		signal.column = column;
		signal.tooltip_layout = &contents;
		send<table_tooltip_callback_signal>(state, parent, signal);
	}
};


template<typename item_type>
class body : public ui::container_base {
protected:
	class _scrollbar : public ui::autoscaling_scrollbar {
	public:
		void on_value_change(sys::state& state, int32_t v) noexcept override {
			static_cast<body*>(parent)->update(state);
		};
	};
public:
	_scrollbar* list_scrollbar = nullptr;
	std::vector<entry<item_type>*> cells{};
	int32_t scroll_pos;
	uint8_t columns;
	uint16_t rows;
	float scroll_impulse;

	body(uint8_t in_columns, uint8_t in_rows) {
		scroll_pos = 0;
		columns = in_columns;
		rows = in_rows;
		scroll_impulse = 0;
	}

	void update(sys::state& state) {
		auto rows_visible = cells.size() / columns;
		auto content_off_screen = int32_t(rows) - int32_t(rows_visible);

		scroll_pos = list_scrollbar->raw_value();
		if(content_off_screen <= 0) {
			list_scrollbar->set_visible(state, false);
			scroll_pos = 0;
		} else {
			list_scrollbar->change_settings(state, ui::mutable_scrollbar_settings{ 0, content_off_screen, 0, 0, false });
			list_scrollbar->set_visible(state, true);
			scroll_pos = std::min((int32_t)scroll_pos, content_off_screen);
		}

		for(size_t current_row = 0; current_row < rows_visible; current_row++) {
			for(uint8_t current_column = 0; current_column < columns; current_column++) {
				auto cell_index = current_row * columns + current_column;
				if(current_row > rows) {
					cells[cell_index]->set_visible(state, false);
				} else {
					cells[cell_index]->set_visible(state, true);
					cells[cell_index]->on_update(state);
				}
			}
		}
	}

	void on_create(sys::state& state) noexcept override {
		ui::container_base::on_create(state);

		auto ptr = ui::make_element_by_type<_scrollbar>(state, "standardlistbox_slider");
		list_scrollbar = static_cast<_scrollbar*>(ptr.get());
		add_child_to_front(std::move(ptr));
		list_scrollbar->scale_to_parent();
		update(state);
	}

	ui::message_result get(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<table_signal_scroll>()) {
			table_signal_scroll signal = any_cast<table_signal_scroll>(payload);
			auto amount = signal.scroll_amount;
			auto rows_visible = cells.size() / columns;
			auto content_off_screen = int32_t(rows - rows_visible);
			if(content_off_screen > 0) {	
				// for the sake of smooth scrolling:
				scroll_impulse += amount > 0 ? 1 : -1;
			} else {
				scroll_impulse = 0.f;
			}
		}
		return ui::container_base::get(state, payload);
	}

	ui::tooltip_behavior has_tooltip(sys::state& state) noexcept override {
		return ui::tooltip_behavior::no_tooltip;
	}
};

template<typename item_type>
class display : public ui::window_element_base {
public:
	body<item_type>* table_body = nullptr;
	std::string body_def;
	data<item_type> content;
	std::vector<uint16_t> widths;
	uint16_t row_height;

	uint8_t hovered_column = 0;
	uint8_t hovered_row = 0;
	bool column_is_hovered = false;

	bool use_modern_styling = false;
	std::vector<uint8_t> group_separators{};
	std::function<bool(sys::state& state, ui::element_base* container, const item_type& a)> is_row_selected = nullptr;
	std::function<void(sys::state& state, ui::element_base* container, const item_type& a)> row_callback;

	display(std::string body_definition, std::vector<column<item_type>> columns, bool modern_styling = false, std::vector<uint8_t> separators = {})
		: use_modern_styling(modern_styling), group_separators(std::move(separators)) {
		content.columns = columns;
		body_def = body_definition;
		row_callback = [](sys::state& state, ui::element_base* container, const item_type& a) {
			return;
		};
	}

	std::unique_ptr<element_base> make_child(sys::state& state, std::string_view name, dcon::gui_def_id id) noexcept override {
		if(name == body_def) {
			auto ptr_body = ui::make_element_by_type<body<item_type>>(
				state,
				id,
				(uint8_t)content.columns.size(), (uint8_t)0
			);
			table_body = static_cast<body<item_type>*>(ptr_body.get());

			// generate cells
			int16_t offset_y = 0;
			int16_t offset_x = 0;
			row_height = 0;
			uint8_t row = 0;
			while(offset_y + row_height <= base_data.size.y - 40) {
				for(uint8_t column_index = 0; column_index < content.columns.size(); column_index++) {
					auto& column = content.columns[column_index];
					auto ptr = ui::make_element_by_type<entry<item_type>>(
						state,
						column.cell_definition_string,
						row, column_index, column.align
					);
					if(column.width_override > 0) {
						ptr->base_data.size.x = column.width_override;
					}
					ptr->base_data.position.x += offset_x;
					ptr->base_data.position.y += offset_y;
					table_body->cells.push_back(static_cast<entry<item_type>*>(ptr.get()));
					offset_x += ptr->base_data.size.x;
					row_height = std::max<uint16_t>(row_height, (uint16_t)(ptr->base_data.size.y));
					table_body->add_child_to_front(std::move(ptr));
				}

				offset_x = 0;
				offset_y = offset_y + row_height;
				row++;
			}
			return ptr_body;
		}
		return nullptr;
	}

	void on_create(sys::state& state) noexcept override {
		window_element_base::on_create(state);

		int16_t offset_x = 0;
		for(uint8_t column_index = 0; column_index < content.columns.size(); column_index++) {
			auto& column = content.columns[column_index];
			auto def = state.ui_state.defs_by_name.find(
				state.lookup_key(column.header_definition_string)
			)->second.definition;
			auto ptr = ui::make_element_by_type<sort_button<item_type>>(
				state,
				def,
				column_index,
				column.header,
				column.align,
				use_modern_styling
			);
			if(column.width_override > 0) {
				ptr->base_data.size.x = column.width_override;
			}
			ptr->base_data.position.x += offset_x;
			ptr->set_aligned_text(state, text::produce_simple_string(state, column.header));

			widths.push_back(ptr->base_data.size.x);
			offset_x += ptr->base_data.size.x;
			add_child_to_front(std::move(ptr));
		}
	}

	ui::message_result get(sys::state& state, Cyto::Any& payload) noexcept override {
		if(payload.holds_type<table_signal<item_type>>()) {
			table_signal<item_type> signal = any_cast<table_signal<item_type>>(payload);
			auto index = signal.column;
			size_t data_idx = size_t(signal.row) + size_t(table_body->scroll_pos);
			if(data_idx < content.data.size()) {
				auto raw_data = content.data[data_idx];
				auto& col = content.columns[index];
				signal.text_to_set = col.view(state, this, raw_data);
				if(signal.visual) {
					if(col.text_color) {
						signal.visual->has_custom_color = true;
						signal.visual->custom_color = col.text_color(state, this, raw_data);
					}
					if(col.bar_ratio) {
						signal.visual->has_bar = true;
						signal.visual->bar_ratio = col.bar_ratio(state, this, raw_data);
						signal.visual->bar_color = col.bar_color ? col.bar_color(state, this, raw_data) : econ_info::palette::positive_bar;
						signal.visual->bar_overcap = col.bar_overcap_marker;
					}
				}
			} else {
				signal.text_to_set = "";
			}

			if(column_is_hovered) {
				if(signal.column == hovered_column) {
					signal.is_hovered = true;
				}
			}

			payload.emplace<table_signal<item_type>>(signal);
			return ui::message_result::consumed;
		} else if(payload.holds_type<sort_signal>()) {
			sort_signal signal = any_cast<sort_signal>(payload);
			content.toggle_sort_column_by_index(signal.column);
			on_update(state);
			return ui::message_result::consumed;
		} else if(payload.holds_type<table_query_sort_state_signal>()) {
			table_query_sort_state_signal signal = any_cast<table_query_sort_state_signal>(payload);
			for(size_t i = 0; i < content.sort_priority.size(); ++i) {
				if(content.sort_priority[i].sorted_index == signal.column) {
					signal.order = content.sort_priority[i].order;
					signal.is_primary = (i + 1 == content.sort_priority.size());
				}
			}
			payload.emplace<table_query_sort_state_signal>(signal);
			return ui::message_result::consumed;
		} else if(payload.holds_type<table_header_tooltip_signal>()) {
			table_header_tooltip_signal signal = any_cast<table_header_tooltip_signal>(payload);
			if(signal.column < content.columns.size() && signal.tooltip_layout) {
				auto& col = content.columns[signal.column];
				if(col.update_header_tooltip) {
					col.update_header_tooltip(state, *(signal.tooltip_layout), col.header);
				} else {
					auto box = text::open_layout_box(*(signal.tooltip_layout), 0);
					text::localised_format_box(state, *(signal.tooltip_layout), box, std::string_view(col.header));
					text::close_layout_box(*(signal.tooltip_layout), box);
				}
			}
			return ui::message_result::consumed;
		} else if(payload.holds_type<table_signal_cell_hover>()) {
			table_signal_cell_hover signal = any_cast<table_signal_cell_hover>(payload);
			hovered_column = signal.column;
			hovered_row = signal.row;
			return ui::message_result::consumed;
		} else if(payload.holds_type<table_signal_cell_click>()) {
			table_signal_cell_click signal = any_cast<table_signal_cell_click>(payload);
			size_t data_idx = size_t(signal.row) + size_t(table_body->scroll_pos);
			if(data_idx < content.data.size()) {
				row_callback(state, this, content.data[data_idx]);
			}
			return ui::message_result::consumed;
		} else if(payload.holds_type<table_has_tooltip_signal>()) {
			table_has_tooltip_signal signal = any_cast<table_has_tooltip_signal>(payload);
			signal.has_tooltip = (signal.column < content.columns.size()) && content.columns[signal.column].has_tooltip;
			payload.emplace<table_has_tooltip_signal>(signal);
			return ui::message_result::consumed;
		} else if(payload.holds_type<table_tooltip_callback_signal>()) {
			table_tooltip_callback_signal signal = any_cast<table_tooltip_callback_signal>(payload);
			size_t data_idx = size_t(signal.row) + size_t(table_body->scroll_pos);
			if(signal.column < content.columns.size() && data_idx < content.data.size() && signal.tooltip_layout) {
				auto& col = content.columns[signal.column];
				if(col.update_cell_tooltip) {
					col.update_cell_tooltip(state, this, *(signal.tooltip_layout), content.data[data_idx], col.header);
				} else {
					col.update_tooltip(state, *(signal.tooltip_layout), content.data[data_idx], col.header);
				}
			}
			return ui::message_result::consumed;
		}
		return ui::container_base::get(state, payload);
	}

	void on_update(sys::state& state) noexcept override {
		content.update_rows_order(state, this);
		if(table_body != nullptr) {
			table_body->rows = (uint16_t)content.data.size();
			table_body->update(state);
		}
	}

	void render(sys::state& state, int32_t x, int32_t y) noexcept override {
		//smooth scrolling
		constexpr float dt = 0.99f;

		float impulse = table_body->scroll_impulse;
		if(impulse > dt) {
			table_body->scroll_impulse -= dt;
		} else if (impulse < -dt) {
			table_body->scroll_impulse += dt;
		} else {
			table_body->scroll_impulse = 0;
		}

		// if we jumped to another step: make a step
		if(std::floor(impulse) != std::floor(table_body->scroll_impulse)) {
			table_body->list_scrollbar->update_raw_value(state, table_body->list_scrollbar->raw_value() + (impulse < 0 ? 1 : -1));
			state.ui_state.last_tooltip = nullptr; //force update of tooltip
			table_body->update(state);
		}

		auto rtl = state.world.locale_get_native_rtl(
			state.font_collection.get_current_locale()
		);

		float total_width = 0.f;
		for(auto w : widths)
			total_width += float(w);
		if(total_width <= 0.f)
			total_width = float(base_data.size.x);

		if(use_modern_styling && table_body && row_height > 0 && !content.columns.empty()) {
			size_t rows_visible = table_body->cells.size() / content.columns.size();
			float body_y = float(y) + float(table_body->base_data.position.y);

			// Alternating row backgrounds + selected row highlight
			for(size_t r = 0; r < rows_visible; ++r) {
				float ry = body_y + float(r) * float(row_height);
				size_t data_idx = r + size_t(table_body->scroll_pos);
				bool selected = (is_row_selected && data_idx < content.data.size() && is_row_selected(state, this, content.data[data_idx]));
				if(selected) {
					econ_info::draw_rect(state, float(x), ry, total_width, float(row_height), econ_info::palette::parchment_selected, base_data.get_rotation(), rtl);
				} else if(r == hovered_row) {
					econ_info::draw_rect(state, float(x), ry, total_width, float(row_height), econ_info::palette::parchment_hover, base_data.get_rotation(), rtl);
				} else if((r % 2) == 1) {
					econ_info::draw_rect(state, float(x), ry, total_width, float(row_height), econ_info::palette::parchment_alt, base_data.get_rotation(), rtl);
				} else {
					econ_info::draw_rect(state, float(x), ry, total_width, float(row_height), econ_info::palette::parchment_bg, base_data.get_rotation(), rtl);
				}
			}

			// Subtle vertical column-group separators
			float sep_x = float(x);
			for(uint8_t i = 0; i < widths.size(); ++i) {
				sep_x += float(widths[i]);
				for(auto sep_col : group_separators) {
					if(sep_col == i) {
						econ_info::draw_rect(state, sep_x - 1.f, float(y), 1.f,
							float(table_body->base_data.position.y) + float(rows_visible) * float(row_height),
							econ_info::palette::divider_subtle, base_data.get_rotation(), rtl);
					}
				}
			}
		} else if(hovered_column < widths.size()) {
			float tinted_column_x = (float)x;
			for(uint8_t i = 0; i < hovered_column; i++) {
				tinted_column_x += (float)(widths[i]);
			}
			float tinted_column_width = (float)(widths[hovered_column]);
			float tinted_column_y = (float)y;
			float tinted_column_height = (float)(base_data.size.y);

			ogl::render_tinted_rect(state,
				tinted_column_x, tinted_column_y,
				tinted_column_width, tinted_column_height,
				0.9f, 0.8f, 0.8f,
				base_data.get_rotation(), false,
				rtl
			);

			float hovered_row_x = float(x);
			float hovered_row_width = float(base_data.size.x);
			float hovered_row_height = float(row_height);
			float hovered_row_y = float(y) + float(table_body->base_data.position.y) + row_height * hovered_row;

			ogl::render_tinted_rect(state,
				hovered_row_x, hovered_row_y,
				hovered_row_width, hovered_row_height,
				0.9f, 0.8f, 0.8f,
				base_data.get_rotation(), false,
				rtl
			);
		}

		ui::window_element_base::render(state, x, y);
	}
};

}
