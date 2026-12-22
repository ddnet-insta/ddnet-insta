option(SSH "Build the server with ssh remote console" OFF)

message(STATUS "******** ddnet-insta ********")

if(SSH)
  find_package(libssh)
endif()

message(STATUS "Dependencies:")
if(SSH)
  show_dependency_status("libssh" libssh)
endif()

if(NOT(libssh_FOUND) AND SSH)
  message(SEND_ERROR "You must install libssh to compile ${CMAKE_PROJECT_NAME}")
endif()

if(SSH)
  set(OUR_FLAGS_LINK ${OUR_FLAGS_LINK} ssh)
endif()

########################################################################
# DEPENDENCY COMPILATION
########################################################################

function(insta_patch_deps)
  set(DEPS ${DEPS} PARENT_SCOPE)
  set(TARGETS_DEP ${TARGETS_DEP} PARENT_SCOPE)

  if(SSH)
    set_src(DEP_UNICODE_WIDTH_SRC GLOB src/engine/external/unicode-width unicode_width.c unicode_width.h)
    add_library(unicode_width EXCLUDE_FROM_ALL OBJECT ${DEP_UNICODE_WIDTH_SRC})

    set(DEP_UNICODE_WIDTH $<TARGET_OBJECTS:unicode_width>)

    list(APPEND TARGETS_DEP unicode_width)
    list(APPEND DEPS ${DEP_UNICODE_WIDTH})
  endif()

  set(DEPS ${DEPS} PARENT_SCOPE)
  set(TARGETS_DEP ${TARGETS_DEP} PARENT_SCOPE)
endfunction()

########################################################################
# ACCOUNTS
########################################################################

function(generate_acc_table output_file script_parameter)
  add_custom_command(OUTPUT ${output_file}
    COMMAND ${Python3_EXECUTABLE} ddnet-insta/datasrc/codegen.py ${script_parameter}
      > "${PROJECT_BINARY_DIR}/${output_file}"
    DEPENDS
      # tidy-alphabetical-start
      ddnet-insta/datasrc/acc_tables/city.py
      ddnet-insta/datasrc/codegen.py
      ddnet-insta/datasrc/table.py
      # tidy-alphabetical-end
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
  )
endfunction()

file(MAKE_DIRECTORY "${PROJECT_BINARY_DIR}/src/generated/insta")
generate_acc_table("src/generated/insta/mode_account.h" "header")
generate_acc_table("src/generated/insta/mode_account.cpp" "source")

########################################################################
# SERVER & SHARED
########################################################################

function(insta_patch_engine)
    set_src(INSTA_ENGINE_INTERFACE GLOB src/insta/engine
      # tidy-alphabetical-start
      gameserver.h
      server.h
      # tidy-alphabetical-end
    )

    set_src(INSTA_ENGINE_SHARED GLOB_RECURSE src/insta/engine/shared
      # tidy-alphabetical-start
      _network.cpp
      config_variables_insta.h
      ssh_programs/logs.cpp
      ssh_programs/logs.h
      ssh_programs/program.cpp
      ssh_programs/program.h
      ssh_programs/scoreboard.cpp
      ssh_programs/scoreboard.h
      ssh_server.cpp
      ssh_server.h
      # tidy-alphabetical-end
    )

    set_src(INSTA_INCLUDES GLOB_RECURSE src/insta/includes
      # tidy-alphabetical-start
      character.h
      chat_commands.h
      engine/gameserver.h
      engine/server.h
      engine/server/server.h
      engine/shared/config_variables.h
      gamecontext.h
      gamecontroller.h
      player.h
      rcon_commands.h
      # tidy-alphabetical-end
    )

    set(ENGINE_INTERFACE ${ENGINE_INTERFACE} PARENT_SCOPE)
    list(APPEND ENGINE_INTERFACE ${INSTA_ENGINE_INTERFACE})
    set(ENGINE_INTERFACE ${ENGINE_INTERFACE} PARENT_SCOPE)

    set(ENGINE_SHARED ${ENGINE_SHARED} PARENT_SCOPE)
    list(APPEND ENGINE_SHARED ${INSTA_INCLUDES} ${INSTA_ENGINE_SHARED})
    set(ENGINE_SHARED ${ENGINE_SHARED} PARENT_SCOPE)
endfunction()

function(insta_patch_server)
    file(GLOB_RECURSE INSTA_EXTERNAL_GAMEMODES "src/external_gamemodes/*.cpp" "src/external_gamemodes/*.h")

    set_src(INSTA_SERVER GLOB_RECURSE src/insta/server
      # tidy-alphabetical-start
      account.cpp
      account.h
      antibob.cpp
      antibob.h
      chat_commands.cpp
      chat_commands.h
      column_template.h
      db/accounts.cpp
      db/accounts.h
      db/accounts_worker/accounts_worker.cpp
      db/accounts_worker/accounts_worker.h
      db/accounts_worker/chat_cmds.cpp
      db/accounts_worker/chat_cmds.h
      db/accounts_worker/rcon_cmds.cpp
      db/accounts_worker/rcon_cmds.h
      db/accounts_worker/table.cpp
      db/insta.cpp
      db/insta.h
      db/stats.cpp
      db/stats.h
      ddnet_db_utils/ddnet_db_utils.cpp
      ddnet_db_utils/ddnet_db_utils.h
      dead_spec_controller.cpp
      dead_spec_controller.h
      display_name.cpp
      display_name.h
      entities/character.cpp
      entities/character.h
      entities/ddnet_pvp/vanilla_pickup.cpp
      entities/ddnet_pvp/vanilla_pickup.h
      entities/ddnet_pvp/vanilla_projectile.cpp
      entities/ddnet_pvp/vanilla_projectile.h
      entities/flag.cpp
      entities/flag.h
      entities/foot/foot_pickup.cpp
      entities/foot/foot_pickup.h
      entities/foot/foot_projectile.cpp
      entities/foot/foot_projectile.h
      entities/text/laser.cpp
      entities/text/laser.h
      entities/text/projectile.cpp
      entities/text/projectile.h
      entities/text/text.cpp
      entities/text/text.h
      enums.cpp
      enums.h
      extra_columns.h
      gamecontext.cpp
      gamecontext.h
      gamecontext/bangcommands.cpp
      gamecontroller.cpp
      gamecontroller.h
      gamemodes/ball/base_foot.cpp
      gamemodes/ball/base_foot.h
      gamemodes/ball/foot/foot.cpp
      gamemodes/ball/foot/foot.h
      gamemodes/ball/foot/sql_columns.h
      gamemodes/base_pvp/base_pvp.cpp
      gamemodes/base_pvp/base_pvp.h
      gamemodes/base_pvp/chat.cpp
      gamemodes/city/city.cpp
      gamemodes/city/city.h
      gamemodes/ddrace/block/block.cpp
      gamemodes/ddrace/block/block.h
      gamemodes/ddrace/block/ltsblock.cpp
      gamemodes/ddrace/block/ltsblock.h
      gamemodes/ddrace/block/tblock.cpp
      gamemodes/ddrace/block/tblock.h
      gamemodes/insta_core/accounts.cpp
      gamemodes/insta_core/insta_core.cpp
      gamemodes/insta_core/insta_core.h
      gamemodes/instagib/base_fng.cpp
      gamemodes/instagib/base_fng.h
      gamemodes/instagib/base_instagib.cpp
      gamemodes/instagib/base_instagib.h
      gamemodes/instagib/bolofng/bolofng.cpp
      gamemodes/instagib/bolofng/bolofng.h
      gamemodes/instagib/bolofng/sql_columns.h
      gamemodes/instagib/boomfng/boomfng.cpp
      gamemodes/instagib/boomfng/boomfng.h
      gamemodes/instagib/boomfng/sql_columns.h
      gamemodes/instagib/ctf.cpp
      gamemodes/instagib/ctf.h
      gamemodes/instagib/fng/fng.cpp
      gamemodes/instagib/fng/fng.h
      gamemodes/instagib/fng/sql_columns.h
      gamemodes/instagib/gctf/gctf.cpp
      gamemodes/instagib/gctf/gctf.h
      gamemodes/instagib/gctf/sql_columns.h
      gamemodes/instagib/gdm/gdm.cpp
      gamemodes/instagib/gdm/gdm.h
      gamemodes/instagib/gtdm/gtdm.cpp
      gamemodes/instagib/gtdm/gtdm.h
      gamemodes/instagib/ictf/ictf.cpp
      gamemodes/instagib/ictf/ictf.h
      gamemodes/instagib/ictf/sql_columns.h
      gamemodes/instagib/idm/idm.cpp
      gamemodes/instagib/idm/idm.h
      gamemodes/instagib/idm/sql_columns.h
      gamemodes/instagib/itdm/itdm.cpp
      gamemodes/instagib/itdm/itdm.h
      gamemodes/instagib/solofng/solofng.cpp
      gamemodes/instagib/solofng/solofng.h
      gamemodes/instagib/solofng/sql_columns.h
      gamemodes/instagib/tdm.cpp
      gamemodes/instagib/tdm.h
      gamemodes/instagib/team_fng.cpp
      gamemodes/instagib/team_fng.h
      gamemodes/instagib/trainfng/trainfng.cpp
      gamemodes/instagib/trainfng/trainfng.h
      gamemodes/instagib/zcatch/colors.cpp
      gamemodes/instagib/zcatch/sql_columns.h
      gamemodes/instagib/zcatch/track_caught_time.cpp
      gamemodes/instagib/zcatch/zcatch.cpp
      gamemodes/instagib/zcatch/zcatch.h
      gamemodes/vanilla/base_ctf.cpp
      gamemodes/vanilla/base_ctf.h
      gamemodes/vanilla/base_vanilla.cpp
      gamemodes/vanilla/base_vanilla.h
      gamemodes/vanilla/bomb/bomb.cpp
      gamemodes/vanilla/bomb/bomb.h
      gamemodes/vanilla/bomb/sql_columns.h
      gamemodes/vanilla/ctf/ctf.cpp
      gamemodes/vanilla/ctf/ctf.h
      gamemodes/vanilla/ctf/sql_columns.h
      gamemodes/vanilla/dm/dm.cpp
      gamemodes/vanilla/dm/dm.h
      gamemodes/vanilla/dm/sql_columns.h
      gamemodes/vanilla/fly/fly.cpp
      gamemodes/vanilla/fly/fly.h
      gamemodes/vanilla/hide_and_seek/hide_and_seek.cpp
      gamemodes/vanilla/hide_and_seek/hide_and_seek.h
      gamemodes/vanilla/hide_and_seek/skills/skill.h
      gamemodes/vanilla/hide_and_seek/skills/skill.cpp
      gamemodes/vanilla/hide_and_seek/skills/skill_set.h
      gamemodes/vanilla/hide_and_seek/skills/skill_set.cpp
      gamemodes/vanilla/hide_and_seek/skills/server_skill.h
      gamemodes/vanilla/hide_and_seek/skills/server_skill.cpp
      gamemodes/vanilla/hide_and_seek/skills/skills.h
      gamemodes/vanilla/hide_and_seek/skills/skills.cpp
      gamemodes/vanilla/tsmash/tsmash.cpp
      gamemodes/vanilla/tsmash/tsmash.h
      ip_storage.cpp
      ip_storage.h
      password_hash.cpp
      password_hash.h
      persistent_client_data.h
      persistent_data.h
      player.cpp
      player.h
      protocol.h
      ratelimits.cpp
      ratelimits.h
      rcon_commands.cpp
      rcon_commands.h
      rcon_configs.cpp
      round_stats.cpp
      round_stats_ascii.cpp
      round_stats_csv.cpp
      round_stats_one_player.cpp
      round_stats_player.h
      skin_info_manager.cpp
      skin_info_manager.h
      sql_columns_all.h
      sql_stats_player.h
      strhelpers.cpp
      strhelpers.h
      structs.h
      version.h
      # tidy-alphabetical-end
    )

    set_src(INSTA_ENGINE_SERVER GLOB_RECURSE src/insta/engine/server
      # tidy-alphabetical-start
      server.cpp
      server.h
      # tidy-alphabetical-end
    )

    set(INSTA_GENERATED
      src/generated/insta/mode_account.h
      src/generated/insta/mode_account.cpp
    )

    set(GAME_SERVER ${GAME_SERVER} PARENT_SCOPE)
    list(APPEND GAME_SERVER ${INSTA_EXTERNAL_GAMEMODES} ${INSTA_SERVER} ${INSTA_GENERATED})
    set(GAME_SERVER ${GAME_SERVER} PARENT_SCOPE)

    set(ENGINE_SERVER_WITHOUT_MAIN ${ENGINE_SERVER_WITHOUT_MAIN} PARENT_SCOPE)
    list(APPEND ENGINE_SERVER_WITHOUT_MAIN ${INSTA_ENGINE_SERVER})
    set(ENGINE_SERVER_WITHOUT_MAIN ${ENGINE_SERVER_WITHOUT_MAIN} PARENT_SCOPE)
endfunction()
