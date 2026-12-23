add_executable(WaveRoom main.cpp)
target_link_libraries(WaveRoom PRIVATE uiutils::uiutils)
add_custom_command(TARGET WaveRoom POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/audio" "$<TARGET_FILE_DIR:WaveRoom>/waveroom_audio")
install(TARGETS WaveRoom RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY audio/ DESTINATION ${CMAKE_INSTALL_BINDIR}/waveroom_audio)
