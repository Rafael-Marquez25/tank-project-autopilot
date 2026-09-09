# Provide lgpio::lgpio only when both the header and library are available.
find_path(LGPIO_INCLUDE_DIR NAMES lgpio.h)
find_library(LGPIO_LIBRARY NAMES lgpio)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(LGPIO
  REQUIRED_VARS LGPIO_LIBRARY LGPIO_INCLUDE_DIR
)

if(LGPIO_FOUND AND NOT TARGET lgpio::lgpio)
  add_library(lgpio::lgpio UNKNOWN IMPORTED)
  set_target_properties(lgpio::lgpio PROPERTIES
    IMPORTED_LOCATION "${LGPIO_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${LGPIO_INCLUDE_DIR}"
  )
endif()

mark_as_advanced(LGPIO_INCLUDE_DIR LGPIO_LIBRARY)
