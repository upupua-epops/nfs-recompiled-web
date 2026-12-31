# Pending CRT instruction review

## Current disposition: deferred

The investigation of all 60 pending sites is closed for now by project decision.
Retain the inventory, local evidence, analysis tooling/tests and explicit fatal
PC/mnemonic diagnostics. Do not add segment, x87 or interrupt semantics, remove
destinations/instructions, or substitute NOPs. Missing implementations in other
ports do **not** prove these instructions unreachable. This remains a known
compatibility limitation. Reopen only a specific path when a reproducible failure
demonstrates that the game needs to execute it. The candidate work described
below is historical analysis, not an active implementation plan.

## Scope and saved state

Persistence was saved as **021d9e9252939eb37ef122c8071a1d51ee68ff96**, **Persist
player settings and fix audio menu callback translation**, and pushed normally
to `origin/port-web` at `https://github.com/upupua-epops/nfs-recompiled-web.git` before this
review. The user confirmed name retention after OK/save/reload and Audio-menu
operation/settings retention after reload in Safari on
**nfs3-modern-storage-fixed-20261026T225248Z**. That report does not validate a
completed race or audible quality on this artifact.

**Options → Credits → More is a user-reported freeze, low priority and explicitly
deferred.** It was neither reproduced nor investigated in this review. No new
browser was used, race automated, capability flag forced, or timing/precision
setting changed.

This follow-up changes analysis tooling, tests and documentation only. It does
not add instruction semantics or change the engine/generator. **0 resolved,
60 pending, 0 reclassified as data.** The existing fatal PC/mnemonic diagnostics
remain. No new game build ID is needed; the validated artifact stays served at
http://127.0.0.1:8001/nfs3hp.html. Regenerating or linking does not prove that an
unsupported branch is executable successfully.

## Evidence and limits of reachability

The [individual inventory](modern-crt-inventory.json) records all 60 addresses,
mnemonics, owning functions and pinned input hashes. A fresh byte audit of
`build/modern-storage-final/disassembly_modern` finds the same 60 sites in the
supported PE/DLL inputs. None is padding/data at the inspected instruction
boundary. Each address below refers to that verified instruction boundary;
decoding from an arbitrary byte before it is not a valid boundary proof.

The new `scripts/modern_crt_evidence.py` verifies both indexed dispatches, all
128 slots, all 32 INT sites and four adjacent MOV-immediate/CALL pairs. It
checks input fingerprints and generated-source fingerprints first. It relocates
PE objects **in memory** using the same PE relocation operation as the translator;
reference files stay intact. In particular, the Glide table's raw VA is not its
translated VA. The report contains metadata, not executable payloads.

Static references identify potential consumers. They do not establish which
formats, callbacks, capability branches or exception paths ran in Safari. No
unobserved branch is called globally unreachable.

## LES: normal formatting/scanning, conditional far arguments

| Module / owning function | LES addresses | Consumers and branch classification |
| --- | --- | --- |
| executable `4fe1d0` | `4fe276`, `4fe2ce`, `4fe357` | Formatting core, referenced by `4df674` / `4ff014`. Conditional far-pointer format arguments; near alternatives exist. |
| executable `50ca48` | `50ca68` | Scanner helper, format state bit 4 selects far argument. |
| executable `50cb30` | `50cb65` | Scanner helper, far argument branch. |
| executable `50cc88` | `50cca0` | Scanner helper, far argument branch. |
| executable `50cd2c` | `50cd6e` | Scanner helper, far argument branch. |
| executable `50ce18` | `50d07b` | Scanner helper, far argument branch. |
| executable `50d0f0` | `50d4b0` | Scanner helper, far argument branch. Scanner dispatcher `50c650` is a known outer consumer of this group. |
| eacsnd `a55264` | `a552e3`, `a55349`, `a55386` | DLL formatting core; outer consumer `a55234`. |
| softtria `a95770` | `a95816`, `a9586e`, `a958f7` | Software-driver formatting core; outer consumers `a94c44` / `a95044`. This is not evidence that software rendering was tested. |
| voodoo2a `aa9f90` | `aaa036`, `aaa08e`, `aaa117` | Glide-driver formatting core; outer consumer `aa88a4`. |

These are **18 valid code sites in normal library routines**, with execution of
the particular far-argument branches still undetermined. For example, `4fe26a`
tests BL mask `0x80` before `4fe276`; the far branch then writes through
`es:[edx]`. At `50ca5c`, scanner flag 4 selects LES at `50ca68`; the alternative
loads a near offset and sets ES from DS. Neither successful menu use nor a
completed race establishes that all format arguments are near.

In 32-bit operand size LES loads a **32-bit offset and a 16-bit ES selector**
from a six-byte memory operand. Protected-mode selector/descriptor validation,
access rights, null-selector behavior and fault ordering matter. The existing
address helpers add segment values as offsets and do not model descriptor
caches/limits or these faults. Loading only four bytes, treating a selector as a
base, or assigning DS would not implement LES. A segment model and specific
far-format consumers must be established before enabling these sites.

## FNSAVE / FRSTOR: startup hooks and a normal math fallback

| Module / owning function | Save / restore sites | Consumer and classification |
| --- | --- | --- |
| executable `4ff590` / `4ff598` | `4ff591` / `4ff598` | Conditional startup/context hooks. Installer `4ff59c` checks byte `5644c1` and writes function pointers `56acf0` / `56acf4`. Actual later pointer dispatch is undetermined. |
| executable `4ff624` | `4ff62c` / `4ff650` | **Normal-use conditional math fallback.** Wrappers `4e06c4` / `4e06d9` call it at `4e06d3` / `4e06e8` if byte `567858` mask 1 is set; otherwise they use FPATAN. |
| eacsnd `a55fae` / `a55fb3` | `a55faf` / `a55fb3` | Conditional CRT hook installation at `a55fb7`, gated by byte `a5dad1`; pointer outputs `a5dbb8` / `a5dbbc`. |
| softtria `a96950` / `a96958` | `a96951` / `a96958` | Conditional CRT hook installation at `a9695c`, gated by byte `a9e189`; pointer outputs `a9e444` / `a9e448`. |
| voodoo2a `aa94b0` / `aa94b8` | `aa94b1` / `aa94b8` | Conditional CRT hook installation at `aa94bc`, gated by byte `ab368d`; pointer outputs `ab3840` / `ab3844`. |

These are **5 saves and 5 restores**, all valid instruction code. Hook
installation is not proof of a later save/restore call. The math fallback is
not classified as an error-only or dead startup path.

The executable probe at `4ff5dc` uses FNINIT/FNSTCW and a control-word check to
initialize capability bytes. `51f272` performs a separate FPU probe. Routine
`51f2a0` gates a division/multiply/subtract test on `5644c1 >= 3` and may OR 1
into `567858` at `51f310`. Initial PE bytes alone therefore do not prove their
runtime values. CPUID's advertised Pentium/MMX features are not proof of the
outcome of this software arithmetic probe. No flag is overridden in this review.

The small group prioritized was the **`4ff624` save/restore pair**, because it
has direct game-math consumers. Its required contract was checked before any
implementation: reserve `0x76` bytes, pop an 80-bit operand at `[esp+0x6c]`,
save the remaining x87 state at `[esp]`, load saved ST(0) from image offset
`0x1c` and the extra operand, call `51f320`, store the result back at `0x1c`,
merge status at image offset 4, then restore the image. This routine genuinely
**reads and modifies the architectural image**; an opaque host-state snapshot
or a shortcut that skips the image would not be equivalent.

Default 32-bit FNSAVE writes a **108-byte image**: 28 bytes of environment plus
eight 80-bit registers, then initializes the x87 environment. FRSTOR consumes
that environment/register image, including TOP/tags and exception state; it is
not merely eight double loads. Capstone's `dword ptr` label is not a four-byte
transfer size. GPRs and integer arithmetic flags are not the saved x87 state.

`include/fpu.h` holds control/status words, a count and eight Float values;
normal builds use double. It lacks full physical-register tags (including holes),
tracked last instruction/data pointers/opcode and lossless raw 80-bit values.
Its push/pop count is not an independently maintained architectural TOP/tag
model. Existing WAIT/FNCLEX handling also does not implement pending exception
delivery. Changing precision alone would not supply these missing semantics.
**No partial save/restore implementation was added.**

If a reproducible failure later establishes a need for this pair, the prerequisite
would be a scoped x87 state-design task:
define physical/logical register mapping, TOP/tags, environment pointers/opcode,
raw image storage and exception policy, then fixtures for save/reset, restore,
the image edits used by `4ff624`, empty/noncontiguous tags, masked/unmasked
exceptions and byte-preserving round trips. Do not enable either instruction
until that contract is representable. This review does not change game physics
or FPU precision to make a test pass.

## INT: software-vector entries in FDIV dispatchers

| Selector | executable INT site (`526aeb`, table `56ccdc`) | Glide INT site (`aa827f`, relocated table `ab3d90`) |
| ---: | --- | --- |
| 1 | `526afe` | `aa8292` |
| 3 | `526b09` | `aa829d` |
| 9 | `526b42` | `aa82d6` |
| 11 | `526b5d` | `aa82f1` |
| 17 | `526bd2` | `aa8366` |
| 19 | `526bf1` | `aa8385` |
| 25 | `526c76` | `aa840a` |
| 27 | `526c95` | `aa8429` |
| 33 | `526d1a` | `aa84ae` |
| 35 | `526d39` | `aa84cd` |
| 41 | `526dbe` | `aa8552` |
| 43 | `526ddd` | `aa8571` |
| 49 | `526e62` | `aa85f6` |
| 51 | `526e81` | `aa8615` |
| 57 | `526f06` | `aa869a` |
| 59 | `526f25` | `aa86b9` |

Each dispatcher first reserves `0x2c` stack bytes and jumps through a 64-slot
EAX-indexed table. At every site above the selected entry **adds `0x2c` to ESP
before `INT 6`**. Thus these are deliberate software-interrupt/failure entries
for particular selector combinations, not executable padding or the division
instruction itself. The pattern is `selector % 8 in {1,3}`. The exact original
handler/policy for those selectors has not been established; no architectural
exception or recovery behavior is inferred just from this pattern.

The operand in `CD 06` is the **immediate software interrupt vector 6**. It is
not automatically a hardware invalid-opcode exception (#UD). In protected mode
INT uses interrupt-gate/IDT rules, including privilege/presence checks; hardware
fault delivery and software INT need not have the same result even when their
vector numbers coincide. The runtime has no guest IDT/gate/IRET delivery model.
Keeping an explicit unsupported failure is honest; treating the instruction as
a return, a NOP or a successful arithmetic path is not.

The following **four direct call sites**, in three owning functions, have a
stronger local proof than the previous inventory:

| Owner / site | Immediately preceding selector load | Selected target |
| --- | --- | --- |
| executable `51f320` / `51f3b6` | `51f3b1`: EAX = `0x0f` | `526b9f` |
| executable `51f320` / `51f3ef` | `51f3ea`: EAX = `0x0f` | `526b9f` |
| executable `523332` / `52340c` | `523407`: EAX = `0x0f` | `526b9f` |
| Glide `aa78a2` / `aa797c` | `aa7977`: EAX = `0x0f` | `aa8333` |

Selector 15 chooses a division branch, **not one of the 16 INT entries**.
For example `526b9f` stores two 80-bit operands, calls division helper `5269d4`,
releases the stack reservation and returns. `523332` selects that dispatcher
conditionally on the same legacy-math flag; its alternative is FDIVRP ST(1).
These facts narrow ordinary direct-call risk, but do not prove the table has
no indirect consumers, that any arbitrary EAX is safe, or that software
interrupt handling is implemented. All 32 unsupported diagnostics stay present.

## Reproduction and verification

Use the existing approved local Python/Capstone environment; no installation:

```sh
PYTHONDONTWRITEBYTECODE=1 local/modern-tools-py313/bin/python \
  scripts/audit-modern-translation.py \
  --generated build/modern-storage-final/disassembly_modern \
  --patch-directory local/web-data-modern \
  --output local/new-crt-byte-audit.json
PYTHONDONTWRITEBYTECODE=1 local/modern-tools-py313/bin/python \
  scripts/modern_crt_evidence.py \
  --generated build/modern-storage-final/disassembly_modern \
  --patch-directory local/web-data-modern \
  --output local/new-crt-dispatch-report.json
PYTHONDONTWRITEBYTECODE=1 local/modern-tools-py313/bin/python \
  -m unittest discover -s tests -p 'test_*.py'
```

Reports refuse existing destinations. The fresh local evidence is retained in
`local/crt-review/`: `verified-before.json`, `dispatch-evidence.json`,
`python-tests.log`. All **16 Python tests passed**, including six new CRT tests:
unselected fatal slots remain accounted for; selected fatal slots are reported;
out-of-range selectors and changed call/vector patterns are rejected; all four
instruction families still emit explicit PC/mnemonic fatal diagnostics; and
the pinned executable/relocated DLL tables and four selector loads are checked.
These are analysis/diagnostic regressions, **not CPU execution tests of a newly
implemented instruction**. The inherited fixture ResourceWarning about an
unclosed generator output remains visible; it does not change the test result.

Modern Release and separate Debug build targets were checked with CMake/Ninja.
Only some technical probe targets needed compilation/linking; the game target
was already current. Both runtime/package and launcher suites passed, including
all 972 assets (478,688,189 bytes) and stale-artifact rejection. Focused config,
Modern API, memory-protection, DirectSound lifecycle (dummy audio) and timer
probes passed. Existing SDK mprotect warnings remain visible; they do not
establish native memory protection or audible quality.

The saved SHA-256/size metadata still matches **every game artifact** in Release
and Debug. An HTTP check on port 8001 verified the current build metadata,
HTML/JS/WASM hashes and data-package length. It did not start game main or test
browser graphics/input. No fresh Safari game-navigation test was run for this
analysis-only phase. The checkpoint's separate Safari storage suite passed with
isolated synthetic databases and explicit transaction barriers; it is distinct
from the user's manual name/Audio observations.

The ISA contract was checked against Intel's [instruction reference](https://www.intel.com/content/dam/www/public/us/en/documents/manuals/64-ia-32-architectures-software-developer-vol-2a-manual.pdf)
and its [software developer manuals](https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html),
with the bytes and actual runtime state model taking precedence over a guessed
library function name. No external implementation code was incorporated.

No new manual gameplay validation is required for these analysis-only changes.
The user's name/Audio persistence observations remain the validation of the
unchanged served build. Credits → More stays deferred.
