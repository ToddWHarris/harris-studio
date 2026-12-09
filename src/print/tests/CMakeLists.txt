# PROTOTYPE, not verified: unit tests for the print plan (finale-top5 branch)
set(MODULE_TEST print_test)

set(MODULE_TEST_SRC
    ${CMAKE_CURRENT_LIST_DIR}/printplan_tests.cpp
    ${CMAKE_CURRENT_LIST_DIR}/../internal/printplan.cpp
)

set(MODULE_TEST_INCLUDE
    ${CMAKE_CURRENT_LIST_DIR}/..
)

set(MODULE_TEST_LINK
)

include(SetupGTest)
