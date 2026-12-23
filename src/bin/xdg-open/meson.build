xdg_open_name = 'xdg-open'

xdg_open = executable(
  xdg_open_name,
  'xdg-open.c',
  c_args: ['-DTOOL_NAME="@0@"'.format(xdg_open_name)],
  dependencies: [portal_dep],
  install: true,
)

if get_option('tests')
  test('xdg-open --help', xdg_open, args: ['--help'])
  test('xdg-open --manual', xdg_open, args: ['--manual'])
  test('xdg-open --version', xdg_open, args: ['--version'])

  if meson.version().version_compare('>= 1.11.0')
    test('xdg-open unknown option', xdg_open, args: ['--bogus'], expected_fail: true)
    test('xdg-open extra argument', xdg_open, args: ['a', 'b'], expected_fail: true)
  else
    test('xdg-open unknown option', xdg_open, args: ['--bogus'], should_fail: true)
    test('xdg-open extra argument', xdg_open, args: ['a', 'b'], should_fail: true)
  endif
endif
