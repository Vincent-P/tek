#pragma once

struct PlayerEntity;
struct BattleNonState;

void ed_display_player_entity(const char* id, struct PlayerEntity *player);
void ed_display_debug_menu(struct BattleNonState *nonstate);
