#pragma once
#include "battle_system.h"

#define REPLAY_LENGTH_IN_FRAMES (60*60*60) // 1 hour

struct Game;
struct GameUpdateContext;

enum LabState
{
	LAB_STATE_PLAY,
	LAB_STATE_PAUSE,
};

enum LabDummyAction
{
	DUMMY_ACTION_STANDING,
	DUMMY_ACTION_BLOCK_STANDING,
	DUMMY_ACTION_CROUCH_BLOCK,
	DUMMY_ACTION_BLOCK_ALL,
	DUMMY_ACTION_SIDESTEP_LEFT,
	DUMMY_ACTION_SIDESTEP_RIGHT,
	DUMMY_ACTION_COUNT,
};

struct LabSettings
{
	enum LabDummyAction default_action;
	enum LabDummyAction after_block_action;
};


struct Lab
{
	struct LabSettings settings;

	struct BattleState previous_frame_sim_state;

	// State
	enum LabState state;
	enum LabState pause_previous_state;
	uint32_t p2_last_hit_count_frame;
	int p2_hit_count;
	struct BattleInput p2_input_queue[32];
	int p2_input_queue_length;

	// UI data
	bool pause_resume_pressed;
	bool pause_mainmenu_pressed;
	int pause_row_selected_index;
};


void lab_init(struct Game *game);
void lab_term(struct Game *game);
bool lab_update(struct Game *game, struct GameUpdateContext const *ctx);
void lab_render(struct Game *game);
