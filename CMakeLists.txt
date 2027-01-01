cmake_minimum_required(VERSION 3.24)
project(bf3vr C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# A class handed to a variadic function (Log, printf) is an error: src/gamebuild.h's game addresses (gamebuild::Va, gamebuild::Rva) would print the
# build the mod was made for's number, not the running build's.
if(MSVC)
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/we4840>)
endif()
# The C runtime built in (/MT), so the mod, the injector and the tools run on any PC without Microsoft's VC++
# redistributable installed. The OpenXR loader's own build asks for the DLL runtime for a static loader: set back below.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)

include(FetchContent)

# OpenXR loader, linked statically into the mod DLL.
set(DYNAMIC_LOADER OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(BUILD_API_LAYERS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(openxr
    URL https://github.com/KhronosGroup/OpenXR-SDK/archive/refs/tags/release-1.1.38.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)

# MinHook for function hooking. Its own CMake is old, so build the sources directly.
FetchContent_Declare(minhook
    URL https://github.com/TsudaKageyu/minhook/archive/refs/tags/v1.3.3.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR do-not-add)

FetchContent_MakeAvailable(openxr minhook)
# Its CMake sets the DLL runtime on a static loader (src/loader/CMakeLists.txt): the static one, as everything else here.
set_target_properties(openxr_loader PROPERTIES MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_library(minhook STATIC
    ${minhook_SOURCE_DIR}/src/buffer.c
    ${minhook_SOURCE_DIR}/src/hook.c
    ${minhook_SOURCE_DIR}/src/trampoline.c
    ${minhook_SOURCE_DIR}/src/hde/hde32.c
    ${minhook_SOURCE_DIR}/src/hde/hde64.c)
target_include_directories(minhook PUBLIC ${minhook_SOURCE_DIR}/include)

add_library(bf3vr SHARED
    src/dllmain.cpp
    src/posebridge.cpp
    src/togetherdraw.cpp
    src/wristdraw.cpp
    src/wristpanel.cpp
    src/worldmarks.cpp
    src/vrsettings.cpp
    src/d3d11_hook.cpp
    src/xr_runtime.cpp
    src/config.cpp
    src/camera.cpp
    src/posehunt.cpp
    src/remotepose.cpp
    src/finder.cpp
    src/aim.cpp
    src/input.cpp
    src/mountseat.cpp
    src/filmrun.cpp
    src/filmhint.cpp
    src/podrun.cpp
    src/fullcamrun.cpp
    src/jethuddraw.cpp
    src/jethands.cpp
    src/tankrun.cpp
    src/crewrun.cpp
    src/qtewatch.cpp
    src/knifereact.cpp
    src/stabkillrun.cpp
    src/roofrun.cpp
    src/seatroomrun.cpp
    src/thumbsuprun.cpp
    src/jetgripsrun.cpp
    src/jetwholerun.cpp
    src/takeoffrun.cpp
    src/fov.cpp
    src/window.cpp
    src/skin.cpp
    src/depth3d.cpp
    src/god.cpp
    src/bodies.cpp
    src/novrbox.cpp
    src/ammo.cpp
    src/gunmechrun.cpp
    src/hands.cpp
    src/handpose.cpp
    src/fingerfollow.cpp
    src/buzzrun.cpp
    src/buzzpanel.cpp
    src/gunrumblerun.cpp
    src/freetune.cpp
    src/freeplaces.cpp
    src/views.cpp
    src/perfinfo.cpp
    src/gputime.cpp
    src/edgefill.cpp
    src/effects.cpp
    src/exitguard.cpp
    src/reload.cpp
    src/sounds.cpp
    src/soundmake.cpp
    src/soundtable.cpp
    src/gearsounds.cpp
    src/menustate.cpp
    src/leverfeelrun.cpp
    src/pad.cpp
    src/gunshape.cpp
    src/shapemake.cpp
    src/collide.cpp
    src/pouch.cpp
    src/handmag.cpp
    src/charges.cpp
    src/whackrun.cpp
    src/grenades.cpp
    src/flap.cpp
    src/scopezoom.cpp
    src/signalscope.cpp
    src/shadercache.cpp
    src/scopeview.cpp
    src/thermalview.cpp
    src/framemem.cpp
    src/gripicon_run.cpp
    src/seenplacesrun.cpp
    src/scenebagdraw.cpp
    src/scenebagrun.cpp
    src/toygrabrun.cpp
    src/loosethingsrun.cpp
    src/loosepushrun.cpp
    src/seenplacesdraw.cpp
    src/gripicondraw.cpp
    src/beltguns.cpp
    src/taught.cpp
    src/tutorialdraw.cpp
    src/tutorial_run.cpp
    src/cardshow.cpp
    src/carddraw.cpp
    src/cardplay.cpp
    src/quaddraw.cpp
    src/vrmenu.cpp
    src/vrpaint.cpp
    src/footsteps.cpp
    src/placecheck.cpp
    src/gunmeshlock.cpp
    src/suppresslog.cpp
    src/gripprompts.cpp
    src/controlwords.cpp
    src/hudplacerun.cpp
    src/hudgame.cpp
    src/nametagsrun.cpp
    src/tipsonce.cpp
    src/vanknockrun.cpp
    src/ladder.cpp
    src/finalerun.cpp
    src/flasheyes.cpp
    src/fpbatch.cpp
    src/gunlearn.cpp
    src/loose.cpp
    src/gunhost.cpp
    src/itemcache.cpp
    src/shadercode.cpp
    src/m67kit.cpp
    src/ground.cpp
    src/pickups.cpp
    src/pickparts.cpp
    src/levelfix.cpp
    src/oldfaults.cpp
    src/pouchshade.cpp
    src/floorcarry.cpp
    src/m320.cpp
    src/launchers.cpp
    src/shellload.cpp
    src/cylinder.cpp
    src/pump.cpp
    src/rocket.cpp
    src/pistolmag.cpp
    src/pistolslide.cpp
    src/overlay.cpp
    src/markers.cpp
    src/skyrays.cpp
    src/shaders.cpp
    src/postpin.cpp
    src/eyetonerun.cpp
    src/lensfitrun.cpp
    src/cabindraw.cpp
    src/cabinhands.cpp
    src/cabinmake.cpp
    src/cabinmap.cpp
    src/cabinrules.cpp
    src/cabinrun.cpp
    src/cabinspace.cpp
    src/rimshift.cpp
    src/laserdot.cpp
    src/laserdotdraw.cpp
    src/lightmoverun.cpp
    src/ownglowrun.cpp
    src/glowlogrun.cpp
    src/flareshaperun.cpp
    src/skysunrun.cpp
    src/lensroundrun.cpp
    src/pickupshinerun.cpp
    src/nearslabrun.cpp
    src/cuffrun.cpp
    src/solidjudgerun.cpp
    src/solidrun.cpp
    src/solidmenrun.cpp
    src/palmflatrun.cpp
    src/proneaimrun.cpp
    src/palmgaprun.cpp
    src/palmskinrun.cpp
    src/shapenearrun.cpp
    src/stockrun.cpp
    src/scopeeaserun.cpp
    src/looselook.cpp
    src/landingrun.cpp
    src/brassrun.cpp
    src/gunknockrun.cpp
    src/casings.cpp
    src/streamview.cpp
    src/headmove.cpp
    src/recoilrun.cpp
    src/headtest.cpp
    src/log.cpp
    src/launchreport.cpp
    src/xrcheck.cpp
    src/keybind.cpp
    src/gundetail.cpp
    src/gamebuild.cpp)
# BF3VR_GAMEBUILD_DETECT: nothing of the game's is read at a fixed place till dllmain's Start has told the running bf3.exe's build (src/gamebuild.h).
target_compile_definitions(bf3vr PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX BF3VR_GAMEBUILD_DETECT)
target_link_libraries(bf3vr PRIVATE openxr_loader minhook d3d11 dxgi d3dcompiler xaudio2 ole32 ws2_32)

# The commit the DLL is built from, named at every build (tools/buildinfo.cmake writes build\generated\buildinfo.h only when it changed): the DLL's
# version resource (src/bf3vr.rc) and its first log line carry it, and the launcher and the report read it back from the DLL (never git's latest
# commit: the source can be newer than the build).
find_package(Git QUIET)
set(BF3VR_GENERATED ${CMAKE_BINARY_DIR}/generated)
add_custom_target(buildinfo
    COMMAND ${CMAKE_COMMAND} -DSOURCE=${CMAKE_SOURCE_DIR} -DOUT=${BF3VR_GENERATED}/buildinfo.h -DGIT=${GIT_EXECUTABLE}
            -P ${CMAKE_SOURCE_DIR}/tools/buildinfo.cmake
    BYPRODUCTS ${BF3VR_GENERATED}/buildinfo.h
    COMMENT "Naming the commit the mod is built from"
    VERBATIM)
target_sources(bf3vr PRIVATE src/bf3vr.rc)
target_include_directories(bf3vr PRIVATE ${BF3VR_GENERATED})
set_source_files_properties(src/bf3vr.rc src/dllmain.cpp src/posebridge.cpp PROPERTIES OBJECT_DEPENDS ${BF3VR_GENERATED}/buildinfo.h)
add_dependencies(bf3vr buildinfo)

# Diagnostic: OpenXR instance creation outside the game.
add_executable(xrtest tools/xrtest.cpp)
target_compile_definitions(xrtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(xrtest PRIVATE openxr_loader)

# The bench's simulated headset (tools/simxr, issue #25): an OpenXR runtime of our own, its head, hands and buttons from a script. Never shipped.
add_library(simxr SHARED tools/simxr/simxr.cpp tools/simxr/simxr.def)
target_compile_definitions(simxr PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(simxr PRIVATE OpenXR::headers minhook d3d11 dxgi ws2_32 winmm)
add_custom_command(TARGET simxr POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_SOURCE_DIR}/tools/simxr/simxr.json
                   $<TARGET_FILE_DIR:simxr>/simxr.json)

# It, without the game: the script's reading and movement (simtrack.h), then the runtime through the mod's own OpenXR loader: the session's states,
# 72 frames a second, hands, squeeze, tap, speed, tracking lost, the headset off and on, a buzz, a recenter, an eye's picture saved, calls out of order.
add_executable(simxrtest tools/simxrtest.cpp)
target_compile_definitions(simxrtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(simxrtest PRIVATE openxr_loader d3d11 ws2_32)
add_dependencies(simxrtest simxr)
# A pretend headset for tests with no real one about (asleep, flat, away): an OpenXR runtime of our own, taken by build\runtime.txt "pretend" with its
# manifest beside the mod. Never in a release.
add_library(pretendxr SHARED tools/pretendxr.cpp)
target_compile_definitions(pretendxr PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(pretendxr PRIVATE OpenXR::headers d3d11 dxgi)
file(WRITE ${CMAKE_BINARY_DIR}/pretendxr.json
    "{\"file_format_version\": \"1.0.0\", \"runtime\": {\"name\": \"Pretend headset\", \"library_path\": \".\\\\pretendxr.dll\"}}\n")

add_executable(pretendxrtest tools/pretendxrtest.cpp)
target_compile_definitions(pretendxrtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(pretendxrtest PRIVATE OpenXR::headers openxr_loader d3d11)
add_dependencies(pretendxrtest pretendxr)

# A vibration every controller really plays (src/buzzplan.h's rules, header only), and the whole way of it through the OpenXR loader against the pretend
# headset, each controller's profile in turn, single paths refused and short pulses dropped (src/buzzrun.cpp, src/buzzpanel.cpp as the mod runs them).
add_executable(buzzplantest tools/buzzplantest.cpp)
target_compile_definitions(buzzplantest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# The mounted guns, the tank and the jet felt in the hands (src/gunrumble.h, header only): a beat a shot at 30, 72 and 144 pictures a second.
add_executable(gunrumbletest tools/gunrumbletest.cpp)
target_compile_definitions(gunrumbletest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
add_executable(buzzxrtest tools/buzzxrtest.cpp src/buzzrun.cpp src/buzzpanel.cpp src/novrbox.cpp)
target_compile_definitions(buzzxrtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(buzzxrtest PRIVATE OpenXR::headers openxr_loader d3d11)
add_dependencies(buzzxrtest pretendxr)

# The left glove's finger poses drawn from a mesh dump, to shape them without the game.
add_executable(handview tools/handview.cpp src/handpose.cpp)
target_compile_definitions(handview PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The left glove fitted onto the rifle's charging handle from the mesh dumps, for hands.cpp.
add_executable(leverfit tools/leverfit.cpp src/handpose.cpp)
target_compile_definitions(leverfit PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The left glove fitted round the rifle's handguard from the mesh dumps, for hands.cpp.
add_executable(gripfit tools/gripfit.cpp src/handpose.cpp)
target_compile_definitions(gripfit PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The game's own hand on the launcher's case, from a recording of its reload and the mesh dumps.
add_executable(rocketgrip tools/rocketgrip.cpp src/handpose.cpp)
target_compile_definitions(rocketgrip PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The left glove fitted round the launcher's case joint by joint, thumb round the other way, for src/rocketposes.h.
add_executable(rocketfit tools/rocketfit.cpp src/handpose.cpp)
target_compile_definitions(rocketfit PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The M67 held in either hand (src/grenaderows.h), on both meshes of the hands: each hold seated and its fingers and thumb closed onto the body the exact
# way (no part deeper than 1.5 mm, every finger on it), the pulled ring on the other hand's index, the game's own hold read from its record, every row
# measured again, pictures from the eye and six sides (tools/grenadefit.h, which grenadetest measures with too; tools/grenadelook.h). Not run by the
# self-test: a fitting tool, as rocketfit.
add_executable(grenadefit tools/grenadefit.cpp src/handpose.cpp)
target_compile_definitions(grenadefit PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# The claymore held in either hand (src/chargerows.h), fitted, measured and drawn the same way (tools/grenadefit.cpp's own solver). Not run by the self-test.
add_executable(chargefit tools/chargefit.cpp src/handpose.cpp)
target_compile_definitions(chargefit PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# The hands round a ladder's bars (src/laddergrips.h), the same way. Not run by the self-test.
add_executable(laddergripfit tools/laddergripfit.cpp src/handpose.cpp)
target_compile_definitions(laddergripfit PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The toy dinosaur held in either hand (src/toyrows.h), fitted, measured and drawn with the same solver. Not run by the self-test.
add_executable(toyfit tools/toyfit.cpp src/handpose.cpp)
target_compile_definitions(toyfit PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The rifle's collision shape (a distance field) for the mod, from the gun's mesh dump.
add_executable(gunshape tools/gunshape.cpp src/handpose.cpp)
target_compile_definitions(gunshape PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The guns' shapes made on the player's PC (src/shapemake.cpp, src/shaperecipes.h): every recipe a gunshape command, its names against skin.cpp's
# held guns, and a mesh dump made into a shape as the mod does it (its .tmp, the rename, the load), byte for byte gunshape's own, with every way it
# can fail leaving no file and one line.
add_executable(shapemaketest tools/shapemaketest.cpp src/shapemake.cpp src/gunshape.cpp src/log.cpp)
target_compile_definitions(shapemaketest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(shapemaketest PRIVATE d3d11)
# The making itself, inside the mod since 2026-12-22 with no program started (src/shapecut.h): byte for byte gunshape's way on made-up guns, its memory
# given back however it ends, damaged meshes, the game's end in the middle of it, and no source of the mod's starting a program.
add_executable(shapecuttest tools/shapecuttest.cpp src/shapemake.cpp src/gunshape.cpp src/handpose.cpp src/log.cpp)
target_compile_definitions(shapecuttest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(shapecuttest PRIVATE d3d11)

# The left glove fitted round a gun's magazine, each part of each finger on its surface, for src/magposes.h.
add_executable(magfit tools/magfit.cpp src/handpose.cpp src/gunshape.cpp src/log.cpp)
target_compile_definitions(magfit PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Every fitted hand measured on every real hand the game draws on a gun, both ways, at every place it's drawn at, one table for all of them; and one of
# them fitted again by the least that makes it clean (tools/holdsweep.cpp, tools/holdsweep/rows.txt). Built when asked for: cmake --build build --target holdsweep
add_executable(holdsweep EXCLUDE_FROM_ALL tools/holdsweep.cpp src/handpose.cpp src/log.cpp)
target_compile_definitions(holdsweep PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_include_directories(holdsweep PRIVATE src tools)
target_link_libraries(holdsweep PRIVATE OpenXR::headers)

# The hands fitted again on 2026-12-21 (src/fits1221.h, weapon.txt "fits1221", off): the word, the rows with it on and off, the tables, skin.cpp's wiring.
add_executable(fits1221test tools/fits1221test.cpp src/handpose.cpp)
target_compile_definitions(fits1221test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(fits1221test PRIVATE OpenXR::headers)
# The tests of the hands on the guns once more, on those hands: a copy of the sources with each table in its own's place (tools/fits1221tree.cmake).
set(FITS_TREE ${CMAKE_BINARY_DIR}/fits1221tree)
file(GLOB FITS_FROM CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.h ${CMAKE_SOURCE_DIR}/src/magposes/*.h ${CMAKE_SOURCE_DIR}/src/magposes/f1221/*.h)
set(FITS_CPP src/handmag.cpp src/turnbolt.cpp src/handpose.cpp src/pouch.cpp src/shellload.cpp tools/heldmagtest.cpp tools/otherhandtest.cpp tools/leverfingerstest.cpp)
list(TRANSFORM FITS_CPP PREPEND ${FITS_TREE}/ OUTPUT_VARIABLE FITS_COPIES)
list(TRANSFORM FITS_CPP PREPEND ${CMAKE_SOURCE_DIR}/ OUTPUT_VARIABLE FITS_CPP)
add_custom_command(OUTPUT ${FITS_TREE}/stamp.txt BYPRODUCTS ${FITS_COPIES}
    COMMAND ${CMAKE_COMMAND} -DS=${CMAKE_SOURCE_DIR} -DO=${FITS_TREE} -P ${CMAKE_SOURCE_DIR}/tools/fits1221tree.cmake
    DEPENDS ${FITS_FROM} ${FITS_CPP} tools/fits1221tree.cmake VERBATIM)
set_source_files_properties(${FITS_COPIES} PROPERTIES OBJECT_DEPENDS ${FITS_TREE}/stamp.txt)  # (a table changed: compiled again in the same build)
foreach(t heldmag otherhand leverfingers)
    add_executable(${t}fitstest ${FITS_TREE}/tools/${t}test.cpp ${FITS_TREE}/src/handmag.cpp ${FITS_TREE}/src/pouch.cpp ${FITS_TREE}/src/shellload.cpp
        ${FITS_TREE}/src/handpose.cpp ${FITS_TREE}/stamp.txt)
    target_compile_definitions(${t}fitstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX FITS1221_TREE)
    target_link_libraries(${t}fitstest PRIVATE OpenXR::headers)
endforeach()

# The hands on the magazines redone on 2026-12-23 (src/fits1223.h, weapon.txt "fits1223", off): the word, the rows with it on and off, the tables, the MP7's
# fingers by its magazine's way through handmag.cpp itself (src/magclose.h), the M416's (src/pouchfit.h), the wiring.
add_executable(fits1223test tools/fits1223test.cpp src/handmag.cpp src/pouch.cpp src/handpose.cpp)
target_compile_definitions(fits1223test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(fits1223test PRIVATE OpenXR::headers)
# The tests of the magazines by hand once more on those hands: the copy of the sources that "fits1221" has, its magazines' tables these (tools/fits1221tree.cmake).
set(FITS_TREE3 ${CMAKE_BINARY_DIR}/fits1223tree)
file(GLOB FITS_FROM3 CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/magposes/f1223/*.h)
list(TRANSFORM FITS_COPIES REPLACE "fits1221tree" "fits1223tree" OUTPUT_VARIABLE FITS_COPIES3)
add_custom_command(OUTPUT ${FITS_TREE3}/stamp.txt BYPRODUCTS ${FITS_COPIES3}
    COMMAND ${CMAKE_COMMAND} -DS=${CMAKE_SOURCE_DIR} -DO=${FITS_TREE3} -DMORE=f1223 -P ${CMAKE_SOURCE_DIR}/tools/fits1221tree.cmake
    DEPENDS ${FITS_FROM} ${FITS_FROM3} ${FITS_CPP} tools/fits1221tree.cmake VERBATIM)
set_source_files_properties(${FITS_COPIES3} PROPERTIES OBJECT_DEPENDS ${FITS_TREE3}/stamp.txt)
foreach(t heldmag otherhand)
    add_executable(${t}fits3test ${FITS_TREE3}/tools/${t}test.cpp ${FITS_TREE3}/src/handmag.cpp ${FITS_TREE3}/src/pouch.cpp ${FITS_TREE3}/src/shellload.cpp
        ${FITS_TREE3}/src/handpose.cpp ${FITS_TREE3}/stamp.txt)
    target_compile_definitions(${t}fits3test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX FITS1221_TREE FITS1223_TREE)
    target_link_libraries(${t}fits3test PRIVATE OpenXR::headers)
endforeach()

# The fitted hands (fitted on the old left glove, 1.15 wide with its fingers at 0.88) as fitted and drawn whole (the new hand, 2026-12-09), each
# finger's deepest on what it holds: the gun's shape and parts, the belt's link, the shell, the round, the launcher's case. A measure, not a test.
add_executable(wholefit tools/wholefit.cpp src/handpose.cpp src/gunshape.cpp src/log.cpp)
target_compile_definitions(wholefit PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The SCAR-H's charging handle hooked by the index finger, each hand over the top and from below, clear of the gun, its ACOG and its magazine over the
# whole travel, for src/scarhhook.h (src/leverhook.h; --check holds the header to the dumps, --pics draws it).
add_executable(hookfit tools/hookfit.cpp src/handpose.cpp src/gunshape.cpp src/log.cpp)
target_compile_definitions(hookfit PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The way a box drawn apart (the M249's pouch) comes off and goes on in its gun's own reload, from that reload's recording, for src/magposes/<gun>_way.h
# (handmag::BoxWay).
add_executable(boxway tools/boxway.cpp)
target_compile_definitions(boxway PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The free left glove kept out of the rifle (src/collide.cpp) on scripted hand paths at 72 Hz, from
# the rifle's collision shape: penetration, passing through, jerks, jitter, slaps felt, time a frame. The shape from build\guns\m416.bin (or the
# original author's E:\BF3 VR PROJECT\build\guns\m416.bin): every check SKIPPED, the file named, without it (tools/gunshape makes it; issue #27).
add_executable(collidetest tools/collidetest.cpp src/collide.cpp src/gunshape.cpp src/handpose.cpp src/log.cpp)
target_compile_definitions(collidetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# A free hand's glove never leaps out of a gun or back onto its hand (src/handleap.h, through src/collide.cpp), scripted hands on the guns' shapes at 40 to
# 120 Hz, both hands; and a magazine in a hand drawn while the game's own moves on the gun play (src/magfollow.h).
add_executable(handleaptest tools/handleaptest.cpp src/collide.cpp src/gunshape.cpp src/handpose.cpp src/log.cpp)
target_compile_definitions(handleaptest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# A magazine from the pouch at the pelvis pushed into the rifle's well by the left hand (src/pouch.cpp)
# on scripted frames at 72 Hz: the zone, the squeeze, the body's heading, the funnel, the seat, letting go.
add_executable(magtest tools/magtest.cpp src/pouch.cpp)
target_compile_definitions(magtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(magtest PRIVATE OpenXR::headers)  # pouch.h's XrPosef: the headers only, no loader

# Any other gun's magazine and lever by the left hand (src/handmag.cpp) on scripted frames at 72 Hz: the magnet, the gun or the magazine, the knock, the lever.
add_executable(heldmagtest tools/heldmagtest.cpp src/handpose.cpp src/handmag.cpp src/pouch.cpp)
target_compile_definitions(heldmagtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(heldmagtest PRIVATE OpenXR::headers)

# The owner's rule of 2026-11-19 (src/workhand.h: while one hand holds a gun, by its pistol grip or its front alone, the other works every part it has,
# either hand in either role) through the very code hands.cpp runs, on scripted frames at 72 Hz: grasp.h, workhand.h, handmag.cpp by either hand (every
# held gun's lever over and under, its magazine or box, lid and belt; the right's the left's mirror image across the gun's middle; a hand changed;
# Claims against Update), shellload.cpp's handle; the owner's M249 and M240 end to end (the left lays the belt, holds the front, the right pulls the
# handle, takes its grip back and fires) and mirrored for a lefty, the PKP's too; every held gun's lever with the gun held by its front alone by either
# hand; the Saiga 12K's magazine by either hand with the other on its front (out, home, the flick, the handle).
add_executable(otherhandtest tools/otherhandtest.cpp src/handmag.cpp src/pouch.cpp src/shellload.cpp src/handpose.cpp)
target_compile_definitions(otherhandtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(otherhandtest PRIVATE OpenXR::headers)

# The fingers on a lever or a charging handle (weapon.txt heldtest 3 and 4's scripted hand, src/heldtest.h, through handmag.cpp and the fitted hands, the
# glove and fingers drawn as hands.cpp draws the left and the right) for every gun with a lever, over the top and from under it, either hand, every frame
# of the pull at 72 Hz: the glove a turn, each finger bone its own length, none stretched (the proof of 2026-11-25: the Mk11's from under drawn as rods);
# the fingers eased out from the table they were on as the hand lets go (handmag::EaseFingers, as hands.cpp has it: the review of 84654d7, a lever let go
# of had eased out from the magazine's). "leverfingerstest old" runs the wrist as it was, "leverfingerstest oldletgo" the let-go as it was: both fail.
add_executable(leverfingerstest tools/leverfingerstest.cpp src/handmag.cpp src/pouch.cpp src/handpose.cpp)
target_compile_definitions(leverfingerstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(leverfingerstest PRIVATE OpenXR::headers)

# No finger of a fitted hand folded into its own palm: every table in src/magposes on Dima's hand, whose gloves end at the fingers' middles (build\gamemesh\
# arms1p_rus_mesh, SKIP without). (The proof of 2026-12-16: jagged stubs where the ring and the little finger should be, in the holds of handles from below.)
add_executable(foldtest tools/foldtest.cpp src/handpose.cpp)
target_compile_definitions(foldtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(foldtest PRIVATE OpenXR::headers)

# A foregrip on a held gun (src/foregrips.h: where the game's left hand takes the SG 553, the G36C and the AK-74M with one on), without the game: its rows
# against the recordings with it on, its own two draws, and the places in skin.cpp that take the left palm from them.
add_executable(foregriptest tools/foregriptest.cpp)
target_compile_definitions(foregriptest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The right's hands on the levers off the gun's middle, which no reload of the game's shows (src/sidelever.h): each held gun's lever has a hand for either
# hand or is said to have none yet; the right's on its gun's own mesh, exactly (tools/handinmesh.h; build\mesh_*, SKIP without), in the Marines' gloves and
# Dima's, at rest and over the travel: nothing deeper than 1.5 mm, a finger on the lever and in front of its bar; skin.cpp's rows. (The proof of 2026-12-16:
# a curled fist hovering 11 cm under the MP7's handle.)
add_executable(sidelevertest tools/sidelevertest.cpp src/handmag.cpp src/pouch.cpp src/handpose.cpp src/shellload.cpp)
target_compile_definitions(sidelevertest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(sidelevertest PRIVATE OpenXR::headers)

# The player's hand on the held guns' front grips, fitted clear of the gun (src/fronthold.h, weapon.txt "fronthold"): each gun's row, and the hand on the
# gun's own mesh, exactly (tools/handinmesh.h; build\mesh_*, SKIP without), in the Marines' gloves and Dima's, either hand, as fitted and opened for a light
# grip: nothing deeper than 1.5 mm; skin.cpp's wiring of it. (The films of 2026-12-16: the AK-74M's rail cut through the game's own fingers there.)
add_executable(frontholdtest tools/frontholdtest.cpp src/handpose.cpp)
target_compile_definitions(frontholdtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(frontholdtest PRIVATE OpenXR::headers)

# The base grip's thirteen tables (the magazine standing on the palm by its floor plate, src/magposes/<gun>_base.h, tools/magfit.cpp base) held to the
# owner's grip and each gun's own meshes and shape: the palm touching the magazine and the fingers on it, the plate on the palm's middle, the magazine
# square to the palm, the forearm from the player's side, clear of the gun, the take, either hand, sound numbers, handmag's own start off (a player's
# default is skin.cpp's: off again since 0.1.23, "magbase 1" on; on in 0.1.22).
# "magbasetest <folder with the dumps>" (read only); without them the mesh checks are skipped.
add_executable(magbasetest tools/magbasetest.cpp src/handmag.cpp src/pouch.cpp src/handpose.cpp src/gunshape.cpp src/log.cpp)
target_compile_definitions(magbasetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(magbasetest PRIVATE OpenXR::headers)

# The magazine in the hand as the mod draws it (the base grip and the middle grip, either hand, on the seated magazine, pulled, from the belly; and the
# base hold drawn from other hands), pictures from the mesh dumps: "basegripview <dump folder> <out folder> [shape ...]". Nothing measured for a pass.
add_executable(basegripview tools/basegripview.cpp src/handmag.cpp src/pouch.cpp src/handpose.cpp src/gunshape.cpp src/log.cpp)
target_compile_definitions(basegripview PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(basegripview PRIVATE OpenXR::headers)

# Reads the game's own sound assets out of its data files (catalogues, bundles, EBX, the audio chunks); writes only to build\gamesounds.
add_executable(gamesounds tools/gamesounds.cpp tools/antclip.cpp)
target_compile_definitions(gamesounds PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The guns' own animations (tools/antclip.cpp) read out of a package made in the test, posed as bones and written as recordings; the game's own packages
# against their known numbers where they are at hand (build\ant, gamesounds --ant; skipped, and named, without).
add_executable(antcliptest tools/antcliptest.cpp tools/antclip.cpp)
target_compile_definitions(antcliptest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The launcher loaded by the left hand (src/rocket.cpp) on scripted frames at 72 Hz: the spent case, the shoulder, the
# catch at the launcher's back, the push and the seat, letting go, the launcher or the hand lost, the game's own reload.
add_executable(rockettest tools/rockettest.cpp src/rocket.cpp)
target_compile_definitions(rockettest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(rockettest PRIVATE OpenXR::headers)  # rocket.h's XR types: the headers only, no loader

# Loose things let go of (src/loose.cpp: magazines, cases, casings as small rigid bodies) on scripted frames: the eject, the fall, the bounce, a minute on the ground.
add_executable(loosetest tools/loosetest.cpp src/loose.cpp)
target_compile_definitions(loosetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# What the mod leaves out of the game's draws, by eye (src/leftout.h): pure, no game.
add_executable(leftouttest tools/leftouttest.cpp)
target_compile_definitions(leftouttest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Hosting a gun that lies (src/hostrules.h, src/gunhost.cpp): the pure rules, and the graphics part on a software graphics card (WARP): a lying gun's
# draws kept as the mod draws them, then drawn after another gun's in each pass, the same pixels as the game's own, every state put back; hosted at a place on
# the body (#61: hostrules::BodyRoom, BodyInDraw, from bodyzones' places) in both eyes where the test's own vectors put it.
# The primary on the sling (#55): SlingHang (BF4-VR's hang: the palm at the place, the barrel 75 degrees down, a turn never a mirror) and FollowYaw
# (the body's lazy yaw, across the wrap).
# w29-w35: a kind written to a file and made again from it on another device (as a later run's): the same pixels, at another picture size too; a damaged or
# cut file refused; the game's own draw takes its place.
add_executable(hosttest tools/hosttest.cpp src/gunhost.cpp src/shadercode.cpp src/loose.cpp)
target_compile_definitions(hosttest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(hosttest PRIVATE d3d11 d3dcompiler)

# Things lying in the world as they're drawn (src/looserules.h, src/looselook.cpp, src/lightblock.h) without the game: hidden by what stands before them
# in a frame drawn in the game's order on a software graphics card (WARP), each with its own gun's look whichever gun is in the hand, its light, the
# room kept for them, the walls a thrown one runs into, weapon.txt's words (docs/research/loose-look.md).
add_executable(looseseentest tools/looseseentest.cpp src/looselook.cpp src/gunhost.cpp src/shadercode.cpp src/loose.cpp)
target_compile_definitions(looseseentest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(looseseentest PRIVATE d3d11 d3dcompiler)

# Whatever is let go of lands on what is there (src/landing.h, src/landingstep.h round src/loose.cpp) in worlds made of boxes: let go of under the ground,
# in a crate, through a desk; a rail, a fence, a wall reached over that mustn't catch it; edges, stairs, walls, thin floors at speed; the rays late and lost.
add_executable(landingtest tools/landingtest.cpp src/loose.cpp)
target_compile_definitions(landingtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Each round's casing heard where it lands (src/brass.h) in worlds made of boxes: where and when it comes down from a gun held level, sideways, high, at a
# wall, over stairs; the grounds, the rounds that sound in a burst and how loud, the rays late, lost and never back, the words, a frame's cost.
# And src/brassrun.cpp itself, round a made-up game: off nothing asked of it, single shots, water, high places, halls, a scene in between, the cost.
add_executable(brasstest tools/brasstest.cpp src/brassrun.cpp src/casings.cpp src/loose.cpp src/soundtable.cpp)
target_compile_definitions(brasstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX BRASSRUN_TEST CASINGSTUBS_OWN_GAME)
target_link_libraries(brasstest PRIVATE OpenXR::headers)

# The mod's own casings' pure parts (src/casings.cpp): each gun's throw, the rounds told by the count, the placements, the mesh's shape read back.
add_executable(casingtest tools/casingtest.cpp src/casings.cpp src/loose.cpp)
target_compile_definitions(casingtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The game's rays as src/ground.cpp asks for them (the whole of it compiled into the test, the game's cast answered by a made-up world, its clocks turned by
# hand): whose go first, how long what's known answers, what only the coarse shapes have, the time on the game's thread, faults.
add_executable(groundtest tools/groundtest.cpp)
target_compile_definitions(groundtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(groundtest PRIVATE ${minhook_SOURCE_DIR}/include)  # MinHook's header only: the test has a MinHook of its own

# The M67's kit (src/m67kit.cpp, m67kitfile.h, shaderdef.h): the file's every damage refused, what the game's own shaders read (build\ps where it's
# there), and on WARP with the mod's creation hooks in: learnt from the game's own draws, saved, read in another run on a new device, adopted and drawn
# as the game's own draw's pixels, replaced, made again, forgotten; nothing of a device held. And the run's first take made ready before it
# (src/m67prime.h): its rules alone, and its draws at no size on WARP, nothing of them on the picture.
add_executable(m67kittest tools/m67kittest.cpp src/m67kit.cpp src/gunhost.cpp src/shadercode.cpp src/loose.cpp src/shaders.cpp)
target_compile_definitions(m67kittest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(m67kittest PRIVATE minhook d3d11 d3dcompiler)

# The grenade launcher's reload by hand (src/m320.cpp: its barrel, the round in it, the hands on it) on scripted frames: the release, the spring, gravity, the belly, the magnet, the push shut.
add_executable(m320test tools/m320test.cpp src/m320.cpp)
target_compile_definitions(m320test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The GP-30 (src/gp30.h over the same module, loaded at its muzzle, #78).
add_executable(gp30test tools/gp30test.cpp src/m320.cpp)
target_compile_definitions(gp30test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The M26 (src/m26.h: a box magazine and a straight-pull handle, #78) with made-up hands and a made-up server that answers late.
add_executable(m26test tools/m26test.cpp)
target_compile_definitions(m26test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# The standalone M320 (Operation Guillotine's) broken open and loaded by hand (src/m320open.h over src/m320.cpp): its bones against its recording and its
# mesh, either hand's whole reload on it, every hold's depth in it, the words (src/launchers.cpp), pictures ("m320opentest --pictures <folder>").
add_executable(m320opentest tools/m320opentest.cpp src/m320.cpp src/handpose.cpp src/launchers.cpp)
target_compile_definitions(m320opentest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The train pistol's slide worked by the left hand (src/pistolslide.cpp, as hands.cpp runs it) on scripted
# frames at 72 Hz: the three grips and which the hand takes, the grab and its reach (the first headset
# test's misses), a press waiting for the hand, the hand gliding on and off, fresh presses, the ride back
# and its stops, the spring home, the slide stop, the trigger's rack, the hand or the pistol lost, the
# hand still coming in as it takes hold (from every side), tracking jumps, why a press missed.
add_executable(pistolslidetest tools/pistolslidetest.cpp src/pistolslide.cpp)
target_compile_definitions(pistolslidetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The train pistol's magazine by the left hand (src/pistolmag.cpp, as hands.cpp runs it) on scripted frames at
# 72 Hz: the take at the pelvis, the carry and the flat base, what's caught under the grip and what isn't, the
# ride up the raked line, the snap home and how near the palm came, parked and pushed on, let go and fallen, the
# hand or the pistol lost, the game's own reload, the carries, broken inputs. The design's reloadtest, ported.
add_executable(pistolmagtest tools/pistolmagtest.cpp src/pistolmag.cpp)
target_compile_definitions(pistolmagtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(pistolmagtest PRIVATE OpenXR::headers)  # pistolmag.h's XrVector3f: the headers only

# The train pistol's rounds with its magazine by hand (src/pistolammo.h, header only, as ammo.cpp runs it) on a stand-in for the game's count:
# fired to empty and the slide on its stop, the trigger at an empty chamber, the magazine out (the chambered round stays) and a fresh one in (its
# rounds from the spare ones), the slide sent home, tugged or racked, the game's own reload undone or kept, the hidden round put back, a write held
# off a frame, random sessions with no round made or lost.
add_executable(pistolammotest tools/pistolammotest.cpp)
target_compile_definitions(pistolammotest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The M1014's shells by hand (src/shotgunammo.h, header only; nothing in the game runs it yet) on a stand-in for the game's count: fired to empty and
# the bolt held open, a shell at a time up the tube (its size the caller's), the port load and the release, the handle racked, the trigger at an empty
# chamber, the game's own reload undone or kept a shell a loop with the hidden round out, that round put back, a write held off a frame, random
# sessions with no shell made or lost.
add_executable(shotgunammotest tools/shotgunammotest.cpp)
target_compile_definitions(shotgunammotest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The M1014's shells by hand, what the hands do (src/shellload.cpp, as hands.cpp runs it) on scripted frames at 72 Hz: a shell from the belly, the loading port's
# way in pushed by the hand (no magnet) to the latch, pulled back out, a full tube's knock, the ejection port with the bolt held open, the release (arriving or
# poked, never hovered on), the handle racked or tugged, the bolt as drawn, either hand, the hand or the gun lost, numbers not finite.
add_executable(shellloadtest tools/shellloadtest.cpp src/shellload.cpp)
target_compile_definitions(shellloadtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The 870 MCS's pump by hand (src/pump.cpp: the fore-end; src/shotgunammo.h's pump: the count) and its rows (src/r870rows.h), offline: the count's pump rules
# (a shot leaves the hull, firing again refused till a stroke, the stroke back throws out what's chambered and lets one onto the carrier, home chambers it, the
# double pump, the port with the action open), the hand's fore-end (a full stroke, a short one, the locked action, either hand, the lefty, held by its front
# alone, let go of part way, past its stop, the game's own reload), the two together, its shells up its own loading port (shellload on its rows), random
# sessions with no shell made or lost, and the rows against the gun's own mesh (build\mesh_12246_0_*: made by gamesounds --mesh; skipped, and named, without).
add_executable(pumptest tools/pumptest.cpp src/pump.cpp src/shellload.cpp)
target_compile_definitions(pumptest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The SCAR-H as a held gun, offline (Operation Guillotine's kit primary; src/scarhrows.h, src/sidehandles.h: the mod's only with weapon.txt "scarh 1"): its
# rows in order, the side handle family's table, its magazine and handle by either hand through the very module hands.cpp runs (src/handmag.cpp), the
# sources that make it opt-in (this program's own ..\src), and its rows against the gun's own mesh, its irons, the M4A1's grip and the family's other
# meshes (build\mesh_15030_0_*, build\gamemesh\*: made by gamesounds --mesh; skipped, and named, without). scarhtest --rest writes its dumps at rest.
add_executable(scarhtest tools/scarhtest.cpp src/handmag.cpp src/pouch.cpp)
target_compile_definitions(scarhtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(scarhtest PRIVATE OpenXR::headers)

# The bipod by hand (src/bipod.h; #78, #75): its legs pinched and swung out and in, the gun planted on them, sliding, lifted off, its kick a fifth then.
add_executable(bipodtest tools/bipodtest.cpp)

# The trigger finger off the trigger during a reload by hand (src/triggerfinger.h; #72): when, how fast, and straight along the frame from any gun's grip.
add_executable(triggerfingertest tools/triggerfingertest.cpp src/handpose.cpp)
target_compile_definitions(triggerfingertest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Where VU's client Lua was at a crash (src/luacrash.h, told in the crash log): the lua_State found among the crash's stack words, and against VU's own
# lua.dll (SKIPs without it) a script whose C function crashes, its calls told by file and line.
add_executable(luacrashtest tools/luacrashtest.cpp)

# Which of the game's access violations the log tells as they happen (src/firstchance.h, #137): the game's own code only, each place once, eight in all.
add_executable(firstchancetest tools/firstchancetest.cpp)

# Each magazine keeps its own rounds (bfvr-sync's ext/Shared/magazinerounds.lua, #72): the file itself run in VU's own lua.dll (SKIPs without it) through
# part-used magazines, an ammo box, single rounds taken, and a whole pouch shot out with no round made or lost.
add_executable(magazineroundstest tools/magazineroundstest.cpp)

# The server mod's hold on the game's data over a level's end (ext/Shared/leveldata.lua, #139): its Lua run in VU's own lua.dll (SKIPs without it) against
# a made-up game that frees its data between maps: no reference left alive, the rules still written after.
add_executable(leveldatatest tools/leveldatatest.cpp)

# What the others see of a VR player (#21): bfvr-sync's skeleton.lua and posesend.lua in VU's own lua.dll (SKIPs without it) against a made-up soldier: a free
# right hand opens and closes, the gun's magazine goes with the hand that holds it, the poses go out evenly and faster up close. The elbows hang, stay hinges, never snap or shake (o17-o24).
add_executable(othersposetest tools/othersposetest.cpp)

# The mirror's body (bfvr-sync's ext/Server/mirrorbody.lua): the stand-in's walk after the player it copies, run in VU's own lua.dll (SKIPs without it):
# face to face and side by side, through turns, at a speed it guessed wrong, against a wall, over a respawn.
add_executable(mirrorbodytest tools/mirrorbodytest.cpp)

# Every Lua file of the server mod compiled by VU's own lua.dll (SKIPs without it): a stray "end" passed the gate before this (2026-12-24).
add_executable(luasyntaxtest tools/luasyntaxtest.cpp)

# The M98B as a held gun and the turn bolt by hand (Operation Guillotine's bank; src/m98brows.h, src/turnbolts.h: the M98B's row the mod's only with
# weapon.txt "m98b 1"; src/turnbolt.cpp, the bolt by hand, in play for the M98B, the M40A5 and the SV-98: src/turnboltrows.h): its rows in order, the turn
# bolt family's table, the three bolts against their recordings, the bolt's lift, back, forward and down by either hand through its own module, the
# sources that keep it opt-in and wire the bolt, and its rows against the gun's own mesh, its
# attachments', the M4A1's grip and the family's other meshes (build\mesh_17274_0_*, build\gamemesh\*: made by gamesounds --mesh; skipped, and named,
# without). m98btest --rest writes its dumps at rest.
add_executable(m98btest tools/m98btest.cpp src/turnbolt.cpp)
target_compile_definitions(m98btest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Night Shift's M40A5 with its bolt and its magazine by hand, offline (weapon.txt "bolt40 1"; src/bolt40.h): the whole reload by either hand through
# src/handmag.cpp with the game's count, its chamber, the switch of the game's own cycle on made memory, its word, its brass and its hands against its own
# mesh and clips (build\handover\army_1221\antclips: skipped, and named, without). tools/longrifle.h.
add_executable(bolt40test tools/bolt40test.cpp src/handmag.cpp src/pouch.cpp src/handpose.cpp)
target_compile_definitions(bolt40test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(bolt40test PRIVATE OpenXR::headers)
# A hand fitted to a handle or a magazine from a clip's own hand (src/magposes/m40a5*.h), with its pictures.
add_executable(holdfit tools/holdfit.cpp src/handpose.cpp)
target_compile_definitions(holdfit PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The AS Val as a held gun, offline (Comrades' starting gun, Dima's; src/asvalrows.h: the mod's by default, weapon.txt "asval 0" the game's): its
# rows themselves, its draws' palettes, its magazine, bolt handle, palms, zoomed eye, muzzle and port against its own mesh (build\mesh_15012_0_*,
# build\gamemesh\asval_1p_mesh\, kobra_1p_mesh\) and the game's own hands in its recordings (build\survey\ASVal_partial.bin, ASVal_empty.bin,
# ASVal_zoom_all.txt, ASVal_zoom2.txt), the fresh magazine hooked against the module's Rock and HookedAt, the places in the sources that carry it,
# tools/dimagloves.h on its recordings, its fitted hand on the bolt handle from below against its mesh with the gloves' dump, and its kick in all four
# recordings of its fire (ASVal_kick1.bin and ASVal_dry.bin too; tools/streetrec.h) (each skipped, and named, without its files).
add_executable(asvaltest tools/asvaltest.cpp src/handpose.cpp)
target_compile_definitions(asvaltest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# A recording of Dima's arms given the Marines' gloves' records (tools/dimagloves.h), so magfit's grip and vanilla read the game's own hands on a gun of
# Comrades: dimagloves <in.bin> <out.bin> (never over a file that's there).
add_executable(dimagloves tools/dimagloves.cpp)
target_compile_definitions(dimagloves PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The F2000 as a held gun, offline (Comrades' street guns, the lane's first; src/f2000rows.h: the game's own by default till its runbook passes,
# f2000rows::kOnByDefault, weapon.txt "f2000 1" the mod's; docs/research/street-guns.md): its rows and fitted tables themselves, the game's own hands,
# reloads, kick and counts in its recordings (build\survey\F2000_partial.bin, F2000_empty.bin, and their _gloves.bin from tools/dimagloves), its draws
# and mesh (build\gamemesh\f2000_1p_mesh\, f2000_sight_1p_mesh\), its sights' line (or UNPROVEN), its magazine along its own way and its handle by
# either hand through the very module (src/handmag.cpp), its fitted hand on the handle from below against its mesh with the gloves' dump
# (tools/streetunder.h, as asvaltest A10), and the places in the sources that carry it (each skipped, and named, without its files). The street guns'
# tests share tools/streetrec.h. f2000test --rest writes its dumps' palettes at rest.
add_executable(f2000test tools/f2000test.cpp src/handmag.cpp src/pouch.cpp src/handpose.cpp)
target_compile_definitions(f2000test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(f2000test PRIVATE OpenXR::headers)
# Its magazine held by its base (src/f2000base.h, weapon.txt "f2000base 0-3"): the word, the three hands' tables, each by either hand (handmag.cpp).
add_executable(f2000basetest tools/f2000basetest.cpp src/handmag.cpp src/pouch.cpp src/handpose.cpp)
target_compile_definitions(f2000basetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(f2000basetest PRIVATE OpenXR::headers)

# The SG 553 as a held gun, offline (Comrades' street guns, the lane's next; src/sg553rows.h: the game's own by default till its runbook passes,
# sg553rows::kOnByDefault, weapon.txt "sg553 1" the mod's; docs/research/street-guns.md): its rows and fitted tables themselves, the game's own hands,
# reloads, kick, counts and release in its recordings (build\survey\SG553LB_partial.bin, SG553LB_empty.bin, and their _gloves.bin), its draws and mesh
# (build\gamemesh\sg553lb_1p_mesh\, sg553lb_sights_1p_mesh\), its irons' line (or UNPROVEN), its magazine rocked, its release slapped
# (src/reload.cpp's Slapped, its calls into the game stubbed) and its knob by either hand, its fitted hand on the knob from below against its mesh
# with the gloves' dump (tools/streetunder.h, as asvaltest A10), and the places in the sources that carry it. sg553test --rest writes its dumps'
# palettes at rest.
add_executable(sg553test tools/sg553test.cpp src/handmag.cpp src/pouch.cpp src/reload.cpp src/handpose.cpp)
target_compile_definitions(sg553test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(sg553test PRIVATE OpenXR::headers)

# The MP7 as a held gun, offline (src/mp7rows.h: the mod's by default, mp7rows::kOnByDefault, weapon.txt "mp7 0" the
# game's): its rows themselves, the game's own hands, counts and the kick its recordings can't give (cut by the second round's count) in
# build\survey\MP7_partial.bin and MP7_empty.bin, its zoomed eye on its irons' two dots (MP7_zoom.txt), its draws and mesh and its magazines' sockets
# (build\gamemesh\mp7_1p_mesh\), its magazine by hand, the one the mod draws on a kit that brings none (src/ownmag.h: its file, its places against the
# game's own in build\survey\MP7R_*.bin, its rounds' look), and the places in the sources that carry it. mp7test --rest writes its dumps' palettes at
# rest.
add_executable(mp7test tools/mp7test.cpp src/handmag.cpp src/pouch.cpp)
target_compile_definitions(mp7test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(mp7test PRIVATE OpenXR::headers)

# The trains' M9 as a held gun, offline (src/trainpistol.h: weapon.txt "trainpistol 1", off by default): its rows, its word, its magazine by its button and
# its slide by either hand, the hands that bring a fresh magazine home (src/maghome.h), the bare hands on its grip against their own mesh (tools/barehands.h; skipped,
# and named, without the dumps), the places in the sources that carry it. trainpistoltest --fit finds the grip's opening.
add_executable(trainpistoltest tools/trainpistoltest.cpp src/handmag.cpp src/pouch.cpp src/handpose.cpp src/gunshape.cpp src/log.cpp)
target_compile_definitions(trainpistoltest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(trainpistoltest PRIVATE OpenXR::headers)

# The MP7's extended magazine by hand (src/mp7xrows.h, src/magposes/mp7x.h), offline: its rows, its seat in build\survey\MP7X_*.bin, the hand on it on both
# gloves' and both magazines' own meshes, the lines that carry it; mp7xtest --fit makes the hold, --draw its picture (each skipped, and named, without).
add_executable(mp7xtest tools/mp7xtest.cpp src/handmag.cpp src/pouch.cpp)
target_compile_definitions(mp7xtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(mp7xtest PRIVATE OpenXR::headers)

# Night Shift's sniper zoom (src/snipezoom.h) and its level's two words (src/nightwords.h), offline.
add_executable(snipezoomtest tools/snipezoomtest.cpp)
target_compile_definitions(snipezoomtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(snipezoomtest PRIVATE OpenXR::headers)  # holster.h's poses: the headers only, no loader

# The MP7's magazine drawn by the mod on a kit that brings none (src/ownmagdraw.h, src/ownmag.h), on a software graphics card (WARP): after the gun's body
# in its two passes, by the code skin.cpp draws it with, the pixels of the game's own way of drawing it; and on the game's own meshes and bones against
# its own magazine (build\survey\MP7R_*.bin). ownmagtest --pictures <folder> draws the gun without and with it, and the game's reload with both.
add_executable(ownmagtest tools/ownmagtest.cpp)
target_compile_definitions(ownmagtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(ownmagtest PRIVATE d3d11 d3dcompiler OpenXR::headers)

# The open handcuff on Blackburn's right wrist (src/cuffpart.h the piece, src/cuffswing.h its movement, src/cuffdraw.h its draw, src/cuffwords.h its words, src/cuffgun.h the gun it bumps), on
# made-up hands, the game's own recorded ones (build\survey) and a software graphics card. cufftest --pictures <folder> draws it on the game's own bare arm.
add_executable(cufftest tools/cufftest.cpp src/gunshape.cpp src/log.cpp)
target_compile_definitions(cufftest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(cufftest PRIVATE d3d11 d3dcompiler)

# The G36C as a held gun, offline (Comrades' street guns, the lane's last two; src/g36crows.h: the game's own by default till its runbook passes,
# g36crows::kOnByDefault, weapon.txt "g36c 1" the mod's; docs/research/street-guns.md): its rows and fitted tables themselves, the game's own hands,
# reloads, kick, counts and its folding handle's swing and pull in its recordings (build/survey/G36C_partial.bin, G36C_empty.bin, and their
# _gloves.bin), its zoomed eye on its irons' dots (G36C_zoom2.txt), its draws and mesh (build/gamemesh/g36c_1p_mesh/), its magazine rocked and its
# handle swung out and drawn by either hand, and the places in the sources that carry it. g36ctest --rest writes its dumps' palettes at rest.
add_executable(g36ctest tools/g36ctest.cpp src/handmag.cpp src/pouch.cpp)
target_compile_definitions(g36ctest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(g36ctest PRIVATE OpenXR::headers)

# The P90 as a held gun, offline (src/p90rows.h: the game's own by default till its runbook passes, p90rows::kOnByDefault, weapon.txt "p90 1" the
# mod's): its rows and fitted tables themselves, the game's own hands, reloads, kick, counts and its knobs' pull in build/survey/P90_partial.bin and
# P90_empty.bin, its zoomed eye on its irons (P90_zoom.txt), its draws and mesh (build/gamemesh/p90_1p_mesh/, general_back_sight_1p_mesh/,
# general_front_sight_1p_mesh/), its magazine off its top and on along its own reload's way and its knobs drawn by either hand, and the places in the
# sources that carry it. p90test --rest writes its dumps' palettes at rest.
add_executable(p90test tools/p90test.cpp src/handmag.cpp src/pouch.cpp)
target_compile_definitions(p90test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(p90test PRIVATE OpenXR::headers)

# The asking for the game's own reload of a tube shotgun (src/tubeask.h, header only, as ammo.cpp's StepTube keeps it around each look of shotgunammo.h) on a
# stand-in for the game's count and a clock: the key's 3 s, each kept shell's 1.5 s, a shot ending it (the key held through it asking again only pressed anew),
# the latch for a reload begun on an empty gun, the wait before the game's own shells are given back, random sessions with the game's count never at 0 unasked.
add_executable(tubeasktest tools/tubeasktest.cpp)
target_compile_definitions(tubeasktest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# A tube shotgun's shells by hand on a server (src/togethertube.h, header only; #38): the count from the server's word, a shell told and pending till
# the server shows it, given up after 1.5 s, full and empty refused, another gun forgetting the pending ones, the state made afresh from the count.
add_executable(togethertubetest tools/togethertubetest.cpp)
target_compile_definitions(togethertubetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The view through a scope's frame-rate guard (src/scopegov.h, header only): seconds under the floor with the view on hold it back, longer each
# time soon after; the lens's own tests for turning the view on (its line, its size, in front of the eye); the view's own switch a dispatch at a time
# (back on soon after it went off with an eyepiece pressed close); weapon.txt's scopegov line taken away, or the file deleted and put back with its
# old write time (skin.cpp's reader, word for word).
add_executable(scopegovtest tools/scopegovtest.cpp)
target_compile_definitions(scopegovtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The scans of the game's memory for a gun's data (src/scanthread.h, as skin.cpp's four scans run it): a scan's thread in background mode through its
# walk alone, its own priorities again at Foreground and at its end; each of skin.cpp's scans' walks followed at once by Foreground, nothing logged,
# locked, added or written in background mode (word for word, run from the project's folder).
add_executable(scantest tools/scantest.cpp)
target_compile_definitions(scantest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The forearm placed from its hand (src/armik.h, header only): the bind pose, rigid moves, the game's
# own rifle hold from the mesh dumps, the wrist's readings and range, the twist sweep, degenerate
# poses, the time a solve takes, and the stand-in's test hooks.
add_executable(armtest tools/armtest.cpp)
target_compile_definitions(armtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The left hand steering the gun while it holds the handguard (src/steer.h, header only) on scripted
# frames at 72 Hz: both hands swinging it, the left hand pivoting it, wandering off the handguard, the
# hands coming together, letting go, one-frame glitches, the line back while the last steer eases out,
# degenerate inputs, the time an update takes.
add_executable(steertest tools/steertest.cpp)
target_compile_definitions(steertest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Who holds the rifle (src/grasp.h, header only, as hands.cpp runs it) on scripted frames at 72 Hz, every row also run
# with the hands swapped and mirrored: the right hand holding it from a spawn, arming and letting go, the drop, the hold
# on the handguard alone, the pickup and the regrip and their glides, what never takes or drops it (the stand-in, a
# controller unread or untracked, a busy hand, a scripted moment, the game's reload), a new life and the returns, broken
# inputs, the films' timelines (src/freetest.h) and rounds 4-9 on their real places (src/freeplaces.cpp), a squeeze a
# module takes never regripping, the time.
add_executable(grasptest tools/grasptest.cpp src/freeplaces.cpp src/pouch.cpp src/m320.cpp src/handpose.cpp src/shellload.cpp)
target_compile_definitions(grasptest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(grasptest PRIVATE OpenXR::headers)  # pouch.h's XrPosef: the headers only, no loader

# The rules of the game's dropped guns (src/pickrules.h, header only) without the game: the drawn pose where one lies, the countdowns by the
# policy, the view, a request's life, the seqlock, the world into the room, a take landed, the slot in hand, what a swap means to the hands and
# to ammo.
add_executable(picktest tools/picktest.cpp)
target_compile_definitions(picktest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The game's side of its dropped guns (src/pickups.cpp, compiled into the test with every call out of it stubbed) against fake game memory laid
# out as the game's: the checks of its code, the hook, the tick, the walk, a hand's take and each refusal, the counts handed over, the game's own
# take, faults, the policy, pickups.txt. Its pickups.txt is in a folder of its own under the temp folder, never beside the DLL.
add_executable(pickruntest tools/pickruntest.cpp)
target_compile_definitions(pickruntest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(pickruntest PRIVATE OpenXR::headers)  # hands.h's XR types: the headers only, no loader

# The level fixes (src/levelfix.h, and src/levelfix.cpp compiled into the test with every call out of it stubbed): Operation Swordbreaker's laundry
# street door opened the game's own way after the fist fight's checkpoint, on made-up memory laid out as the game's, and its proofs against both
# builds' images (SKIP without them); and weapon.txt's words for the old faults (src/oldfaults.h).
add_executable(levelfixtest tools/levelfixtest.cpp)
target_compile_definitions(levelfixtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
add_executable(oldfaultstest tools/oldfaultstest.cpp)
target_compile_definitions(oldfaultstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The M249's pouch off the gun without the gun's shadow painted into its texture (src/pouchshade.h): its shader on a software graphics card (WARP)
# beside the game's own (build\ps\1bb0e34f1be87932.dxbc; SKIP without it).
add_executable(pouchshadetest tools/pouchshadetest.cpp)
target_compile_definitions(pouchshadetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(pouchshadetest PRIVATE d3d11 d3dcompiler dxguid)

# A hand whose controller is lost not drawn, nor what it holds (src/unseen.h, header only): which hand, which gun, what keeps the game's own.
add_executable(unseentest tools/unseentest.cpp)
target_compile_definitions(unseentest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Far models and ground picked finer in the eyes (src/fardetail.h, header only): the word, the angle, the frame-rate guard, the ground's number in a view.
add_executable(fardetailtest tools/fardetailtest.cpp)
target_compile_definitions(fardetailtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# A dropped gun's attachments where it lies (src/pickpartsrules.h, and src/pickparts.cpp compiled into the test with every call out of it
# stubbed) on made-up memory laid out as the game's: the walk of an entry's unlocks, the entry the game draws, the sockets and their objects,
# a part's place, the key, the kinds, what each switch value draws, the parts' lives through the game's builder, setTransform and destructor.
add_executable(pickpartstest tools/pickpartstest.cpp)
target_compile_definitions(pickpartstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The charging handle and the bolt release by either hand (src/reload.cpp) on scripted frames at 72 Hz, the game's calls
# stubbed: the left alone frame for frame as before (tools/reloadtest_old.inc), the right's grabs, one hand at a time, the
# slaps, a palm withdrawn, a held trigger, broken inputs.
add_executable(reloadtest tools/reloadtest.cpp src/reload.cpp)
target_compile_definitions(reloadtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The right glove as the left's mirror image (src/handpose.cpp): the twin bones, the two tables, the mirror, the right's
# poses and pivots.
add_executable(twintest tools/twintest.cpp src/handpose.cpp)
target_compile_definitions(twintest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The left glove posed as the right one is (src/leftlike.h, header only, as hands.cpp poses the left by weapon.txt "leftlikeright"): the word off the old
# left's posing bit for bit, with today's tables as they are (those fitted again for the new hand drawn whole: at the wrist the old look's own on the
# gloves' mesh); the left with it the right as drawn, mirrored, bit for bit; every bone it draws rigid (nothing inside out); both gloves of the mesh
# dump (the dump folder given, read only; SKIP without it) surface to surface; every shipped fitted table through SkinTable; the grenade launcher's rebase
# and reach (src/m320.cpp itself); the wiring read from src (run from the project folder or the worktree); the time.
add_executable(leftliketest tools/leftliketest.cpp src/handpose.cpp src/m320.cpp)
target_compile_definitions(leftliketest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Each hand its own side (the hands check of 2026-12-09, docs/research/hands-check.md: its standing test): the twin maps, each glove's thumb-side sign from its drawn points,
# every pose path and fitted table of either glove (as made, on skin, flipped), every held thing's place in either hand (the knife, the M67 and its ring,
# every held gun's magazine, lever and lid, the pouch's, the launcher's, a shell's), the side switches frame by frame (grasp.h over freetest's rounds,
# handmag, the knife's gate, the grenade, the launcher's and a shell's hand at work), no cross-talk between the hands, and the wiring read from src (run
# from the project folder or the worktree). A lane's file not on the branch is a note, never a failure.
add_executable(handednesstest tools/handednesstest.cpp src/handpose.cpp src/handmag.cpp src/pouch.cpp src/shellload.cpp src/m320.cpp src/freeplaces.cpp)
target_compile_definitions(handednesstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(handednesstest PRIVATE OpenXR::headers)  # pouch.h's XrPosef: the headers only, no loader

# Every gun's body when it's let go of, fitted from the game's own first-person meshes (the mesh dumps in build\) into src/gunbodies.h: its frame
# bone, its parked parts left out, its parts drawn apart and its sights added, its middle, at most 22 hull points with a keel; --check compares the
# header with the meshes (writing nothing), --pictures draws each body from four sides.
add_executable(gunbodyfit tools/gunbodyfit.cpp src/handpose.cpp)
target_compile_definitions(gunbodyfit PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# How low every gun in the hands is along its length, attachments and all (src/gunlowdata.h), from the same dumps (gunbodyfit.cpp taken in whole).
add_executable(gunlow tools/gunlow.cpp src/handpose.cpp)
target_compile_definitions(gunlow PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Every gun's body let go of (src/gunbodies.h, moved by src/loose.cpp) on scripted frames at 72 Hz, the M416's as the reference: dropped near upright
# and on either side, stood on end every way, thrown 200 ways, lying looked away from, the fit's own rules, the SMAW nose up with its case and
# without, the AN-94 with a sight on its side; at rest, none of its mesh's outermost vertices in the ground. Without build\bodytest_points.bin
# (gunbodyfit, from the mesh dumps) the mesh checks and a hull-narrow body's never-stands and keel rules are SKIPPED and counted (issue #27); a
# stale file still fails. The thrown bodies' time a frame (under 40 us) the best of up to three runs of the same throws (this PC's load).
add_executable(bodytest tools/bodytest.cpp src/loose.cpp)
target_compile_definitions(bodytest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Recoil for every gun (src/recoil.h, header only, as recoilrun.cpp runs it) on scripted frames at 72 Hz with fixed seeds: one round and long
# strings of the M416 and others, the frame rates alike, the string's recovery, first shots, one hand against two, the pistol, the sight at the eye
# and the glass kept off it, the clears, the mirror, the aim's fold, nothing not finite, the buzz, the AN-94's pair, the slack, the time.
add_executable(recoiltest tools/recoiltest.cpp)
target_compile_definitions(recoiltest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# A tube launcher's kick once its rocket has left (src/launchkick.h, header only, as recoilrun.cpp runs it): the wait, what drops it, the look held.
add_executable(launchkicktest tools/launchkicktest.cpp)
target_compile_definitions(launchkicktest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Recoil's game side (src/recoilrun.cpp, compiled into the test with every call out of it stubbed) against fake game memory laid out as the game's
# data: a gun's kick taken out of its data and put back bit for bit, the checks before any write, a write refused, "off" and "game 1", recoil.txt's
# numbers, the shots and their guards, the grenade launcher's data checked, the eye at the sight and far off it, a switch, the clears, a change of
# gun under way (the slot's gun by its name never touched under the drawn gun's). Its recoil.txt is in a folder of its own under the temp folder,
# never beside the DLL.
add_executable(recoilruntest tools/recoilruntest.cpp)
target_compile_definitions(recoilruntest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(recoilruntest PRIVATE OpenXR::headers)  # hands.h's and input.h's XR types: the headers only, no loader

# The profile of whatever gun is in hand (src/gunprofile.h, header only, as hands.cpp makes it once a frame): the M416's row today's numbers bit
# for bit, every held gun's, the Stinger's and the SMAW's from their palms, "guns m416", what's left dormant, the names, the time, a change of gun.
add_executable(profiletest tools/profiletest.cpp)
target_compile_definitions(profiletest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Guns never seen before learned (src/gunlearn.cpp) from the mesh dumps and on a software graphics card: each one's frame bone, its parked parts, its
# body against gunbodyfit's, the buffers it reads and refuses, its depth pass, the size of a gun (a sidearm's shorter), a narrow bottom put onto its keel, a saved row, the draw it watches, its table read by
# many threads at once and the locks' order. The graphics card is found at run time: nothing more to link.
add_executable(learntest tools/learntest.cpp src/gunlearn.cpp src/log.cpp)
target_compile_definitions(learntest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Pictures of each gun's holds by the other hand from the mesh dumps and the guns' recordings: the left glove on its pistol grip as the game's own
# right hand there mirrored, the right glove on its front grip as the game's left hold mirrored, the fingertips' distances to the gun's shape.
add_executable(holdpic tools/holdpic.cpp src/handpose.cpp)
target_compile_definitions(holdpic PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The trigger finger off the trigger on every gun (src/fingerpose.h, src/fingerfit.h), fitted, measured with the glove's skin and pictured.
add_executable(fingerofftool tools/fingerofftool.cpp src/handpose.cpp)
target_compile_definitions(fingerofftool PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The fingers that follow the player's own (weapon.txt "fingerfollow", "triggerfinger"; src/fingerrules.h, src/fingerpose.h, header only) at 72 Hz.
add_executable(fingerrulestest tools/fingerrulestest.cpp src/handpose.cpp)
target_compile_definitions(fingerrulestest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# The thumbs, still while their stick is pushed and whatever they roll over (weapon.txt "thumbstill"; src/thumbstill.h, header only).
add_executable(thumbstilltest tools/thumbstilltest.cpp src/handpose.cpp)
target_compile_definitions(thumbstilltest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The Stinger's aerial folded and lifted by the left hand (src/flap.cpp) on scripted frames at 72 Hz: every way as before, and a lift let go of, nothing
# taken, when no hand holds the Stinger.
add_executable(flaptest tools/flaptest.cpp src/flap.cpp)
target_compile_definitions(flaptest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The view cameras' turn to the head (src/viewturn.h, header only, as camera.cpp TurnToHead runs it): the player's
# camera turned bit for bit as before (synthetic and recorded turns), a scripted camera (a cutscene's or a ride's, its
# rows' w lanes filled) turned about its own yaw with the horizon level and its w lanes kept, the camera check, the
# eye shift, mirrored rows, a forward near the vertical, a camera offered again, the w lanes' finding, the time; how
# far a 1-degree turn of a scripted camera turns its level yaw (the review's finding), the drive of Comrades as at
# 833abbd, the yaw going on from frame to frame (spins, pans, cuts, tumbling, a frame's cameras alike); the body's own
# views turned where they're uploaded (skin.cpp's body lock): the math, which uploads are turned, a normal picture's
# left bit for bit, the FOV fix after it as before, the time; and the review's findings: the body at the picture's
# field of view (the knees on the scene as the head turns), a mirrored camera's twin left alone, a frame's build (a
# normal picture drawn behind left bit for bit).
add_executable(viewturntest tools/viewturntest.cpp)
target_compile_definitions(viewturntest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Pictures drawn off-centre (src/offcentre.h, header only, as skin.cpp's FOV fix, viewturn.h's body lock and xr_runtime.cpp run it): a view-projection's
# rows split into their scale and their part along w and widened with it kept, the Pimax player's 0.105 (the 0.6% his arms' views were long), centred to
# the bit, the headset's own field (his Dream Air SE's gives 0.105, the Frame's none), the name test, the body lock's per-view constants.
add_executable(offcentretest tools/offcentretest.cpp)
target_compile_definitions(offcentretest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Each eye's picture made for its own lens (src/lensfit.h, src/rimpatch.h; src/lensfitrun.cpp with the settings, the views and the log made up): the window's move, size and angle for every headset's numbers, the middle turn
# of eyes turned outward, nothing stretched (a direction's place and size against the picture before), the dark rim's middle and reach, the word and the kept file.
add_executable(lensfittest tools/lensfittest.cpp src/lensfitrun.cpp)
target_compile_definitions(lensfittest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(lensfittest PRIVATE d3d11 d3dcompiler)

# The tank's cabin (docs/research/tank-cabin.md), offline. Its steel: rays, the nearest face, a ball pushed at every wall and into every corner, the corners' light.
add_executable(cabinspacetest tools/cabinspacetest.cpp src/cabinspace.cpp)
target_compile_definitions(cabinspacetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# ... its rules: in and out by both grips, the seat, the hands on the sticks, the sticks by thumb and by motion, the toy; at 60, 72, 90 and 120 pictures a second.
add_executable(cabinrulestest tools/cabinrulestest.cpp src/cabinrules.cpp src/cabinspace.cpp src/cabinhands.cpp src/handpose.cpp)
target_compile_definitions(cabinrulestest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# ... its gloves and arms: every bone in every hold, no finger in the thing it holds, no arm torn from its hand.
add_executable(cabinhandstest tools/cabinhandstest.cpp src/cabinhands.cpp src/cabinspace.cpp src/handpose.cpp)
target_compile_definitions(cabinhandstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# ... and where those holds come from: fits them to the player's own meshes and prints the rows of src/cabinholds.h (by hand, not in the self-test).
add_executable(cabinholdfit tools/cabinholdfit.cpp src/handpose.cpp)
target_compile_definitions(cabinholdfit PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# ... its picture, on this PC's card or Windows' software device: pictures of every view with a folder given, the context left as found, the colours.
add_executable(cabindrawtest tools/cabindrawtest.cpp src/cabindraw.cpp src/cabinhands.cpp src/cabinspace.cpp src/handpose.cpp)
target_compile_definitions(cabindrawtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(cabindrawtest PRIVATE d3d11 d3dcompiler dxgi)

# ... its file, made from this PC's own copy of the game where there is one (SKIP without): the same bytes as tools/cabindata.py's, damaged and stopped reads.
add_executable(cabinmaketest tools/cabinmaketest.cpp src/cabinmake.cpp src/cabinspace.cpp)
target_compile_definitions(cabinmaketest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# ... the marks on its map, from made-up lists of the game's.
add_executable(cabinmaptest tools/cabinmaptest.cpp src/cabinmap.cpp)
target_compile_definitions(cabinmaptest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# ... and all of it in the running game (src/cabinrun.cpp, cabinways.h) round a made-up one: the full view untouched, the gun's mark in the monitor's middle for both
# eyes, the controls handed on, a pause, a scene, another size, let go of and made again. Its second half needs the cabin's file (SKIP without).
add_executable(cabinruntest tools/cabinruntest.cpp src/cabinrun.cpp src/cabinrules.cpp src/cabinspace.cpp src/cabinhands.cpp src/cabindraw.cpp src/handpose.cpp)
target_compile_definitions(cabinruntest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(cabinruntest PRIVATE OpenXR::headers d3d11 d3dcompiler dxgi)

# A scripted scene's straight ahead (src/sceneview.h, header only, with src/viewturn.h's turn, as camera.cpp and xr_runtime.cpp run them): the head's
# yaw, the turn bit for bit as before at the room's own, the owner's breach of 2026-11-26 (its forward shown at his face from the first picture, the
# head about after it), the scene's end (no jump), a ride's one latch, the scenes' numbering (Comrades' drive, the interrogation's retries, Semper
# Fidelis' death and checkpoint, a recenter, the clock), nothing in play, mirrored cameras, the head's place, the time.
add_executable(sceneviewtest tools/sceneviewtest.cpp)
target_compile_definitions(sceneviewtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The look angles' search rules and a held gun's bullets' line (src/aimrules.h, header only, as aim.cpp and skin.cpp run them): the walk's test and the
# one at one instant, a walk against a turning look, the pass by the pitch alone, the vehicle's turn at the proof, mouse aim's step and its loop, what
# proved itself and waiting for it, a pitch limit learned and tried again on a simulated game, the held line, broken inputs, the time; each rule as it
# stood before this round checked bit for bit against its old expression; mouse aim's view held off level, straight ahead and the box where memory is
# full of pairs like the look (the logged searches "too many" and "straight ahead", a million random aims, its loop from a load's level view), the gun
# kept with what proved itself (the user's switch to the AT4 of 2026-11-19: no 15 s wait), the next search sooner after a loss, the gun a proof counts
# for taken as the proof began and ended (the user's switch to the Mk11 landing mid-search, 2026-11-19 01:09:12: the Mk11's, not the M4A1's); mouse
# aim's hold never while a round can fly and the box's side kept through a hand's tremor at level (the review of d32a39b: the bridge M249's burst on the
# gun's line, not 6 degrees off; no flip in 600 frames, 67 as it was).
add_executable(aimrulestest tools/aimrulestest.cpp)
target_compile_definitions(aimrulestest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The look angles' row swept from the copies written over (src/aimrules.h's SlotWords, SweepWanted, SweepTakes and SweepChoice, as aim.cpp's Search runs
# them) on a made-up piece of memory with a stand-in for the game's ticks and for the proof: the launch that never found them (three copies reached,
# the slot the game reads 0x300 to 0x880 past them) finds it by the sweep, nothing written but nudges on the look's slots, each undone; the launch
# that worked never sweeps; four a search, the tried left out, the reach's end, broken inputs, the time; the hold's 600 ms, the copies from the answers, a candidate
# of the pass not counted as tried, the round again after five searches, a new soldier, a find. And the reach (ReachKind, ReachScan, ReachSpans, ReachThrough,
# ReachChoice, ReachPointerAlone) on a sparse memory megabytes across with VirtualQuery's regions and allocations, a working set and a clock: the M249's
# checkpoint of 2026-11-18 (its look 0x1580 from the copies: nothing in 43 searches as it was, the first search now), the user's play of 2026-11-19 (the
# M4A1's look 1.9 MB away, the M249's 3.4 MB, two arenas), a new life about a look proved before, a look without the row's shape only where its copies lack
# it (the .50 cal run), crowds never nudged (every place counted, 17 of a kind kept), AMD's write-combined memory, threads' stacks and the rest never read,
# memory slower than RAM left, pages out of the working set never read, rings nearest first, 64 MB and 25 ms at most; and src/aimmemory.h (aim.cpp's
# reads of the game's memory) on this program's own: 32 MB's time, a page put out of the working set, stacks with and without a guard page; each piece
# timed by the reading thread's own cycles (two 15 ms stalls in a row never strike plain RAM: the review of d32a39b) and a strike kept for its life only.
# The 32 MB read's cut is tried with a third of this PC's own best time for it (at most 3 ms: issue #27, a fast PC never cut).
add_executable(aimsweeptest tools/aimsweeptest.cpp)
target_compile_definitions(aimsweeptest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The mod's reads at addresses that may be anything (src/guardread.h, camera::SafeRead's and the look's reach's) against this program's own threads'
# stacks: a guard page touched is armed again, so a stack can still grow (the game's crash as the mission after Comrades began, 2026-12-16: the read as it
# was makes it again, its numbers the same), stacks growing while they're read, other memory, the counts, the sources' wiring (from the project's folder).
add_executable(guardreadtest tools/guardreadtest.cpp)
target_compile_definitions(guardreadtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Holsters (src/holster.h, header only, as hands.cpp runs it) on scripted frames at 72 Hz, with a stand-in for the grasp and the body as the
# pouch places it (src/pouch.cpp): the places against each other, the belly and the user's own squeezes, a slot to its place, putting away and
# drawing by either hand, the game's switch checked and its key pressed again, a hand not seen, the head's turns, a throw, the tick,
# holsters.txt, the lines, broken inputs, the time.
add_executable(holstertest tools/holstertest.cpp src/pouch.cpp)
target_compile_definitions(holstertest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(holstertest PRIVATE OpenXR::headers)  # pouch.h's XrPosef: the headers only, no loader

# Two rifle holsters and guns off the floor by touch (src/twoholsters.h, src/floorgrab.h, src/floorswap.h, src/holster.h, src/grasp.h, header only) without
# the game: where the game puts a taken gun and where the plan puts it, the launcher under a rifle, the guns on the floor still in their slots, the hands'
# slot, a gun let go of at a full shoulder, the touch and the lowered hand, the shown gun's way to the hold, the gun given up for one, the words.
add_executable(twoholsterstest tools/twoholsterstest.cpp src/pouch.cpp)
target_compile_definitions(twoholsterstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(twoholsterstest PRIVATE OpenXR::headers)  # holstertest.cpp is compiled into it for its script: pouch.h's XrPosef

# A gun out of a holster in the hand in the picture of the squeeze (holsternow.h, weapon.txt "holsternow").
add_executable(holsternowtest tools/holsternowtest.cpp src/pouch.cpp)
target_compile_definitions(holsternowtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(holsternowtest PRIVATE OpenXR::headers)  # holstertest.cpp is compiled into it for its script: pouch.h's XrPosef
# ... and at a wall, in solidtest's own made-up world (tools/solidtest.cpp taken in whole, its main left out).
add_executable(holsterwalltest tools/holsterwalltest.cpp)
target_compile_definitions(holsterwalltest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The small fixes of 2026-12-21 (src/smallwords.h, src/switchframe.h and the rest of docs/research/small-fixes.md, header only) without the game.
add_executable(smallfixestest tools/smallfixestest.cpp src/loose.cpp)
target_compile_definitions(smallfixestest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# Dima's glove cuffs kept on his forearms with the wrist bent hard ("cuffclose 1", src/dimacuff.h), on his own mesh.
add_executable(dimacufftest tools/dimacufftest.cpp)
target_compile_definitions(dimacufftest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# A magazine or a grenade tossed from one hand and caught with the other ("tosscatch 1", src/tosscatch.h, with src/grenade.h).
add_executable(tosscatchtest tools/tosscatchtest.cpp src/loose.cpp src/pouch.cpp src/handmag.cpp)
target_compile_definitions(tosscatchtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(tosscatchtest PRIVATE OpenXR::headers)  # pouch.h's XrPosef: the headers only
# A draw from a holster the game refuses (src/drawback.h, src/holster.h): the gun the hand had back in it.
add_executable(drawbacktest tools/drawbacktest.cpp src/pouch.cpp)
target_compile_definitions(drawbacktest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(drawbacktest PRIVATE OpenXR::headers)  # holstertest.cpp is compiled into it for its script: pouch.h's XrPosef

# A script's kit onto the shoulders (src/kitshoulders.h, src/holster.h's kitShoulders, header only) without the game: every swap Kaffarov's files have and
# the other missions' (the gun handed over in the hand at once, each gun on a shoulder of its own, nothing the player hung moved), off as before.
add_executable(kitshoulderstest tools/kitshoulderstest.cpp src/pouch.cpp)
target_compile_definitions(kitshoulderstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(kitshoulderstest PRIVATE OpenXR::headers)

# The light and laser button (src/lightbutton.h, src/kaffarovwords.h) without the game: the words, the guns' table of modules (against laserrows.h,
# recoilguns.h and the guns' shapes), the press by either hand and all it refuses, whose a pull is between the light and the gun's own handle and
# magazine (src/handmag.cpp itself), the key, the hooks read from the sources.
add_executable(lightbuttontest tools/lightbuttontest.cpp src/gunshape.cpp src/log.cpp src/handmag.cpp src/pouch.cpp src/handpose.cpp)
target_compile_definitions(lightbuttontest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(lightbuttontest PRIVATE OpenXR::headers)

# Kaffarov's sights (src/moresights.h, header only) without the game: the RX01 on the SCAR-H and the M27 IAR, the M145, the IRNV on dropped guns: their
# distances by tools/zoomeye.h's sum, their marks on their lines and against the game's meshes (SKIP without), the words, skin.cpp's rows.
add_executable(moresightstest tools/moresightstest.cpp)
target_compile_definitions(moresightstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The sprint kept on by one click (src/sprintlatch.h, header only) without the game: scripted thumbs against the button as it was, the word, the hook.
add_executable(sprintlatchtest tools/sprintlatchtest.cpp)
target_compile_definitions(sprintlatchtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Grenades by hand (src/grenade.h, header only, as src/grenades.cpp runs it) without the game: scripted frames at 72 Hz for a seated body: grenades.txt,
# the take at the left chest by either hand and its refusals, the pin by the other hand's trigger (and the teeth), the let-go (back, thrown, dropped),
# the release velocity's look-back, the safety rules, the launch in the game's shot frame (ShotStart's lines word for word from src\skin.cpp), the
# flying copy, the game's throw timed (and Uprising's second session of 2026-12-02 replayed: the key, the give-up, the bridge, the next take; the first
# run's 2.40 s explained), the game's short switch to its grenade kept from the hands, what's seen through the game's throw (its grenade left out, the
# arms held on the gun till its return: read from src\skin.cpp, src\hands.cpp and src\grenades.cpp), the probe's look for the grenade's flight
# (src\grenadewalk.h walking this program's own memory), and every offset of the game's data against bf3_mem.exe's own reflection (build\bf3_mem.exe;
# SKIP without it); the M67 on a hand posed by src/handpose.cpp (the glove's widening and slimming taken off its palm and index), and its rows measured
# again on the meshes themselves (tools/grenadefit.h; SKIP without build\m67 and the hands' dumps). From the project's folder.
add_executable(grenadetest tools/grenadetest.cpp src/handpose.cpp)
target_compile_definitions(grenadetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# A grenade from the swing to the bang (src/grenadeflight.h, src/grenadereal.h, src/throwpeak.h): the let-go at the peak, the power's curve, the one body
# led onto the game's own, that one found in a made-up client world and by both images' own code, the thrown magazine's and gun's own swing.
add_executable(grenadeflighttest tools/grenadeflighttest.cpp src/loose.cpp)
target_compile_definitions(grenadeflighttest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Claymores and C4 held and placed by hand (src/chargerules.h, as src/charges.cpp runs it) without the game: the take at the right chest and its refusals,
# the game's own claymore into a hand, the trigger and the let-go against a surface, the launch in the game's shot frame, the placing asked by the Fire or
# the key, the clacker, the Fire kept from the game meanwhile, weapon.txt's words, and src's own hooks read; the hold measured on the meshes
# (tools/chargefit.cpp's rows; SKIP without build\charges\claymore and the hands' dumps). From the project's folder.
add_executable(chargetest tools/chargetest.cpp src/handpose.cpp)
target_compile_definitions(chargetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# ... and src/charges.cpp itself run over a made-up game: the gun kept in the hands through a placing by its key, the throw's refusal, its word gone off
# with one in the hand, the clacker's lever.
add_executable(chargeruntest tools/chargeruntest.cpp src/handpose.cpp)
target_compile_definitions(chargeruntest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(chargeruntest PRIVATE OpenXR::headers)
# A claymore whacked down stands where the hand put it (src/whackdown.h, src/minefind.h) against the game's own rule for a mine made again (its ray from the
# start along its way, else its fall in the game's steps): ten whacked and ten by trigger, crouched, standing and lying, 0 to 3 m/s, on a floor, a table, a
# stair and a slope; the first way beside it; the fall; the copy's going; the game's own found in a made-up world.
add_executable(whackdowntest tools/whackdowntest.cpp)
target_compile_definitions(whackdowntest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The M67's film rounds (src/freetest.h tests 16 to 19: the scripted hands take, pull the pin, throw, drop and put back, each hand, the pin by the other
# hand's finger or the teeth) as hands.cpp runs them, at 72, 90 and 120 Hz, with two line-ups and both gloves: freeplaces.cpp's places, grenade.h's own
# Update and driver, grasp.h with the rifle, a game that answers a throw as the films timed it; every event at its time, nothing else taking a squeeze; the
# round's pictures (src/burstcount.h: the first one exact to the frame); the fingers in the ring on the meshes (tools/grenadefit.h; SKIP without them); the
# wiring read from src.
add_executable(m67roundtest tools/m67roundtest.cpp src/freeplaces.cpp src/pouch.cpp src/m320.cpp src/handpose.cpp)
target_compile_definitions(m67roundtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(m67roundtest PRIVATE OpenXR::headers)  # pouch.h's XrPosef: the headers only, no loader

# input.cpp's and ammo.cpp's rules that need no game (src/inputrules.h) and the controllers' tracking record (src/tracking.h), header only, as input.cpp
# and ammo.cpp run them: a lone release of a mouse button owed to the game (Operation Swordbreaker's roof replayed), the fire button's sends said, a film
# round's real rounds, X held waiting for the game's reload (Rock and a Hard Place's rise, Swordbreaker's refusals), the record's states, changes, caps and
# squeezes, the places' words, the time; Page Up and Page Down (xr_runtime.cpp's ViewKeyStep: a step only from a key held half a second with the headset
# on, the knocked keyboard of 2026-11-18 replayed, the session focused only while frames are begun, a gap in the frames, both keys at once) and the
# developer's keys' words in what ships (from the project's folder). The prompts a hand doesn't use: the left stick into the game, a climb on it forward
# whatever way the head looks; each kind's answer (src/usepoint.h) and the game's numbers. The VR session lost for good by its calls' results
# (XR_ERROR_SESSION_LOST, XR_ERROR_INSTANCE_LOST with no loss event), xrPollEvent's too (the session stopped); every key the mod has down let go as
# bf3 ends or crashes (src/heldkeys.h: SendKey's record by the key that went, the crash filter's let-go and nothing pressed after it; a kill's the
# injector's, the cleared file as it is, nothing of the record shared with it), and while bf3 runs a key's release Windows refused sent again alone
# once a second till it goes (Task Manager replayed); hands.cpp's line for a prompt not a hand's whole. The tests with nobody in the headset: weapon.txt
# filmtrigger's rounds only with the look written 45 degrees down, a free hands round's by that and the head's guard both, a film's pulls with the
# session focused only with neither controller tracked and forceheadless 1, weapon.txt xhold at 72 Hz and its let-go (a real X tap kept); together
# mode's right B (#40): a tap throws a grenade at its let-go, held 0.7 s the view switch and no grenade, never on the flat screen. The lines that
# run them, word for word (src\xr_runtime.cpp, src\input.cpp, src\dllmain.cpp, src\hands.cpp, src\heldkeys.h, injector\main.cpp: run from the
# project's folder).
add_executable(inputrulestest tools/inputrulestest.cpp)
target_compile_definitions(inputrulestest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The game's shaders made before the mod was in, found with their code in its memory (src/lateshaders.h, header only).
add_executable(lateshaderstest tools/lateshaderstest.cpp)
target_compile_definitions(lateshaderstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(lateshaderstest PRIVATE d3d11 d3dcompiler)

# Faster bullets (src/bulletspeed.h, header only, as ammo.cpp, recoilrun.cpp and skin.cpp run it): weapon.txt's "bulletspeed", its rule and its cap,
# the mark the readers read the game's own speed back from, launchers and scripted things left alone, the step on made-up memory. Reads nothing.
add_executable(bulletspeedtest tools/bulletspeedtest.cpp)
target_compile_definitions(bulletspeedtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# GRIP in the game's prompts (src/gripprompts.h, header only, as gripprompts.cpp's hooks run it): weapon.txt's "gripprompts", which prompt reads GRIP or
# TRIGGER and which stays, the game's string written over in place, every text of the quick-time graphs; the places it hooks in both builds against
# build\bf3_mem.exe and build\bf3_mem_20261210_update.exe (SKIP without them).
add_executable(gripprompttest tools/gripprompttest.cpp)
target_compile_definitions(gripprompttest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The grip icon (src/gripicon.h the rules, src/gripiconart.h the picture, header only, and src/gripicondraw.cpp as the mod draws it on Windows' software device):
# which prompts, once, hold or tap, how it comes and goes, its place and size, its stereo, the player's hands over it, the game's state put back; the grips'
# real tapping through src/qte.h; what it hooks in both builds against build\bf3_mem.exe and build\bf3_mem_20261210_update.exe (SKIP without them).
# "gripicontest pictures FOLDER" writes what it draws as PNG files.
add_executable(gripicontest tools/gripicontest.cpp src/gripicondraw.cpp)
target_compile_definitions(gripicontest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(gripicontest PRIVATE d3d11 d3dcompiler)

# When each picture of the player's own controller comes (src/cardplay.h, header only): the tank's six in their order, a mounted gun's two, whatever he does.
add_executable(cardplaytest tools/cardplaytest.cpp)
target_compile_definitions(cardplaytest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# What the player has been taught, for good (src/taught.h, src/taught.cpp as the mod runs it, in a folder of the test's own under the temporary files).
add_executable(taughttest tools/taughttest.cpp src/taught.cpp)
target_compile_definitions(taughttest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The VR tips and NO AMMO (src/tutorial.h the rules and the table, src/tutorialart.h the pictures, header only, and src/tutorialdraw.cpp as the mod draws them
# on Windows' software device). "tutorialtest pictures FOLDER" writes them as raw RGB files, "tutorialtest over ..." over pictures of the game.
add_executable(tutorialtest tools/tutorialtest.cpp src/tutorialdraw.cpp)
target_compile_definitions(tutorialtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(tutorialtest PRIVATE d3d11 d3dcompiler)

# The cards (src/cardshow.h): cardsheet writes sheets of their pictures as PNG files, to be looked at ("cardsheet FOLDER [family | tank | jet]").
add_executable(cardsheet tools/cardsheet.cpp src/tutorialdraw.cpp)
target_compile_definitions(cardsheet PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(cardsheet PRIVATE d3d11 d3dcompiler)
# ... and cardshowtest checks them: every card of every controller, where it stands, and the mod's own code drawing it on Windows' software device.
add_executable(cardshowtest tools/cardshowtest.cpp src/cardshow.cpp src/carddraw.cpp src/tutorialdraw.cpp)
target_compile_definitions(cardshowtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(cardshowtest PRIVATE d3d11 d3dcompiler dxgi OpenXR::headers)

# The laser in the game's menus and the VR SETTINGS panel beside them (src/menulaser.h, menumap.h, vrpanel.h, vrkeep.h, snapturn.h, vignette.h), and what is
# painted and drawn of them (vrpaint.cpp, quaddraw.cpp) on Windows' own software device. "vrmenutest pictures FOLDER [menu picture]" writes PNG files.
add_executable(vrmenutest tools/vrmenutest.cpp src/vrpaint.cpp src/quaddraw.cpp)
target_compile_definitions(vrmenutest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(vrmenutest PRIVATE d3d11 d3dcompiler)
# src/vrmenu.cpp itself, frame by frame, with the game, the headset and Windows' pointer played by the test.
add_executable(vrmenuruntest tools/vrmenuruntest.cpp src/vrpaint.cpp src/quaddraw.cpp)
target_compile_definitions(vrmenuruntest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(vrmenuruntest PRIVATE OpenXR::headers d3d11 d3dcompiler)

# Every prompt and tip names its VR control (src/controlwords.h, header only, as controlwords.cpp's hooks run it): weapon.txt's "controlwords", every
# prompt and tip of docs\research\prompt-words.md with its word, each place's table, each controller's names, the loading screen's sentences; the places
# it hooks in both builds against build\bf3_mem.exe and build\bf3_mem_20261210_update.exe (SKIP without them).
add_executable(controlwordstest tools/controlwordstest.cpp)
target_compile_definitions(controlwordstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The HUD's pieces placed one by one (src/hudplace.h, header only, as hudplacerun.cpp and hudgame.cpp run it; weapon.txt "hudplace"): what each recorded
# draw is (tools\testdata\hud_draws_1221.txt), when one may be moved, where it goes in each eye, the words, the ammo count's rule, the world's tags in each
# eye; the places it hooks in both builds against build\bf3_mem.exe and build\bf3_mem_20261210_update.exe (SKIP without them). Run from the project's folder.
add_executable(hudplacetest tools/hudplacetest.cpp)
target_compile_definitions(hudplacetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The game's names and triangles on the men and vehicles themselves (src/nametags.h, header only, as nametagsrun.cpp and hudplacerun.cpp run it; weapon.txt
# "hudnames"): each draw known by its own mark, its place in both eyes against a projection of the test's own, at 600 m with the own tank driving, turning and
# zoomed, over a walking man's head without a tremble, none after a death or a load; the places it hooks in both builds against build\bf3_mem.exe and
# build\bf3_mem_20261210_update.exe (SKIP without them). Run from the project's folder.
add_executable(nametagstest tools/nametagstest.cpp src/hudplacerun.cpp)
target_compile_definitions(nametagstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(nametagstest PRIVATE d3d11)

# The right stick's crouch and prone (src/stance.h, header only, as input.cpp runs it) on the game's own pose (src/poseread.h, its reader, on a memory
# image made up in the test) against the game's rules as read in bf3.exe 1.6.0.0, at 72 Hz with the game's side at its 30: the owner's sequence of
# 2026-11-19 ("if I flick up, I crouch"), a death while prone, the RPG checkpoint's prone soldier, prone from a crouch, the game's own stand-ups, a
# change during a change, scripted locks, no room to stand, the head's crouch, a fight's prompt and a cutscene; each the old way (the belief alone:
# shown going wrong), with the read and without; the reader's checks; its proofs on a made-up image and against build\bf3_mem.exe (SKIP without it). A
# prompt on the crouch-and-hold (Uprising's CROUCH, Left Ctrl held 1 s): the stick's crouch holding Left Ctrl there, never standing the soldier;
# its review: let go when the VR session is lost for good, its own ends watched with the headset off, one Z with the read lost, kept over a glitch.
# Its recheck: the head's crouch across everything let go (a prone soldier laid meanwhile stays prone), the session lost by its calls' results alone,
# input.cpp's crouch mapping word for word (src\input.cpp: run from the project's folder).
add_executable(stancetest tools/stancetest.cpp)
target_compile_definitions(stancetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The mounted gun (src/mountgun.h and src/seatread.h, header only, as src/mountseat.cpp runs them; docs/research/mounted_gun.md), without the game: its
# rows (every one unmeasured today, Ready naming the first missing for each need and why; a yes or no measured as no and a row half filled refused; the
# law's rows from the gun's rows alone; the game's invert flipping the pitch's sign), the seat's states (only a gun's seat told by measured rows is ever
# one; Rock's ride and every other seat as before; a read missed a moment held; a steering stop putting the seat back as before), the quiet list and the
# stick's routing as input.cpp runs it, the handle law with its takes kept in the holding frame (the hands' line, or the body's; both guns' shapes, the
# truck's post and the Humvee's ring; a lost hand's place moving nothing), the stick's orbit and its eye's speed, the target's smoothing, the steering
# against a simulated turret (rate input, momentum, a 30 Hz tick, its delay, the pad's dead zones and curve or the mouse's counts: converging without
# overshoot, saturating cleanly, nothing sent when it mustn't, a wrong sign big or small and no answer stopped whatever the push's size, a read that
# doesn't follow the turret stopped, a stop met short of its row found, no false stop with the rows off, the strength learned only in steady input), the
# fire rule, the seat's reader on a made-up memory image (its proofs refused while unmeasured); and the broken laws the reviews found, each shown failing.
add_executable(mountguntest tools/mountguntest.cpp)
target_compile_definitions(mountguntest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# The Abrams' roof .50 (src/roofgun.h, header only, as src/roofrun.cpp runs it): the seat told, the ring found on a tank that drives, tips and turns, the
# gun held by one hand or both and left where it was, every seat change of both tank missions under held triggers and sticks.
add_executable(roofguntest tools/roofguntest.cpp)
target_compile_definitions(roofguntest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# Every mounted gun's rules (src/seatdrive.h, src/gunhang.h, src/turretwords.h; docs/research/mounted_gun.md 20): the gunner's arms steady at 0 to 25 m/s.
add_executable(turrettest tools/turrettest.cpp)
target_compile_definitions(turrettest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# A free hand outside a mounted gun's metal (src/turretmetal.h, through src/gunshape.cpp and src/collide.cpp; mounted_gun.md 20.14), and the tool its tables are made by.
add_executable(turretmetaltest tools/turretmetaltest.cpp src/collide.cpp src/gunshape.cpp src/handpose.cpp src/log.cpp)
target_compile_definitions(turretmetaltest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
add_executable(turretmetalmake tools/turretmetalmake.cpp)
target_compile_definitions(turretmetalmake PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# The arms of hands that hold a mounted gun, its muzzle well down (src/heldarms.h, header only, as src/roofrun.cpp runs it; mounted_gun.md 20.9).
add_executable(heldarmstest tools/heldarmstest.cpp)
target_compile_definitions(heldarmstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Ladders hand over hand, or with the stick (src/ladder.h, header only, as src/ladder.cpp runs it; docs/research/ladders.md), without the game: its word,
# the reader on a made-up memory image, the throttle for each way of looking and of getting on, the rungs (what takes one, what doesn't, what lets go),
# the climb on a ladder simulated at the game's 30 Hz, the gun's sling; and the game's code against build\bf3_mem.exe (SKIP without it).
add_executable(laddertest tools/laddertest.cpp)
target_compile_definitions(laddertest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# ... and src/ladder.cpp itself (with laddergrab.h, laddergrips.h, ladderglove.h) over a made-up soldier at each of the campaign's ladders: a squeeze from the
# ground and from the floor above puts him on it, up and down by the hands, by the stick and by both, the gloves on the very bar they took.
add_executable(laddergrabtest tools/laddergrabtest.cpp src/ladder.cpp src/handpose.cpp)
target_compile_definitions(laddergrabtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(laddergrabtest PRIVATE OpenXR::headers)

# The Great Destroyer past the train (src/finale.h, header only, as src/finalerun.cpp runs it; docs/research/great-destroyer.md), without the game: its
# words, its triggers told by their level's name, the window's and the train's jump by a grip through the grips' own step (qte.h) at the game's 30 Hz, the
# last fight's mash by slow hands, the climb by W and by the hands, the ride's pistol against pistolammo.h, a white-out's rule, the wiring read from src.
add_executable(finaletest tools/finaletest.cpp)
target_compile_definitions(finaletest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# A white-out in both eyes alike (src/flasheyes.cpp, weapon.txt "flasheyes") on a software graphics card (WARP): each eye's mean against the picture's own,
# white over the darker alone and as much as finale.h says, everything else and the card's state as they were.
add_executable(flasheyestest tools/flasheyestest.cpp src/flasheyes.cpp)
target_compile_definitions(flasheyestest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(flasheyestest PRIVATE d3d11 d3dcompiler dxgi)

# Going Hunting's jet seats (src/jetseat.h, header only, as src/mountseat.cpp, views.cpp, camera.cpp and input.cpp run it; measured 2026-12-18), without
# the game: the seat told by the jet's mesh and entry (1 the back seat while the player controls it, 2 the pod's; every other seat none) and held through a
# read missed (a vehicle's seat read without its name or entry as well); the quiet list (everything but the fire, the use button, the recenter and the
# grips' quick-time presses); the jet's transform read and refused (unread, not finite, not unit length, not square, too far from the game's camera) and
# the camera's offset in its frame; the gimbal's angles from the game's camera and the head's from its turn (read from the game's own rows whatever their
# yaw), the picture the jet's frame turned by the head (a scripted cockpit shot's turn given to the body lock as it is); the head's target clamped (yaw 160
# each way, pitch -75 to 35 within 130 degrees of the nose, 0 beyond) and kept across the back; the steering by mouse counts against a simulated gimbal
# (the counts setting the angle, a frame's delay, the game's 10-frame average, its limits): degrees a count learned from 0.1 and the sign from a wrong
# start, no overshoot or hunt, a stop met short found, a deaf game stopped, the pitch's sector change at yaw 130 (quick glances over its edge too); the
# left stick's flicks to 1, 2 and 3; each seat's triggers.
add_executable(jetseattest tools/jetseattest.cpp)
target_compile_definitions(jetseattest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# Going Hunting's two looks before the takeoff (src/jetlook.h, header only) through the back seat's own steering (src/jetcalm.h, src/jetsteer.h) on a
# simulated gimbal: how far the head has to turn for each, with weapon.txt "jetlook" and without.
add_executable(jetlooktest tools/jetlooktest.cpp)
target_compile_definitions(jetlooktest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# A player's own settings in the vehicles' seats, header only: the use button's E (src/seatuse.h), a very slow mouse for vehicles (src/seatmouse.h) through the
# jet's steering and the mounted guns' (tools/roofsim.h).
add_executable(seatinputstest tools/seatinputstest.cpp)
target_compile_definitions(seatinputstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# The head never through a seat's glass or metal (src/seatroom.h, header only, as src/seatroomrun.cpp runs it) with the rooms measured from the vehicles' own
# meshes (src/seatroomtables.h, made by seatroommake, which also checks them against the mesh: docs/research/seat-rooms.md).
add_executable(seatroomtest tools/seatroomtest.cpp)
target_compile_definitions(seatroomtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
add_executable(seatroommake tools/seatroommake.cpp)
target_compile_definitions(seatroommake PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# A thumbs up with any empty hand (src/thumbsup.h, src/thumbsupposes.h, header only, onto src/handpose.cpp's own poses): when it's shown, its way in and out,
# every hand's bones whole all the way, the left hand's the right's mirror image.
add_executable(thumbsuptest tools/thumbsuptest.cpp src/handpose.cpp)
target_compile_definitions(thumbsuptest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# The jet's stick and grab handles by hand (src/jetgrips.h, src/jetgripposes.h, header only) and the takeoff by a thumbs up (src/takeoff.h, header only).
add_executable(jetgripstest tools/jetgripstest.cpp src/handpose.cpp)
target_compile_definitions(jetgripstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# The player's own hands on the pilot's arms in the jet's back seat (seathands.h, pilotarms.h, jethands.h).
# src/jethands.cpp itself draws there, with stand-ins for what it asks of the mod.
add_executable(pilotarmstest tools/pilotarmstest.cpp src/handpose.cpp src/jethands.cpp)
target_compile_definitions(pilotarmstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(pilotarmstest PRIVATE OpenXR::headers)
# Her whole body in that seat (src/jetwhole.h, header only): where it sits, leans and keeps clear of the eyes; "--look": her mesh so in the cockpit's, to look at.
add_executable(jetwholetest tools/jetwholetest.cpp src/handpose.cpp src/jetwholerun.cpp)
target_compile_definitions(jetwholetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)

# The points of the lids of her open rings, taken by the card out of the game's own buffers (src/jetwholefill.h, src/jetwholedraw.h), on Windows' software device.
add_executable(jetlidstest tools/jetlidstest.cpp)
target_compile_definitions(jetlidstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_link_libraries(jetlidstest PRIVATE d3d11)

# Going Hunting's targeting pod on a screen in the room (src/podscreen.h, header only, as src/podrun.cpp and xr_runtime.cpp run it with weapon.txt
# "podscreen 1", the default), without the game: when it's on, the switch between two views and one against a pretend game (nothing of the wrong kind
# shown, every wait ended), the screen's place, the zoom, no film told of it, and the wiring read from src.
add_executable(podscreentest tools/podscreentest.cpp)
target_compile_definitions(podscreentest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(podscreentest PRIVATE d3d11)

# The targeting pod and the drone all round the player (src/fullcam.h, header only, as src/fullcamrun.cpp runs it, weapon.txt "podfull"), without the game:
# the picture followed from the world to the headset at life size and enlarged, the zoom's steps, the camera's turning evened, the stick, the symbols, the
# boxes, the wiring read from src.
add_executable(fullcamtest tools/fullcamtest.cpp)
target_compile_definitions(fullcamtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The jet's helmet display drawn from the game camera's own place for each eye (src/jethud.h, header only, as src/jethuddraw.cpp runs it), without the game:
# a draw told by its eye's place among the last builds, the glass's place from its draw's constants, the move for infinity and for a depth against the
# projection the game's shaders do, the moves refused, weapon.txt's words, and the wiring read from src.
add_executable(jethudtest tools/jethudtest.cpp)
target_compile_definitions(jethudtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Thunder Run's tank (src/tankseat.h, header only, as src/tankrun.cpp runs it), without the game: the seat told by its mesh, its entry and who controls it,
# held through a read missed; the quiet list; the left stick as the gas, the brake or reverse and the steering; the right one as the turret, its most kept
# whatever the game's own rate is (a simulated turret); every button; the level picture's frame and where its way is read from; weapon.txt's words; the
# hooks in the other sources.
add_executable(tankseattest tools/tankseattest.cpp)
target_compile_definitions(tankseattest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The tank's own zoom (src/tankzoom.h, header only, as src/tankrun.cpp runs it), without the game: the times from the game camera's angle, the picture magnified
# about the gun and still round the head, near things' depth kept, the key against a game that changes its view a press late or not at all, the turret's
# finer turn; the hooks in the other sources.
add_executable(tankzoomtest tools/tankzoomtest.cpp)
target_compile_definitions(tankzoomtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The tank missions' other seats (src/crewseats.h, header only, as src/crewrun.cpp runs it), without the game: Thunder Run's drone and Fear No Evil's seat
# inside the turret told, every seat change of both missions with the controls held through it, a load into each seat, a death in each, a scene playing in
# the seat, the drone's use key and its camera, the flat screen with the drone, a seat not known, the look after a scene that began in a seat, the words,
# the hooks in the other sources.
add_executable(crewseatstest tools/crewseatstest.cpp)
target_compile_definitions(crewseatstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(crewseatstest PRIVATE OpenXR::headers)

# A vehicle driven and flown by hand (src/cockpit.h, header only, as input.cpp and views.cpp run it): the seat told from the vehicle's name (a name not
# known is no cockpit), the ride (the vehicle's camera whole with the head on it through viewturn.h's own Turn, a lean in a banked and an upturned
# cabin), the wheel (both hands, one, hand over hand, let go, a fist brought to it closed, a controller lost), the bars, the flight stick (every way it
# tips, a twist, a tremble), the lever that stays and its notch, the thumbsticks beside them, and numbers gone wrong.
add_executable(cockpittest tools/cockpittest.cpp)
target_compile_definitions(cockpittest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# Changing seats in a vehicle with one button (src/seatswitch.h, #146), no game.
add_executable(seatswitchtest tools/seatswitchtest.cpp)
target_compile_definitions(seatswitchtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The game's quick-time events on the grips (src/qte.h, header only, as input.cpp runs it) on scripted frames at 72 Hz: nothing held in ordinary play,
# a fresh squeeze of either grip in a scripted moment holding the six inputs till it's let go, a grip held as the moment began pressing nothing, everything
# let go the frame the moment ends, a flick's 120 ms, the game's turn of the look with and without a gun in hand, bf3 not in front, "qte 0", a grip not
# read, a clock going back, the time. Version 2 (qte.h's Step2 and src/qtelist.h, the reader of the game's list of live input triggers, on a memory
# image made up in the test): exactly the awaited keys, a tap's 70 ms and the mash every 130 ms, held keys, everything let go at every end, play's own
# Fire, Jump and Interact only in a scripted moment, the list not found or not read pressing nothing; the reader's entities, adds and removes not yet
# applied, wrong vtables, no manager, an entity listed again and again, bounds that make no sense; the signature's search; the train's three events. A
# climb on the stick: a trigger reading the game's Throttle found, no key of the grips', the game's Throttle and Left Ctrl's Clutch in its input state,
# Left Ctrl's read with no trigger manager yet; weapon.txt "fightguard 1", the wrong keys held back between a fight's prompts too (src/fightgap.h).
add_executable(qtetest tools/qtetest.cpp)
target_compile_definitions(qtetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The left glove on a launcher-pose gun through the game's own moves (src/gameleft.h, header only, as hands.cpp runs it): the left tracked never the game's
# (the owner's KH2002 run dry at Uprising, 2026-12-02, replayed), the left not tracked the game's as before (the SMAW's own reload, a held gun's), the hold
# at the gun's rest, the raise after a scene not followed (the owner's three replayed), weapon.txt gameleft 1 as before; hands.cpp's and skin.cpp's wiring
# read from src (run from the project folder or a lane's; SKIP elsewhere).
add_executable(gamelefttest tools/gamelefttest.cpp)
target_compile_definitions(gamelefttest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Which eye each first-person view upload is for, by the eyes' pictures gone out so far (src/eyeorder.h), with the count changing from a frame to the next as
# at a gun switch or a throw; skin.cpp's, overlay.cpp's and xr_runtime.cpp's wiring read from src.
add_executable(eyeordertest tools/eyeordertest.cpp)
target_compile_definitions(eyeordertest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The hands in both eyes' right place from the first picture after a scene, a load, a seat or a menu (src/handview.h, header only, as skin.cpp runs it
# with weapon.txt "handeyes 1", the default): the kept logs' seconds played again draw for draw (told the right eye's with the word at 0, as logged),
# every way into play at every place of the FOV fix's 2 s, the game's zoom, the hand-over's log line; skin.cpp's wiring read from src (SKIP elsewhere).
add_executable(handviewtest tools/handviewtest.cpp)
target_compile_definitions(handviewtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The hand-over after a scripted moment, frame by frame (src/aimrules.h CalmStep with weapon.txt scenesnap, src/gameleft.h's raise, src/emptyhands.h): the
# owner's play of 2026-12-03 replayed (15 scene ends, two scripted turns: the old rule gives his log's 17 "Bare hands: allowed" times), the player's own
# hands the picture after a scene's end with the snap, a fist fight's turns kept, the breach's end picture by picture (the arms, the left glove, the gun),
# empty hands after a knife-only scene; xr_runtime.cpp's, skin.cpp's and hands.cpp's wiring read from src (SKIP elsewhere).
add_executable(scenesnaptest tools/scenesnaptest.cpp)
target_compile_definitions(scenesnaptest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The arms as a scripted scene begins (src/scenestart.h, header only, as skin.cpp runs it with weapon.txt "scenestart 1"): a scene's start drawn picture by
# picture the way skin.cpp draws it (the origin's drop before the camera, the gun's last draw, Dima's draws by the Marines' rows): torn with the word at 0,
# whole with it at 1 at every place of the eye, the hand-over's picture; play, a raise after a scene, rides and deaths bit for bit as before; the scene's
# own arms' views turned with the head from the first picture they're in, all of one picture's alike (src/viewturn.h, src/camera.h); the recorded arms
# (build\survey\ASVal_partial.bin, SKIP without it); skin.cpp's, camera.cpp's and xr_runtime.cpp's wiring read from src (SKIP elsewhere).
add_executable(scenestarttest tools/scenestarttest.cpp)
target_compile_definitions(scenestarttest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Your own hands, gun and aim right in the first picture after every scripted moment (src/sceneends.h, header only, as skin.cpp, xr_runtime.cpp and hands.cpp run
# it; weapon.txt "sceneends 1", the default): pictures drawn and handed over one by one, as before and with the new rules; the owner's 38 scene ends of
# 2026-12-17; every kind of hand-over by its name; the log's line and tally; the wiring read from src (SKIP elsewhere).
add_executable(sceneendstest tools/sceneendstest.cpp)
target_compile_definitions(sceneendstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Arms that hang in a scripted moment, left out (src/hangarms.h, hangarmsrun.h, hangrests.inc, header only, as skin.cpp runs them; weapon.txt "scenearms 1", the
# default): the word, the pictures one by one, the poses, the recorded reloads and the last scene's own hands (build\survey; SKIP without), the wiring from src.
add_executable(hangarmstest tools/hangarmstest.cpp)
target_compile_definitions(hangarmstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# ... but arms at work in it never are, off the flat game's screen too (src/scenehold.h, sceneholdrun.h; weapon.txt "scenehold 1", the default): the word, the
# campaign's own hands closed or open, moving, the toy and the injector by their meshes, whole scenes as before and now.
add_executable(sceneholdtest tools/sceneholdtest.cpp)
target_compile_definitions(sceneholdtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# His own neck behind him in a scene, never before his eyes (src/sceneneck.h, sceneneckrun.h, viewturn.h MakeLevel; weapon.txt "sceneneck 1", the default): the rope down
# Night Shift's building by the game's own camera of it before and now, upright cameras bit for bit, the head's way, his arms alone, the wiring.
add_executable(scenenecktest tools/scenenecktest.cpp)
target_compile_definitions(scenenecktest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The focus on the toy in his hands (src/scenefocus.h, scenefocusrun.h; weapon.txt "scenefocus 1", the default): its shader drawn by the software renderer, the draw's scope, the wiring.
add_executable(scenefocustest tools/scenefocustest.cpp)
target_compile_definitions(scenefocustest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(scenefocustest PRIVATE d3d11 d3dcompiler)

# The adrenaline shot goes home (src/scenestab.h, scenestabrun.h; weapon.txt "scenestab 1", the default): by the game's own clip of the hand, the wiring.
add_executable(scenestabtest tools/scenestabtest.cpp)
target_compile_definitions(scenestabtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The toy dinosaur in the player's hands (src/toygrab.h; weapon.txt "loosegrab", off): the rules, its body on the ground, its rows, the wiring.
add_executable(toygrabtest tools/toygrabtest.cpp src/handpose.cpp src/loose.cpp)
target_compile_definitions(toygrabtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Her helmet in her arm on the way to her jet (src/walkhelmet.h; weapon.txt "walkhelmet 1", the default): by the game's own clips of her hand, its bones, its vertices, the wiring.
add_executable(walkhelmettest tools/walkhelmettest.cpp)
target_compile_definitions(walkhelmettest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Dark under the bag at Fear No Evil's end (src/scenebag.h, src/scenebagdraw.cpp; weapon.txt "scenebag 1", the default): the rules, the drawing on a software graphics card (WARP), the wiring.
add_executable(scenebagtest tools/scenebagtest.cpp src/scenebagdraw.cpp)
target_compile_definitions(scenebagtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(scenebagtest PRIVATE d3d11 d3dcompiler)

# The killer's knife at Fear No Evil's end, not seen till his hand moves it (src/sceneknife.h, scenekniferun.h; weapon.txt "sceneknife 1", the default).
add_executable(sceneknifetest tools/sceneknifetest.cpp)
target_compile_definitions(sceneknifetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The game's pause menu from the controllers (src/pausemenu.h, header only, as input.cpp's PauseStep runs it) at 72 Hz: B held 1.5 s taps Escape once a
# hold, never off, behind, in a quick-time event, at a prompt, in a scene, on the claymore's hold or with Ctrl, Alt or a Windows key down (the real
# crouch's Left Ctrl: Ctrl+Esc is Windows' Start menu); Escape never left down; B bound on the Steam Frame, the Quest's Touch, the Index and the Touch
# layout's others, and input.cpp's and skin.cpp's wiring, read from src (SKIP elsewhere).
add_executable(pausetest tools/pausetest.cpp)
target_compile_definitions(pausetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The game's menus from the controllers (src/menustate.h, src/menunav.h, src/pauseguard.h, header only, as menustate.cpp and input.cpp run them) at 72 Hz:
# when a menu is up and when not; the sticks, A, the click and B in it; nothing of play in a menu nor of a menu in play; the grips kept; B held refused in a
# fight; every controller and the wiring read from src (SKIP elsewhere); the time a frame.
add_executable(menunavtest tools/menunavtest.cpp)
target_compile_definitions(menunavtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The scripted scenes' words (src/maskscene.h "maskscene", src/unposed.h "unposed", src/scenemenu.h "scenemenu", header only, as skin.cpp and input.cpp run
# them by src/scenefixes.h): the gas mask in both eyes' own views through src/viewturn.h, off the face as before and in the middle with the word; going on and
# off picture by picture; the lift's attacker left out till he's posed, a parked car never for long; B held in a scene; the wiring read from src (SKIP elsewhere).
add_executable(scenefixtest tools/scenefixtest.cpp)
target_compile_definitions(scenefixtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The knife's prompts on the game's Fire (src/knifeprompt.h: Uprising's stab at the bazaar door, Night Shift's stairs guard, answered by the trigger as
# ever and by a fresh squeeze of either grip with the knife up) and B's slot keys (src/slotkeys.h: the knife and the claymore), header only, as input.cpp
# runs them, on scripted frames at 72 Hz with a made-up game whose input shows the mod's Fire a frame on: the names from the game's data, which prompts,
# one tap a squeeze and its 120 ms, a grip held from before, a gun up, quick-time keys and fights, the trigger's own press, bf3 out of front, the game's
# input not showing it, the test's grip; Uprising's door and stab and Night Shift's stairs guard replayed; B's tap and hold on Uprising's, Night
# Shift's, Rock and a Hard Place's and The Great Destroyer's kits, its refusals, its timing, the gun before; B bound on every controller (src\input.cpp).
add_executable(knifetest tools/knifetest.cpp)
target_compile_definitions(knifetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The knife let go of (src/knifefree.h, header only, over src/knifehip.h's own step, as src/knifefreerun.inl runs it; weapon.txt "knifefree"): thrown, dropped,
# lying, its point in wood or earth, back in its sheath by the clock or a hand there, caught by either hand out of the air or the other hand, the gun back
# meanwhile, everything that takes it out of the world at once; with the word off knifehip's step to the letter; the way it is wired into the sources.
# The knife held the other way round (src/knifeup.h, "knifefree"'s second hold): fitted, measured and drawn on the hands' dumps, as knifegrip does the first.
add_executable(knifeup tools/knifeup.cpp src/handpose.cpp)
target_compile_definitions(knifeup PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

add_executable(knifefreetest tools/knifefreetest.cpp src/handpose.cpp src/loose.cpp)
target_compile_definitions(knifefreetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The small gun details (src/gundetail.cpp's words and src/magrounds.h, src/chamberround.h, src/fireselect.h, header only), without the game: magazines
# keeping their own rounds on a stand-in for the game's two counts (loaded + spare never changes), the chamber's round shown by the handle eased back
# (its runs held to the game's meshes where they're dumped), B's tap for the fire mode and its refusals, the words, the wiring read from the sources.
add_executable(gundetailtest tools/gundetailtest.cpp src/gundetail.cpp)
target_compile_definitions(gundetailtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The knife in the hand (src/knifehand.h, header only, as skin.cpp and hands.cpp run it; src/kniferows.h's hold row; src/handpose.cpp's mirror): the knife's
# draws as Uprising's run measured them, the game's own right hand's numbers, the placing on the right glove and on the left (the right's mirror, a
# proper turn), the hand's table round the knife, the gate (on by default since the owner's look of 2026-12-02, "knifehand 1" waiting for the hold
# row, the test), kniferows.h's rows, the meter "knifehold" runs (a rest, a rigid slash, a slipping knife, the run's pairing by milliseconds), the grip
# made firmer on the game's meshes (F), the knife held still through the recorded slashes (N), the wiring read from src\skin.cpp and src\hands.cpp
# beside the build folder, the time.
add_executable(knifehandtest tools/knifehandtest.cpp src/handpose.cpp)
target_compile_definitions(knifehandtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The knife's real-time swings (src/knifestrike.h, header only, as hands.cpp runs it; the owner, 2026-12-02: "I want real-time swings"): the blade cast
# through the game's world each frame of a fast move, a soldier met at a swing's speed pressing the knife's own attack once a swing, the game aimed at
# the point; its own body passed by, too slow, the pace, the reach, barred, the tip's path, lost casts, the aim; the wiring read from src\.
add_executable(knifestriketest tools/knifestriketest.cpp)
target_compile_definitions(knifestriketest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# What a knife's real swing does to the soldier it reaches (src/knifehit.h, header only, as knifereact.cpp runs it): the blade swept against his body, a
# wall between, another point of him within the aim, his push over the game's steps, the read of a soldier, the game's code as read (both builds' dumps).
add_executable(knifehittest tools/knifehittest.cpp)
target_compile_definitions(knifehittest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The knife's point into an enemy kills him (src/stabkill.h, src/knifestab.h, and src/stabkillrun.cpp compiled into the test with every call out of it
# stubbed): who may be killed and the call's own blocks, in made-up memory; the point in a body, thrusts and slashes at 72, 90 and 120 Hz; the kill asked
# for and made, with test functions for the game's; the game's code as read (both builds' dumps); the wiring read from src\.
add_executable(stabkilltest tools/stabkilltest.cpp)
target_compile_definitions(stabkilltest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(stabkilltest PRIVATE OpenXR::headers)  # input.h: the headers only, no loader

# The solid world (src/solid.h and src/solidwords.h, header only, as src/solidrun.cpp runs them; the owner: "CERTIFIED YES but make sure it doesn't get
# stuck"): the gun and the hands stopping at walls, the gun on cover, a shot's start on this side of a wall, in a made-up world of boxes with late answers;
# the hard rule (drawn is real the frame it's free, and while the soldier moves) bit for bit; the words; the wiring read from src\.
add_executable(solidtest tools/solidtest.cpp)
target_compile_definitions(solidtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The gun at whatever it meets while he walks, runs, turns and crawls (src/gunslide.h, header only, as src/solid.h asks it), in solidtest's made-up world (its main left
# out): through an office's door, round a pillar, along a wall, between two cars, at 30, 72 and 144 pictures a second: never inside, never stuck, never further off.
add_executable(slideguntest tools/slideguntest.cpp)
target_compile_definitions(slideguntest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The gun on a thin top, a desk's, a shelf's, a rail's, however far the hand is pushed through it (src/gunstay.h, header only, as src/solid.h's StepGun asks it), in solidtest's
# made-up world with rays like the game's own: by the movements that failed in the game on 2026-12-23, the guns with their own hulls.
add_executable(deskguntest tools/deskguntest.cpp)
target_compile_definitions(deskguntest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The gun and the hands at other men's drawn bodies (src/solidmen.h, src/menshape.h, header only, as src/solidmenrun.cpp runs them): the game's own soldiers, posed and skinned
# (build\survey\men, tools/menshapes.py; without them only the rest runs).
add_executable(closementest tools/closementest.cpp)
target_compile_definitions(closementest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
# ... and the walls beside him (src/solidmenwalls.h; the rays by src/gunslide.h), in solidtest's made-up world, with a made-up man: a man pushes the gun or a hand at a pillar.
add_executable(closewalltest tools/closewalltest.cpp)
target_compile_definitions(closewalltest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)

# Aiming through the sights while lying down (src/proneaim.h, header only, as src/proneaimrun.cpp runs it before src/solid.h's own step), in solidtest's made-up
# world (its main left out), the guns with their own hulls: the ground turns the gun about the eye, never takes it from it.
add_executable(proneaimtest tools/proneaimtest.cpp)
target_compile_definitions(proneaimtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The judge of all that (src/solidjudge.h, header only, as src/solidjudgerun.cpp runs it), which goes by none of the rules: the gun and a glove as drawn, so many millimetres in things of known
# places, hovering, leaping, hanging back, trembling, and in none of it; then at the rules' own work in solidtest's made-up world.
add_executable(solidjudgetest tools/solidjudgetest.cpp src/solidjudgerun.cpp src/handpose.cpp src/gunshape.cpp)
target_compile_definitions(solidjudgetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX SOLIDJUDGE_TEST)
target_link_libraries(solidjudgetest PRIVATE OpenXR::headers)  # skin.h: the headers only, no loader

# What the judge wrote (build\solidjudge\<date>_<time>.bin) as a table: judgeread <file> [-top n] [-from hh:mm:ss] [-to hh:mm:ss] [-pictures] [-csv].
add_executable(judgeread tools/judgeread.cpp)
target_compile_definitions(judgeread PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The whole gun, its launcher, magazine and bipod with it, on tops of every kind (src/guntops.h, src/gunlow.h, header only): a torn crate by its own faces, a slit between two desks, books,
# folders, a pallet, a kerb, hands led anywhere; judged by the things' faces and the gun's own outline, each place with "solidtops 0" too.
add_executable(guntopstest tools/guntopstest.cpp)
target_compile_definitions(guntopstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Which of a thing's two shapes stops the gun and the hands (src/allsolid.h, header only, as src/ground.cpp's CastFan runs it), in solidtest's own made-up
# world (tools/solidtest.cpp taken in whole, its main left out): sandbags, shelves, counters, containers, boxes and the parts of a car with the sizes of the
# game's; what must never stop a hand (unseen walls, ramps over stairs, boxes round a car, lids over an open bed); a level's change, the time, the word.
add_executable(allsolidtest tools/allsolidtest.cpp src/handpose.cpp)
target_compile_definitions(allsolidtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The held gun knocks on what it hits (src/gunknock.h, and src/gunknockrun.cpp round a made-up game: its rays, its sounds, the hands' motors), in solidtest's
# own made-up world (tools/solidtest.cpp taken in whole, its main left out): swung, leaned, slid, tapped, trembling, walked into things, every ground's own
# sound, loads and scenes and shots, a magazine in a hand, what's let go of; the words; the wiring read from src\.
add_executable(gunknocktest tools/gunknocktest.cpp src/gunknockrun.cpp)
target_compile_definitions(gunknocktest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX GUNKNOCK_TEST)
target_link_libraries(gunknocktest PRIVATE OpenXR::headers)  # input.h: the headers only, no loader

# The walls the levels never draw (src/unseenwall.h, header only, as src/ground.cpp asks it): the names, a group of meshes in a made-up memory laid out as the
# running game's, its parts let through or not, everything that must keep a thing solid, a level let go of, what can't be read, a ray's way on, the word.
add_executable(unseenwalltest tools/unseenwalltest.cpp)
target_compile_definitions(unseenwalltest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# What isn't drawn doesn't stop the gun or the hands (src/seenplaces.h and seenplacesdesk.h, header only, as src/ground.cpp asks them, and src/seenplacesdraw.cpp as
# the mod looks at the eyes' depths, on Windows' software device), in a made-up world: walls drawn and not, glass, wire, rails, a barrier before a parapet.
add_executable(seenplacestest tools/seenplacestest.cpp src/seenplacesdraw.cpp)
target_compile_definitions(seenplacestest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(seenplacestest PRIVATE d3d11 d3dcompiler)

# Crates, barrels, boxes and heaps the game's physics doesn't know (src/solidprops.h, header only, as src/ground.cpp runs it): each kind of shape under rays, a hand
# and a rifle at boxes, a barrel and a pile, a magazine let fall on top, the walk through a made-up memory laid out as the running game's, the word, the time.
add_executable(solidpropstest tools/solidpropstest.cpp tools/solidpropsdrop.cpp src/loose.cpp src/handpose.cpp)
target_compile_definitions(solidpropstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# An open hand laid flat on a wall, and any touch bending the fingers that meet it (src/palmflat.h, header only, as src/palmflatrun.cpp runs it), in a made-up
# world with late answers (tools/palmworld.h): a wall, a floor, a desk's edge, a corner, a pipe, a bonnet, uneven triangles; never deeper than 1.5 mm, no step,
# back at the tracked hand to the bit; the words; the wiring read from src\. And its tools: which of the hands' own vertices their skin points are (src/palmskin.h is
# written by palmskin; the points themselves for the tests into build\survey, tools/palmskinfile.h) and the pictures.
add_executable(palmflattest tools/palmflattest.cpp src/handpose.cpp src/log.cpp)
add_executable(palmflatview tools/palmflatview.cpp src/handpose.cpp src/log.cpp)
add_executable(palmskin tools/palmskin.cpp src/handpose.cpp src/log.cpp)
# ... slid round every edge and corner, standing and moving (src/palmslide.h with it), in the same made-up world.
add_executable(handslidetest tools/handslidetest.cpp src/handpose.cpp src/log.cpp)
# ... and by the small things the game moves, a chair, a camera on its tripod (src/loosethings.h; weapon.txt "loosegrab 1"): the hand as it's held.
add_executable(loosethingstest tools/loosethingstest.cpp src/handpose.cpp src/log.cpp)
# ... pushed by the hand and carried by its grip (src/loosepush.h, src/loosefollow.h; the game's code as read in both builds' dumps).
add_executable(loosepushtest tools/loosepushtest.cpp src/handpose.cpp src/log.cpp)
# ... those points as the running mod reads them out of the game's own vertices (src/palmskinread.h, src/palmskinrun.cpp), on Windows' software device.
add_executable(palmskintest tools/palmskintest.cpp src/palmskinrun.cpp src/handpose.cpp)
target_link_libraries(palmskintest PRIVATE d3d11)
foreach(palm palmflattest palmflatview palmskin palmskintest handslidetest loosethingstest loosepushtest)
  target_compile_definitions(${palm} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
  target_include_directories(${palm} PRIVATE src tools)
  target_link_libraries(${palm} PRIVATE OpenXR::headers)
endforeach()

# ... by one rule on the things' own faces (src/nearfaces.h, filled by src/shapenearrun.cpp; src/glideride.h, src/glidewhole.h; weapon.txt "handglide").
add_executable(nearfacestest tools/nearfacestest.cpp)
target_compile_definitions(nearfacestest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_include_directories(nearfacestest PRIVATE src)
# ... a made-up world of such faces and a person's hand in it (tools/glideworld.h), by which every way of doing it is measured.
add_executable(glideworldtest tools/glideworldtest.cpp src/handpose.cpp src/log.cpp)
# ... and the judge of them (tools/glidejudge.cpp: weapon.txt "handglide" 0, 1 and 2 by the hand's whole skin; "-self" judges the judge), with one way drawn from two sides.
add_executable(glidejudge tools/glidejudge.cpp src/handpose.cpp src/log.cpp)
add_executable(glideview tools/glideview.cpp src/handpose.cpp src/log.cpp)
target_link_libraries(glideview PRIVATE gdiplus)
foreach(glide glideworldtest glidejudge glideview)
  target_compile_definitions(${glide} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
  target_include_directories(${glide} PRIVATE src tools)
  target_link_libraries(${glide} PRIVATE OpenXR::headers)
endforeach()

# ... the reading of them (src/shapenear.h) in a made-up memory, and in a piece of the game's own where one was kept (build\shapenear\*.snap, never committed).
add_executable(shapeneartest tools/shapeneartest.cpp)
target_compile_definitions(shapeneartest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_include_directories(shapeneartest PRIVATE src)

# ... src/glideride.h ("handglide 1"): boxes, boards, posts, corners, a slit, stairs, rubble, a car's own faces where those are here; how deep, how near, how smooth, how dear.
add_executable(glideridetest tools/glideridetest.cpp src/handpose.cpp src/log.cpp)
target_compile_definitions(glideridetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_include_directories(glideridetest PRIVATE src tools)
target_link_libraries(glideridetest PRIVATE OpenXR::headers)

# ... the whole hand anew by it (src/glidewhole.h, weapon.txt "handglide 2"), by all of its skin, picture by picture.
add_executable(glidewholetest tools/glidewholetest.cpp src/handpose.cpp src/log.cpp)
target_compile_definitions(glidewholetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_include_directories(glidewholetest PRIVATE src tools)
target_link_libraries(glidewholetest PRIVATE OpenXR::headers)

# ... on what is drawn where the game's own shape stands off it (src/palmgap.h, and src/palmgaprun.cpp's reading of the depth on Windows' software device).
add_executable(palmgaptest tools/palmgaptest.cpp src/palmgaprun.cpp src/log.cpp)
target_compile_definitions(palmgaptest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
target_include_directories(palmgaptest PRIVATE src)
target_link_libraries(palmgaptest PRIVATE d3d11 d3dcompiler)

# The stock to the shoulder (src/stockhold.h, header only, as src/stockrun.cpp runs it after src/steer.h): the muzzle's scatter at 50 m with and without on
# made-up hands with real controller noise, the lag on a swing, the way in and out, a lost controller, a hand let go of, the left shoulder, each gun's butt
# against its mesh's hull, the words, the wiring read from src\.
add_executable(stocktest tools/stocktest.cpp)
target_compile_definitions(stocktest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The magnified scopes made easy (src/scopeease.h, header only, weapon.txt "scopeease"): the picture and cross in the middle of the glass wherever the eye is
# behind it (the lens's shader held to it on the software card), the scope to the eye, the hands' tremble taken out, a swing not held back, the shot on the cross.
add_executable(scopeeasetest tools/scopeeasetest.cpp)
target_compile_definitions(scopeeasetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(scopeeasetest PRIVATE d3d11 d3dcompiler dxguid)

# The knife's grip made firmer (the owner, 2026-12-02: "have the fingers really grip the grip of the knife"): the game's own idle hold on the knife (the
# second session's recording) closed finger by finger, joint by joint, until each segment's skin touches the knife's own mesh, never through it; prints
# the gaps before and after and kniferows.h's kGrip row (tools/knifegripfit.h; knifehandtest's F rows measure it again). Not run by the self-test: a
# fitting tool, as rocketfit.
add_executable(knifegrip tools/knifegrip.cpp src/handpose.cpp)
target_compile_definitions(knifegrip PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Empty hands and the hand-over's jumps (src/emptyhands.h, src/aimrules.h's JudgeJump and CalmStep, header only, as hands.cpp, aim.cpp and
# xr_runtime.cpp run them; docs/research/knife.md "Hands with the knife only (2026-12-02)"): with the knife up and drawn and no gun in hand the
# player's own hands at the controllers, the knife not drawn (the owner's moment on, each refusal, a gun in hand never, the knife not drawn never, the
# knife going away while its draws go on, a read missing, a switch's first frames and its bridge, the finished missions' kits, a gun the mod doesn't
# stamp both ways, the rifle's sleeping mechanics held off); the arms' draw choice; the owner's 117.9 and 166.5 degree misreads (SteamVR's menu)
# replayed from the log and put back by the session's focus alone, the game's real scripted turns still seen, a source switch, a recenter and the
# stick turn never a hand-over; the log's "Bare hands: allowed" times reproduced and the menus never taking the hands away; the wiring read from
# src\skin.cpp, hands.cpp, aim.cpp, xr_runtime.cpp and input.cpp beside the build folder.
add_executable(emptyhandstest tools/emptyhandstest.cpp)
target_compile_definitions(emptyhandstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# A held gun's magazine's seat with bare arms (src/seatrest.h, header only, as skin.cpp runs it): with gloves and the palms known nothing changes, with
# gloves and no palms only a seat not known is taken at rest; the magazine's rest on its frame; the game's own reloads of the AKS-74u and the UMP-45
# recorded on the train replayed (build\survey, SKIP without them): no seat is ever taken from a magazine on its way; the Mk11's and the M4A1's under
# the gloves' rule: their seats taken once, the gun's, and none replaced in the reload of the gun empty.
add_executable(seatresttest tools/seatresttest.cpp)
target_compile_definitions(seatresttest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# A magazine in a hand drawn after a death, on every gun the hands reload (src/inputrules.h's stance at a new soldier and its HandsMovedByStance,
# src/heldpalms.h, src/seatrest.h's Take and Change; header only, as input.cpp and skin.cpp run them): the owner's Operation Swordbreaker of 2026-11-19
# replayed at 72 Hz from its log's lines (prone at a death, the next life's Mk11 with no magazine drawn in the hand), with the rules as they were (the log
# again, to the 10 s windows and each draw's palms) and as they are (every frame drawn); thirteen guns drawn the first time prone, sprinting, standing,
# again after another gun and after a death; what was right kept (bare arms, the game's own reload, the palms' rule, the seats kept); the game's own
# reload while the stance or a sprint moves its hands, cut by a change of gun or a death: the seat kept is the gun's own (its review's case).
add_executable(magseattest tools/magseattest.cpp)
target_compile_definitions(magseattest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# A gun's first draw in a launch: the game's hands still on it yet (src/rigsettle.h) and the right glove's ease onto its grip (hands.cpp's blend rule,
# copied): a raise, a pause in it, drift, a reload after, a paused game; the owner's Mk11 drawn from the left shoulder (2026-12-03) as it was and as it is.
add_executable(rigsettletest tools/rigsettletest.cpp)
target_compile_definitions(rigsettletest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The hands on a gun from its first picture, the first time in a start too (src/firstrest.h, firstrestrun.h, firstrestrig.inl, firstholds.inc): the file written and read back,
# every damaged form of it, other arms, another gun with as many indices, a full table, the word; two starts one after the other through the real files; the
# AS Val's and the Mk11's first draws with and without.
add_executable(firstresttest tools/firstresttest.cpp src/log.cpp)
target_compile_definitions(firstresttest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The look kept through a cutscene and taken up again at its end (src/lookresume.h, aim.cpp's ResumeFrame) against a simulated game: the slot it
# reads found within 150 ms, a copy it rebuilds or a slot it no longer reads never; firing, the gun's raise, a mouse move landing, the game's own turn.
add_executable(lookresumetest tools/lookresumetest.cpp)
target_compile_definitions(lookresumetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The look walked to from the soldier's own weapon each frame and the view held over every hand-over (src/aimback.h, weapon.txt "aimback 1"): the walk on a
# made soldier and against both builds' code, the logged scene ends, a load, a scripted turn's end, the pictures and the walk across an end.
add_executable(aimbacktest tools/aimbacktest.cpp)
target_compile_definitions(aimbacktest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The Mk11 Mod 0 and its rifle scope (Operation Swordbreaker) held to what was measured: skin.cpp's rows for it (copied) against its mesh dumps and its
# recordings (build\mesh_12456_2214_* and the rest, build\survey\MK11_*.bin; SKIP without them): its magazine, T handle, bolt catch, muzzle and port
# on the mesh; its scope's eyepiece, the zoomed eye on its line, the power, the lens big enough for the second renderer's picture; its reticle
# (scopemarks.h's kRifleScope) made again from the dumps, centred, its dots even; its depth pass's and parts' bones in every recorded frame; its own
# reload's magazine straight down the well; the hand at the bolt catch; its eleven rounds' kick as its recoil row has it.
add_executable(mk11test tools/mk11test.cpp src/handpose.cpp)
target_compile_definitions(mk11test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The AT4 (Operation Swordbreaker's M136) held to what was measured, without the game: its row in each table (recoil, body, shape, profile, skin.cpp's
# word for word); its mesh's bones and front ring; its sights (the rear aperture's ring, the front post's tip: their line 0.47 degrees under and 0.68
# right of its tube, the game's zoomed eye on it); the game's palms in its recording; the sights' turn as hands.cpp places it (bit for bit the raise for
# every other gun); a hand's use of a scripted prompt by reach and grip (src/usepoint.h); the quick-time guard with a launcher in a hand, one rule with
# the fist fights' guard (src/qtewatch.h's Bar); its holster's place beside the Mk11; the game's use's code against bf3_mem.exe; its rocket's start
# and the SMAW's each in its own firing data alone (src/at4shot.h, the roof's dump); the take's side effects on the held magazine (src/pickrules.h).
add_executable(at4test tools/at4test.cpp src/handpose.cpp)
target_compile_definitions(at4test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The handles drawn apart with the hand (src/handleruns.h, header only, as skin.cpp draws them: the Mk11's T handle, with no bone of its own) against the
# mesh dump they were read from (build\mesh_12456_2214_*, whose buffers hold its depth pass too; SKIP without it): its runs the T and its latch whole, on
# the frame alone, sharing no corner with the rest; the depth pass's runs the same triangles; the body less its runs and its runs every index once; the
# shaft's four faces made from the stem's own top, a closed box from the pulled stem home, lit as the top is.
add_executable(handleruntest tools/handleruntest.cpp)
target_compile_definitions(handleruntest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The first-person batches probe (weapon.txt "fpbatchlog 1"; src/fpbatchrules.h and the hook's stub src/fpbatchstub.h, header only, as
# fpbatch.cpp runs them), without the game: every place of the game's code it goes by against build\bf3_mem.exe (SKIP without it) and the
# calls' targets and returns made from them; a call read from a made-up frame, view and batch, and each way of it not being the batch
# camera's frame refused alone; the origin's pair check; views by name and kind; per-view uploads matched to a batch's camera (near,
# far, rows off, a camera of frames before; two kinds of batch with one camera shared, never the first's; only the cameras a batch's
# per-view block is made from, as the game tests flag 4 and the origin); the draws kept, shared ones apart; the books full; the log's
# lines; the names; the pages never read; the stub on a stand-in setter (the two calls noted with EBX, EBP and the stack, every other
# passed straight on, the registers and the stack kept); the time.
add_executable(fpbatchtest tools/fpbatchtest.cpp)
target_compile_definitions(fpbatchtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The mod's table of bf3.exe's builds (src/gamebuild.h and src/gamebuild1210.h, header only) against the two images it was made from (build\bf3_mem.exe,
# the original build, and build\bf3_mem_20261210_update.exe, the 2026-12-10 update: beside the test, SKIP without them): Judge telling each apart
# and refusing doctored ones; every address of the update's table on the same kind of thing as the original's (its code decoded side by side by
# MinHook's hde32, the addresses in it aside; a vtable's type, a field record, a type's name, a string, an import, a constant, a global's alignment)
# and as often referred to by the code; every byte check, hash and word as each image has it; the ini's bases; the lookups for each build and for
# one not known; the time.
add_executable(gamebuildtest tools/gamebuildtest.cpp ${minhook_SOURCE_DIR}/src/hde/hde32.c)
target_compile_definitions(gamebuildtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(gamebuildtest PRIVATE ${minhook_SOURCE_DIR}/src)

# The M249 (Operation Swordbreaker), offline: skin.cpp's own rows for it (src/m249rows.h) against its mesh dumps (build\mesh_24291_2808_*, 2808_0,
# 987_27099, the gloves' 13755_15051), its shape (build\guns\m249.bin) and its recordings (build\survey\M249_*.bin, M240_*.bin), skipped without them;
# its fitted hands against its meshes; its belt reload by hand through handmag on its own table, its box along its own reload's way; what rides its cover.
add_executable(m249test tools/m249test.cpp src/handmag.cpp src/pouch.cpp src/handpose.cpp src/gunshape.cpp src/log.cpp)
target_compile_definitions(m249test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(m249test PRIVATE OpenXR::headers)

# The bridge M249's ACOG (the M416's own, on Operation Swordbreaker's overpass), offline: its row's numbers (src/acog.h), the feed cover's mount it rides
# (m249rows::kSightMount, lidride::OnMount), its marks (scopemarks::kAcog), its corners (gunbodies' kAttach) against today's dumps of its draws and its
# zoomed model, the 11-05 dumps kAcog was made from, the game's own reload with it on and the bare M249's recordings (build, build\survey; SKIP without
# them); its line: the lens along the gun's sights' line, its bullets' start on it, its chevron over it; whose its six draws are, frame by frame (the
# held gun's sight on whichever held gun carries it, the M249's or the M4A1's after Guillotine's bridge; the M416's own from its first frame back).
add_executable(m249acogtest tools/m249acogtest.cpp src/handpose.cpp)
target_compile_definitions(m249acogtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# What hangs on a belt fed gun's feed cover, offline (src/lidmounts.h, weapon.txt "lidrides": the PKP's rear sight's leaf, a sight or the M240's side rail): the
# places the game's files say against its recordings of the three guns' reloads (build\survey; SKIP without them), the leaf's lift, skin.cpp's lines;
# "--pictures DIR MESHES" draws the guns with the cover at 0, 45 and 90 degrees from three sides.
add_executable(lidmountstest tools/lidmountstest.cpp)
target_compile_definitions(lidmountstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# An empty magazine or belt box pulled off by hand stays off till it has been 25 cm away (src/emptymag.h, weapon.txt "emptystays"), through handmag.cpp and
# pouch.cpp themselves: the PKP's, the M249's, the AS Val's and the M416's; one with rounds in it and a fresh one as before.
add_executable(emptymagtest tools/emptymagtest.cpp src/handmag.cpp src/pouch.cpp src/handpose.cpp src/log.cpp)
target_compile_definitions(emptymagtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(emptymagtest PRIVATE OpenXR::headers)

# "[GRIP] LIFT THE LID" (src/lidsign.h, weapon.txt "lidsign"): when a player with a box in the hand is told that the feed cover comes first, through handmag.cpp's own
# PKP, beltguns.cpp and the tips' own rules (src/tutorial.h).
add_executable(lidsigntest tools/lidsigntest.cpp src/beltguns.cpp src/handmag.cpp src/pouch.cpp src/handpose.cpp src/log.cpp)
target_compile_definitions(lidsigntest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(lidsigntest PRIVATE OpenXR::headers)

# The Saiga 12K (Operation Swordbreaker), offline: skin.cpp's own rows for it (src/saiga12krows.h) against its body's mesh dump (build\mesh_14970_0_*),
# its magazine's own three draws (a mesh of its own: build\mesh_1176_0_*, 450_1176_*, 1626_1626_*, made by gamesounds --mesh) at its seat in the
# receiver's opening, its recordings (build\survey\SAIGA12K_*), its tables (its recoil row and kick.tsv's, its body, its shape's recipe, its sound cuts),
# its fitted hands against its meshes; skipped without them. Its reload by hand through handmag is heldmagtest's.
add_executable(saiga12ktest tools/saiga12ktest.cpp src/handpose.cpp src/loose.cpp)
target_compile_definitions(saiga12ktest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(saiga12ktest PRIVATE OpenXR::headers)

# The M1911 (multiplayer, every US kit's sidearm), offline: skin.cpp's own rows for it (src/m1911rows.h) against its live dumps (build\m1911live:
# mesh_9828_0_*, mesh_10380_10380_*, reloadrec.bin; the bench of 2026-12-06): its bones at rest, its sights' line from the rear notch and the front post,
# the bore round its muzzle, its port on the slide, the depth pass's bones, the game's palms through its recording; and its rows in the shared tables
# (its held-gun row, its spread row, its shape's recipe, its body), which run everywhere. The dumps' checks skip without them. Also its magazine and
# slide by hand (the raked well), the pistols' own sounds, the hand fitted round its magazine on the well and its slide's travel from a recording of it fired.
add_executable(m1911test tools/m1911test.cpp src/loose.cpp src/handmag.cpp src/pouch.cpp)
target_compile_definitions(m1911test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(m1911test PRIVATE OpenXR::headers)

# The M9 (multiplayer; src/m9rows.h, 2026-12-18): its rows on the M1911's rig (the well's turn, the slide's travel), its magazine's top, base and middle
# from its box through the seat, its by-hand row on the M1911's hands, its kHeldKinds row together mode only (kOptInM9); and against its dump
# (build\m9live, skipped without it) the magazine inside the box and the slide's front behind the muzzle.
add_executable(m9test tools/m9test.cpp src/handmag.cpp src/pouch.cpp)
target_compile_definitions(m9test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(m9test PRIVATE OpenXR::headers)

# The ACR (multiplayer's ACW-R; src/acrrows.h, 2026-12-20): its rows (the box, top, hook, grab and mouth from its seat and the well's lip; its fitted
# hold, a button, the catch, a fist on the knob), its kHeldKinds row together mode only (kOptInAcr) and its spread row; against its dump and the
# game's own reloads (build\acrlive, skipped without them) the magazine inside the box, the knob, the muzzle, the lip, the seat, the straight pull, the
# handle never moved.
add_executable(acrtest tools/acrtest.cpp)
target_compile_definitions(acrtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(acrtest PRIVATE OpenXR::headers)
# The M27 IAR (src/m27rows.h, 2026-12-20), as acrtest the ACR: its rows, its kHeldKinds row together mode only (kOptInM27) and its spread row the
# table's last; against its dump and the game's own reloads (build\m27live, skipped without them) the magazine inside the box, its top's front, the T,
# the muzzle, the lip, the seat, the straight pull, the handle never moved.
add_executable(m27test tools/m27test.cpp)
target_compile_definitions(m27test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(m27test PRIVATE OpenXR::headers)
# The L85A2 (src/l85a2rows.h, 2026-12-20), as acrtest the ACR: its rows, its kHeldKinds row together mode only (kOptInL85a2) and its spread row the
# table's last; against its dump and the game's own reloads (build\l85live, skipped without them) the magazine inside the box, its top's front, the
# handle's knob, the muzzle, the lip, the seat, the straight pull, the handle's stroke on the last shot.
add_executable(l85a2test tools/l85a2test.cpp)
target_compile_definitions(l85a2test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(l85a2test PRIVATE OpenXR::headers)
# The A-91 (src/a91rows.h, 2026-12-20), as acrtest the ACR: its rows (a paddle, rocked in, its back edge, a bullpup's reach), its kHeldKinds row together
# mode only (kOptInA91) and its spread row the table's last at 420; against its dump and the game's own reloads (build\a91live, skipped without them)
# the magazine inside the box, its top's front, its back edge, the knob, the muzzle, the lip, the seat, the pull along its curve, the handle never moved.
add_executable(a91test tools/a91test.cpp)
target_compile_definitions(a91test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(a91test PRIVATE OpenXR::headers)
# The SVD (src/svdrows.h, 2026-12-20), as a91test the A-91: its rows (a paddle, rocked in 28 degrees, its back edge, held open dry and home only by
# its handle), its kHeldKinds row together mode only (kOptInSvd) and its spread row the table's last at 530; against its dump and the game's own
# reloads (build\svdlive, skipped without them) the magazine inside the box, its top's front, its back edge, the knob, the muzzle, the lip, the seat,
# the rock out, the handle held open and drawn.
add_executable(svdtest tools/svdtest.cpp)
target_compile_definitions(svdtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(svdtest PRIVATE OpenXR::headers)
# The M39 EMR (src/m39rows.h, 2026-12-20), as svdtest the SVD but on a raked well (the magazine's places on the well's frame): its rows (a paddle,
# rocked in 29 degrees, its well raked 5, no hold-open: the drawn gun's), its kHeldKinds row together mode only (kOptInM39) with its depth pass's own
# frame and its spread row the table's last at 570; against its dump and the game's own reloads (build\m39live, skipped without them) the seat's turn,
# the magazine inside the box, its top's front, its back edge, the knob, the muzzle, the lip, the seat, the rock out, the handle's lock and charge.
add_executable(m39test tools/m39test.cpp)
target_compile_definitions(m39test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(m39test PRIVATE OpenXR::headers)
# The M60E4 (src/m60rows.h, 2026-12-22), as pkptest the PKP but with a four-piece belt (handmag::BeltGun::pieceCount): its rows (the belt's pieces
# joined, the box's grab, top, hook and paddle, the handle's knob, the cover's hinge and angle, its fitted holds), its kHeldKinds row together mode only
# (kOptInM60) and its spread row the table's last at 560; against its dump and the game's own empty reload (build\m60live, skipped without them) the box,
# the muzzle, the knob, the cover turning about the hinge, the box's seat, the belt laid and hanging.
add_executable(m60test tools/m60test.cpp)
target_compile_definitions(m60test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(m60test PRIVATE OpenXR::headers)
# The MK3A1 (src/mk3a1rows.h, 2026-12-23): its rows, its reload by hand through handmag (its front grip slid forward: handmag::Gun::foreslide); against its
# dump and the game's own two reloads (build\mk3a1live, skipped without them).
add_executable(mk3a1test tools/mk3a1test.cpp src/handmag.cpp src/pouch.cpp)
target_compile_definitions(mk3a1test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(mk3a1test PRIVATE OpenXR::headers)
# The LSAT (src/lsatrows.h, 2026-12-23), as m60test the M60E4, its belt five bones of its body (HeldMagBones::beltBody): its rows, its aim along its own two
# sights; against its dump and the game's own empty reload (build\lsatlive, skipped without them).
add_executable(lsattest tools/lsattest.cpp)
target_compile_definitions(lsattest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(lsattest PRIVATE OpenXR::headers)
# The Type 88 (src/type88rows.h, 2026-12-23), as m60test the M60E4: its rows, its belt drawn twice (HeldMagBones::beltAlsoCount) and after its body in the
# depth pass (beltDepthFirst), its box's way along its rail; against its dump and the game's own empty reload (build\type88live, skipped without them).
add_executable(type88test tools/type88test.cpp)
target_compile_definitions(type88test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(type88test PRIVATE OpenXR::headers)
# The USAS-12, the PDW-R and the PP-2000 (src/usas12rows.h, pdwrrows.h, pp2000rows.h, 2026-12-23): the guns whose magazine is a mesh of its own, there only
# with its plain accessory (HeldMagBones::partRequired); their rows, skin.cpp's, and against their dumps and the game's own reloads (build\usas12live,
# pdwrlive, pp2000live, skipped without them) the seats, the wells, the handles' travels.
add_executable(accmagtest tools/accmagtest.cpp src/handmag.cpp src/pouch.cpp)
target_compile_definitions(accmagtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(accmagtest PRIVATE OpenXR::headers)
# The FAMAS, the SCAR-L, the MTAR-21 and the M417 (src/famasrows.h, scarlrows.h, mtar21rows.h, m417rows.h, 2026-12-23): their magazine a bone of their body;
# their rows and skin.cpp's against their dumps and the game's own reloads (build\famaslive, scarllive, mtar21live, m417live, skipped without them).
add_executable(boxmagtest tools/boxmagtest.cpp src/handmag.cpp src/pouch.cpp)
target_compile_definitions(boxmagtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(boxmagtest PRIVATE OpenXR::headers)

# The DAO-12 (src/dao12rows.h, 2026-12-23): its shells one by one through its drum's gate (shellload.cpp, the way turned to the side), either hand; against
# its dump and the game's own reload (build\dao12live, skipped without them).
add_executable(dao12test tools/dao12test.cpp src/shellload.cpp src/handpose.cpp)
target_compile_definitions(dao12test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(dao12test PRIVATE OpenXR::headers)

# The M40A5's and the SV-98's magazines by hand (src/m40a5rows.h, src/sv98rows.h, 2026-12-22): their rows (no handle, their bolts turnbolt's, held by the
# floor plate, top, hook, grab, back edges and the well's lip on the box, the M40A5's rocked in and the SV-98's straight), their kHeldKinds rows together
# mode only (opt-ins 23 and 24), their spread rows the table's last, the chamber kept after a magazine seated by hand (hands_turnbolt.inl); against their
# dumps and the game's own empty reloads (build\m40a5live, build\sv98live, skipped without them) the box and seat, home at the end, the rock going in.
add_executable(boltmagtest tools/boltmagtest.cpp)
target_compile_definitions(boltmagtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(boltmagtest PRIVATE OpenXR::headers)

# The learned guns' own weights (src/gunweights.h, 2026-12-18): a line for each gun of recoilguns.h with no hand-made row and none for one with,
# each naming a row once, the figures within a gun's; gunlearn.cpp's Weigh writes them to the learned body and gunmechrun.cpp calls it with the held
# body and its slot's row.
add_executable(gunweightstest tools/gunweightstest.cpp)

# The .44 Magnum's cylinder by hand (src/cylinder.h, 2026-12-20) on scripted frames: its rig against the game's own reload as recorded (the crane's stop, the
# speedloader's seat), the latch, the crane as a hinge (gravity, a flick, the other hand's squeeze and push), the ejector, the speedloader from the belly onto
# the axis, shots turning it, the game's own reload; against its dump (build\taurus44live, skipped without it) the cylinder, bore and rod.
add_executable(cylindertest tools/cylindertest.cpp src/cylinder.cpp)
target_compile_definitions(cylindertest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The PKP Pecheneg (Operation Swordbreaker), offline: skin.cpp's own rows for it (src/pkprows.h) against its mesh dumps (build\mesh_23298_2310_*, 2310_0, the
# gloves' 13755_15051), its shape (build\guns\pkp.bin) and its recordings (build\survey\PKP_*.bin), skipped without them; its fitted hands (each its own
# reload's right hand mirrored onto the left) against its meshes and its shape; its belt reload by hand through handmag on its own table, its box along its
# own reload's way to the gun's right, its belt numbered from the box; its cover's four bones; its clips in the game's own sounds' table.
add_executable(pkptest tools/pkptest.cpp src/handmag.cpp src/pouch.cpp src/handpose.cpp src/gunshape.cpp src/log.cpp src/loose.cpp)
target_compile_definitions(pkptest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(pkptest PRIVATE OpenXR::headers)

# The G3A3's sights (Uprising's drops: the ACOG, the RX01), offline: src/g3a3sights.h, src/rx01.h and src/sightmodels.h against the game's own files (its
# meshes as gamesounds --mesh writes them into build\gamemesh, the public dump's data in build\gamedata), the game's own dumps of the M416's ACOG and of the
# G3A3 (build), skin.cpp's own lines (SKIP without them); the G3A3's sights along its gun's line (every sight's on the SG 553 too), every other row along
# the gun's z unless weapon.txt "sightsline 1", the RX01's lens refused on each gun till that gun's numbers are in, the Kobra's and the RX01's one glass by
# the latest body (sightpick.h).
add_executable(g3a3sighttest tools/g3a3sighttest.cpp)
target_compile_definitions(g3a3sighttest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The sights' own rows on Comrades' guns, offline: the sum that gives a sight's zoomed eye from its gun's blueprint (tools/zoomeye.h), shown on the ten
# sights it was found on with each one's error, then src/rx01.h's rows on the UMP-45, the G36C, the SG 553 and the P90, src/sightlines.h's Kobra on the
# AS Val and the AK-74M, src/eotechrows.h's EoTech on those four and the F2000, each against what the game had on its zoom and against the sum it was made
# with first, and its MP7's against the sum alone (not read in the game yet); the numbers against the blueprints (build\gamesounds\ebx, as gamesounds
# --dump writes them), the small reticle against its mesh (build\gamemesh), the readings against their recordings (build\survey): SKIP without them;
# skin.cpp's own lines (weapon.txt "eotechline"), and where an EoTech's dot and the rounds stand at 50 m on each gun by them.
add_executable(sightrowstest tools/sightrowstest.cpp)
target_compile_definitions(sightrowstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The AKS-74u's attachments on Uprising, offline: the Kobra's own measured line (src/sightlines.h: its aim, its lens, its marks baked from the game's
# zoomed view, weapon.txt "kobraline"), its suppressor (src/suppressors.h: the muzzle at its front for the flash and smoke, the bullets, and the hull
# with its Kobra within loose's 22 points, "suppressor"), the Kobra's old marks (src/kobrafov.h, "kobrafov 15"), against the run of 2026-12-02, the
# game's meshes and blueprint (build\gamemesh, build\gamedata, build\survey\up1202: SKIP without them) and skin.cpp's and hands.cpp's own lines; the
# light's entity where the research says (docs/research/aks74u-attachments.md).
add_executable(aks74uattachtest tools/aks74uattachtest.cpp)
target_compile_definitions(aks74uattachtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Blackburn's bare arms by their draws (src/barestate.h, header only, as skin.cpp's draw hook asks it): handcuffed and with the cuffs off (the same arm
# mesh from another start, the body's draws moved) both taken; everywhere else the answer is the old table's; no draw recorded on a level with gloves
# (tools/barestatetest_draws.inc) is taken; the recordings themselves read (build\survey, SKIP without them).
add_executable(barestatetest tools/barestatetest.cpp)
target_compile_definitions(barestatetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Blackburn's bare arms with a gun in hand as the gloves under another numbering (src/barehold.h, header only, as skin.cpp's DrawBareArms runs it): the
# table there and back, the forearms from the arm solved from the hand as drawn (or whole with it), a hand folded away, the fitted hands (src/magposes) on
# the bare left hand; the train's recordings (build\survey, SKIP without them): the rig can learn the game's hold from the bare draw, and placed as the
# rig places the gloves the bare hands are on the held gun as the game has them on its own.
add_executable(bareholdtest tools/bareholdtest.cpp src/handpose.cpp)
target_compile_definitions(bareholdtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The hands' stretch check (src/stretch.h, header only but for handpose.cpp, as hands.cpp runs it at every stage that makes a hand's bones: fit, blend,
# mirror, solver, palette): the spread of known matrices and the quick bounds against it; every hand the mod has clean (handpose's poses, every fitted
# table shipped, on skin, flipped, blended at every share); a blend of two hands a half turn apart found; heldtest 4's scripted glove as it was found, as
# it is now (src/heldtest.h's LeverWrist) clean; the right
# glove's bones by their own numbers; the arm's solve; a frame's findings and the line once a second; the time.
add_executable(stretchtest tools/stretchtest.cpp src/handpose.cpp)
target_compile_definitions(stretchtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# weapon.txt's words (src/weaponwords.h, header only, as skin.cpp's reader runs it) and the reader's chain read from src\skin.cpp (run from the project
# folder): a word found only where it stands alone ("fxhold 1" has no "xhold": the review of 2026-11-25), every word's own line taken by its own handler
# and none with two, the chain as it was shown taking "fxhold 1" for the test's X held; tools\weaponkeep.ps1 never carrying filmtrigger or xhold over.
add_executable(weaponwordstest tools/weaponwordstest.cpp)
target_compile_definitions(weaponwordstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Blackburn's arms whole up to the shoulders on the bare arms' levels (src/barestate.h's parts, src/barehold.h's sleeve tables, src/armik.h's solver and
# collar, header only, as skin.cpp's DrawBareSleeves and hands.cpp's PlaceBareForearms run them): the torso's and the strip's draws in both cuff states,
# none on a level with gloves, a sleeve only on an arm solved whole; with the mesh dump and the train's recordings (build, build\survey: SKIP without
# them) the torso, sleeves and strip posed from the game's own frames join the forearm at the elbow, no bone stretched, the arms' open end inside the sleeve.
add_executable(baresleevetest tools/baresleevetest.cpp)
target_compile_definitions(baresleevetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The player's own key bindings (src/keybind.h, header only, as keybind.cpp and input.cpp's SendKey use it) without the game: the game's default
# bindings as its settings file has them giving every one of today's keys, no file or no key bindings giving them too, a player's keys followed (the
# walking keys by their axes' direction, the arrows and the right Ctrl with their extended flag), the keys the mod never sends (its own, Escape,
# the F keys, Windows', media and power keys), an action on the mouse or the pad alone or unbound pressing nothing, the quick-time actions' own,
# broken lines, the log's words; this PC's own settings file read when it's there (SKIP without it, or with no infantry binding lines in it,
# the file named: issue #27; shared with the game's saves); the fights' guard
# by the key that goes (use moved onto F held up at an E prompt: src/qtefight.h's KeysOfQuickTime); the watch's looks (a read that fails or finds
# the file empty keeps the player's keys and reads again); the reload key's Windows key code by its scan code (ammo.cpp); the grenade (together
# mode's B tap, #40) on the mouse or the pad alone pressing nothing, on T sent as T.
add_executable(keybindtest tools/keybindtest.cpp)
target_compile_definitions(keybindtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The game's pad read with its window in the background (src/globalpad.h, header only, as pad.cpp runs it) on a memory image made up in the test:
# its proofs (the field record, ClientSettings' type and vtable, the four places that read it), each broken alone, at another base too; a look at the
# setting (not kept yet, not a ClientSettings, not a bool, off, on); against build\bf3_mem.exe (SKIP without it): every proof borne out, the field
# among ClientSettings' own, the import the first three places call USER32's GetFocus.
add_executable(globalpadtest tools/globalpadtest.cpp)
target_compile_definitions(globalpadtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The other controllers' OpenXR profiles (src/xrprofiles.h, header only, as input.cpp suggests them): every path against the OpenXR specification's
# list for its profile and hand, each action's input of its type, the Touch's layout as input.cpp's own, every control there on each (no D-pad or
# View alone), the grips' buttons, the extensions; the Vive wands' right trackpad counted only clicked away from its middle, a turn held at its
# edge never a recenter.
add_executable(xrprofilestest tools/xrprofilestest.cpp)
target_compile_definitions(xrprofilestest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The VR runtime's own recenter followed (src/spacechange.h, header only, as xr_runtime.cpp runs it) on scripted frames at 72 Hz: LOCAL's change
# recentered once its time has come, other spaces' left alone, a time never reached, a clock gone back, two changes, a runtime that keeps sending them,
# bf3vr.ini's follow_recenter=0 following none.
add_executable(spacechangetest tools/spacechangetest.cpp)
target_compile_definitions(spacechangetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Other programs in the game's folder (src/conflicts.h, header only, as launchreport.cpp runs it): the game's own folder giving nothing, ReShade,
# 3DMigoto, DXVK, ENB, Special K, SweetFX, an ASI loader, x360ce and any other proxy DLL each named with its DLLs, a program's files without a DLL
# giving nothing, each DLL named once, names in any case.
add_executable(conflictstest tools/conflictstest.cpp)
target_compile_definitions(conflictstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Read only: the running game's list of live input triggers through that same reader, from outside (ReadProcessMemory): the signature's finds, the
# place the manager's vtable picks, the list and the awaited keys, the game's input; "qtepeek 120" writes every change for two minutes.
add_executable(qtepeek tools/qtepeek.cpp)
target_compile_definitions(qtepeek PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The head's place moving the game's cameras (src/headmove.h, header only, as views.cpp runs it) on scripted heads and
# a simulated soldier: leaning, the limit, the neck deciding, walking under the head, walls, crouching without dropping
# twice, the turn about the head, cutscenes, tracking lost and found, the time.
add_executable(headmovetest tools/headmovetest.cpp)
target_compile_definitions(headmovetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The head replay and its meters (src/headtest.cpp, as xr_runtime.cpp runs it) with no game: the angles there and back and against the view turn
# (src/viewturn.h), the slide split into yaw and pitch, a sine, a burst, a track and its loop, the eyes on their pivot, the predictor, the ease in and
# out, headtest.txt, a frame line read back, the noise, the time. With "--synth <file>" it writes a made-up run for tools\headfit.ps1 -SelfTest;
# with "--track <file>" it says how the replay reads and plays a track file.
add_executable(headtesttest tools/headtesttest.cpp src/headtest.cpp)
target_compile_definitions(headtesttest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The frame's memory (src/framemem.h's logic and src/framemem.cpp, compiled into the test with every call out of it stubbed: MinHook, the game's
# allocator, the system's memory) against a made-up shader system, settings and block laid out as the game's: the sizes to try, the meter and the
# net, the game's code not as read, the hooks, the block made bigger at the first frame's end, the lines, no piece to be had, settings waiting to be
# taken, the block made anew, odd blocks, the crash record's line, the time; together mode (#31): nothing hooked, the block's use read by the sampler,
# its frames and the net from them, which pieces of the game's code the reading rests on, the 5-second line.
add_executable(framememtest tools/framememtest.cpp)
target_compile_definitions(framememtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(framememtest PRIVATE ${minhook_SOURCE_DIR}/include)  # MinHook's header only: the test has a MinHook of its own

# Each eye's own passes without the game (src/eyefx.h and src/markermath.h, header only, as overlay.cpp, shaders.cpp, skyrays.cpp and markers.cpp run
# them): the HUD's depth in pixels and its place, the world markers' matrix taken apart and rebuilt for the head in both layouts, the sky's shaders known by
# their bytecode (with build\ps: all of the sky's and none else), the mod's sky vertex shader run on a software graphics card (WARP) against the rays
# worked out on the CPU, centred and off-centre, and the hooked code's first bytes against build\bf3_mem.exe (SKIP without them). And src/skyrays.cpp
# itself (the game's side stubbed) on WARP: which sky draws it takes (an eye's own picture only, the depth off) and the game's state put back after.
add_executable(eyefxtest tools/eyefxtest.cpp src/skyrays.cpp)
target_compile_definitions(eyefxtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(eyefxtest PRIVATE d3d11 d3dcompiler)

# Both eyes' exposure and film grain made alike (src/eyetone.h, and src/eyetonerun.cpp itself with the log and the checksums stubbed): the words, the pairs of
# frames (equal eyes to the bit, eyes apart, cuts, a frame of one eye alone, numbers that aren't good ones), the bytes touched and none else, the wiring read
# from src\, and with a folder of the game's shaders their constants' places and which of them read the grain (SKIP without it).
add_executable(eyetonetest tools/eyetonetest.cpp src/eyetonerun.cpp)
target_compile_definitions(eyetonetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(eyetonetest PRIVATE d3dcompiler dxguid)

# The overlay's routing (src/overlay.cpp, compiled into the test with the game's side stubbed) on a software graphics card (WARP), a made-up frame drawn
# through it: the eyes' pictures, the depth of field's composites with the window's and an eye's viewport, the first view's effects matched and alone,
# the HUD at infinity and at a depth, scaled, clipped to its eye, the pieces reading an eye's picture, the held effects; the HUD laid into each eye's
# own square (weapon.txt "hudeye 1") and the window's one picture of that (src/streamview.cpp); each picture read back.
add_executable(overlaytest tools/overlaytest.cpp src/overlay.cpp src/streamview.cpp src/flasheyes.cpp src/hudplacerun.cpp)
target_compile_definitions(overlaytest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(overlaytest PRIVATE d3d11 d3dcompiler dxgi OpenXR::headers)

# The grip icon in whole frames (src/gripicon_run.cpp, src/gripicondraw.cpp and src/overlay.cpp behind a hooked Draw, the game's side made up): one icon in
# each eye, the game's own prompt not beside it, every frame. It takes in tools/overlaytest.cpp and so needs whatever sources that one has.
get_target_property(overlaytest_sources overlaytest SOURCES)
list(REMOVE_ITEM overlaytest_sources tools/overlaytest.cpp)
add_executable(gripiconframetest tools/gripiconframetest.cpp src/gripicon_run.cpp src/gripicondraw.cpp ${overlaytest_sources})
target_compile_definitions(gripiconframetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(gripiconframetest PRIVATE minhook d3d11 d3dcompiler dxgi OpenXR::headers)

# Where the game's threads spend their time, sampled from outside the game.
add_executable(sampler tools/sampler.cpp)
target_compile_definitions(sampler PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The player's look angles found from outside the game (pairs matching the game camera).
add_executable(anglescan tools/anglescan.cpp)
target_compile_definitions(anglescan PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Records what the PC plays and cuts clips from it: the game's own reload sounds for the mod.
add_executable(capture tools/capture.cpp)
target_compile_definitions(capture PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
target_link_libraries(capture PRIVATE ole32)

# The mod's reload sounds played outside the game.
add_executable(playtest tools/playtest.cpp src/sounds.cpp src/soundmake.cpp src/soundtable.cpp)
target_compile_definitions(playtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(playtest PRIVATE xaudio2 ole32)

# Where the mod's own sounds and the pieces of the game's meshes it draws are kept (src/soundsdir.h, src/partsdir.h), without the game: which folder, a clip
# whole or not, either folder's. Nothing copied or started (its throwaway copies of gamesounds.exe set Windows Security off until 2026-12-22).
add_executable(soundsmaketest tools/soundsmaketest.cpp)
target_compile_definitions(soundsmaketest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)

# The mod's sounds made inside the mod (src/soundmake.cpp, src/gamefiles.h, src/xasclip.h, src/soundtable.cpp), without the game: every clip against the
# tool's own arithmetic and against a folder of its clips ("--sounds <folder>", read only), made-up and damaged game folders, a reading that faults, which
# clip first, the wait for one that isn't made yet, the words. The game's files, where they are, read only; it writes beside itself alone.
add_executable(soundsinsidetest tools/soundsinsidetest.cpp tools/antclip.cpp src/soundmake.cpp src/soundtable.cpp src/log.cpp)
target_compile_definitions(soundsinsidetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# How loud the hands' sounds play (src/handlevels.h, header only), on tones, on a folder of the clips and on the game's own waves (read only).
add_executable(handlevelstest tools/handlevelstest.cpp src/soundmake.cpp src/soundtable.cpp src/log.cpp)
target_compile_definitions(handlevelstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# On which of Windows' outputs the mod's sounds play, and after the game's when they move (src/soundroute.h, header only), with made-up outputs.
add_executable(soundroutetest tools/soundroutetest.cpp)

# What the mod's code asks for, gun by gun (tools/soundneeds.h), against the table of clips and the sources; and the owner's sheet of it (a picture, by
# Windows' own drawing), each clip's loudness measured from the game's own files, read only: soundsheet.exe [--game <folder>] <picture.png>.
add_executable(soundneedstest tools/soundneedstest.cpp src/soundtable.cpp)
target_compile_definitions(soundneedstest PRIVATE NOMINMAX)
add_executable(soundsheet tools/soundsheet.cpp src/soundmake.cpp src/soundtable.cpp src/log.cpp)
target_compile_definitions(soundsheet PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(soundsheet PRIVATE gdiplus)

# A gun's handle felt in the hands at its end, let go of and home, its chambered round thrown out and kept, the empty trigger's tap (src/leverfeel.h,
# header only, and src/leverfeelrun.cpp), without the game: every handle's travel at three frame rates, the pulses, whose hand and when, the words; every
# hand-reloaded gun's chamber and counts, checkpoints, the old way with "racklive 0"; the thrown round's fall (src/loose.cpp); the wiring from the sources.
add_executable(leverfeeltest tools/leverfeeltest.cpp src/leverfeelrun.cpp src/loose.cpp src/handpose.cpp)
target_compile_definitions(leverfeeltest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(leverfeeltest PRIVATE OpenXR::headers)

# The empty gun's dry click, the gear's rustle and the charging handle's clacks (src/gearrules.h, header only, as src/gearsounds.cpp runs it) on scripted
# hands, heads and pulls at 72 Hz, and its words' and clips' places in the sources (from the project's folder).
add_executable(gearsoundstest tools/gearsoundstest.cpp)
target_compile_definitions(gearsoundstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

add_executable(injector injector/main.cpp)
target_compile_definitions(injector PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)

# The BF3 VR launcher (docs/LAUNCHER.md, #69): one window for playing together, BF4-VR's launcher's look (src/launcher/theme.cpp, ported
# as is); the scripts beside it stay the engine behind its buttons. "bf3vr_launcher.exe --page together --shot x.bmp" draws it off-screen.
# BF3VR_VERSION: the multiplayer package's version, in the launcher (its updates compare it with the releases' tags, v<version>-multiplayer) and the
# installer (tools/package-together.ps1 reads it from here). Raised with each release.
set(BF3VR_VERSION "0.2.0")
string(REPLACE "." "," BF3VR_VERSION_NUMBERS "${BF3VR_VERSION}.0")
file(CONFIGURE OUTPUT ${CMAKE_BINARY_DIR}/generated/launcherversion.h CONTENT "#define BF3VR_VERSION_TEXT \"@BF3VR_VERSION@\"\n#define BF3VR_VERSION_NUMBERS @BF3VR_VERSION_NUMBERS@\n" @ONLY)
add_executable(bf3vr_launcher WIN32 src/launcher/main.cpp src/launcher/theme.cpp src/launcher/invites.cpp src/launcher/hosting.cpp src/launcher/launcher.rc
    src/launcher/update.cpp src/launcher/launcher.manifest)
target_include_directories(bf3vr_launcher PRIVATE ${CMAKE_SOURCE_DIR}/src ${CMAKE_BINARY_DIR}/generated)
target_compile_definitions(bf3vr_launcher PRIVATE NOMINMAX UNICODE _UNICODE)
target_link_libraries(bf3vr_launcher PRIVATE comctl32 shell32 ole32 dwmapi uxtheme windowscodecs winhttp crypt32 msimg32)
# (The art the resources embed: a changed picture rebuilds the exe.)
set_property(SOURCE src/launcher/launcher.rc APPEND PROPERTY OBJECT_DEPENDS
    ${CMAKE_SOURCE_DIR}/src/launcher/art/launcher.ico ${CMAKE_SOURCE_DIR}/src/launcher/art/wallpaper.jpg)

# The one case outside the campaign, a VU client joined to a server named in bf3vr.ini [together] servers (src/together.h), and the game
# base rule (src/gamebase.h): bf3-vr docs/VR-TOGETHER.md.
add_executable(togethertest tools/togethertest.cpp)
target_compile_definitions(togethertest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)

# The weapon camera's check in together mode (src/weaponcam.h, issue #32): what [aim] game_camera holds against the render camera (nothing read, no
# camera, nothing to compare, near, far, the bounds), when camera.cpp says it (first, a change, every 30 s), and camera.cpp calling it only in
# together mode and reading only (run from the project's folder).
add_executable(weaponcamtest tools/weaponcamtest.cpp)
target_compile_definitions(weaponcamtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# A gun part known by a small shared key (src/partkey.h, issue #46): the ACOG's parts (12/0 its reticle ...) taken only while its body was drawn in
# the last 2 frames, so the laser's dot (12/0 too) on the UMP-45 is never the reticle; frames as the bench drew them; skin.cpp's lookup and
# fpbatchlog's tag by the rule (run from the project's folder).
add_executable(partkeytest tools/partkeytest.cpp)
# The body's places for together mode (src/bodyzones.h, issue #56; the owner's layout, BF4-VR's): the primary at the sling, the secondary at the
# right hip, the knife on the left chest, gadgets over the shoulders, grenades on the right chest; a grip pressed in a zone draws, one carried in
# doesn't; the body's yaw lazy (0.6 rad), the eyes levelled about the neck, the places fitted to a 1.60 m and a 1.95 m player; mirrored left-handed.
add_executable(bodyzonetest tools/bodyzonetest.cpp)
# The wrist glance (src/wristglance.h, issue #58; BF4-VR's forearm_glance): the inside of the left wrist looked at shows the minimap, the right
# wrist's the ammo counter; after 0.25 s, hidden 0.3 s after looking away; never while the support hand braces the gun, at the low ready, aiming
# down the sights, shouldered or in a sprint's swing; mirrored left-handed.
add_executable(wristglancetest tools/wristglancetest.cpp)
# The scout's look (src/browglance.h, the owner 2026-12-05; kept 2 s for a hand the cameras lose there, the panels' fade src/glancefade.h): either hand flat at the eyebrow shows the objectives after 0.25 s, hidden 0.35 s
# after it drops; never the gun shouldered, the palm out, above the head, under the eyes' line, a busy or lost hand; moves with the head.
add_executable(browglancetest tools/browglancetest.cpp)
# The scout's look's in-world markers (src/objmarks.h, the owner 2026-12-06): the client Lua's objectives line read, each objective's direction
# from the head camera, its marker 6 m along it at 4.8 degrees wide (none under 4 m), pinned at the view's edge with an arrow when out of it (several
# there in their letters' order), its colour by side, its picture.
add_executable(objmarkstest tools/objmarkstest.cpp)
# The rest of the HUD where it belongs (src/worldmarks.h and its words, src/textpic.h; the owner 2026-12-16, issue #100): the client Lua's lines, people
# carried smoothly between tellings, a hit's mark and a kill's, points summed, their panel beside the barrel and what the gun hides of it, the prompt.
# A dropped kit taken on a server by reaching for it and gripping (src/kitgrab.h, #23): the reach and its buzz, a fist closing there holds the
# game's interact, a fist that came over closed or a busy hand never, the hold's end and the open grip before another.
add_executable(kitgrabtest tools/kitgrabtest.cpp)
# Getting into a vehicle on a server by taking hold of it (src/vehiclegrab.h, #165): a free hand closed at its body from open, and still empty 0.3 s on.
add_executable(vehiclegrabtest tools/vehiclegrabtest.cpp)
# The in-VR settings panel (src/vrsettings.h, #26): its rows the weapon.txt words skin.cpp reads, values read from and set into the file's text (a missing
# line at the top: the mod reads only 1023 bytes), a click's next value, the layout on the flat screen, and the trigger's press the panel's or the game's.
add_executable(vrsettingstest tools/vrsettingstest.cpp)
add_executable(worldmarkstest tools/worldmarkstest.cpp)
target_compile_definitions(worldmarkstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(worldmarkstest PRIVATE gdi32)
# The menu pointer drawn as a laser (src/flatlaser.h, #105, #20): the beam from the controller to the spot the cursor goes to, facing the eye, the
# dot on the screen, a screen placed in front of the head, pointing past it.
add_executable(menulasertest tools/menulasertest.cpp)
# Together mode's flat view follows the game's menu (src/menuview.h, #102): the screens' names, opened and closed any way (RESUME, a suicide), a view
# the player switched by hand left alone.
add_executable(menuviewtest tools/menuviewtest.cpp)
# The wrist minimap the mod draws itself (src/radar.h, issue #89): the client Lua's teammates line read, the heading from the head, a point's place
# in the round picture (ahead up, turned with the player, past 80 m pinned at the rim), the picture painted: the disc, the squad green, the team blue,
# the objectives in their side's colour, the player's arrow.
add_executable(radartest tools/radartest.cpp)
# The game's soldier HUD in the stereo picture (src/hudsafe.h, 2026-12-15): the safe area "auto" for [window] size, where the minimap and the
# counter then sit (fitted to the bench's measurements), the rectangles the wrist and the magazine draw them from, and tools/gamesettings.ps1's
# GsSafeArea saying the same.
add_executable(hudsafetest tools/hudsafetest.cpp)
target_compile_definitions(hudsafetest PRIVATE HUDSAFE_PS1="${CMAKE_SOURCE_DIR}/tools/gamesettings.ps1")
# Drawing by hand in together mode (src/drawrules.h, issue #57; BF4-VR's weapon_swap): each US kit's places to its slots (#28, #44), the keys 1-4,
# the game's slot checked at 0.6 s, one retry, "no switch" at 1.2 s; the weapon in hand or on the sling needs no key; the knife's key not known.
add_executable(drawrulestest tools/drawrulestest.cpp)
# The knife and the M67 on the chest (src/itemrows.h, #55): the bench's blueprints and draws to their rows and places, a kit's slots (the knife 7,
# the M67 6), none for the guns or the default knife, and the hang upright, the knife's blade 0.26 m straight below its place at any body yaw.
# The knife and the M67 in a hand (#41, #54), and the defibrillator's paddles, one carried by each glove as the game's hands hold them (#97).
add_executable(itemrowstest tools/itemrowstest.cpp)
# The multiplayer's knife held as the game holds it, every finger on its own handle (src/razorhold.h, #119: measured on the glove's and the knife's
# dumps), and nothing of an item left where the game holds it (itemrows.h LeftOut and Hosts, #118): its depth pass and trimmings, and through a switch.
add_executable(razorholdtest tools/razorholdtest.cpp src/handpose.cpp)
target_compile_definitions(razorholdtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# The kit swept at a life's start (src/kitsweep.h, the owner 2026-12-21: every item in 3D at its body place from the first spawn): each item not kept
# yet selected by its key in turn (2, 6, 5, 3, 4) once the primary is in the hands and kept, the next once it's kept, the primary's 1 at the end; a key
# again after 0.9 s, an item given up after 3 s; nothing with everything kept; the player's pick stops it; a new life sweeps what's missing.
add_executable(kitsweeptest tools/kitsweeptest.cpp)
# Grenades by hand without the game (src/grenadehands.h, issue #60; BF4-VR's grenade_hands and its reload_test grenade cases): taken at the right
# chest, the pin pulled 5 cm within 10 cm, an overarm and an underarm throw at the hand's speed (5 percent), a slow let-go dropped, the pin in or
# tracking lost put back, a grip far from the grenade pulling nothing, the teeth, either hand, the place turned and sized with the player.
add_executable(grenadehandstest tools/grenadehandstest.cpp)
# Which hand may take a grenade in together mode (src/grenadefree.h, the owner 2026-12-21: either hand, as long as it's a true free hand): the
# table of everything a player holds (the guns one- and two-handed, the pistol, a magazine, every itemrows row) and each hand's answer; the
# defibrillator takes both, the T-UGS the left alone; a new itemrows row without a decision fails.
add_executable(grenadefreetest tools/grenadefreetest.cpp)
# The gun kept in the right hand while the left holds a grenade (src/gunkept.h, #120): from the grenade being the game's weapon till the gun is back, let go
# of to the sling, never with the grenade in that hand, a second grenade, a gun that never comes back, a death, a quick put-back.
add_executable(gunkepttest tools/gunkepttest.cpp)
# The medic bag, the ammo box, C4 and the mines let go of by hand (src/bagthrow.h, #97; gadgetrules' LetGoBag): held while the grip is (drawn with it held, or
# closed on it later), a 4 m/s swing thrown at its speed along it (5 percent), stopped 0.1 s before still thrown, slow let go at the hand, opened
# near its shoulder put back, tracking lost or the bag gone throwing nothing; the five gadgets' kinds by name, the mines set down and never thrown.
add_executable(bagthrowtest tools/bagthrowtest.cpp)
# Where a gadget set down by hand stands when a wall or a kerb takes the room the game asks for at the hand's place (src/placespot.h, #97): the nearest
# free place round the hand, 50 cm at most, never behind the feet; and the first bytes of the game's own check, which placecheck.cpp hooks.
add_executable(placespottest tools/placespottest.cpp)
# A gun's two meshes looked up by one thread at a time (src/gunmeshlock.h, #137): the two eyes' jobs at the game's own steps with no lock (one hands on an
# emptied slot: the crash at vu.exe+133C137) and with it (never, each gun told once), and the game's code there as read in VU's client.
add_executable(gunmeshlocktest tools/gunmeshlocktest.cpp)
# The physics' step length as VU gives it to the game (src/vustep.h, #154), for the log beside a view that lurches: both of its words found, no others taken.
add_executable(vusteptest tools/vusteptest.cpp)
# What the game has gathered of enemy fire on the player (src/suppresslog.h, #126), for the log: the walk to it, no other taken, a line every ten seconds at the most.
add_executable(suppresslogtest tools/suppresslogtest.cpp)
# The launcher under a rifle in multiplayer (src/underbarrel.h, #78): its draws, a second weapon by the rifle's name in slot 2, whose gun the hands hold; and
# worked by the hand on its grip (src/launcherhand.h): in the hands while it's held, its own trigger, the rifle's never firing it, the rifle back after.
add_executable(underbarreltest tools/underbarreltest.cpp)
# The irons whose gun's row is an optic's line or its rail's top (src/ironlines.h, #78): used with nothing on the gun, each tilt its fall, each at its row's muzzle.
add_executable(ironlinestest tools/ironlinestest.cpp)
# The Reflex's, IRNV's and ballistic scope's lenses in together mode (src/togethersights.h, #78): one red dot on the line for any gun, the reticle baked from
# the zoomed eye measured on our server, the night picture the IRNV's alone, and skin.cpp asking none of it in the campaign.
add_executable(togethersightstest tools/togethersightstest.cpp)
# When the launch report says the controllers won't vibrate (src/buzzreport.h, #17): a refused pulse alone, never a binding SteamVR doesn't name.
add_executable(buzzreporttest tools/buzzreporttest.cpp)
target_link_libraries(buzzreporttest PRIVATE openxr_loader)
# The ammo counter and the wrist panels' places (src/wristpanel.*, issue #59; BF4-VR's forearm minimap, hud_layout::on_body): the counter's
# stroked digits drawn on a software graphics card (WARP) and read back pixel by pixel and stroke by stroke ("27" over "4/30"), nothing drawn with
# no counts, every state it binds put back (its own picture in the caller's pixel shader too); the panels' corners on a known forearm within 1 mm, turned to the eyes, mirrored left-handed.
add_executable(wristpaneltest tools/wristpaneltest.cpp src/wristpanel.cpp)
target_compile_definitions(wristpaneltest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(wristpaneltest PRIVATE d3d11 d3dcompiler)
# The ammo counter drawn into the eyes (src/wristview.h and the painter in src/wristpanel.*, issue #22): room points projected into each eye against
# matrices worked out apart, the bench's made-up glance shown by the real glance, the counter painted into both halves of a 2:1 target on WARP and
# each pixel held against the counter's picture where that eye's ray meets the panel; nothing outside touched; the caller's state put back.
add_executable(wristdrawtest tools/wristdrawtest.cpp src/wristpanel.cpp)
target_compile_definitions(wristdrawtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(wristdrawtest PRIVATE d3d11 d3dcompiler)
# A rectangle of the HUD's layout grabbed into a picture of its own and left out of the eyes' copies (src/hudgrab.h, issue #53: the minimap on the
# left wrist): the plan for the whole window and the measured corner (512x409 as on the bench), the corner by window shape, the game's scissor moved,
# the bands round a hole against every pixel of 400 random cases; on WARP the corner's picture against the window it was drawn from, and a quad drawn
# through the bands: the hole untouched, everything else drawn once; the HUD drawn into one eye's square planned as the window it was laid out for.
add_executable(hudgrabtest tools/hudgrabtest.cpp)
target_compile_definitions(hudgrabtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(hudgrabtest PRIVATE d3d11 d3dcompiler)

# Together mode's flat screen (src/theaterplace.h, #93): straight ahead of the head when it comes up (a death, the pause view), upright at the
# eyes' height whatever the look's pitch and roll; turned round or walked, it follows; a lost frame keeps the old place.
add_executable(theaterplacetest tools/theaterplacetest.cpp)

# The pose line for the server mod (src/posewire.h): the body frame along the gun, the hands from the eyes, the head's turn.
add_executable(posewiretest tools/posewiretest.cpp)

# The gun line for the client Lua (src/gunwire.h, #78): the game's gun, the drawn one and the turn between them, exact 500 m from the world's
# origin, a light on the gun carried over by it; nothing when it doesn't fit or isn't a number.
add_executable(gunwiretest tools/gunwiretest.cpp)

# A grenade's throw for the server mod (src/throwwire.h, #54): the arm's velocity and the hand's offset in the pose line's body frame, the
# caps (30 m/s, 1.5 m), no flat forward refused, the bridge's throw line.
add_executable(throwwiretest tools/throwwiretest.cpp)

# Pose recordings (src/poserec.h; #66, #25): the last minute of pose lines the bridge keeps, the file GET /record/save writes, read back
# (broken files refused), and GET /replay/start's timing: each pose at its own time, looping one median gap after the last.
add_executable(poserectest tools/poserectest.cpp)

# The soldier's slots as the client Lua tells them (src/gunslots.h, issue #30: GET /gun/slots/<current>/<names>): the bench's US Assault, "none",
# fewer names, a name too long cut, broken lines refused, the request line's end.
add_executable(gunslotstest tools/gunslotstest.cpp)

# The launcher's Together page without a window (src/launcher/serverlist.h, invites.h; docs/LAUNCHER.md): the VR directory's answer read, join
# links read and shown without their password, BF3's map and mode names, invites kept with DPAPI (no secret in plain text in the file).
add_executable(launcherlisttest tools/launcherlisttest.cpp src/launcher/invites.cpp)
target_compile_definitions(launcherlisttest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)

# The launcher's Host page without a window or a game (src/launcher/hosting.h, hosting.cpp; docs/LAUNCHER.md "Hosted here"): Startup.txt read as
# vu-server.ps1 reads it, RCON packets and the hashed login, serverInfo and bfvr-sync's status line, the password compared and never shown, the
# invite link's checks, and a whole session against a fake RCON server on loopback (an event acknowledged, a wrong password refused).
add_executable(launcherhosttest tools/launcherhosttest.cpp src/launcher/hosting.cpp)
target_include_directories(launcherhosttest PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_compile_definitions(launcherhosttest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)

# The launcher's Setup page and its updates without a window or a network (src/launcher/ready.h, update.h, update.cpp; docs/LAUNCHER.md "Setup"):
# what a PC still needs and each row's button, the Host page's big button, GitHub's list of releases read, versions compared, the installer
# taken only from this fork's downloads and with its SHA-256.
add_executable(launcherreadytest tools/launcherreadytest.cpp src/launcher/update.cpp)
target_include_directories(launcherreadytest PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_compile_definitions(launcherreadytest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)

# Every gun as the real one, the rules without a game (src/gunmech.h; #72, #81): hold-open and ride-forward, one dry click, B per release kind,
# the catch and the trigger sending the bolt home, tactical +1, the handle's stroke (short rides home, eased shows the chamber), the AK's
# knock-out, magazines keeping their rounds, the open-bolt belt-fed, turn bolt and straight pull, the pump's stroke, the double-action cylinder.
add_executable(gunmechtest tools/gunmechtest.cpp)

# Every multiplayer gun's traits in one table (src/gunfacts.h; #82), from the class issues #73-#77 and #79: all 69, the families agreeing (belt-feds
# open bolt, rock-in not drop-free, every hold-open gun with a catch or a handle that releases it), spot checks, each gun fired dry through gunmech.
add_executable(gunfactstest tools/gunfactstest.cpp)

# gunmech's rules following the gun in hand from the mod's own events (src/gunmechshadow.h; #72's bench part): the guns' table's names to the
# class issues' rows, an AR and an AK through an empty and a tactical reload (the bolt locked back or ridden home, the catch or the handle, 30+1
# kept), a belt-fed and a pistol met as the mod counts them.
add_executable(magslotstest tools/magslotstest.cpp)
add_executable(gunmechshadowtest tools/gunmechshadowtest.cpp)

# Gadgets used by hand (src/gadgetrules.h; #86, #80): placeables set where the hand lets go (C4 on anything, the rest on flat ground, the
# Claymore faced), the clacker's bail and firm squeeze, the defibrillator charged and pressed apart on the chest, the repair tool's heat, bags.
add_executable(gadgetrulestest tools/gadgetrulestest.cpp)

# Fire selectors as the real ones (src/firecontrol.h; #85, #72): every gun's selector kind and real order, the game's modes and default, the
# lever stepped and stopping at its ends, the AUG's two-stage trigger, the shots per pull, safe only as an option.
add_executable(firecontroltest tools/firecontroltest.cpp)

# Sidearm triggers (src/pistolrules.h; #87, #79): single action, DA/SA, striker and revolver break points on the analogue trigger, the reset,
# the M9's decocker, the G18 on auto, the 93R's folding grip, the M1911's grip safety as an option.
add_executable(pistolrulestest tools/pistolrulestest.cpp)

# Launchers used by hand as the real ones (src/launcherrules.h; #88, #39): the RPG-7V2 muzzle-loaded and thumb-cocked, the SMAW's container
# twisted off and on at the back, the Stinger/Igla/Javelin gripstock onto a new tube and the lock only at the eye, the M320's breech (no
# extractor), the M26 MASS on gunmech's straight pull.
add_executable(launcherrulestest tools/launcherrulestest.cpp)

# The attachments used by hand (src/attachrules.h; #83, #78 step 2): the light and laser's thumb switch (tap, momentary hold),
# the bipod rested within its legs' length and swing limits, the Straight Pull Bolt / Extended Mag / tube extension on gunmech's
# traits, the 13 optics' magnifications.
add_executable(attachrulestest tools/attachrulestest.cpp)

# The launcher's Settings page without a window (src/launcher/settingsfile.h; docs/LAUNCHER.md "Settings"): bf3vr.ini read as Windows reads it and
# edited in place (one line changed, every comment kept, a missing key or section added), the player's input checked against each setting's range,
# the steps, the shown values, and the catalog against src/config.cpp's reads and the shipped release/settings/bf3vr.ini.
add_executable(launchersettingstest tools/launchersettingstest.cpp)

# The bots' difficulties (#113; server/bot-difficulty.txt, src/launcher/botlevels.h): the table's rows, the same 17 fun-bots settings in each of the
# five levels, the levels as the owner asked (peaceful never attacks, easy the owner's nerf, medium fun-bots' defaults, harder from there), the
# launcher's names and button, and vu-server.ps1, host.ps1 and the launcher wired to it (run from the project's folder).
add_executable(botlevelstest tools/botlevelstest.cpp)

# The server's pose relay by distance (src/relayrules.h, docs/MULTIPLAYER.md "Scaling to 64"): no bots, every pose within 30 m, 10 a second to
# 100 m, 3 past it; the bandwidth sums for the milestones; the server mod's Lua on the same numbers.
add_executable(relayruletest tools/relayruletest.cpp)

# The open-bolt guns alike on both sides (issue #37): the server mod's list by blueprint name (bfvr-sync's Server Lua, read from the project's
# folder) and src/pickrules.h's kOpenBolts by the guns' table; the M240B closed on both.
add_executable(openbolttest tools/openbolttest.cpp src/handpose.cpp)
target_compile_definitions(openbolttest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The rounds counted for the drawn kick and the firing buzz (src/shotcount.h, issue #34): 1 to 3 between two frames, a magazine's change none, and in
# together mode the client Lua's told count for the slot in hand alone; the bench's measured counts (the M249, 200 to 196: 4 rounds);
# and a magazine taken out by hand there, whose drop in the count is no shot.
add_executable(shotcounttest tools/shotcounttest.cpp)
target_compile_definitions(shotcounttest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Multiplayer's own actions from the controllers in together mode (src/mpactions.h, issue #41): the quick knife's thrust of the gun hand (BF4-VR's
# melee_gesture ported: ahead only, not when slow, pulled back, sideways or busy, a cooldown and re-arm, turned and pitched heads); the spot's
# pointed free hand (measured in the head's level frame) and its trigger (one Q tap, the zoom held off for that pull only); the scoreboard's input.
add_executable(mpactionstest tools/mpactionstest.cpp)
target_compile_definitions(mpactionstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The menu pointer (src/menupointer.h, issue #1): the right controller's ray onto theater mode's flat screen.
add_executable(menupointertest tools/menupointertest.cpp)

# The players' weapons table (src/gunstatus.h, #107): 45 guns once each, the reloads by hand the 2026-12-20 server run measured, no learned gun
# claiming one, docs/WEAPONS.md's table the header's (gunstatustest --write writes it), and in game each gun of recoilguns.h finding its row and words.
add_executable(gunstatustest tools/gunstatustest.cpp)

# The campaign-only rule (src/campaign.h, header only, as the injector and dllmain.cpp run it) without the game: Battlelog's
# campaign start against multiplayer and co-op starts and broken lines, the split against the system's own, a running process's
# command line read as the injector reads it (injector/cmdline.h: its 32-bit PEB, and by asking), the injector itself with
# "--injector <path>" (its --judge, nothing loaded), and SteamVR's 32-bit OpenXR runtime preferred (src/xrpick.h).
add_executable(campaigntest tools/campaigntest.cpp)
target_compile_definitions(campaigntest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
target_link_libraries(campaigntest PRIVATE shell32)

# The OpenXR runtime's and API layers' check before the loader takes them (src/xrcheck.h, src/xrcheck.cpp) without a headset or a VR runtime: made-up
# manifests, the small DLLs below (a DLL needing others, one whose start-up refuses, a made-up runtime that loads and refuses every instance), Windows'
# own 64-bit DLL through Sysnative, and the real OpenXR loader linked as the mod links it, each in a child process with every implicit layer of the PC
# turned off in it (never elevated: SKIP): what -32 is, a layer that can't load turned off by its own switch, VDXR's runtime falling back to another.
# Writes only its own folder under %TEMP% and, for an implicit layer, a private registry key one child alone reads (HKEY_CURRENT_USER\Software\
# BF3VR_xrchecktest_<process>), both removed after.
foreach(fixture DEP DEPVC NEEDS INITFAILS RUNTIME)
    string(TOLOWER ${fixture} fixtureLower)
    set(fixtureTarget xrchecktest_${fixtureLower})
    add_library(${fixtureTarget} SHARED tools/xrchecktest_fixtures.cpp)
    target_compile_definitions(${fixtureTarget} PRIVATE XRCHECKTEST_${fixture} WIN32_LEAN_AND_MEAN NOMINMAX)
endforeach()
set_target_properties(xrchecktest_depvc PROPERTIES OUTPUT_NAME msvcp140_xrchecktest)
target_link_libraries(xrchecktest_needs PRIVATE xrchecktest_dep xrchecktest_depvc)
target_link_libraries(xrchecktest_runtime PRIVATE OpenXR::headers)
add_executable(xrchecktest tools/xrchecktest.cpp src/xrcheck.cpp)
target_compile_definitions(xrchecktest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
target_link_libraries(xrchecktest PRIVATE openxr_loader)
add_dependencies(xrchecktest xrchecktest_dep xrchecktest_depvc xrchecktest_needs xrchecktest_initfails xrchecktest_runtime)

# The window's one picture with no VR session (src/streamview.cpp DrawIdle, as src/xr_runtime.cpp DrawNoHeadset draws it) on Windows' software graphics
# device (WARP: nothing of the game's graphics card): two eyes side by side drawn over with the left eye alone, whatever the stream view's switch; with
# a session as before; the wiring read from src (from the project's folder or a worktree); the launch report's one line, each way in a process of its own.
add_executable(streamviewtest tools/streamviewtest.cpp tools/streamviewclock.cpp src/launchreport.cpp)  # (src/streamview.cpp in the second: its clock the test's)
target_compile_definitions(streamviewtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(streamviewtest PRIVATE d3d11 dxgi d3dcompiler OpenXR::headers)

# The stream view's smoothed way (src/streamsmooth.h, header only, as src/streamview.cpp runs it with weapon.txt "streamsteady 2") without the game:
# bf3vr.ini's number read as a way, a still head's shake taken out and held still the eye's own view, deliberate turns followed closely and a roll
# with them, cuts gone to at once (a recenter's next frames too) and spikes and held jumps not, the window on the eye's picture through 54 s of flicks
# at the owner's picture and a 90-degree one, q and -q alike, frames of 2 and 100 ms, a scalar copy of its rules, the frame interval's pacing, the
# once-a-second line's figures, numbers that aren't finite, and its time a frame.
add_executable(streamsmoothtest tools/streamsmoothtest.cpp)
target_compile_definitions(streamsmoothtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The DLL's own build read back (tools/buildinfo.cmake, src/bf3vr.rc): build\bf3vr.dll's version resource names a commit as the launcher and the report
# read it, and it is this build's (build\generated\buildinfo.h, written in the same build; SKIP for a DLL older than the tests, built while it was locked).
# The game's exit on Virtual Desktop's runtime (src/exitrules.h): the process ends at once only on VDXR, only at the first exit call, only with
# vdxr_quick_exit on; the wiring read from src (exitguard.cpp's hook, the keys let go before TerminateProcess with the game's exit code; dllmain.cpp
# installs it after the game's hooks; the setting read with its default on).
add_executable(exitguardtest tools/exitguardtest.cpp)
target_compile_definitions(exitguardtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

add_executable(buildinfotest tools/buildinfotest.cpp)
target_compile_definitions(buildinfotest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
target_include_directories(buildinfotest PRIVATE ${BF3VR_GENERATED})
target_link_libraries(buildinfotest PRIVATE version)
set_source_files_properties(tools/buildinfotest.cpp PROPERTIES OBJECT_DEPENDS ${BF3VR_GENERATED}/buildinfo.h)
add_dependencies(buildinfotest buildinfo)

# The player's report (tools/report.ps1) without the game: its pieces out of it by PowerShell's parser, run in Windows PowerShell on a made-up log under
# %TEMP% (never build\): every hosting line the mod writes (src\*.cpp's Log("Host: ...")) one of its key lines, the word elsewhere not, the key lines'
# section from a long log holding each hosting kind once with its count, and from a log of many kinds its first 50 and last 150. From the project's
# folder.
add_executable(reporttest tools/reporttest.cpp)
target_compile_definitions(reporttest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)

# The start window's watch (tools/startwatch.ps1: Steam waiting for the player's click, a newer start having taken over; the report's verdict) without
# Steam or the game: runs tools/startwatchtest.ps1 in Windows PowerShell, made-up logs and the whole launcher with stand-ins for all it starts. From the
# project's folder.
add_executable(startwatchtest tools/startwatchtest.cpp)
target_compile_definitions(startwatchtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)

# The release's played settings (tools/package.ps1's bf3vr.ini) without packing: its DevKeysLine and ShippedIni out of it by PowerShell's parser, run in
# Windows PowerShell on made-up lines: the comment on dev_keys shipped as src\config.cpp's (a played bf3vr.ini's old line named Page Up / Page Down),
# the rest as before, release\settings\bf3vr.ini unchanged. From the project's folder.
add_executable(packagetest tools/packagetest.cpp)
target_compile_definitions(packagetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)

# A bf3vr.ini copied over from an older release (src/config.cpp itself, its file in a folder of the test's own) without the game: the old files'
# corpse_seconds=600 taken as the game's own time and said so, any other number as written, the rest of the file as it stands.
add_executable(oldinitest tools/oldinitest.cpp)
target_compile_definitions(oldinitest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The standalone M320 (Operation Guillotine's pickup, src/m320alone.h, header only, as skin.cpp's row takes it with weapon.txt "m320alone 1") without the
# game: its rest table and palettes, its rows against its own mesh at rest (build\mesh_12450_0_*, mesh_1440_12450_*: gamesounds --mesh, then this
# program's --rest; SKIP without them), the places in src\skin.cpp that take it (run from the project folder or the worktree), its name, recoil and body
# rows. "m320alonetest --rest <folder>" writes the dumps' palettes at rest (docs/research/javelin.md's data steps).
add_executable(m320alonetest tools/m320alonetest.cpp)
target_compile_definitions(m320alonetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The FGM-148 Javelin (Operation Guillotine's plaza, src/javelin.h, header only, as skin.cpp takes it with weapon.txt "javelinbyhand 1" and its lock with
# "javelinlock") without the game: its rows against its own mesh (build\mesh_22698_72_*, build\gamemesh\fgm148_sp_1p_mesh\mesh_72_0_*: gamesounds --mesh;
# SKIP without them), its shot's and its lock's identities in its data, the lock's word and its putting back, when (in the hands, half a second out), the
# profile's two handgrips, its holster, and the places in src\*.cpp that take it (run from the project folder or the worktree).
add_executable(javelintest tools/javelintest.cpp)
target_compile_definitions(javelintest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Operation Guillotine's start, the M224 mortar carried (docs/research/m224-carry.md) without the game: its row (no recoil, no held gun, never a faster
# bullet), holsters' gear rule and the SCAR-H kit given mid-scene, the set-up prompt a hand's, and the places in src\*.cpp that keep the mortar the game's
# own (run from the project folder or the worktree); its mesh (build\gamemesh\m224_sponly_1p_mesh: gamesounds --mesh; SKIP without it).
add_executable(m224carrytest tools/m224carrytest.cpp)
target_compile_definitions(m224carrytest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
# The M224 mortar's carry read from the game's own (build\survey\M224_carry.bin, its mesh's dump): the rows of src\m224hold.h and where each palm
# sits on the tube (docs/research/m224-carry.md section 8; m224carrytest c8 holds the rows to the same recording). Not run by the self-test: a fitting
# tool, as rocketfit.
add_executable(m224carryfit tools/m224carryfit.cpp)
target_compile_definitions(m224carryfit PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The game's films told from play and put on a screen in the room (src/filmwatch.h), and the launch report's black picture (src/blackwatch.h), without
# the game: Uprising's opening as the run of 2026-12-02 logged it (the load, the 52 s film at one picture a frame, the level's two eyes), play, menus,
# loads and stray frames never a film, holes in a film, a slow PC's film, the film's place in the window, the screen's place and size, and the
# launch report quiet through a film and its dark next scene but telling a level black for 20 s.
add_executable(filmtest tools/filmtest.cpp)
target_compile_definitions(filmtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# A film told by the game's own word (src/filmsign.h, header only, as src/filmrun.cpp and xr_runtime.cpp run it with weapon.txt "filmscreen 1") without the
# game: on at the film's very first picture and off at the level's, a mission's start before its soldier, the epilogue with none, a skip, the word early
# or late by frames, no word at all as filmwatch.h's rule to the frame, 200,000 made-up frames never a level's eye on the screen; the word's places and
# the film's rectangle against both images of the game beside it (skipped without them); the wiring in src (run from the project folder or the worktree).
add_executable(filmsigntest tools/filmsigntest.cpp src/filmhint.cpp)
target_compile_definitions(filmsigntest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The game's loading screens told from everything else it shows (src/loadeye.h, header only, as xr_runtime.cpp runs it with weapon.txt "loadeye 1")
# without the game: loads as the logs have them, deaths with the world drawn, films, the pause menu, the main menu, hitches, a mission's start, the eyes
# back for a moment, the count out of force or not working, 200,000 made-up frames against the rule worked out afresh, the films' rule over the same
# frames never on with it; the part of the window each eye gets at every size; the wiring in src (run from the project folder or the worktree).
add_executable(loadeyetest tools/loadeyetest.cpp)
target_compile_definitions(loadeyetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# A gun's first moments in the hands without a frozen frame (Uprising's AKS-74u after the stab, 2026-12-02: one frame of 368 ms): the gun-moment
# shaders (src/gunshaders.h) timed as they were compiled on the drawing thread, and from the warm-up's cache (src/shadercache.cpp: at once, the same
# code, never twice, eight threads at it, a broken one); the shader objects made from it on this PC's graphics card; a gun's shape read on a thread of
# its own (gunshape::UseSoon: back at once, there a moment later), and the owner's AKS-74u shape as before and so (from the project's folder).
add_executable(firstholdtest tools/firstholdtest.cpp src/shadercache.cpp src/gunshape.cpp src/log.cpp)
target_compile_definitions(firstholdtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(firstholdtest PRIVATE d3d11 d3dcompiler)

# Operation Swordbreaker's van knock-back over both cars' whole outline (src/vanknock.h, header only, as src/vanknockrun.cpp runs it with weapon.txt
# "vanknock 1") without the game: the game's own two zones and both cars' 2.5 m band off their sides, ends and corners with the throw's way back
# (against the soldier's facing) clear of both cars, the owner's own places, a zone before the band, the feet's height, once a life (the game's own
# throw after the mod's dropped), the game's own first, the window, a soldier found again inside the throw, the level's data as the level has it, the
# soldier not read, the level's places agreeing, the wiring read from src (run from the project folder or the worktree; SKIP where the sources have no
# vanknockrun.cpp), the way back at the in-game check's places, and the way's distance to a car against a 1 mm walk.
add_executable(vanknocktest tools/vanknocktest.cpp)
target_compile_definitions(vanknocktest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The players' small fixes (src/playerfix.h's words and the rules they switch: canalbodies.h, novr.h and its box novrbox.cpp, relink.h, gripkeep.h, hzhint.h,
# pulllog.h, shotplace.h) without the game, a headset or a window shown, and their hooks read from src\ (beside the build folder).
add_executable(playerfixtest tools/playerfixtest.cpp src/novrbox.cpp)
target_compile_definitions(playerfixtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Dima's first-person arms drawn by the Marines' rows (src/dimaarms.h, header only, as skin.cpp's DrawDimaArms runs it) without the game: the tables,
# the Marines' rows' palettes against skin.cpp's kArmDraws, the skeleton's numbers as the bones every map of theirs was matched by, one source a bone
# that moves it, the rows each draw needs, no other draw taken, a frame's rows made and put back, the game's files (build\gamemesh\arms1p_rus_mesh and
# arms1p_bareglove03_mesh: gamesounds --mesh; SKIP without them) and the wiring in src (run from the project folder or the worktree).
add_executable(dimaarmstest tools/dimaarmstest.cpp src/handpose.cpp)
target_compile_definitions(dimaarmstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Dima's sleeves closed at the shoulder (src/dimasleeve.h, header only, as skin.cpp runs it with weapon.txt "dimasleeve 1" and "2") without the game: his own mesh
# (build\gamemesh\arms1p_rus_mesh: gamesounds --mesh; SKIP without it) posed as hands.cpp poses it and drawn from both eyes (tools/dimaview.h): the ends'
# triangles on the open rings, the same in the depth passes, the shoulder's cloth alone moved, a grid of heads and hands with no view into a sleeve, no long
# points, no limit to flicker at, the game's own recorded poses (build\survey; SKIP without them), the wiring in src (run from the project folder or the
# worktree). "dimasleevetest draw <folder>" writes the pictures; "grid" the whole fine grid.
add_executable(dimasleevetest tools/dimasleevetest.cpp)
target_compile_definitions(dimasleevetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Every first-person arm mesh of the campaign (src/armlevels.h, header only, as skin.cpp and hands.cpp run it with weapon.txt "armsall 1") without the game: each
# draw through the mod's own recognition, every bone one of the hands' or the arms', the fingers against the gloves the holds were fitted on, the wrists bent, and
# Blackburn's sleeves kept on beyond the arm's reach (the game's files, build\gamemesh\arms1p_*: gamesounds --mesh; SKIP without them), the wiring in src (run from
# the project folder or the worktree). "armlevelstest draw <folder>" writes the pictures, "fingers" each finger's numbers.
add_executable(armlevelstest tools/armlevelstest.cpp src/handpose.cpp)
target_compile_definitions(armlevelstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Dima's body left out of the ending's picture (src/dimabody.h, header only, as skin.cpp runs it with weapon.txt "dimabody 1") without the game: his own
# mesh (build\gamemesh\arms1p_rus_mesh; SKIP without it) posed by the bones recorded in Comrades' last seconds and looked at from where the eyes were in
# the headset's pictures of them (tools/dimabodytest_poses.inc): the depth pass without his chest's gear and his legs and nothing else, the camera's way past
# his chest picture by picture, the pieces there today and none with the word, the raised arm and the throw to the pixel as they were, the depth in step with
# the colour, one word a picture, the whole recording (build\survey; SKIP without it), the wiring in src (run from the project folder or the worktree).
# "dimabodytest draw <folder>" writes the pictures.
add_executable(dimabodytest tools/dimabodytest.cpp)
target_compile_definitions(dimabodytest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Solomon's revolver whole (src/revolver.h, header only, as skin.cpp's DrawRevolver runs it with weapon.txt "revolver", on without a line) without the game: the
# runs left of its eight draws against the game's own mesh (tools/revolvertest_mesh.inc: every triangle of the speedloader out, every other in), every other mesh
# with its far draws' numbers told apart by its buffers' sizes, the words, its other pieces judged and put back 2 km out, its lines, no other gun of src with its
# numbers, and the wiring in src\skin.cpp (run from the project folder or the worktree).
add_executable(revolvertest tools/revolvertest.cpp)
target_compile_definitions(revolvertest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Whole guns in other men's hands (src/menguns.h and mengunrows.h, header only, as skin.cpp's DrawMansGun runs them with weapon.txt "wholeguns", on without a line)
# without the game: every gun's draws in the pose an M4A1's and an M16A4's clip leave its pieces in and whole again, against what the running game has shown of the
# same meshes (shaperecipes.h), a piece that really moves left alone, the shell's own draw, the words, the lines and the wiring (run from the worktree).
add_executable(mengunstest tools/mengunstest.cpp)
target_compile_definitions(mengunstest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The draws near the eyes in a scripted picture (src/drawsnear.h, weapon.txt "drawsnear", off with no line) without the game: the word, how near, a line for each
# kind and for each change of what becomes of it, and the wiring in src\skin.cpp (run from the worktree).
add_executable(drawsneartest tools/drawsneartest.cpp)
target_compile_definitions(drawsneartest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The left stick's walk while the look angles aren't written (src/walkturn.h, as xr_runtime.cpp feeds input::SetMoveTurn by it): the gaps after Semper
# Fidelis's climb-out replayed at 72 Hz from a player's log (VDXR, his game 90 degrees from mouse aim's yaw: he walked sideways) and the owner's (his game
# following mouse aim, his stick turns, a recentre): the walk within a few degrees of where the head looks; the look written as before bit for bit; the
# wiring in src (run from the project folder or the worktree).
add_executable(walkgaptest tools/walkgaptest.cpp)
target_compile_definitions(walkgaptest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# Lying down, the game's own limit on a turn told from a scripted turn (src/pronelimit.h, as aim.cpp, input.cpp and xr_runtime.cpp run it), without the game:
# full stick turns both ways lying and up again (no scripted moment, the walk where the head looks), every scripted moment of the owner's two logs of
# 2026-12-22, a moment's quiet not begun anew by his own stick, the walk measured for the log, the wiring in src (run from the worktree).
add_executable(pronelimittest tools/pronelimittest.cpp)
target_compile_definitions(pronelimittest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The glares kept off a magnified lens (src/scopeglare.h, header only, as scopezoom.cpp and effects.cpp run it with weapon.txt "scopeglare") without the
# game: the word, skin.cpp's chain taking its line, which lenses and depth views are marked, the glass's stencil kept bit for bit with the mark beside it
# (every start value), which draws are kept off, the logged frames of 2026-11-05 and 2026-11-16 replayed (build\logs; SKIP without them), an eye pair
# drawn on a grid, the kept-off state, the scope's own lens flares' switch, and the wiring in src (run from the project folder or the worktree).
add_executable(scopeglaretest tools/scopeglaretest.cpp)
target_compile_definitions(scopeglaretest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The thermal picture in a night scope's glass (src/thermallook.h, header only, as src/thermalview.cpp runs it with weapon.txt "thermal") without the game:
# the words, skin.cpp's chain, the environment written into the scope's own copy, the curve and its inverse, the look against the game's own colour table,
# the lens shader of every other sight byte for byte as before, and pictures through the real lens shader on a software graphics card (WARP) into
# build\thermal\*.png, measured (docs/research/thermal.md).
add_executable(thermaltest tools/thermaltest.cpp)
target_compile_definitions(thermaltest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(thermaltest PRIVATE d3d11 d3dcompiler dxguid)

# The laser's dot where the held gun's beam meets the world (src/laserdotmath.h, header only, and src/laserdotdraw.cpp, as src/laserdot.cpp runs them
# with weapon.txt "laserdot 1") without the game: the line from the gun's pose, the beam's draw told from the rest, the cut from the ray's hit, the
# dot's size in each eye, the draw itself on a software graphics card (WARP) into an eye-like picture with its typeless depth (24/8 and 32/8): the dot
# where the line meets the wall in both eyes, nothing on the gun, the sky, a pole beside the line or past a cut, the alpha untouched, the game's state
# put back; the game's dot's hide and the gates (docs/research/laser-dot.md).
add_executable(laserdottest tools/laserdottest.cpp src/laserdotdraw.cpp)
target_compile_definitions(laserdottest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(laserdottest PRIVATE d3d11 d3dcompiler)

# Each eye its own answer to whether a lamp is seen (src/ownglow.h, and src/ownglowrun.cpp itself, the game's asking and reading, its graphics card's delay and
# MinHook played by the test): a lamp one eye alone sees is drawn in that eye and never in the other (the fault shown with the game's own way), both at once when
# both see it, no question left blocking the ring, weapon.txt "ownglow", and the two functions whole in both builds' images (SKIP without them).
add_executable(ownglowtest tools/ownglowtest.cpp)
target_compile_definitions(ownglowtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(ownglowtest PRIVATE ${minhook_SOURCE_DIR}/include)  # MinHook's header only: the test has a MinHook of its own

# What glares in the eyes, in numbers (src/glowlog.h, and src/glowlogrun.cpp itself on a software graphics card): quads of a known light, size and place told as they are, half hidden by
# the depth, of each blend; the game's state put back and its picture and depth untouched, bit for bit; two eyes, the cadence, weapon.txt "glowlog", and nothing asked for while it's off.
add_executable(glowlogtest tools/glowlogtest.cpp)
target_compile_definitions(glowlogtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(glowlogtest PRIVATE d3d11 d3dcompiler)

# The suns' and the lamps' flares as in the flat game (src/flareshape.h and src/flareshaperun.cpp themselves, the game's making of the squares played by the test): as wide and as high in degrees,
# round, where they were, the game's numbers back bit for bit; the sun's white glow and a lamp's big one held down; weapon.txt "flareshape", "whiteglare", "lampglare".
add_executable(flareshapetest tools/flareshapetest.cpp)
target_compile_definitions(flareshapetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# The sun the sky draws itself no wider than a man beside it can be seen by (src/skysun.h and src/skysunrun.cpp themselves, the shader's own sum beside them): every level's sun, its middle as
# bright as before, no other draw touched; weapon.txt "skysun".
add_executable(skysuntest tools/skysuntest.cpp)
target_compile_definitions(skysuntest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(skysuntest PRIVATE d3d11 d3dcompiler)

# The dirt and the drops on the glass round (src/lensround.h, and src/lensroundrun.cpp itself on a software graphics card): the pattern as wide and as high in degrees as in the flat game at
# several sizes, no seam, the game's state put back, everything else bit for bit; weapon.txt "lensround".
add_executable(lensroundtest tools/lensroundtest.cpp)
target_compile_definitions(lensroundtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(lensroundtest PRIVATE d3d11 d3dcompiler)

# The shine on a gun to pick up in both eyes at once (src/pickupshine.h, and src/pickupshinerun.cpp itself, the game's step and MinHook played by the test):
# two views' drawers stepped at different times and by different lengths have one number, the period and the pauses stay the game's, weapon.txt "pickupshine",
# the hook made only where the code is as read, and the game's step whole in both builds' images (SKIP without them).
add_executable(pickupshinetest tools/pickupshinetest.cpp)
target_compile_definitions(pickupshinetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(pickupshinetest PRIVATE ${minhook_SOURCE_DIR}/include)  # MinHook's header only: the test has a MinHook of its own

# The held gun's flashlight and laser light from the held gun (src/lightmove.h, header only, as src/lightmoverun.cpp runs it with weapon.txt
# "lightmove 1") without the game: which lights are the gun's, the place learned from still frames alone, the last move carried on, the transform the
# game is given, never two dots, its words, and the game's code at the hook in both builds' images (SKIP without them).
add_executable(lightmovetest tools/lightmovetest.cpp)
target_compile_definitions(lightmovetest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

# What's nearer than 6 cm of the held gun drawn in its own order (src/nearslab.h, header only, as src/nearslabrun.cpp runs it with weapon.txt
# "nearslab 1") without the game: the sums, and the two halves on a software graphics card (WARP) with the 24-bit depth: a screw behind a plate seen
# as before and hidden now, no crack at the plane, the world's depth untouched, and the ACOG's own mesh from 1 to 6 cm behind it against its true
# picture (docs/research/scope-nails.md; the mesh SKIPs without its dump).
add_executable(nearslabtest tools/nearslabtest.cpp)
target_compile_definitions(nearslabtest PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(nearslabtest PRIVATE d3d11 d3dcompiler)
