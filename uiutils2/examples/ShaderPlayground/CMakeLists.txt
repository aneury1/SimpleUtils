add_executable(ShaderPlayground main.cpp)
target_link_libraries(ShaderPlayground PRIVATE uiutils::uiutils)
install(TARGETS ShaderPlayground RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
