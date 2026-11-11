#include "game_lab.h"

#include "battle_system.h"
#include "game.h"
#include "ui_helpers.h"
#include <adjust.h>
#include <stdio.h>
#include <tracy/tracy/TracyC.h>

void lab_new_match(struct Game *game)
{
	struct Simulation *simulation = &game->simulation;

	memset(&simulation->battle_context, 0, sizeof(simulation->battle_context));
	simulation->battle_context.assets = game->assets;
	simulation->battle_context.battle_non_state.rounds_first_to = 1;
	battle_state_init(&simulation->battle_context);

	simulation->render_context.renderer = game->renderer;
	simulation->render_context.assets = game->assets;
	battle_render_init(&simulation->render_context, &simulation->battle_context);
}

void lab_init(struct Game *game)
{
	printf("LAB: Init\n");
	memset(&game->lab, 0, sizeof(struct Lab));
	lab_new_match(game);
}

static void _exit_lab(struct Game *game)
{
	printf("LAB: Exit to mainmenu\n");

	battle_state_term(&game->simulation.battle_context);
	battle_render_term(&game->simulation.render_context);
	game->current_state = GAME_STATE_MAIN_MENU;
	memset(&game->mainmenu, 0, sizeof(struct MainMenu));
}

// Compute frame advantage by simulating battle state and checking idle state!
int _compute_advantage(struct Lab *data, struct Simulation *simulation)
{
	// save state
	memcpy(&data->previous_frame_sim_state, &simulation->battle_context.battle_state, sizeof(struct BattleState));

	int p1_recover_frame = -1;
	int p2_recover_frame = -1;
	struct BattleInputs neutral_inputs = (struct BattleInputs){0};
	for (int i = 0; i < 120; ++i) {
		enum BattleFrameResult temp_result = battle_simulate_frame(&simulation->battle_context, neutral_inputs);
		if (temp_result != BATTLE_FRAME_RESULT_CONTINUE) {
			break;
		}
		bool const has_p1_recovered = simulation->battle_context.battle_state.p1_entity.tek.status == CHARACTER_STATUS_IDLE;
		bool const has_p2_recovered = simulation->battle_context.battle_state.p2_entity.tek.status == CHARACTER_STATUS_IDLE;
		if (p1_recover_frame == -1 && has_p1_recovered) {
			p1_recover_frame = i;
		}
		if (p2_recover_frame == -1 && has_p2_recovered) {
			p2_recover_frame = i;
		}
	}
	int advantage = p2_recover_frame - p1_recover_frame;

	// restore state
	memcpy(&simulation->battle_context.battle_state, &data->previous_frame_sim_state, sizeof(struct BattleState));
	return advantage;
}

bool lab_update(struct Game *game, struct GameUpdateContext const *ctx)
{
	struct Inputs const* inputs = game->inputs;
	struct Lab *data = &game->lab;
	struct Simulation *simulation = &game->simulation;

	if (data->state != LAB_STATE_PAUSE) {
		if (inputs->buttons_was_pressed[InputButtons_Escape]
		    || inputs->gamepad_buttons_is_down[InputGamepadButtons_START]) {
			data->pause_previous_state = data->state;
			data->state = LAB_STATE_PAUSE;
		}
	} else {
		if (inputs->buttons_was_pressed[InputButtons_Escape]
		    || inputs->gamepad_buttons_is_down[InputGamepadButtons_START]) {
			data->pause_resume_pressed = true;
		}
	}


	bool result = false;
	switch (data->state) {
	case LAB_STATE_PLAY: {
		// Playing. Read inputs and simulate battle.
		simulation->accumulator += ctx->previous_frame_time;
		const uint64_t dt = 16;
		while (simulation->accumulator >= dt) {
			TracyCZoneN(f, "Battle Frame", true);
			struct BattleInputs battle_inputs = battle_read_input(inputs);
			if (data->p2_input_queue_length > 0) {
				battle_inputs.player2 = data->p2_input_queue[--data->p2_input_queue_length];
			}
			enum BattleFrameResult battle_result = battle_simulate_frame(&simulation->battle_context, battle_inputs);
			TracyCZoneEnd(f);

			bool p2_status_changed = simulation->battle_context.battle_state.p2_entity.tek.status_has_changed != 0;
			if (p2_status_changed) {

				// Detect hits to block in time.
				if (simulation->battle_context.battle_state.p2_entity.tek.status == CHARACTER_STATUS_HITSTUN) {
					// p2 was hit!
					enum LabDummyAction action = data->p2_hit_count == 0 ? data->settings.default_action : data->settings.after_block_action;

					if (action != DUMMY_ACTION_STANDING) {
						struct tek_Character *p1_char = tek_characters + simulation->battle_context.battle_state.p1_entity.tek.character_id;
						struct tek_Move *p1_move = tek_character_find_move(p1_char, simulation->battle_context.battle_state.p1_entity.tek.current_move_id);
						enum tek_HitLevel hit_level = p1_move->hit_level;

						if (action == DUMMY_ACTION_BLOCK_ALL) {
							if (hit_level == TEK_HIT_LEVEL_LOW) {
								battle_inputs.player2.motion = TEK_MOTION_INPUT_DB;
							} else {
								battle_inputs.player2.motion = TEK_MOTION_INPUT_B;
							}
							battle_inputs.player2.actions = 0;
						} else if (action == DUMMY_ACTION_BLOCK_STANDING) {
							if (hit_level == TEK_HIT_LEVEL_MID || hit_level == TEK_HIT_LEVEL_HIGH) {
								battle_inputs.player2.motion = TEK_MOTION_INPUT_B;
								battle_inputs.player2.actions = 0;
							} else {
								// low attack, standing block won't work
							}
						} else if (action == DUMMY_ACTION_CROUCH_BLOCK) {
							if (hit_level == TEK_HIT_LEVEL_LOW || hit_level == TEK_HIT_LEVEL_MID) {
								battle_inputs.player2.motion = TEK_MOTION_INPUT_DB;
								battle_inputs.player2.actions = 0;
							} else {
								// high attack, crouch block won't work (high crush)
							}
						}

						// revert battle state
						memcpy(&simulation->battle_context.battle_state, &data->previous_frame_sim_state, sizeof(struct BattleState));
						// simulate again with new inputs
						battle_result = battle_simulate_frame(&simulation->battle_context, battle_inputs);
					}

					int p1_advantage = _compute_advantage(data, simulation);
					if (p1_advantage >= 0) {
						printf("advantage: +%d\n", p1_advantage);
					} else {
						printf("advantage: %d\n", p1_advantage);
					}
					printf("hit count: %d\n", data->p2_hit_count);
					data->p2_hit_count += 1;
					data->p2_last_hit_count_frame = simulation->battle_context.battle_state.frame_number;

				} else if (simulation->battle_context.battle_state.p2_entity.tek.status == CHARACTER_STATUS_IDLE) {
					if (data->p2_hit_count > 0) {
						if (data->settings.after_block_action == DUMMY_ACTION_SIDESTEP_LEFT) {
							battle_inputs.player2.motion = TEK_MOTION_INPUT_U;
							battle_inputs.player2.actions = 0;

							// HACK: if the character status is IDLE, we should be able to sidestep next frame!
							// Why do we have to queue this input for 2 frames?
							data->p2_input_queue[data->p2_input_queue_length++] = battle_inputs.player2;
							data->p2_input_queue[data->p2_input_queue_length++] = battle_inputs.player2;
						} else if (data->settings.after_block_action == DUMMY_ACTION_SIDESTEP_RIGHT) {
							battle_inputs.player2.motion = TEK_MOTION_INPUT_D;
							battle_inputs.player2.actions = 0;

							// HACK: if the character status is IDLE, we should be able to sidestep next frame!
							// Why do we have to queue this input for 2 frames?
							data->p2_input_queue[data->p2_input_queue_length++] = battle_inputs.player2;
							data->p2_input_queue[data->p2_input_queue_length++] = battle_inputs.player2;
						}
					}
				}
			}

			memcpy(&data->previous_frame_sim_state, &simulation->battle_context.battle_state, sizeof(struct BattleState));
			simulation->t += dt;
			simulation->accumulator -= dt;
			if (data->p2_last_hit_count_frame + 150 < simulation->battle_context.battle_state.frame_number) {
				data->p2_hit_count = 0;
			}

			if (battle_result != BATTLE_FRAME_RESULT_CONTINUE) {
				// The battle is done, restart the simulation from initial state
				battle_state_term(&game->simulation.battle_context);
				battle_render_term(&game->simulation.render_context);
				lab_new_match(game);
				break;
			}
		}

		break;
	}

	case LAB_STATE_PAUSE: {
		if (data->pause_resume_pressed) {
			data->pause_resume_pressed = false;
			data->state = data->pause_previous_state;
			ASSERT(data->state != LAB_STATE_PAUSE);
		}
		if (data->pause_mainmenu_pressed) {
			data->pause_mainmenu_pressed = false;
			_exit_lab(game);
			result = true;
		}


		break;
	}
	}

	return result;
}


static void _lab_render_player_input(UiHierarchy *h, struct BattleState const* battle_state, struct TekPlayerComponent const *p1)
{
	uint32_t count = INPUT_BUFFER_SIZE;
	if (p1->input_buffer_head < count) {
		count = (uint32_t)p1->input_buffer_head;
	}

	uint32_t it = (uint32_t)p1->input_buffer_head-1;
	uint32_t p1_cur_input_index = it % INPUT_BUFFER_SIZE;
	struct BattleInput input = p1->input_buffer[p1_cur_input_index];
	uint32_t frame = battle_state->frame_number;
	for (uint32_t i = 0; i < count; i++, it--) {
		uint32_t cur_input_index = it % INPUT_BUFFER_SIZE;
		if (p1->input_buffer[cur_input_index].motion == input.motion
		    && p1->input_buffer[cur_input_index].actions == input.actions) {
			// Input is the same from the previous one
		} else {
			// Input is different, display
			struct BattleInput next_input = p1->input_buffer[cur_input_index];
			uint32_t next_frame = battle_state->frame_number - i;

			uint32_t duration = frame - next_frame;
			char label[64] = {0};
			uint32_t label_length = sprintf(label, "%s %s - %u", _get_motion_label(input), _get_action_label(input), duration);
			ui_label(h, "input", ui_string(label, label_length), label_length, 24.0f, 0xFF000000);


			input = next_input;
			frame = next_frame;
		}
		if (it == 0) {
			break;
		}
	}
	// Last input
	uint32_t duration = frame - (battle_state->frame_number - count);
	char label[64] = {0};
	uint32_t label_length = sprintf(label, "%s %s - %u", _get_motion_label(input), _get_action_label(input), duration);
	ui_label(h, "input", ui_string(label, label_length), label_length, 24.0f, 0xFF000000);
}



static bool _lab_render_button(UiHierarchy *h, const char *label, bool selected)
{
	static ADJUST_CONST_FLOAT(FONT_SIZE, 48.0f);
	static ADJUST_CONST_FLOAT(HOVER_FONT_SIZE, 64.0f);

	static ADJUST_CONST_INT(COLOR, 0xFF000000);
	static ADJUST_CONST_INT(HOVER_COLOR, 0xFF0403e8);

	UiWidgetId row = ui_push_container(h, "row", UI_WidgetFlag_Clickable, (UiSize){0}, (UiSize){0});
	UiWidgetInputs inputs = ui_widget_behavior(h, row);
	{
		int color = (selected || inputs.hovered) ? HOVER_COLOR : COLOR;
		float font_size = (selected || inputs.hovered) ? HOVER_FONT_SIZE : FONT_SIZE;
		ui_label_nt(h, "name", label, font_size, color);
	}
	ui_pop_parent(h);

	return inputs.clicked;
}

void lab_render(struct Game *game)
{
	struct Inputs const *inputs = game->inputs;
	struct Lab *data = &game->lab;
	struct Simulation *simulation = &game->simulation;
	battle_render(&simulation->render_context, &simulation->battle_context);


	struct BattleState const* battle_state = &simulation->battle_context.battle_state;
	struct TekPlayerComponent const *p1 = &battle_state->p1_entity.tek;
	struct TekPlayerComponent const *p2 = &battle_state->p2_entity.tek;

	float p1_hp_filled = saturate(simulation->battle_context.battle_state.p1_entity.tek.hp * 0.01f);
	float p2_hp_filled = saturate(simulation->battle_context.battle_state.p2_entity.tek.hp * 0.01f);
	int rounds_first_to = simulation->battle_context.battle_non_state.rounds_first_to;
	int rounds_p1_won = simulation->battle_context.battle_non_state.rounds_p1_won;
	int rounds_p2_won = simulation->battle_context.battle_non_state.rounds_p2_won;

	UiHierarchy *h = &game->ui;

	if (data->state == LAB_STATE_PLAY) {
		UiWidgetId outer = ui_push_container(h, "vertical_container", 0, UI_SIZE_PERCENT(1.0f), UI_SIZE_PERCENT(1.0f));
		ui_widget_set_layout(h, outer, 1, 16.0f); // Y=11


		const int OUTLINE_COLOR = ADJUST_INT(0xFFecf4f1);
		const int FILLED_COLOR = ADJUST_INT(0xFF02e9fb);
		const int EMPTY_COLOR = ADJUST_INT(0xFF00008e);
		//  light grey - ecf4f1
		//  yellow - 02e9fb
		//  green - 37cf29
		//  dark red - 00008e
		//  red - 0000fc

		// header bar
		ui_push_container(h, "header_bar", 0, UI_SIZE_PERCENT(1.0f), (UiSize){0});
		{
			UiWidgetId p1_bar = ui_push_container(h, "p1_bar", 0, UI_SIZE_FLEX_AUTO, (UiSize){0});
			ui_widget_set_layout(h, p1_bar, UI_AXIS_Y, 4.0f);
			{
				UiWidgetId hp_bar = ui_push_container(h, "health_bar", 0, UI_SIZE_PERCENT(1.0f), UI_SIZE_PIXELS(50.0f));
				ui_widget_set_layout(h, hp_bar, UI_AXIS_X, 2.0f); // 4px padding
				ui_widget_set_color(h, hp_bar, OUTLINE_COLOR);
				{
					float empty_bar_percent = 1.0f - p1_hp_filled;
					float filled_bar_percent = p1_hp_filled;

					UiWidgetId emptyhealth = ui_widget_make(h, 0, "empty_health");
					ui_widget_set_size_x(h, emptyhealth, UI_SIZE_PERCENT(empty_bar_percent));
					ui_widget_set_size_y(h, emptyhealth, UI_SIZE_PERCENT(1.0f));
					ui_widget_set_color(h, emptyhealth, EMPTY_COLOR);

					UiWidgetId filledhealth = ui_widget_make(h, 0, "filled_health");
					ui_widget_set_size_x(h, filledhealth, UI_SIZE_PERCENT(filled_bar_percent));
					ui_widget_set_size_y(h, filledhealth, UI_SIZE_PERCENT(1.0f));
					ui_widget_set_color(h, filledhealth, FILLED_COLOR);
				}
				ui_pop_parent(h);

				ui_push_container(h, "info", 0, UI_SIZE_FLEX_AUTO, (UiSize){0});
				{
					const char *name_str = "SuperBob";
					uint32_t name_len = (uint32_t)strlen(name_str);
					ui_label(h, "name", ui_string(name_str, name_len), name_len, 24.0f, 0xFF880000);

					UiWidgetId padding = ui_widget_make(h, 0, "padding");
					ui_widget_set_size_x(h, padding, UI_SIZE_FLEX_AUTO);
					ui_widget_set_size_y(h, padding, UI_SIZE_PIXELS(10.0f));

					ui_push_parent(h, ui_widget_make(h, 0, "rounds"));
					for (int i = 1; i <= rounds_first_to; ++i) {
						const char *label = (i <= rounds_p1_won) ? "X" : "O";
						ui_label(h, "icon", label, 1, 24.0f, 0xFF880000);
					}
					ui_pop_parent(h);

				}
				ui_pop_parent(h);
			}
			ui_pop_parent(h);


			UiWidgetId padding = ui_push_parent(h, ui_widget_make(h, 0, "padding"));
			ui_widget_set_layout(h, padding, 0, 8.0f);
			{
				ui_label(h, "timer", "59", 2, 50.0f, 0xFF000000);
			}
			ui_pop_parent(h);

			UiWidgetId p2_bar = ui_push_container(h, "p2_bar", 0, UI_SIZE_FLEX_AUTO, (UiSize){0});
			ui_widget_set_layout(h, p2_bar, UI_AXIS_Y, 4.0f);
			{
				UiWidgetId hp_bar = ui_push_container(h, "health_bar", 0, UI_SIZE_PERCENT(1.0f), UI_SIZE_PIXELS(50.0f));
				ui_widget_set_layout(h, hp_bar, UI_AXIS_X, 2.0f); // 4px padding
				ui_widget_set_color(h, hp_bar, OUTLINE_COLOR);
				{
					float empty_bar_percent = 1.0f - p2_hp_filled;
					float filled_bar_percent = p2_hp_filled;

					UiWidgetId filledhealth = ui_widget_make(h, 0, "filled_health");
					ui_widget_set_size_x(h, filledhealth, UI_SIZE_PERCENT(filled_bar_percent));
					ui_widget_set_size_y(h, filledhealth, UI_SIZE_PERCENT(1.0f));
					ui_widget_set_color(h, filledhealth, FILLED_COLOR);

					UiWidgetId emptyhealth = ui_widget_make(h, 0, "empty_health");
					ui_widget_set_size_x(h, emptyhealth, UI_SIZE_PERCENT(empty_bar_percent));
					ui_widget_set_size_y(h, emptyhealth, UI_SIZE_PERCENT(1.0f));
					ui_widget_set_color(h, emptyhealth, EMPTY_COLOR);
				}
				ui_pop_parent(h);

				ui_push_container(h, "info", 0, UI_SIZE_FLEX_AUTO, (UiSize){0});
				{
					ui_push_parent(h, ui_widget_make(h, 0, "rounds"));
					for (int i = 1; i <= rounds_first_to; ++i) {
						const char *label = (i <= rounds_p2_won) ? "X" : "O";
						ui_label(h, "icon", label, 1, 24.0f, 0xFF880000);
					}
					ui_pop_parent(h);

					padding = ui_widget_make(h, 0, "padding");
					ui_widget_set_size_x(h, padding, UI_SIZE_FLEX_AUTO);
					ui_widget_set_size_y(h, padding, UI_SIZE_PIXELS(10.0f));

					const char *name_str = "Seb";
					uint32_t name_len = (uint32_t)strlen(name_str);
					ui_label(h, "name", ui_string(name_str, name_len), name_len, 24.0f, 0xFF880000);
				}
				ui_pop_parent(h);
			}
			ui_pop_parent(h);
		}
		ui_pop_parent(h);


		// input replay
		ui_push_container(h, "hud", 0, UI_SIZE_PERCENT(1.0f), UI_SIZE_FLEX_AUTO);
		{
			ui_push_column(h, "p1_input", 0);
			_lab_render_player_input(h, battle_state, p1);
			ui_pop_column(h);

			UiWidgetId padding = ui_widget_make(h, 0, "padding");
			ui_widget_set_size_x(h, padding, (UiSize){UI_SIZE_KIND_FLEX, 1.0f});
			ui_widget_set_size_y(h, padding, (UiSize){UI_SIZE_KIND_FLEX, 1.0f});

			ui_push_column(h, "p2_input", 0);
			_lab_render_player_input(h, battle_state, p2);
			ui_pop_column(h);
		}
		ui_pop_parent(h);
		ui_pop_parent(h);
	}


	// pause menu
	if (data->state == LAB_STATE_PAUSE) {
		if (inputs->buttons_was_pressed[InputButtons_W]) {
			if (data->pause_row_selected_index > 0) {
				data->pause_row_selected_index -= 1;
			}
		}
		if (inputs->buttons_was_pressed[InputButtons_S]) {
			if (data->pause_row_selected_index < 3) {
				data->pause_row_selected_index += 1;
			}
		}

		bool left_pressed = inputs->buttons_was_pressed[InputButtons_A] || inputs->gamepad_buttons_is_down[InputGamepadButtons_DPAD_LEFT];
		bool right_pressed = inputs->buttons_was_pressed[InputButtons_D] || inputs->gamepad_buttons_is_down[InputGamepadButtons_DPAD_RIGHT];
		if (left_pressed || right_pressed) {
			if (data->pause_row_selected_index == 1) {
				if (left_pressed) {
					if (data->settings.default_action > 0) {
						data->settings.default_action--;
					}
				}
				if (right_pressed) {
					if (data->settings.default_action + 1 < DUMMY_ACTION_COUNT) {
						data->settings.default_action++;
					}
				}
			}
			if (data->pause_row_selected_index == 2) {
				if (left_pressed) {
					if (data->settings.after_block_action > 0) {
						data->settings.after_block_action--;
					}
				}
				if (right_pressed) {
					if (data->settings.after_block_action + 1 < DUMMY_ACTION_COUNT) {
						data->settings.after_block_action++;
					}
				}
			}
		}

		UiWidgetId outer = ui_push_container(h, "vertical_container", 0, UI_SIZE_PERCENT(1.0f), UI_SIZE_PERCENT(1.0f));
		ui_widget_set_layout(h, outer, 1, 128.0f);
		{
			const char *dummy_action_names[] = {
				"standing",
				"standing block",
				"crouch block",
				"block all",
				"sidestep left",
				"sidestep right",
			};
			char default_action_label[64] = {0};
			int default_action_label_len = sprintf(default_action_label, "Action: %s", dummy_action_names[data->settings.default_action]);
			char after_block_action_label[64] = {0};
			int after_block_action_label_len = sprintf(after_block_action_label, "After hit or block: %s", dummy_action_names[data->settings.after_block_action]);

			data->pause_resume_pressed = _lab_render_button(h, "Resume", data->pause_row_selected_index == 0);
			ui_label(h, "default_action", ui_string(default_action_label, default_action_label_len), default_action_label_len, 48.0f, data->pause_row_selected_index == 1 ? 0xFF0403e8 : 0xFF000000);
			ui_label(h, "after_blcok_action", ui_string(after_block_action_label, after_block_action_label_len), after_block_action_label_len, 48.0f, data->pause_row_selected_index == 2 ? 0xFF0403e8 : 0xFF000000);
			data->pause_mainmenu_pressed = _lab_render_button(h, "Return to main menu ", data->pause_row_selected_index == 3);
		}
		ui_pop_parent(h);


		// Important to set pressed boolean *AFTER* the UI set it to false if the button is not pressed
		bool activate_pressed = inputs->buttons_was_pressed[InputButtons_U] || inputs->gamepad_buttons_is_down[InputGamepadButtons_SOUTH];
		if (activate_pressed) {
			if (data->pause_row_selected_index == 0) {
				data->pause_resume_pressed = true;
			}
			if (data->pause_row_selected_index == 3) {
				data->pause_mainmenu_pressed = true;
			}
		}
	}

}
