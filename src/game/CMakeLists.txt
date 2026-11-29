if (PBEM)
  add_definitions(-DALLOW_PBEM=1)
endif (PBEM)

# Silence some warnings on MSVC
if (MSVC)
  add_definitions(-D_CRT_SECURE_NO_DEPRECATE)
  add_compile_options(/Zc:preprocessor) # fix MSVC variadic macros
else (MSVC)
  # add_definitions(-Werror=format -Werror=format-security)
endif (MSVC)

set(game_sources
  admin.cpp
  aimast.cpp
  aimis.cpp
  aipur.cpp
  autoplay.cpp
  ast0.cpp
  ast1.cpp
  ast2.cpp
  ast3.cpp
  ast4.cpp
  ast_mod.cpp
  astros.cpp
  budget.cpp
  bzanim.cpp
  crash.cpp
  crew.cpp
  downgrader.cpp
  draw.cpp
  endgame.cpp
  endianness.cpp
  file.cpp
  filesystem.cpp
  fireworks.cpp
  fortify_workaround.cpp
  fs.cpp
  futbub.cpp
  future.cpp
  gamedata.cpp
  game_main.cpp
  gr.cpp
  hardef.cpp
  hardware.cpp
  hardware_catalog.cpp
  hardware_images.cpp
  hardware_buttons.cpp
  intel.cpp
  intro.cpp
  legacy.cpp
  log4c.cpp
  log_default.cpp
  logging.cpp
  mc.cpp
  mc2.cpp
  mis_c.cpp
  mis_d.cpp
  mission_template.cpp
  mis_m.cpp
  mission_util.cpp
  mmfile.cpp
  museum.cpp
  newmis.cpp
  news.cpp
  news_sup.cpp
  news_suq.cpp
  options.cpp
  pace.cpp
  pbm.cpp
  place.cpp
  port.cpp
  prefs.cpp
  prest.cpp
  radar.cpp
  randomize.cpp
  scenario.cpp
  rdplex.cpp
  records.cpp
  replay.cpp
  review.cpp
  roster.cpp
  roster_group.cpp
  roster_entry.cpp
  rush.cpp
  settings.cpp
  spot.cpp
  start.cpp
  state_utils.cpp
  utils.cpp
  vab.cpp
  vehicle.cpp
  sdlhelper.cpp
  timeline.cpp
  )

# Files related only to UI
set (ui_sources
  )

find_package(Ogg REQUIRED)
find_package(unofficial-theora REQUIRED) # name from vcpkg ports
find_package(Vorbis REQUIRED)
find_package(jsoncpp REQUIRED)
include(FixJsonCppTargets)
find_package(cereal REQUIRED)
find_package(Boost CONFIG REQUIRED)
find_package(ZLIB REQUIRED)

# vcpkg only works with CONFIG
find_package(PhysFS CONFIG QUIET)
set(physfs_library "PhysFS::PhysFS-static")
if (NOT PhysFS_FOUND)
  # CMake module FindPhysFS only works without CONFIG
  find_package(PhysFS REQUIRED)
  set(physfs_library ${PHYSFS_LIBRARY})
endif()

set(game_libraries
  Ogg::ogg
  Vorbis::vorbis
  unofficial::theora::theoradec
  JsonCpp::JsonCpp
  "$<IF:$<TARGET_EXISTS:PhysFS::PhysFS>,PhysFS::PhysFS,${physfs_library}>"
  ZLIB::ZLIB
  raceintospace_display
  )

# Defer to the platform-specific CMakeLists for building the actual game target
if (APPLE)
  include(platform_macosx/platform.cmake)
elseif (WINDOWS)
  include(platform_windows/platform.cmake)
else()
  include(platform_misc/platform.cmake)
endif()

# Run this after the platform includes so ${game_sources} will be
# populated with platform-specific files.
# Not using (file GLOB ...) because CMake documentation recommends
# against it (https://cmake.org/cmake/help/v3.14/command/file.html)
if(BUILD_TESTING)
  set(test_dir ${PROJECT_SOURCE_DIR}/test)
  set(test_sources
    ${test_dir}/music_none.cpp
    ${test_dir}/game/mission_test.cpp
    ${test_dir}/game/mission_predicates_test.cpp
    ${test_dir}/game/mission_step_chain_test.cpp
    ${test_dir}/game/downgrade_test.cpp
    ${test_dir}/game/roster_test.cpp
    ${test_dir}/game/serialize_test.cpp
    ${test_dir}/game/hardware_test.cpp
    ${test_dir}/game/hardware_catalog_test.cpp
    ${test_dir}/game/hardware_images_test.cpp
    ${test_dir}/game/golden_test.cpp
    ${test_dir}/game/crisis_test.cpp
    ${test_dir}/game/timeline_test.cpp
    ${test_dir}/game/scenario_test.cpp
    ${test_dir}/game/historical_test.cpp
    ${test_dir}/game/news_events_test.cpp
    ${test_dir}/game/autoplay_test.cpp
    ${test_dir}/game/extra_hardware_test.cpp
    ${test_dir}/game/extra_crew_test.cpp
    ${test_dir}/game/mission_template_test.cpp
    ${test_dir}/game/x15_test.cpp
    )

  add_executable(game_test ${test_dir}/test_main.cpp ${test_sources} ${game_sources})
  target_include_directories(game_test PRIVATE "${PROJECT_SOURCE_DIR}/src/game")
  target_compile_definitions(game_test PRIVATE
    BOOST_TEST_NO_LIB
    BOOST_TEST_INCLUDED
    TEST_DATADIR="${PROJECT_SOURCE_DIR}/data"
    TEST_GOLDEN_DIR="${PROJECT_SOURCE_DIR}/test/data/golden"
  )
  target_link_libraries(game_test ${game_libraries} Boost::headers)
  add_test(
    NAME game_test
    COMMAND game_test --catch_system_errors=yes
    )

  # Short autoplay smoke run (2 AI vs. AI games, headless, < 2 minutes).
  # Needs the game binary to be built: cmake --build <dir> && ctest -R autoplay
  # (see doc/fork/autoplay.md).
  if(TARGET raceintospace AND NOT WINDOWS)
    add_test(
      NAME autoplay_smoke
      COMMAND "${PROJECT_SOURCE_DIR}/tools/autoplay.sh" --smoke --no-build
              --binary "$<TARGET_FILE:raceintospace>"
              --results "${CMAKE_BINARY_DIR}/autoplay-smoke"
              --timeout 90
      )
    set_tests_properties(autoplay_smoke PROPERTIES TIMEOUT 110)
  endif()
endif()
