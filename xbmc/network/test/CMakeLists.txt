set(SOURCES TestDNSNameCache.cpp
            TestEventClient.cpp
            TestIpAddress.cpp
            TestNetwork.cpp
            TestNetworkFileItemClassify.cpp
            TestTCPServer.cpp
            TestWebSocket.cpp
            TestZeroconfBrowser.cpp)

if(TARGET ${APP_NAME_LC}::MicroHttpd)
  list(APPEND SOURCES TestWebServer.cpp)
endif()

if(TARGET ${APP_NAME_LC}::Plist)
  list(APPEND SOURCES TestAirPlayServer.cpp)
endif()

if(TARGET ${APP_NAME_LC}::Shairplay)
  list(APPEND SOURCES TestAirTunesServer.cpp)
endif()

if(ENABLE_OPTICAL)
  list(APPEND SOURCES TestCDDB.cpp)
endif()

core_add_test_library(network_test)
