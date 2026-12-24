cmake_minimum_required(VERSION 3.16)
project(redcat C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

add_compile_options(-Wall -Wextra -Wno-unused-parameter)

# Format core: no SDL, so it can be tested headless.
add_library(rccore STATIC
  src/anims_tab.c
  src/archive.c
  src/gfx8.c
  src/race.c
  src/reken.c
  src/menu.c
  src/podium.c
  src/smd.c
  src/highscore.c
  src/audio.c
  src/rrrmenu_anims_tab.c
  src/reken_screen.c
  src/menu_anims_tab.c
  src/smacker.c
)
target_include_directories(rccore PUBLIC src)
target_link_libraries(rccore PUBLIC m)

add_executable(rc_dump src/rc_dump.c)
target_link_libraries(rc_dump PRIVATE rccore)

add_executable(race_sim src/race_sim.c)
target_link_libraries(race_sim PRIVATE rccore)

add_executable(reken_sim src/reken_sim.c)
target_link_libraries(reken_sim PRIVATE rccore)

# The viewer needs SDL2; skip it (with a note) when it is missing so the core
# and rc_dump still build.
find_package(SDL2 QUIET)
if(SDL2_FOUND)
  add_executable(rcview
    src/main.c
  )
  target_include_directories(rcview PRIVATE ${SDL2_INCLUDE_DIRS})
  target_link_libraries(rcview PRIVATE rccore ${SDL2_LIBRARIES})

  add_executable(redcat
    src/game.c
  )
  target_include_directories(redcat PRIVATE ${SDL2_INCLUDE_DIRS})
  target_link_libraries(redcat PRIVATE rccore ${SDL2_LIBRARIES})

  # REKEN.EXE from the original source: src/ as it is, on orig/'s stand-in for DOS and the PC.
  set(RC_SRC ${CMAKE_CURRENT_SOURCE_DIR}/../src)
  set(REKEN_ORIGINAL
    ${RC_SRC}/reken/main.c ${RC_SRC}/reken/infio.c ${RC_SRC}/reken/gfx.c
    ${RC_SRC}/reken/module1.c ${RC_SRC}/reken/module2.c ${RC_SRC}/reken/module3.c
    ${RC_SRC}/reken/module4.c ${RC_SRC}/reken/menuanim.c ${RC_SRC}/reken/logic.c
    ${RC_SRC}/reken/somdata.c ${RC_SRC}/reken/invoer.c
    ${RC_SRC}/lib/beep.c ${RC_SRC}/lib/dma6.c ${RC_SRC}/lib/easy.c ${RC_SRC}/lib/fileio.c
    ${RC_SRC}/lib/filepath.c ${RC_SRC}/lib/int9v2.c ${RC_SRC}/lib/mouse.c ${RC_SRC}/lib/pal.c
    ${RC_SRC}/lib/rcascii.c ${RC_SRC}/lib/rcbutton.c ${RC_SRC}/lib/rcimgret.c
    ${RC_SRC}/lib/rcobj.c ${RC_SRC}/lib/rcpcx.c ${RC_SRC}/lib/rctools.c
    ${RC_SRC}/lib/sfileio.c ${RC_SRC}/lib/sndbuf.c ${RC_SRC}/lib/stdlib.c
  )
  # char is unsigned in Watcom C, and the matched code leans on 1996's rules throughout
  set(RC_ORIGINAL_OPTIONS
    "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/orig/watcom.h" -std=gnu89 -funsigned-char
    -fno-strict-aliasing -fwrapv -fno-builtin -U_FORTIFY_SOURCE -w -Wno-int-conversion
    -Wno-incompatible-pointer-types)
  add_library(reken_original OBJECT ${REKEN_ORIGINAL} orig/asm.c)
  target_include_directories(reken_original PRIVATE orig/include orig ${RC_SRC}/reken)
  target_compile_definitions(reken_original PRIVATE REKEN main=reken_main)
  target_compile_options(reken_original PRIVATE ${RC_ORIGINAL_OPTIONS})
  set_source_files_properties(${RC_SRC}/lib/dma6.c ${RC_SRC}/lib/int9v2.c
    PROPERTIES COMPILE_DEFINITIONS RC_HARDWARE)
  add_executable(reken orig/main.c orig/dospc.c orig/dosfile.c $<TARGET_OBJECTS:reken_original>)
  target_compile_definitions(reken PRIVATE ORIGINAL_NAME="REKEN" ORIGINAL_MAIN=reken_main ORIGINAL_RETURNS=void)
  target_include_directories(reken PRIVATE orig ${SDL2_INCLUDE_DIRS})
  target_link_libraries(reken PRIVATE ${SDL2_LIBRARIES})

  # RRRMENU.EXE, the menu, the same way. smacker.c's palette is rcpcx.c's under another name.
  set(RRRMENU_ORIGINAL
    ${RC_SRC}/rrrmenu/main.c ${RC_SRC}/rrrmenu/menu.c ${RC_SRC}/rrrmenu/menuanim.c
    ${RC_SRC}/rrrmenu/infio.c ${RC_SRC}/rrrmenu/rapport.c ${RC_SRC}/rrrmenu/somdata.c
    ${RC_SRC}/rrrmenu/naam.c ${RC_SRC}/rrrmenu/hiscore.c
    ${RC_SRC}/lib/form/cl2.c ${RC_SRC}/lib/form/fm2.c ${RC_SRC}/lib/form/stredit.c
    ${RC_SRC}/lib/beep.c ${RC_SRC}/lib/dma6.c ${RC_SRC}/lib/easy.c ${RC_SRC}/lib/fileio.c
    ${RC_SRC}/lib/filepath.c ${RC_SRC}/lib/int9v2.c ${RC_SRC}/lib/mouse.c ${RC_SRC}/lib/pal.c
    ${RC_SRC}/lib/rcascii.c ${RC_SRC}/lib/rcbutton.c ${RC_SRC}/lib/rcimgret.c
    ${RC_SRC}/lib/rcobj.c ${RC_SRC}/lib/rcpcx.c ${RC_SRC}/lib/rctools.c
    ${RC_SRC}/lib/sfileio.c ${RC_SRC}/lib/smacker.c ${RC_SRC}/lib/sndbuf.c ${RC_SRC}/lib/stdlib.c
  )
  add_library(rrrmenu_original OBJECT ${RRRMENU_ORIGINAL} orig/asm.c orig/rrrmenu_data.c)
  target_include_directories(rrrmenu_original PRIVATE orig/include orig ${RC_SRC}/rrrmenu ${RC_SRC}/lib/form)
  target_compile_definitions(rrrmenu_original PRIVATE REKEN RRRMENU main=rrrmenu_main)
  target_compile_options(rrrmenu_original PRIVATE ${RC_ORIGINAL_OPTIONS})
  set_source_files_properties(${RC_SRC}/lib/smacker.c PROPERTIES COMPILE_DEFINITIONS palette=xvga_lib_pal)
  # rctools.c has these two as well
  set_source_files_properties(${RC_SRC}/lib/form/fm2.c PROPERTIES COMPILE_DEFINITIONS
    "calc_word_length=fm_word_length;calc_space_length=fm_space_length")
  add_executable(rrrmenu orig/main.c orig/dospc.c orig/dosfile.c orig/smack.c src/smacker.c
    $<TARGET_OBJECTS:rrrmenu_original>)
  target_compile_definitions(rrrmenu PRIVATE ORIGINAL_NAME="RRRMENU" ORIGINAL_MAIN=rrrmenu_main ORIGINAL_RETURNS=int)
  target_include_directories(rrrmenu PRIVATE orig ${SDL2_INCLUDE_DIRS})
  target_link_libraries(rrrmenu PRIVATE ${SDL2_LIBRARIES} m)

  # INTRO.EXE, the film before the menu, the same way
  set(INTRO_ORIGINAL
    ${RC_SRC}/intro/main.c
    ${RC_SRC}/lib/beep.c ${RC_SRC}/lib/dma6.c ${RC_SRC}/lib/easy.c ${RC_SRC}/lib/fileio.c
    ${RC_SRC}/lib/filepath.c ${RC_SRC}/lib/int9v2.c ${RC_SRC}/lib/mouse.c ${RC_SRC}/lib/pal.c
    ${RC_SRC}/lib/rcascii.c ${RC_SRC}/lib/rcbutton.c ${RC_SRC}/lib/rcimgret.c
    ${RC_SRC}/lib/rcobj.c ${RC_SRC}/lib/rcpcx.c ${RC_SRC}/lib/rctools.c
    ${RC_SRC}/lib/sfileio.c ${RC_SRC}/lib/smacker.c ${RC_SRC}/lib/sndbuf.c ${RC_SRC}/lib/stdlib.c
  )
  add_library(intro_original OBJECT ${INTRO_ORIGINAL} orig/asm.c orig/intro_data.c)
  target_include_directories(intro_original PRIVATE orig/include orig ${RC_SRC}/intro)
  target_compile_definitions(intro_original PRIVATE REKEN INTRO main=intro_main)
  target_compile_options(intro_original PRIVATE ${RC_ORIGINAL_OPTIONS})
  add_executable(intro orig/main.c orig/dospc.c orig/dosfile.c orig/smack.c src/smacker.c
    $<TARGET_OBJECTS:intro_original>)
  target_compile_definitions(intro PRIVATE ORIGINAL_NAME="INTRO" ORIGINAL_MAIN=intro_main ORIGINAL_RETURNS=int)
  target_include_directories(intro PRIVATE orig ${SDL2_INCLUDE_DIRS})
  target_link_libraries(intro PRIVATE ${SDL2_LIBRARIES} m)

  # RRR.EXE, the race, the same way
  set(RRR_ORIGINAL
    ${RC_SRC}/main.c ${RC_SRC}/ai.c ${RC_SRC}/bull.c ${RC_SRC}/crashbull.c ${RC_SRC}/crashmuis.c
    ${RC_SRC}/drive.c ${RC_SRC}/guard.c ${RC_SRC}/heap.c ${RC_SRC}/hiscore.c ${RC_SRC}/hud.c
    ${RC_SRC}/init.c ${RC_SRC}/map.c ${RC_SRC}/muis.c ${RC_SRC}/new2io.c ${RC_SRC}/objects.c
    ${RC_SRC}/order.c ${RC_SRC}/raceanim.c ${RC_SRC}/racer.c ${RC_SRC}/rrr.c ${RC_SRC}/rrrio.c
    ${RC_SRC}/shade.c ${RC_SRC}/shadeobj.c ${RC_SRC}/shadeobj2.c ${RC_SRC}/tick.c
    ${RC_SRC}/lib/beep.c ${RC_SRC}/lib/dma6.c ${RC_SRC}/lib/easy.c ${RC_SRC}/lib/fileio.c
    ${RC_SRC}/lib/filepath.c ${RC_SRC}/lib/int9v2.c ${RC_SRC}/lib/mouse.c ${RC_SRC}/lib/pal.c
    ${RC_SRC}/lib/rcascii.c ${RC_SRC}/lib/rcbutton.c ${RC_SRC}/lib/rcimgret.c
    ${RC_SRC}/lib/rcobj.c ${RC_SRC}/lib/rcpcx.c ${RC_SRC}/lib/rctools.c
    ${RC_SRC}/lib/sfileio.c ${RC_SRC}/lib/smacker.c ${RC_SRC}/lib/sndbuf.c ${RC_SRC}/lib/stdlib.c
  )
  add_library(rrr_original OBJECT ${RRR_ORIGINAL} orig/asm.c orig/rrr_data.c)
  target_include_directories(rrr_original PRIVATE orig/include orig ${RC_SRC})
  # here smacker.c's palette has its own name
  target_compile_definitions(rrr_original PRIVATE main=rrr_main xvga_lib_pal=palette)
  target_compile_options(rrr_original PRIVATE ${RC_ORIGINAL_OPTIONS})
  add_executable(rrr orig/main.c orig/dospc.c orig/dosfile.c orig/smack.c src/smacker.c
    $<TARGET_OBJECTS:rrr_original>)
  target_compile_definitions(rrr PRIVATE ORIGINAL_NAME="RRR" ORIGINAL_MAIN=rrr_main ORIGINAL_RETURNS=int
    ORIGINAL_FPS=30)
  target_include_directories(rrr PRIVATE orig ${SDL2_INCLUDE_DIRS})
  target_link_libraries(rrr PRIVATE ${SDL2_LIBRARIES} m)

  # The race with a log of all it does, for tools/check_race.py
  add_library(race_trace_log OBJECT EXCLUDE_FROM_ALL orig/race_trace.c)
  target_include_directories(race_trace_log PRIVATE orig/include orig ${RC_SRC})
  target_compile_options(race_trace_log PRIVATE ${RC_ORIGINAL_OPTIONS})
  add_executable(race_trace EXCLUDE_FROM_ALL orig/main.c orig/dospc.c orig/dosfile.c orig/smack.c src/smacker.c
    $<TARGET_OBJECTS:race_trace_log> $<TARGET_OBJECTS:rrr_original>)
  target_compile_definitions(race_trace PRIVATE ORIGINAL_NAME="RRR" ORIGINAL_MAIN=rrr_main ORIGINAL_RETURNS=int)
  target_include_directories(race_trace PRIVATE orig ${SDL2_INCLUDE_DIRS})
  foreach(f malloc fg_vbpaste fg_setdacs main_sound_init play_sound_fx dos_track_busyp stop_track_fx
      buffer_play_smack_sound_xy dos_exit)
    target_link_options(race_trace PRIVATE -Wl,--wrap=${f})
  endforeach()
  target_link_libraries(race_trace PRIVATE ${SDL2_LIBRARIES} m)

  # MOTOR.EXE: runs the programs one after the other
  add_executable(motor orig/motor.c)
  target_include_directories(motor PRIVATE ${SDL2_INCLUDE_DIRS})
  target_link_libraries(motor PRIVATE ${SDL2_LIBRARIES})
  add_dependencies(motor intro reken rrr rrrmenu)

  # Its sum generators alone, for tools/check_reken.py; the rest of what they name is never called
  add_library(reken_gen_modules OBJECT
    ${RC_SRC}/reken/module1.c ${RC_SRC}/reken/module2.c ${RC_SRC}/reken/module3.c
    ${RC_SRC}/reken/module4.c ${RC_SRC}/reken/logic.c)
  target_include_directories(reken_gen_modules PRIVATE orig/include orig ${RC_SRC}/reken)
  target_compile_definitions(reken_gen_modules PRIVATE REKEN)
  target_compile_options(reken_gen_modules PRIVATE ${RC_ORIGINAL_OPTIONS}
    "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/orig/reken_gen.h")
  add_executable(reken_gen EXCLUDE_FROM_ALL orig/reken_gen.c $<TARGET_OBJECTS:reken_gen_modules>)
  target_link_options(reken_gen PRIVATE -no-pie -Wl,--unresolved-symbols=ignore-all)
else()
  message(STATUS "SDL2 not found: building rccore and rc_dump only")
endif()
