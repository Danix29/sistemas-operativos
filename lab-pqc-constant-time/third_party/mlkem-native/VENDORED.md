# Vendored: mlkem-native

- Upstream: <https://github.com/pq-code-package/mlkem-native>
- Version: `v2.1.0` (commit `4d69d6b0358e678e3a694ea1bb8404a41770f68e`)
- License: Apache-2.0 OR ISC OR MIT, used here under MIT. See [`LICENSE`](LICENSE).
- Copyright: the mlkem-native project authors (per-file headers preserved).

Only the portable C sources are included: `mlkem/src` without the `native/`
assembly backends, plus `mlkem_native.h` and `mlkem_native_config.h`. No file
was modified; configuration happens through `-D` flags in the lab `Makefile`.
