# LICENSE

install (FILES "${CMAKE_SOURCE_DIR}/LICENSE" DESTINATION "${CMAKE_INSTALL_FULL_DATADIR}/licenses/${CMAKE_PROJECT_NAME}")

# ayatana-appindicator.desktop

configure_file ("${CMAKE_CURRENT_SOURCE_DIR}/ayatana-appindicator.desktop.in" "${CMAKE_CURRENT_BINARY_DIR}/ayatana-appindicator.desktop" @ONLY)
install (FILES "${CMAKE_CURRENT_BINARY_DIR}/ayatana-appindicator.desktop" DESTINATION "${CMAKE_INSTALL_FULL_SYSCONFDIR}/xdg/autostart")

# org.ayatana.appindicator.gschema.xml

find_package (GSettings REQUIRED)
add_schema ("org.ayatana.appindicator.gschema.xml")
