#include "anim.h"

void Serialize_AnimSkeleton(Serializer *serializer, AnimSkeleton *value)
{
	SV_ADD(SV_INITIAL, AssetId, id);
	SV_ADD(SV_INITIAL, uint32_t, bones_length);
	for (uint32_t i = 0; i < value->bones_length; ++i) {
		SV_ADD(SV_INITIAL, uint32_t, bones_identifier[i]);
	}
	for (uint32_t i = 0; i < value->bones_length; ++i) {
		SV_ADD(SV_INITIAL, Float3x4, bones_local_transforms[i]);
	}
	for (uint32_t i = 0; i < value->bones_length; ++i) {
		SV_ADD(SV_INITIAL, Float3x4, bones_global_transforms[i]);
	}
	for (uint32_t i = 0; i < value->bones_length; ++i) {
		SV_ADD(SV_INITIAL, uint8_t, bones_parent[i]);
	}
}

void Serialize_AnimTrack(Serializer *serializer, AnimTrack *value)
{
	SV_ADD(SV_INITIAL, Float3List, translations);
	SV_ADD(SV_INITIAL, QuatList, rotations);
	SV_ADD(SV_INITIAL, FloatList, scales);
}

void Serialize_Animation(Serializer *serializer, Animation *value)
{
	SV_ADD(SV_INITIAL, AssetId, id);
	SV_ADD(SV_INITIAL, AssetId, skeleton_id);
	SV_ADD(SV_INITIAL, AnimTrack, root_motion_track);
	SV_ADD(SV_INITIAL, uint32_t, tracks_length);
	for (uint32_t i = 0; i < value->tracks_length; ++i) {
		SV_ADD(SV_INITIAL, AnimTrack, tracks[i]);
	}
	for (uint32_t i = 0; i < value->tracks_length; ++i) {
		SV_ADD(SV_INITIAL, uint32_t, tracks_identifier[i]);
	}
}

void Serialize_SkeletalMeshAsset(Serializer *serializer, SkeletalMeshAsset *value)
{
	SV_ADD(SV_INITIAL, AssetId, id);
	SV_ADD(SV_INITIAL, uint32_t, indices_length);
	SV_ADD(SV_INITIAL, uint32_t, vertices_length);
	SV_ADD(SV_INITIAL, uint32_t, bones_length);
	if (serializer->is_reading) {
		value->indices = calloc(value->indices_length, sizeof(uint32_t));
		value->vertices_positions = calloc(value->vertices_length, sizeof(Float3));
		value->vertices_normals = calloc(value->vertices_length, sizeof(Float3));
		value->vertices_tangents = calloc(value->vertices_length, sizeof(Float3));
		value->vertices_uvs = calloc(value->vertices_length, sizeof(Float2));
		value->vertices_colors = calloc(value->vertices_length, sizeof(uint32_t));
		value->vertices_bone_indices = calloc(value->vertices_length, sizeof(uint32_t));
		value->vertices_bone_weights = calloc(value->vertices_length, sizeof(uint32_t));
	}
	if (serializer->version>=SV_INITIAL) {
		SerializeBytes(serializer, value->indices, value->indices_length*sizeof(uint32_t));
		SerializeBytes(serializer, value->vertices_positions, value->vertices_length*sizeof(Float3));
		SerializeBytes(serializer, value->vertices_normals, value->vertices_length*sizeof(Float3));
		SerializeBytes(serializer, value->vertices_tangents, value->vertices_length*sizeof(Float3));
		SerializeBytes(serializer, value->vertices_uvs, value->vertices_length*sizeof(Float2));
		SerializeBytes(serializer, value->vertices_colors, value->vertices_length*sizeof(uint32_t));
		SerializeBytes(serializer, value->vertices_bone_indices, value->vertices_length*sizeof(uint32_t));
		SerializeBytes(serializer, value->vertices_bone_weights, value->vertices_length*sizeof(uint32_t));
	}
	for (uint32_t i = 0; i < value->bones_length; ++i) {
		SV_ADD(SV_INITIAL, uint32_t, bones_identifier[i]);
	}
	for (uint32_t i = 0; i < value->bones_length; ++i) {
		SV_ADD(SV_INITIAL, Float3x4, bones_local_from_bind[i]);
	}
}

bool anim_evaluate_animation(struct AnimSkeleton const *skeleton, Animation const* anim, struct AnimPose *out_pose, uint32_t frame)
{
	uint32_t count = anim->tracks[0].translations.length;
	bool has_ended = frame >= count;

	if (frame >= count) {
		frame = count - 1;
	}
	out_pose->bones_length = skeleton->bones_length;
	for (uint32_t ibone = 0; ibone < anim->tracks_length; ++ibone) {
		ASSERT(anim->tracks[ibone].translations.length == count);
		ASSERT(anim->tracks[ibone].rotations.length == count);
		ASSERT(anim->tracks[ibone].scales.length == count);
		ASSERT(anim->tracks_identifier[ibone] == skeleton->bones_identifier[ibone]);

		Float3 translation = anim->tracks[ibone].translations.data[frame];
		Quat rotation = anim->tracks[ibone].rotations.data[frame];
		float scale = anim->tracks[ibone].scales.data[frame];

		out_pose->local_transforms[ibone] = float3x4_from_transform(translation, rotation, float3_from_float(scale));
	}

	if (frame > 0) {
		// apply the translation from previous frame to this frame
		ASSERT(anim->root_motion_track.translations.length == count);
		Float3 prev_translation = anim->root_motion_track.translations.data[frame-1];
		Float3 current_translation = anim->root_motion_track.translations.data[frame];
		out_pose->root_motion_delta_translation = float3_sub(current_translation, prev_translation);

		Quat prev_rotation = anim->root_motion_track.rotations.data[frame-1];
		Quat current_rotation = anim->root_motion_track.rotations.data[frame];
		out_pose->root_motion_delta_rotation = quat_delta(current_rotation, prev_rotation);
	} else {
		// apply the first root motion translation key
		ASSERT(anim->root_motion_track.translations.length == count);
		Float3 current_translation = anim->root_motion_track.translations.data[frame];
		out_pose->root_motion_delta_translation = current_translation;

		Quat current_rotation = anim->root_motion_track.rotations.data[frame];
		out_pose->root_motion_delta_rotation = current_rotation;

		out_pose->root_motion_delta_translation = (Float3){0.0f, 0.0f, 0.0f};
		out_pose->root_motion_delta_rotation = (Quat){0.0f, 0.0f, 0.0f, 1.0f};
        }

	return has_ended;
}

void anim_evaluate_animation_blend(struct AnimSkeleton const *skeleton, Animation const *old_anim, uint32_t old_frame, Animation const *new_anim, uint32_t new_frame, struct AnimPose *out_pose, float weight)
{
	uint32_t count = new_anim->tracks[0].translations.length;
	if (new_frame >= count) {
		new_frame = count - 1;
	}
	out_pose->bones_length = skeleton->bones_length;
	for (uint32_t ibone = 0; ibone < new_anim->tracks_length; ++ibone) {
		Float3 translation = new_anim->tracks[ibone].translations.data[new_frame];
		Quat rotation = new_anim->tracks[ibone].rotations.data[new_frame];
		float scale = new_anim->tracks[ibone].scales.data[new_frame];
		if (old_anim != NULL && weight < 1.0f) {
			uint32_t old_count = old_anim->tracks[0].translations.length;
			uint32_t oframe = old_frame;
			if (oframe >= old_count) {
				oframe = old_count - 1;
			}
			Float3 old_translation = old_anim->tracks[ibone].translations.data[oframe];
			Quat old_rotation = old_anim->tracks[ibone].rotations.data[oframe];
			float old_scale = old_anim->tracks[ibone].scales.data[oframe];
			translation = float3_lerp(old_translation, translation, weight);
			rotation = quat_slerp(old_rotation, rotation, weight);
			scale = float_lerp(old_scale, scale, weight);
		}
		out_pose->local_transforms[ibone] = float3x4_from_transform(translation, rotation, float3_from_float(scale));
	}

	// Root motion: always from the new animation
	if (new_frame > 0) {
		Float3 prev_translation = new_anim->root_motion_track.translations.data[new_frame-1];
		Float3 current_translation = new_anim->root_motion_track.translations.data[new_frame];
		out_pose->root_motion_delta_translation = float3_sub(current_translation, prev_translation);

		Quat prev_rotation = new_anim->root_motion_track.rotations.data[new_frame-1];
		Quat current_rotation = new_anim->root_motion_track.rotations.data[new_frame];
		out_pose->root_motion_delta_rotation = quat_delta(current_rotation, prev_rotation);
	} else {
		out_pose->root_motion_delta_translation = (Float3){0.0f, 0.0f, 0.0f};
		out_pose->root_motion_delta_rotation = (Quat){0.0f, 0.0f, 0.0f, 1.0f};
	}
}

void anim_pose_compute_global_transforms(struct AnimSkeleton const *skeleton, struct AnimPose *pose)
{
	pose->global_transforms[0] = float3x4_mul(skeleton->bones_global_transforms[0], pose->local_transforms[0]);
	for (uint32_t i = 1; i < skeleton->bones_length; ++i) {
		uint8_t iparent = skeleton->bones_parent[i];
		ASSERT(iparent < skeleton->bones_length);
		pose->global_transforms[i] = float3x4_mul(pose->global_transforms[iparent], pose->local_transforms[i]);
	}
}

void skeletal_mesh_create_instance(struct SkeletalMeshAsset const *asset, struct SkeletalMeshInstance *instance, struct AnimSkeleton const *skeleton)
{
	instance->asset = asset;
	// create mapping from anim bone to render bone
	for (uint32_t ianimbone = 0; ianimbone < skeleton->bones_length; ++ianimbone) {
		instance->render_bone_from_anim_bone[ianimbone] = MAX_BONES_PER_MESH;
		for (uint32_t irenderbone = 0; irenderbone < asset->bones_length; ++irenderbone) {
			if (asset->bones_identifier[irenderbone] == skeleton->bones_identifier[ianimbone]) {
				instance->render_bone_from_anim_bone[ianimbone] = irenderbone;
				break;
			}
		}
	}
	// apply bind pose
	for (uint32_t ianimbone = 0; ianimbone < skeleton->bones_length; ++ianimbone) {
		uint32_t irenderbone = instance->render_bone_from_anim_bone[ianimbone];
		if (irenderbone < instance->asset->bones_length) {
			instance->pose[irenderbone] = float3x4_mul(
								   skeleton->bones_global_transforms[ianimbone],
								   instance->asset->bones_local_from_bind[irenderbone]
								   );
		}
	}

}

void skeletal_mesh_apply_pose(struct SkeletalMeshInstance *instance, struct AnimPose *pose)
{
	for (uint32_t ianimbone = 0; ianimbone < pose->bones_length; ++ianimbone) {
		uint32_t irenderbone = instance->render_bone_from_anim_bone[ianimbone];
		if (irenderbone < instance->asset->bones_length) {
			instance->pose[irenderbone] = float3x4_mul(
								   pose->global_transforms[ianimbone],
								   instance->asset->bones_local_from_bind[irenderbone]
								   );
		}
	}
}
