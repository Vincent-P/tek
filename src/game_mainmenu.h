#pragma once
#include "core.h"

struct Game;
struct GameUpdateContext;


struct MainMenu
{
	bool lab_pressed;
	bool local_pressed;
	bool network_host_pressed;
	bool network_join_pressed;
};


void mainmenu_init(struct MainMenu *mainmenu);
void mainmenu_term(struct MainMenu *mainmenu);
bool mainmenu_update(struct Game *game, struct GameUpdateContext const *ctx);
void mainmenu_render(struct Game *game);
