add_executable(ComposeCounter main.cpp)
target_link_libraries(ComposeCounter PRIVATE uiutils::uiutils)
install(TARGETS ComposeCounter RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
