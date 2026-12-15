# The port's layer, linked into wiiboot (-DWIIKIT_EXTRA=<root>/tools/smg2.cmake).
target_sources(wiiboot PRIVATE ${CMAKE_CURRENT_LIST_DIR}/smg2.cpp)
