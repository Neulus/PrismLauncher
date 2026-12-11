# SPDX-License-Identifier: GPL-3.0-only
#
# Generates the Prism monoline icon themes from the shared glyph sources in ./glyphs.
#
# Each variant replaces these placeholders in the glyphs:
#   currentColor -> PRIMARY, #ACCENT -> ACCENT, #DANGER -> DANGER, #WARNING -> WARNING

set(_PRISM_GLYPH_DIR "${CMAKE_CURRENT_LIST_DIR}/glyphs")

# Writes CONTENT to PATH only when it differs, so unchanged files keep their timestamps and rcc doesn't rerun for them.
function(_prism_write_if_different path content)
    if(EXISTS "${path}")
        file(READ "${path}" _old)
        if("${_old}" STREQUAL "${content}")
            return()
        endif()
    endif()
    file(WRITE "${path}" "${content}")
endfunction()

# prism_generate_icon_theme(VARIANT <id> PRIMARY <color> ACCENT <color> DANGER <color> WARNING <color>
#                           DISPLAY_NAME <name> OUT_QRC_VAR <var>)
# Generates ${CMAKE_CURRENT_BINARY_DIR}/resources/<id>/{index.theme,<id>.qrc,scalable/*.svg} and stores the
# absolute .qrc path in <var>. The .qrc uses the ":/icons/<id>" prefix.
function(prism_generate_icon_theme)
    cmake_parse_arguments(PARSE_ARGV 0 ARG "" "VARIANT;PRIMARY;ACCENT;DANGER;WARNING;DISPLAY_NAME;OUT_QRC_VAR" "")
    foreach(_required IN ITEMS VARIANT PRIMARY ACCENT DANGER WARNING DISPLAY_NAME OUT_QRC_VAR)
        if(NOT DEFINED ARG_${_required} OR ARG_${_required} STREQUAL "")
            message(FATAL_ERROR "prism_generate_icon_theme: missing ${_required}")
        endif()
    endforeach()

    set(_out_dir "${CMAKE_CURRENT_BINARY_DIR}/resources/${ARG_VARIANT}")
    set(_qrc "${_out_dir}/${ARG_VARIANT}.qrc")

    file(GLOB _glyphs CONFIGURE_DEPENDS "${_PRISM_GLYPH_DIR}/*.svg")
    list(SORT _glyphs)
    if(NOT _glyphs)
        message(FATAL_ERROR "prism_generate_icon_theme: no glyphs found in ${_PRISM_GLYPH_DIR}")
    endif()
    # Re-run configure when any glyph's content changes.
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${_glyphs})

    set(_qrc_content "<!DOCTYPE RCC>\n<RCC version=\"1.0\">\n    <qresource prefix=\"/icons/${ARG_VARIANT}\">\n")
    string(APPEND _qrc_content "        <file>index.theme</file>\n")

    foreach(_glyph IN LISTS _glyphs)
        get_filename_component(_name "${_glyph}" NAME)
        file(READ "${_glyph}" _svg)
        string(REPLACE "currentColor" "${ARG_PRIMARY}" _svg "${_svg}")
        string(REPLACE "#ACCENT" "${ARG_ACCENT}" _svg "${_svg}")
        string(REPLACE "#DANGER" "${ARG_DANGER}" _svg "${_svg}")
        string(REPLACE "#WARNING" "${ARG_WARNING}" _svg "${_svg}")
        _prism_write_if_different("${_out_dir}/scalable/${_name}" "${_svg}")
        string(APPEND _qrc_content "        <file>scalable/${_name}</file>\n")
    endforeach()

    string(APPEND _qrc_content "    </qresource>\n</RCC>\n")

    set(_index "[Icon Theme]\n")
    string(APPEND _index "Name=${ARG_DISPLAY_NAME}\n")
    string(APPEND _index "Comment=Prism monoline icons\n")
    string(APPEND _index "Inherits=multimc\n")
    string(APPEND _index "Directories=scalable\n\n")
    string(APPEND _index "[scalable]\n")
    string(APPEND _index "Size=48\n")
    string(APPEND _index "Type=Scalable\n")
    string(APPEND _index "MinSize=16\n")
    string(APPEND _index "MaxSize=256\n")
    _prism_write_if_different("${_out_dir}/index.theme" "${_index}")
    _prism_write_if_different("${_qrc}" "${_qrc_content}")

    set(${ARG_OUT_QRC_VAR} "${_qrc}" PARENT_SCOPE)
endfunction()
