xdg_email_name = 'xdg-email'

xdg_email = executable(
  xdg_email_name,
  'xdg-email.c',
  c_args: ['-DTOOL_NAME="@0@"'.format(xdg_email_name)],
  dependencies: [portal_dep],
  install: true,
)

if get_option('tests')
  test('xdg-email --help', xdg_email, args: ['--help'])
  test('xdg-email --manual', xdg_email, args: ['--manual'])
  test('xdg-email --version', xdg_email, args: ['--version'])

  if meson.version().version_compare('>= 1.11.0')
    test('xdg-email unknown option', xdg_email, args: ['--bogus'], expected_fail: true)
    test('xdg-email missing attachment', xdg_email, args: ['--attach', '/nonexistent'], expected_fail: true)
  else
    test('xdg-email unknown option', xdg_email, args: ['--bogus'], should_fail: true)
    test('xdg-email missing attachment', xdg_email, args: ['--attach', '/nonexistent'], should_fail: true)
  endif
endif
