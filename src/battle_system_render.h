#pragma once
#include "anim.h"

struct BattleContext;
struct AssetLibrary;
typedef struct Renderer Renderer;

struct BattleRenderContext
{
	// external systems
	struct AssetLibrary *assets;
	Renderer *renderer;
	//
	struct SkeletalMeshInstance mesh_instances[2];
};

void battle_render_init(struct BattleRenderContext *rctx, struct BattleContext *ctx);
void battle_render_term(struct BattleRenderContext *rctx);

void battle_render(struct BattleRenderContext *rctx, struct BattleContext *ctx);
