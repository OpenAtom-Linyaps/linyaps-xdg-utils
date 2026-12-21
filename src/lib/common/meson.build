common_lib = static_library(
  'linyaps-xdg-common',
  files(
    'log.c',
    'uri.c',
  ),
  include_directories: [include_directories('.'), lib_inc, top_inc],
)

common_dep = declare_dependency(
  link_with: common_lib,
  include_directories: [lib_inc, top_inc],
)
