#pragma once
#include "maths.h"
#include "asset.h"

struct AABB
{
	Float3 min;
	Float3 max;
};

struct SpatialComponent
{
	struct AABB bounds;
	Float3x4 world_transform;
};

struct SkeletalMeshComponent
{
	// struct SpatialComponent spatial; how to reference other components? roots?
	AssetId skeletal_mesh_id;
};

struct AnimationComponent
{
	uint32_t frame;
	AssetId animation_id;

	// crossfade from the previous animation (frozen at previous_frame)
	AssetId previous_animation_id;
	uint32_t previous_frame;
	uint8_t blend_remaining;
	uint8_t blend_duration;
};

struct SkeletonComponent
{
	AssetId anim_skeleton_id;
};


void spatial_component_set_position(struct SpatialComponent *cpnt, Float3 pos);
void spatial_component_target(struct SpatialComponent *cpnt, Float3 target_pos);
