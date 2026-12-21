portal_lib = static_library(
  'linyaps-xdg-portal',
  files(
    'bus.c',
    'open-uri.c',
  ),
  include_directories: [include_directories('.'), lib_inc, top_inc],
  dependencies: [common_dep, libsystemd_dep],
)

portal_dep = declare_dependency(
  link_with: portal_lib,
  include_directories: [lib_inc, top_inc],
  dependencies: [common_dep, libsystemd_dep],
)
