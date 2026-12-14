{
  'includes': ['toolchain.gypi'],
  'targets': [
    {
      'target_name': 'simdutf',
      'type': 'static_library',
      'toolsets': ['host', 'target'],
      'variables': {
        'SIMDUTF_ROOT': '../../deps/v8/third_party/simdutf',
      },
      'all_dependent_settings': {
        'include_dirs': [
          '<(SIMDUTF_ROOT)',
        ],
      },
      'include_dirs': ['.', '../../deps/v8/include'],
      'defines': ['SIMDUTF_ATOMIC_REF=1'],
      'cflags_cc': ['-std=gnu++20'],
      'cflags': ['-include', 'cppgc/atomic-ref-android.h'],
      'sources': [
        '<(SIMDUTF_ROOT)/simdutf.cpp',
      ],
    },  # simdutf
  ],
}