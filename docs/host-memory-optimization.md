# Dedicated HOST memory optimization

The dedicated HOST projects an allowlisted set of immutable resources into its private Emscripten filesystem. It reads requested ranges from regular packaged files using positioned reads. The OS page cache can reuse file pages across opens and processes. Each stream keeps its own cursor, with the existing duplicate-stream semantics. The adapter checks file identity on open and uses a bounded buffer for SHA-256 validation. The web clients, asset content, EA/SDL execution and WASM memory settings are inherited from [the fast lobby release](ipx-create-production.md). HOST processes start on demand after native EA confirmation.

## Observed RSS and lobby creation

The measurements compare the published `c9fe72a` package with the validated asset projection on Hometown in Single Race, using Chevrolet Corvettes, Traffic Off, two browser clients and the existing bots where applicable. RSS is for the dedicated process alone. It excludes the browsers, relay and LiveKit. The OS can retain reclaimable file pages.

| Environment | Participants | Median race RSS, original → projection | Create to visible lobby |
| --- | ---: | ---: | ---: |
| macOS ARM64 | 2 | 1,094 → 451 MiB | 2.85 → 2.76 s |
| macOS ARM64 | 8 | 1,075 → 456 MiB | 3.09 → 2.52 s |
| macOS ARM64 | 16 | 1,102 → 454 MiB | 3.24 → 2.81 s |
| Linux AMD64 via Rosetta on Ubuntu | 2 | 1,174 → 587 MiB | 6.50 → 6.21 s |

The earlier **4.0 → 1.05 GiB** peak and **4.41 → 2.27 s** cold-lobby results measured the WASM registration and native-confirmation changes in a separate experiment. The range-based adapter retains both changes.

## Validation and open issues

- The validated projection reached GO at N=2, 8 and 16 in Single Race and Hot Pursuit with Original traffic, using two browsers and up to 14 existing bots. Successful Restart runs reached GO again. An isolated Restart rejection also occurred on the original HOST. Other attempts encountered a wrong native confirmation or aborted before GO. These remain recorded. The upper-size tests used bots. Physical Ubuntu AMD64, Safari mobile, physical Xbox controllers and 16 full browsers remain outside this coverage.
- Two concurrent rooms were checked at lower participant counts. A full 16-participant room plus its dedicated HOST used the relay's 17-endpoint global limit. The additional WebSocket request was rejected with HTTP 503 while the race continued.
- CPU, timer speed and EA credits varied across runs. The experiment does not resolve the existing timer debt, intermittent native-load aborts or parallel build cache collision. The original AI investigation remains separate.
- A later diagnostic lab tested Race Music at zero, pixel-copy deduplication and omitting final PCM mixing. It avoided no texture copies and saved roughly 0.23 ms of final mixing in a 13 s window. Race Music zero stopped the measured music decoding, with no reproducible improvement in total CPU per tick. Initial world/RNG state differed across sessions before the music branch, and the final-consumer variant failed a late remote-control check at N=8. Both experiments were discarded. Neither enters this release.

Raw measurement summaries, the diagnostic study and deployment receipts are retained in the private project release evidence. Users can rebuild both clients and the production HOST via the commands in the [English README](../README.md) or [Spanish README](../README.es.md).
