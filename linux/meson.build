project('olaireky', 'cpp',
  version: '0.1.0',
  license: 'MIT',
  default_options: ['cpp_std=c++17', 'warning_level=2', 'buildtype=debugoptimized'])

add_project_arguments('-DOLAIREKY_VERSION="' + meson.project_version() + '"', language: 'cpp')

qt6 = import('qt6')
qt6_dep = dependency('qt6', modules: ['Core', 'Gui', 'Widgets', 'DBus'])

moc = qt6.compile_moc(headers: ['src/service.h', 'src/window.h'], dependencies: qt6_dep)

executable('olaireky', moc,
  'src/main.cpp', 'src/words.cpp', 'src/service.cpp', 'src/window.cpp', 'src/paint.cpp',
  dependencies: qt6_dep,
  install: true)

install_data('data/olaireky.desktop', install_dir: get_option('datadir') / 'applications')
# The icon (drawn by ../macos/icon/make-icon.swift).
foreach size : ['16', '32', '48', '64', '128', '256', '512']
  dim = size + 'x' + size
  install_data('data/icons' / dim / 'olaireky.png',
    install_dir: get_option('datadir') / 'icons' / 'hicolor' / dim / 'apps')
endforeach
