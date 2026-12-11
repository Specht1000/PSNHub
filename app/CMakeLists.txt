# Keep QML import scanning scoped to application sources, outside local SDKs.
qt_add_executable(SpechtHub main.cpp DashboardController.cpp DashboardController.h Profile.cpp Profile.h Stats.cpp Stats.h
    DeviceSystem.cpp DeviceSystem.h GuideParser.cpp GuideParser.h ConfigServer.cpp ConfigServer.h SpotifyClient.cpp SpotifyClient.h
    ControllerLink.cpp ControllerLink.h InputModeFilter.h BatteryMonitor.cpp BatteryMonitor.h)
qt_add_resources(SpechtHub "interface" PREFIX "/" BASE "${PROJECT_SOURCE_DIR}"
    FILES "${PROJECT_SOURCE_DIR}/spechthub/qml/Main.qml" "${PROJECT_SOURCE_DIR}/spechthub/web/index.html")
target_link_libraries(SpechtHub PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Network Qt6::SerialPort)
target_compile_definitions(SpechtHub PRIVATE SPECHTHUB_SOURCE_DIR="${PROJECT_SOURCE_DIR}" SPECHTHUB_VERSION="${PROJECT_VERSION}")
# Installer used by over-the-air updates on the device (Linux).
configure_file("${PROJECT_SOURCE_DIR}/scripts/apply-update.sh" "${CMAKE_BINARY_DIR}/apply-update.sh" COPYONLY)
