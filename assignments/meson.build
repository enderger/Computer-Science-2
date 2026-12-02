# Copyright 2026 Danielle Hutzley
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#   http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#
project(
    'compsci2-assignments',
    'cpp',
    version: '0.0.0',
    default_options: ['cpp_std=c++23', 'warning_level=3', 'werror=true'],
)

# We support MSVC via pragmas
if meson.get_compiler('cpp').get_id() == 'clang'
    add_global_arguments(
        '-Wno-unknown-pragmas',
        '-Wno-unknown-attributes',
        language: 'cpp',
    )
elif meson.get_compiler('cpp').get_id() == 'gcc'
    add_global_arguments(
        '-Wno-unknown-pragmas',
        '-Wno-unknown-attributes',
        language: 'cpp',
    )
endif

subdir('week1')
subdir('week3')
subdir('week6')
subdir('week7')
subdir('week8')
subdir('week11')
subdir('week12')
