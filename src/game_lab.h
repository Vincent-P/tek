#pragma once
#include "battle_system.h"

#define REPLAY_LENGTH_IN_FRAMES (60*60*60) // 1 hour

enum LabState
{
	LAB_STATE_PLAY,
	LAB_STATE_PAUSE,
};



struct Lab
{

	// States
	enum LabState state;
	enum LabState pause_previous_state;

	// UI data
	bool pause_resume_pressed;
	bool pause_options_pressed;
	bool pause_mainmenu_pressed;
};


void lab_init(struct Game *game);
void lab_term(struct Game *game);
bool lab_update(struct Game *game, struct GameUpdateContext const *ctx);
void lab_render(struct Game *game);
