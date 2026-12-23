common_lib = static_library(
  'linyaps-xdg-common',
  files(
    'cli.c',
    'log.c',
    'mailto.c',
    'percent.c',
    'strv.c',
    'uri.c',
  ),
  include_directories: [include_directories('.'), lib_inc, top_inc],
)

common_dep = declare_dependency(
  link_with: common_lib,
  include_directories: [lib_inc, top_inc],
)
