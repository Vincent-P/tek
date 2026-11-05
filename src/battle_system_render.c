#include "battle_system_render.h"

#include "battle_system.h"
#include "debugdraw.h"
#include "editor.h"
#include "renderer.h"
#include <tracy/tracy/TracyC.h>

void battle_render_init_player(struct BattleRenderContext *rctx, struct PlayerEntity *p, uint32_t iplayer)
{
	struct tek_Character *c = tek_characters + p->tek.character_id;
	SkeletalMeshAsset const *skeletal_mesh = asset_library_get_skeletal_mesh(rctx->assets, c->skeletal_mesh_id);
	AnimSkeleton const *anim_skeleton = asset_library_get_anim_skeleton(rctx->assets, c->anim_skeleton_id);

	struct SkeletalMeshInstanceData render_instance_data = {0};
	render_instance_data.mesh = skeletal_mesh;
	render_instance_data.dynamic_data_mesh = &rctx->mesh_instances[iplayer];
	render_instance_data.dynamic_data_spatial = &p->spatial;
	render_instance_data.dynamic_data_tek = &p->tek;
	renderer_register_skeletal_mesh_instance(rctx->renderer, render_instance_data);

	skeletal_mesh_create_instance(skeletal_mesh, &rctx->mesh_instances[iplayer], anim_skeleton);
}


void battle_render_init(struct BattleRenderContext *rctx, struct BattleContext *ctx)
{
	renderer_clear_skeletal_mesh_instances(rctx->renderer);

	battle_render_init_player(rctx, &ctx->battle_state.p1_entity, 0);
	battle_render_init_player(rctx, &ctx->battle_state.p2_entity, 1);
}

void battle_render_term(struct BattleRenderContext *rctx)
{
	renderer_clear_skeletal_mesh_instances(rctx->renderer);
}

void battle_render(struct BattleRenderContext *rctx, struct BattleContext *ctx)
{
	TracyCZoneN(f, "BattleRender", true);
	struct BattleState *state = &ctx->battle_state;
	struct BattleNonState *nonstate = &ctx->battle_non_state;
	struct PlayerEntity *players[] = {&state->p1_entity, &state->p2_entity};
	struct PlayerNonEntity *nonplayers[] = {
		&nonstate->p1_nonentity,
		&nonstate->p2_nonentity,
	};
	struct tek_Character *characters[] = {
		tek_characters + players[0]->tek.character_id,
		tek_characters + players[1]->tek.character_id,
	};

	ed_display_player_entity("Player 1", &state->p1_entity);
	ed_display_player_entity("Player 2", &state->p2_entity);
	ed_display_debug_menu(nonstate);

	// -- debug draw
	debug_draw_reset();

	// apply animation pose to render skeletons
	for (uint32_t iplayer = 0; iplayer < ARRAY_LENGTH(players); ++iplayer) {
		skeletal_mesh_apply_pose(&rctx->mesh_instances[iplayer], &nonplayers[iplayer]->pose);
	}

	// Evaluate anims
	if (nonstate->draw_bones) {
		for (uint32_t iplayer = 0; iplayer < ARRAY_LENGTH(players); ++iplayer) {
			struct AnimSkeleton const *anim_skeleton = asset_library_get_anim_skeleton(ctx->assets, players[iplayer]->anim_skeleton.anim_skeleton_id);
			struct Animation const *animation = asset_library_get_animation(ctx->assets, players[iplayer]->animation.animation_id);
			(void)animation;
			// Debug draw animated pose
			for (uint32_t ibone = 0; ibone < anim_skeleton->bones_length; ibone++) {
				Float3 p;
				p.x = F34(nonplayers[iplayer]->pose.global_transforms[ibone], 0, 3);
				p.y = F34(nonplayers[iplayer]->pose.global_transforms[ibone], 1, 3);
				p.z = F34(nonplayers[iplayer]->pose.global_transforms[ibone], 2, 3);
				p = float3x4_transform_point(players[iplayer]->spatial.world_transform, p);
				debug_draw_point(p);
			}
		}
	}

	// debug draw hurtboxes cylinders
	if (nonstate->draw_hurtboxes) {
		for (uint32_t iplayer = 0; iplayer < ARRAY_LENGTH(players); ++iplayer) {
			for (uint32_t ihurtbox = 0; ihurtbox < characters[iplayer]->hurtboxes_length; ++ihurtbox) {
				Float3 center = nonplayers[iplayer]->hurtboxes_position[ihurtbox];
				float radius = characters[iplayer]->hurtboxes_radius[ihurtbox];
				float height = characters[iplayer]->hurtboxes_height[ihurtbox];
				debug_draw_cylinder(center, radius, height, DD_RED);
			}
		}
	}

	// debug draw hitboxes cylinders
	if (nonstate->draw_hitboxes) {
		for (uint32_t iplayer = 0; iplayer < ARRAY_LENGTH(players); ++iplayer) {
			struct tek_Move *current_move = tek_character_find_move(characters[iplayer], players[iplayer]->tek.current_move_id);

			uint32_t current = players[iplayer]->animation.frame;
			uint32_t first_active = current_move->first_active;
			uint32_t last_active = current_move->last_active;
			bool is_active = first_active <= current && current <= last_active;
			if (is_active) {
				ASSERT(current_move->hitbox < characters[iplayer]->hitboxes_length);
				uint32_t ihitbox = current_move->hitbox;
				Float3 center = nonplayers[iplayer]->hitboxes_position[ihitbox];
				float radius = characters[iplayer]->hitboxes_radius[ihitbox];
				float height = characters[iplayer]->hitboxes_height[ihitbox];
				debug_draw_cylinder(center, radius, height, DD_GREEN);
			}
		}
	}

	if (nonstate->draw_colisions) {
		for (uint32_t iplayer = 0; iplayer < ARRAY_LENGTH(players); ++iplayer) {
			float radius = (float)characters[iplayer]->colision_radius;
			Float3 center = players[iplayer]->spatial.world_transform.cols[3];
			float height = 2.0;
			center.z += height * 0.5f;
			debug_draw_cylinder(center, radius, height, DD_GREEN);
		}
	}
	// debug draw grid
	if (nonstate->draw_grid) {
		float width = 24.0f;
		for (float i = 1.0f; i <= width; i += 1.0f) {
			debug_draw_line((Float3){i, -width, 0.0f}, (Float3){i, width, 0.0f}, DD_WHITE & DD_HALF_ALPHA);
			debug_draw_line((Float3){-i, -width, 0.0f}, (Float3){-i, width, 0.0f}, DD_WHITE & DD_HALF_ALPHA);
			debug_draw_line((Float3){-width, i, 0.0f}, (Float3){width, i, 0.0f}, DD_WHITE & DD_HALF_ALPHA);
			debug_draw_line((Float3){-width, -i, 0.0f}, (Float3){width, -i, 0.0f}, DD_WHITE & DD_HALF_ALPHA);
		}
		debug_draw_line((Float3){-width, 0.0f, 0.0f}, (Float3){0, 0.0f, 0.0f}, DD_WHITE & DD_HALF_ALPHA);
		debug_draw_line((Float3){0, 0.0f, 0.0f}, (Float3){width, 0.0f, 0.0f}, DD_RED);
		debug_draw_line((Float3){0.0f, -width, 0.0f}, (Float3){0, 0.0f, 0.0f}, DD_WHITE & DD_HALF_ALPHA);
		debug_draw_line((Float3){0, 0.0f, 0.0f}, (Float3){0.0f, width, 0.0f}, DD_GREEN);
		debug_draw_line((Float3){0.0f, 0.0f, -width}, (Float3){0.0f, 0.0f, 0.0f}, DD_WHITE & DD_HALF_ALPHA);
		debug_draw_line((Float3){0.0f, 0.0f, 0.0f}, (Float3){0.0f, 0.0f, width}, DD_BLUE);
		width = 2.4f;
		for (float i = 0.1f; i <= width; i += 0.1f) {
			debug_draw_line((Float3){i, -width, 0.0f}, (Float3){i, width, 0.0f}, DD_WHITE & DD_QUARTER_ALPHA);
			debug_draw_line((Float3){-i, -width, 0.0f}, (Float3){-i, width, 0.0f}, DD_WHITE & DD_QUARTER_ALPHA);
			debug_draw_line((Float3){-width, i, 0.0f}, (Float3){width, i, 0.0f}, DD_WHITE & DD_QUARTER_ALPHA);
			debug_draw_line((Float3){-width, -i, 0.0f}, (Float3){width, -i, 0.0f}, DD_WHITE & DD_QUARTER_ALPHA);
		}
	}
	// draw local axis for players
	for (uint32_t iplayer = 0; iplayer < ARRAY_LENGTH(players); ++iplayer) {
		struct SpatialComponent *root = &players[iplayer]->spatial;
		Float3 origin = {0};
		Float3 x_axis = (Float3){0.1f, 0.0f, 0.0f};
		Float3 y_axis = (Float3){0.0f, 0.1f, 0.0f};
		Float3 z_axis = (Float3){0.0f, 0.0f, 0.1f};
		Float3 o = float3x4_transform_point(root->world_transform, origin);
		Float3 x = float3x4_transform_point(root->world_transform, x_axis);
		Float3 y = float3x4_transform_point(root->world_transform, y_axis);
		Float3 z = float3x4_transform_point(root->world_transform, z_axis);
		debug_draw_line(o, x, DD_RED);
		debug_draw_line(o, y, DD_GREEN);
		debug_draw_line(o, z, DD_BLUE);
	}


	// interpolate camera for smooth movement
	float coef = 0.05f;
	nonstate->camera_display.position.x = nonstate->camera_display.position.x*(1.0f-coef) + nonstate->camera.position.x*coef;
	nonstate->camera_display.position.y = nonstate->camera_display.position.y*(1.0f-coef) + nonstate->camera.position.y*coef;
	nonstate->camera_display.position.z = nonstate->camera_display.position.z*(1.0f-coef) + nonstate->camera.position.z*coef;
	nonstate->camera_display.lookat.x = nonstate->camera_display.lookat.x*(1.0f-coef) + nonstate->camera.lookat.x*coef;
	nonstate->camera_display.lookat.y = nonstate->camera_display.lookat.y*(1.0f-coef) + nonstate->camera.lookat.y*coef;
	nonstate->camera_display.lookat.z = nonstate->camera_display.lookat.z*(1.0f-coef) + nonstate->camera.lookat.z*coef;
	nonstate->camera_display.vertical_fov = nonstate->camera_display.vertical_fov*(1.0f-coef) + nonstate->camera.vertical_fov*coef;
	renderer_set_main_camera(rctx->renderer, nonstate->camera_display);

	TracyCZoneEnd(f);
}
