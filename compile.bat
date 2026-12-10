:: set common_flags=-isystem src\libs
:: set sdl_flags=-lSDL3
:: set vulkan_flags=-isystem %VULKAN_SDK%/include -L %VULKAN_SDK%/lib -lvulkan-1 -luser32
:: set imgui_flags=-L src\libs\imgui_build -limgui
:: set tracy_flags=-ltracy -DTRACY_ENABLE
:: set ggpo_flags=-lggpo -lWinmm
:: clang.exe src/main.c -o game.exe -g %common_flags% %sdl_flags% %vulkan_flags% %imgui_flags% %tracy_flags% %ggpo_flags%
:: clang.exe src/cooker.c -o cooker.exe -g %common_flags% %vulkan_flags% -lshaderc_shared

mkdir build
pushd build

call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" x64

set common_flags=/std:c17 /W4 /external:W0 /external:I ..\thirdparty\libs /Zi /MDd /Gy /Gw /Gm- /D _CRT_SECURE_NO_WARNINGS
set link_flags=/FUNCTIONPADMIN /OPT:NOREF /OPT:NOICF /DEBUG:FULL /LIBPATH:..\thirdparty\libs\
set sdl_link_flags=SDL3.lib
set vulkan_flags=/external:I %VULKAN_SDK%/include
set vulkan_link_flags=/LIBPATH:%VULKAN_SDK%/lib vulkan-1.lib user32.lib
set imgui_link_flags=/LIBPATH:..\thirdparty\libs\imgui_build imgui.lib
set tracy_flags=/DTRACY_ENABLE
set tracy_link_flags=tracy.lib
set ggpo_flags=/DGGPO_STEAM
set ggpo_link_flags=ggpo.lib Winmm.lib ws2_32.lib
set steamworks_link_flags=steam_api64.lib
set lpp_flags=/external:I ..\thirdparty



if "%~1"=="" (
    set "bgame=true"
    set "bcooker=true"
    set "bforge=true"
) else if /i "%~1"=="game" (
    set "bgame=true"
) else if /i "%~1"=="cooker" (
    set "bcooker=true"
) else if /i "%~1"=="unity" (
    set "bunity=true"
) else if /i "%~1"=="forge" (
    set "bforge=true"
) else (
    echo Invalid argument: "%~1". Usage: %~nx0 [game^|cooker^|forge^|unity]
    exit /b 1
)


if "%bunity%"=="true" (
    cl.exe ../src/asset.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/vulkan.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/debugdraw.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/renderer.c /c %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/game.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/battle_system.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/battle_system_render.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/game_mainmenu.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/game_lab.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/game_local_battle.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/game_network_battle.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/inputs.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/anim.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/game_components.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/tek.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/watcher.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/drawer2d.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/atlas2d.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/ui.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/ui_helpers.c /c   %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
    cl.exe ../src/editor.c /c  %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags%
)

if "%bgame%"=="true" (
   cl.exe ../src/main.c %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% %ggpo_flags% /link /out:game.exe %link_flags% %sdl_link_flags% %vulkan_link_flags% %imgui_link_flags% %tracy_link_flags% %ggpo_link_flags% %steamworks_link_flags%
)

if "%bforge%"=="true" (
   cl.exe ../src/forge.c %common_flags% %lpp_flags% %vulkan_flags% %tracy_flags% /link /out:forge.exe %link_flags% %sdl_link_flags% %vulkan_link_flags% %tracy_link_flags%
)

if "%bcooker%"=="true" (
   cl.exe ../src/cooker.c %common_flags% %vulkan_flags% /link /out:cooker.exe %vulkan_link_flags% shaderc_shared.lib /DEBUG:FULL
)

popd
