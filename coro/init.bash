#!/usr/bin/env bash

get_conan() (
  echo $1--$2

  # suppress all output
  exec >/dev/null
  exec 2>&1

  conan list $1 | grep -E "^\s*$1" && return 1

  pushd ../$2
  shift 2
  git pull
  conan create "$@"
  popd
)

export CONAN_HOME="$(pwd)"/.conan

[[ -f devenv.nix ]] \
  || nix flake init -t git+ssh://git@github.com/cwsamuelson/devenv-base.git#cpp \
      --extra-experimental-features 'nix-command flakes'

echo Initialize profiles
conan profile list 2>/dev/null \
  | grep default >/dev/null 2>&1 \
  || conan profile detect >/dev/null 2>&1

get_conan roster conan-config && conan config install-pkg roster/[^0.6.0]
get_conan echo conan-base
get_conan cmake_scripts cmake-scripts
get_conan error_support error-support --build=missing

[[ -f conanfile.py ]] \
  || conan new templ-cpp
