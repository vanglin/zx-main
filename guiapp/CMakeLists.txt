cmake_minimum_required(VERSION 3.21)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# fix No known features for CXX compiler
set(CMAKE_CXX_COMPILE_FEATURES
    cxx_aggregate_default_initializers
    cxx_alias_templates
    cxx_alignas
    cxx_alignof
    cxx_attributes
    cxx_auto_type
    cxx_binary_literals
    cxx_constexpr
    cxx_decltype
    cxx_decltype_auto
    cxx_default_function_template_args
    cxx_defaulted_functions
    cxx_defaulted_move_initializers
    cxx_delegating_constructors
    cxx_deleted_functions
    cxx_digit_separators
    cxx_enum_forward_declarations
    cxx_explicit_conversions
    cxx_extended_friend_declarations
    cxx_extern_templates
    cxx_final
    cxx_func_identifier
    cxx_generalized_initializers
    cxx_goto_statements
    cxx_inheriting_constructors
    cxx_inline_namespaces
    cxx_lambdas
    cxx_local_type_template_args
    cxx_long_long_type
    cxx_noexcept
    cxx_nonstatic_member_init
    cxx_nullptr
    cxx_override
    cxx_range_for
    cxx_raw_string_literals
    cxx_reference_qualified_functions
    cxx_return_type_deduction
    cxx_right_angle_brackets
    cxx_rvalue_references
    cxx_sizeof_member
    cxx_static_assert
    cxx_strong_enums
    cxx_template_template_parameters
    cxx_thread_local
    cxx_trailing_return_types
    cxx_unicode_literals
    cxx_uniform_initialization
    cxx_unrestricted_unions
    cxx_user_literals
    cxx_variable_templates
    cxx_variadic_macros
    cxx_variadic_templates
    cxx_std_11
    cxx_std_14
    cxx_std_17  # 匹配你的 C++17 要求
    cxx_std_20
)

project(guiapp LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.10 REQUIRED COMPONENTS Core Gui Qml Quick WaylandClient WaylandCompositor Multimedia)

# libcamera dependency (via pkg-config)
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBCAMERA REQUIRED libcamera)

qt_add_executable(guiapp
    src/main.cpp
    src/pageSource.hpp
    src/pageDataList.hpp
    src/pageDataList.cpp
    src/customQml/libCameraQml.hpp
    src/customQml/libCameraQml.cpp
    resource/resource.qrc
)

# QML,js outside the binary due to easy debugging!!!
# compile QML,js files into the binary
# qt_add_qml_module(guiapp
#     URI UI
#     VERSION 1.0
#     QML_FILES
#         ui/qml/main.qml
#         ui/qml/BaseComponent/MyText.qml
#     RESOURCES
#         ui/Theme/color.js
#         ui/Theme/size.js
# )

target_link_libraries(guiapp PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::WaylandClient
    Qt6::WaylandCompositor
    Qt6::Multimedia
    ${LIBCAMERA_LIBRARIES}
)

target_include_directories(guiapp PRIVATE ${LIBCAMERA_INCLUDE_DIRS})
target_compile_options(guiapp PRIVATE ${LIBCAMERA_CFLAGS_OTHER})
