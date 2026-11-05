#pragma once
#include "offalloc.h"
#include "renderer.h"

typedef struct VulkanDevice VulkanDevice;

#define RENDERER_MESH_CAPACITY (8)
#define RENDERER_INSTANCES_CAPACITY (8)

struct RenderMesh
{
	oa_allocation_t skinned_vbuffer_allocation;
	oa_allocation_t ibuffer_allocation;
	uint32_t vertex_count;
	uint32_t index_count;
	uint32_t first_index;
	int32_t vertex_offset;
};

struct RenderMeshInstance
{
	oa_allocation_t vbuffer_allocation;
	Float3x4 previous_transform;
};

struct Renderer
{
	VulkanDevice *device;
	// render targets
	uint32_t hdr_msaa_rt;
	uint32_t depth_msaa_rt;
	uint32_t hdr_resolved_rt;
	uint32_t depth_rt;
	uint32_t motion_vectors_rt;
	uint32_t output_rt;
	uint32_t final_rt;
	// drawer2d
	uint32_t drawer2d_pso;
	uint32_t drawer2d_ibuffer;
	uint32_t drawer2d_vbuffer;
	// imgui
	uint32_t imgui_pso;
	uint32_t imgui_fontatlas;
	uint32_t imgui_ibuffer;
	uint32_t imgui_vbuffer;
	// debug draw
	uint32_t dd_pso;
	uint32_t dd_line_pso;
	uint32_t dd_ibuffer;
	uint32_t dd_vbuffer;
	// 3d meshes
	uint32_t draw_buffer;
	uint32_t skinning_compute_pso;
	uint32_t mesh_pso;
	uint32_t mesh_depth_pso;
	uint32_t mesh_motion_pso;
	// instances buffer
	uint32_t instances_buffer;
	// global geometry buffer
	uint32_t mesh_ibuffer;
	oa_allocator_t mesh_vbuffer_allocator;
	oa_allocator_t mesh_ibuffer_allocator;
	uint32_t mesh_positions_vbuffer;
	uint32_t mesh_last_positions_vbuffer;
	uint32_t mesh_normals_vbuffer;
	// global deformable geometry buffer
	oa_allocator_t mesh_skinned_vbuffer_allocator;
	uint32_t mesh_skinned_positions_vbuffer;
	uint32_t mesh_skinned_normals_vbuffer;
	uint32_t mesh_skinned_bone_indices_weights_vbuffer;
	struct RenderMesh meshes[RENDERER_MESH_CAPACITY];
	// background shaders
	uint32_t bg0_pso;
	// postfx shaders
	uint32_t resolve_pso;
	uint32_t compositing_pso;
	// IBL
	uint32_t convolve_diffuse_irradiance_pso;
	uint32_t diffuse_ibl_buffer;
	// context
	Float4x4 proj;
	Float4x4 invproj;
	Float3x4 view;
	Float3x4 invview;
	float time;
	uint32_t constant_buffer;
	uint32_t constant_offset;
	uint32_t upload_buffer;
	uint32_t upload_offset;
	bool is_hdr;
	// scene
	struct Camera main_camera;
	struct SkeletalMeshInstanceData skeletal_mesh_instances[RENDERER_INSTANCES_CAPACITY];
	struct RenderMeshInstance mesh_instances[RENDERER_INSTANCES_CAPACITY];
	uint32_t mesh_instances_length;
	struct Drawer2D *drawer;
};
