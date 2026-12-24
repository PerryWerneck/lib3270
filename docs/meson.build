# C API reference. The GObject API is built by gtk-doc in docs/reference.

dot = find_program('dot', required: false)
sh = find_program('sh', required: true)

doxy_conf = configuration_data()
doxy_conf.set('PACKAGE_NAME', meson.project_name())
doxy_conf.set('PACKAGE_VERSION', meson.project_version())
doxy_conf.set('PACKAGE_DESCRIPTION', project_description)
doxy_conf.set('TOP_SRCDIR', meson.project_source_root())
doxy_conf.set('OUTPUT_DIRECTORY', meson.current_build_dir())
doxy_conf.set('HOST_SYSTEM', host_machine.system())
doxy_conf.set('HAVE_DOT', dot.found() ? 'YES' : 'NO')
doxy_conf.set(
  'OS_HEADER',
  meson.project_source_root() / 'src' / 'include' / host_machine.system() / 'lib3270' / 'os.h',
)
doxy_conf.set('SH', sh.full_path())
doxy_conf.set('FILTER_SCRIPT', meson.current_source_dir() / 'doxygen-file.sh')

doxyfile = configure_file(
  input: 'Doxyfile.in',
  output: 'Doxyfile',
  configuration: doxy_conf,
)

# Listed so the HTML is regenerated when an API comment changes.
# Doxygen still reads every header under src/include/lib3270.
doxygen_sources = [doxyfile]
doxygen_sources += files(
  'doxygen-file.sh',
  '../README.md',
  'actions.md',
  'properties.md',
  'scripts.md',
  '../src/include/lib3270.h',
  '../src/include/lib3270/actions.h',
  '../src/include/lib3270/callbacks.h',
  '../src/include/lib3270/charset.h',
  '../src/include/lib3270/colors.h',
  '../src/include/lib3270/contents.h',
  '../src/include/lib3270/cursor.h',
  '../src/include/lib3270/defs.h',
  '../src/include/lib3270/host.h',
  '../src/include/lib3270/keyboard.h',
  '../src/include/lib3270/log.h',
  '../src/include/lib3270/memory.h',
  '../src/include/lib3270/network.h',
  '../src/include/lib3270/oia.h',
  '../src/include/lib3270/pointer.h',
  '../src/include/lib3270/popup.h',
  '../src/include/lib3270/properties.h',
  '../src/include/lib3270/screen.h',
  '../src/include/lib3270/script.h',
  '../src/include/lib3270/selection.h',
  '../src/include/lib3270/session.h',
  '../src/include/lib3270/ssl.h',
  '../src/include/lib3270/toggle.h',
  '../src/include/lib3270/trace.h',
  '../src/include/lib3270/version.h',
)

if host_machine.system() == 'windows'
  doxygen_sources += files('../src/include/windows/lib3270/os.h')
elif host_machine.system() == 'darwin'
  doxygen_sources += files('../src/include/darwin/lib3270/os.h')
else
  doxygen_sources += files('../src/include/linux/lib3270/os.h')
endif

# A stamp, not the html directory: ninja does not notice edits inside a
# directory output, so a changed header would not rebuild the reference.
custom_target(
  'doxygen',
  input: doxygen_sources,
  output: 'doxygen.stamp',
  command: [
    sh, '-c',
    '"$1" "$2" && touch "$3"',
    'doxygen',
    doxygen,
    doxyfile,
    '@OUTPUT@',
  ],
  build_by_default: false,
  console: true,
)
