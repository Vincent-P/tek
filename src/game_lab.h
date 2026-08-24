#pragma once
#include "battle_system.h"

#define REPLAY_LENGTH_IN_FRAMES (60*60*60) // 1 hour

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
};

struct LabSettings
{
	enum LabDummyAction dummy_action;
};


struct Lab
{
	struct LabSettings settings;

	struct BattleState previous_frame_sim_state;

	// State
	enum LabState state;
	enum LabState pause_previous_state;

	// UI data
	bool pause_resume_pressed;
	bool pause_mainmenu_pressed;
	int pause_selected_index;
};


void lab_init(struct Game *game);
void lab_term(struct Game *game);
bool lab_update(struct Game *game, struct GameUpdateContext const *ctx);
void lab_render(struct Game *game);
