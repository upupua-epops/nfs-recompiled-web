#pragma once

// Direct experiment builds retain diagnostics unless they opt out explicitly.
#ifndef NFS_DIAGNOSTICS
#define NFS_DIAGNOSTICS 1
#endif

// A discarded statement keeps format/type checking without evaluating arguments.
#define NFS_DIAGNOSTIC(statement) do { if constexpr (NFS_DIAGNOSTICS) { statement; } } while (false)
