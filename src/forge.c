#define SDL_MAIN_USE_CALLBACKS
#define MODE_PRODUCTION

#include <LivePP/API/x64/LPP_API_x64_CPP.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL.h>
#include <stdio.h>
#include <assert.h>
#include <math.h>
#include <tracy/tracy/TracyC.h>

#include "core.h"
#include "asset.h"
#include "vulkan.h"
#include "debugdraw.h"
#include "file.h"
#include "drawer2d.h"
#include "ui.h"

#include <windows.h>

struct Application
{
	SDL_Window *window;
	struct AssetLibrary assets;
	struct Drawer2D *drawer;
	struct UiHierarchy ui;

	uint64_t current_time;
	uint64_t f;
};


static void load_assets_materials(struct AssetLibrary *assets)
{
	Serializer s = {0};

	const char* materials[] = {
		"cooking/3661877039",
		"cooking/3200094153",
		"cooking/2553420529",
		"cooking/295627051",
		"cooking/4245599685",
		"cooking/3339345721",
		"cooking/1240723512",
	};
	for (uint32_t i = 0; i < ARRAY_LENGTH(materials); ++i) {
		struct MaterialAsset material = {0};
		s = serialize_begin_read_file(materials[i]);
		Serialize_MaterialAsset(&s, &material);
		serialize_end_read_file(&s);
		asset_library_add_material(assets, material);
	}

	const char* programs[] = {
		"cooking/3356797155",
		"cooking/4212483871",
		"cooking/4060554051",
		"cooking/1083048551"
	};
	for (uint32_t i = 0; i < ARRAY_LENGTH(programs); ++i) {
		struct ComputeProgramAsset program = {0};
		s = serialize_begin_read_file(programs[i]);
		Serialize_ComputeProgramAsset(&s, &program);
		serialize_end_read_file(&s);
		asset_library_add_compute_program(assets, program);
	}
}

static void load_assets(struct AssetLibrary *assets)
{
	Serializer s = {0};

	s = serialize_begin_read_file("cooking/3227071964");
	SkeletalMeshWithAnimationsAsset skeletal_mesh_with_animations;
	Serialize_SkeletalMeshWithAnimationsAsset(&s, &skeletal_mesh_with_animations);
	serialize_end_read_file(&s);

	/*AssetId skel_id =*/ asset_library_add_anim_skeleton(assets, skeletal_mesh_with_animations.anim_skeleton);
	asset_library_add_skeletal_mesh(assets, skeletal_mesh_with_animations.skeletal_mesh);
	for (uint32_t ianim = 0; ianim < skeletal_mesh_with_animations.animations_length; ++ianim) {
		asset_library_add_animation(assets, skeletal_mesh_with_animations.animations[ianim]);
	}

	load_assets_materials(assets);
}

void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
	// struct Application *application = appstate;
	(void)appstate;
	(void)result;
}

bool ui_process_event(struct UiInputs *inputs, SDL_Event* event)
{
	switch (event->type) {
	case SDL_EVENT_MOUSE_MOTION:
		{
			float mouse_pos_x = (float)event->motion.x;
			float mouse_pos_y = (float)event->motion.y;

			inputs->mouse_position[0] = mouse_pos_x;
			inputs->mouse_position[1] = mouse_pos_y;
			return true;
		}
	case SDL_EVENT_MOUSE_WHEEL:
		{
		}
	case SDL_EVENT_MOUSE_BUTTON_DOWN:
	case SDL_EVENT_MOUSE_BUTTON_UP:
		{
			int mouse_button = -1;
			if (event->button.button == SDL_BUTTON_LEFT) { mouse_button = 0; }
			if (event->button.button == SDL_BUTTON_RIGHT) { mouse_button = 1; }
			if (event->button.button == SDL_BUTTON_MIDDLE) { mouse_button = 2; }
			if (event->button.button == SDL_BUTTON_X1) { mouse_button = 3; }
			if (event->button.button == SDL_BUTTON_X2) { mouse_button = 4; }
			if (mouse_button == -1)
				break;

			if (event->button.button == SDL_BUTTON_LEFT) {
				inputs->mouse_is_down = (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN);
			}

			return true;
		}

        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
		{
		}
	case SDL_EVENT_TEXT_INPUT:
		{
		}
	}
	return false;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
	TracyCZoneN(f, "AppEvent", true);

	struct Application *application = appstate;
	if (event->type == SDL_EVENT_QUIT) {
		return SDL_APP_SUCCESS;
	}

	ui_process_event(&application->ui.inputs, event);


	TracyCZoneEnd(f);
	return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate)
{
	TracyCZoneN(appiterate, "MainLoop", true);

	struct Application *application = appstate;

	// Setup display size (every frame to accommodate for window resizing)
	int w, h;
	int display_w, display_h;
	SDL_GetWindowSize(application->window, &w, &h);
	if (SDL_GetWindowFlags(application->window) & SDL_WINDOW_MINIMIZED)
		w = h = 0;
	SDL_GetWindowSizeInPixels(application->window, &display_w, &display_h);

	drawer2d_reset_frame(application->drawer);
	ui_new_frame();

	// Setup UI size
	UiWidgetId root = ui_widget_make(&application->ui, 0, "root");
	ui_widget_set_size_x(&application->ui, root, (UiSize){UI_SIZE_KIND_PIXELS, (float)display_w});
	ui_widget_set_size_y(&application->ui, root, (UiSize){UI_SIZE_KIND_PIXELS, (float)display_h});
	ui_push_parent(&application->ui, root);


	application->current_time = SDL_GetTicks();


	ui_pop_parent(&application->ui);
	ui_layout_end_frame(&application->ui, root, application->drawer);

	ui_render(&application->ui, root, application->drawer);


	application->drawer->viewport_width = (float)display_w;
	application->drawer->viewport_height = (float)display_h;

	application->f += 1;
	TracyCZoneEnd(appiterate);
	TracyCFrameMark;
	return SDL_APP_CONTINUE;
}

#include "asset.c"
#include "vulkan.c"
#include "debugdraw.c"
#include "anim.c"
#include "drawer2d.c"
#include "atlas2d.c"
#include "ui.c"
#include "ui_helpers.c"
