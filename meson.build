project(
  'linyaps-xdg-utils',
  'c',
  version: '0.1.0',
  license: 'LGPL-3.0-or-later',
  meson_version: '>= 0.61.0',
  default_options: [
    'c_std=gnu17',
    'warning_level=3',
  ],
)

top_inc = include_directories('.')

# sd-bus is shipped as part of libsystemd. Only the portal helpers need it.
libsystemd_dep = dependency('libsystemd', version: '>= 241', required: true)

conf = configuration_data()
conf.set_quoted('PROJECT_VERSION', meson.project_version())
configure_file(output: 'config.h', configuration: conf)

subdir('src')

if get_option('tests')
  subdir('tests')
endif

summary({
  'libsystemd': libsystemd_dep.version(),
}, section: 'Dependencies')
