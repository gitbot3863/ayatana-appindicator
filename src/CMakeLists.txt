# ayatana-application-service.xml.h
# ayatana-application-service.xml.c

add_custom_command (
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ayatana-application-service-xml.h" "${CMAKE_CURRENT_BINARY_DIR}/ayatana-application-service-xml.c"
    COMMAND ${GDBUS_CODEGEN} --interface-info-header --output "${CMAKE_CURRENT_BINARY_DIR}/ayatana-application-service-xml.h" "${CMAKE_CURRENT_SOURCE_DIR}/ayatana-application-service.xml"
    COMMAND ${GDBUS_CODEGEN} --interface-info-body --output "${CMAKE_CURRENT_BINARY_DIR}/ayatana-application-service-xml.c" "${CMAKE_CURRENT_SOURCE_DIR}/ayatana-application-service.xml"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/ayatana-application-service.xml"
    VERBATIM
)

# ayatana-notification-watcher-xml.h
# ayatana-notification-watcher-xml.c

add_custom_command (
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/ayatana-notification-watcher-xml.h" "${CMAKE_CURRENT_BINARY_DIR}/ayatana-notification-watcher-xml.c"
    COMMAND ${GDBUS_CODEGEN} --interface-info-header --output "${CMAKE_CURRENT_BINARY_DIR}/ayatana-notification-watcher-xml.h" "${CMAKE_CURRENT_SOURCE_DIR}/ayatana-notification-watcher.xml"
    COMMAND ${GDBUS_CODEGEN} --interface-info-body --output "${CMAKE_CURRENT_BINARY_DIR}/ayatana-notification-watcher-xml.c" "${CMAKE_CURRENT_SOURCE_DIR}/ayatana-notification-watcher.xml"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/ayatana-notification-watcher.xml"
    VERBATIM
)

# libayatana-application.so

set (SOURCES
    dbusmenu.c
    ayatana-application-service-xml.h
    ayatana-application-service-xml.c
    indicator-application.c
)

add_library (ayatana-application SHARED ${SOURCES})
target_compile_definitions (ayatana-application PUBLIC G_LOG_DOMAIN="libayatana-application")
target_include_directories (ayatana-application PUBLIC ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries (ayatana-application PRIVATE PkgConfig::PROJECT_LIB)
pkg_get_variable (INDICATORDIR ayatana-indicator3-0.4 indicatordir)
install (FILES "${CMAKE_CURRENT_BINARY_DIR}/libayatana-application.so" DESTINATION "${INDICATORDIR}")

# ayatana-appindicator

set (SOURCES
    application-service-appstore.c
    application-service-watcher.c
    ayatana-application-service-xml.h
    ayatana-application-service-xml.c
    ayatana-notification-watcher-xml.h
    ayatana-notification-watcher-xml.c
    application-service.c
)

add_executable (${CMAKE_PROJECT_NAME} ${SOURCES})
target_compile_definitions (${CMAKE_PROJECT_NAME} PRIVATE G_LOG_DOMAIN="${CMAKE_PROJECT_NAME}")
target_include_directories (${CMAKE_PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries (${CMAKE_PROJECT_NAME} PRIVATE PkgConfig::PROJECT_BIN)
install (TARGETS ${CMAKE_PROJECT_NAME} RUNTIME DESTINATION "${CMAKE_INSTALL_FULL_BINDIR}")
