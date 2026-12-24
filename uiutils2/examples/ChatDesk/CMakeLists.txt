add_executable(ChatDesk main.cpp)
target_link_libraries(ChatDesk PRIVATE uiutils::uiutils)
install(TARGETS ChatDesk RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
