include(FetchContent)

set(LIB_NAME "imgui")
message(STATUS "Setting up ${LIB_NAME}")

FetchContent_Declare(
    ${LIB_NAME}
    GIT_REPOSITORY https://github.com/ocornut/imgui
    GIT_TAG 725d185a31f860b74014aba167aa69003d12c01a
    GIT_PROGRESS TRUE
)
FetchContent_MakeAvailable(${LIB_NAME})

file(GLOB SRC_IMGUI
    "${imgui_SOURCE_DIR}/*.cpp"
    "${imgui_SOURCE_DIR}/*.h"
    "${imgui_SOURCE_DIR}/backends/imgui_impl_win32.*"
    "${imgui_SOURCE_DIR}/backends/imgui_impl_dx12.*"
    "${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.*"
)

source_group(TREE ${imgui_SOURCE_DIR} PREFIX "imgui" FILES ${SRC_IMGUI})
# These built-in strings have no ImGuiLocKey in the pinned version.
# Compile localized copies without modifying the fetched checkout.
foreach(unit IN ITEMS imgui_widgets imgui_tables)
    set(original "${imgui_SOURCE_DIR}/${unit}.cpp")
    set(localized "${CMAKE_CURRENT_BINARY_DIR}/${unit}_zh.cpp")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${original}")
    file(READ "${original}" contents)
    string(PREPEND contents "namespace YimMenu { namespace I18n { const char* Text(const char*); } }\n")
    string(REPLACE "Text(\"Current\")" "TextUnformatted(YimMenu::I18n::Text(\"Current color\"))" contents "${contents}")
    string(REPLACE "Text(\"Original\")" "TextUnformatted(YimMenu::I18n::Text(\"Original color\"))" contents "${contents}")
    foreach(label IN ITEMS "Copy as.." "Alpha Bar" "Hex" "Sort in Ascending Order" "Sort in Descending Order")
        string(REPLACE "\"${label}\"" "YimMenu::I18n::Text(\"${label}\")" contents "${contents}")
    endforeach()
    file(CONFIGURE OUTPUT "${localized}" CONTENT "${contents}" @ONLY)
    list(REMOVE_ITEM SRC_IMGUI "${original}")
    list(APPEND SRC_IMGUI "${localized}")
endforeach()

add_library(imgui STATIC ${SRC_IMGUI})
if(MSVC)
    target_compile_options(imgui PRIVATE /utf-8)
endif()
target_include_directories(imgui PRIVATE
    "${imgui_SOURCE_DIR}"
    "${imgui_SOURCE_DIR}/backends"
    "${imgui_SOURCE_DIR}/misc/cpp"
)