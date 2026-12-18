# LIBSIG evasion PoC — altering the Library Signature

A small, reproducible proof of concept for the research question in the thread:
**can we transform a binary so that it does *not* preserve its Library Signature,
while keeping its behaviour identical?**

The Library Signature (Rimsa et al., *Binary Diffing via Library Signatures*, CGO
2026) is the sequence of calls a program makes to functions **outside its `.text`
section**. This PoC takes one reference program and produces several
semantics-equivalent variants, each of which changes or erases that signature.
Every variant prints byte-identical output for the same input.

```
src/v0_baseline.c      atoi -> sqrt -> printf         (the reference)
src/v2_substitute.c    strtol, sqrt, snprintf, fwrite (equivalent-function swap)
src/v3_reimpl.c        write                          (reimplement everything in .text)
src/v4_noise.c         + getpid, time, getenv         (effect-free dilution)
src/v5_dlopen.c        dlopen, dlsym                  (hide imports; resolve at runtime)
src/v6_nolibc_linux.c  (none)                         (freestanding, raw syscalls; Linux)
# v1_optimize is v0's SOURCE rebuilt with -O2 -ffast-math: sqrt vanishes, no code change
```

## Run it (Linux container only)

This PoC targets Linux/glibc. Do **not** build it on macOS — the Makefile will
refuse and point you back here. Everything runs inside the container:

```bash
podman build -t libsig-poc .
podman run --rm libsig-poc
```

The container prints each binary's **static** signature (`nm -u`) and its
**dynamic** signature (`ltrace`), then a three-way static/ltrace/loader view of
`v5_dlopen`. The three disagree — which is the whole point: `dlopen`+`dlsym` hides
the calls from both `nm` and `ltrace`, yet the loader still resolves them at
runtime and the program works.

To poke around interactively:

```bash
podman run --rm -it libsig-poc bash
# inside:  ./run_demo.sh 42   and   ltrace -e '*' ./build/v0_baseline 42
```

## How each variant maps to the attack surface

The signature is "calls leaving `.text`." That boundary can only be moved,
hidden, dissolved, or scrambled. Each variant exercises one lever:

| Variant | Lever | What changes | Beats which classifier |
|---|---|---|---|
| `v1_optimize` | compiler flags | `sqrt` → hardware instr. | shrinks signature with **no source change** (paper §V-B) |
| `v2_substitute` | equivalent-function swap | identity **set** changes | static **and** dynamic (the calls really differ) |
| `v3_reimpl` | boundary dissolution | collapses to `{write}` | static and dynamic (nothing left to see) |
| `v4_noise` | dilution / permutation | extra + reordered calls | degrades **matching**, not recovery (paper "Hindsight") |
| `v5_dlopen` | hide imports | `{dlopen, dlsym}` | static **and** PLT-tracers (ltrace/RTLD-AUDIT); only Valgrind-grade monitoring catches it |
| `v6_nolibc` | freestanding | `{}` — empty | static and dynamic; only raw **syscalls** remain |

## Two axes (the framework from the thread)

- **`v5_dlopen` is the key teaching case.** Statically it imports only
  `dlopen`/`dlsym`. `ltrace` (PLT-based) *also* misses `atoi`/`sqrt`/`printf`,
  because the calls go through `dlsym`-returned pointers rather than the PLT. Yet
  the program prints `16 4` and `LD_DEBUG=symbols` shows all three resolved at
  runtime — the calls do cross `.text`. Only a tracer that watches the actual
  boundary jumps (Valgrind-based LIBSIG, or symbol-level breakpoints) recovers
  them. So indirection defeats static recovery **and the ltrace/RTLD-AUDIT
  family** — which is exactly why the paper builds LIBSIG on Valgrind, and reports
  ltrace/RTLD-AUDIT failing where Valgrind succeeds (§III-B, §V-B).
- **`v3_reimpl` and `v6_nolibc` show the evasion *floor*.** To erase the library
  signature you push the work down to raw syscalls. The signature doesn't vanish —
  it *relocates* to the syscall layer, which an unprivileged process cannot erase
  (you can't do the `write` without doing the `write`).
- **But the floor is not the discrimination ceiling.** A syscall trace is coarser:
  two independently-written programs (e.g. merge sort vs heap sort) can share the
  same syscalls yet have different provenance. So the most evasion-resistant layer
  is also the *least* discriminative. That tension — evasion floor vs
  discrimination ceiling, both relative to program population and input — is the
  real research object.

## What this PoC deliberately does NOT include: the Illusion attack

The thread asked about the **Illusion attack**. It is *not* implemented here, for
two reasons:

1. **Wrong layer.** Illusion (Srivastava, Lanzi & Giffin, RAID 2008) hides a
   program's *syscalls* from a behavioural monitor by routing real operations
   through a malicious **kernel module** so only benign `ioctl`s are visible.
   LIBSIG watches the **library/`.text`** boundary, not syscalls. To beat LIBSIG
   you attack the library boundary — which the variants above do directly and far
   more simply. Illusion is a sledgehammer aimed at a different, harder monitor.
2. **It is a general anti-forensics primitive.** A working syscall-disguising
   kernel module is a detection-evasion tool whose dominant real-world use is
   concealing malicious behaviour. That is out of scope for a provenance-robustness
   study, and intentionally not provided as runnable code. The *concept* is
   documented above; the legitimate point it would make (evasion can reach below
   the library layer) is already demonstrated benignly by `v3`/`v6`.

APIASO (Li et al., *Applied Sciences*, 2023) is the library-layer cousin: it
encrypts library functions and relocates them into the program's own address
space. Its **benign core is just static linking + reimplementation**, which `v3`
captures. Note that *relocating existing library code inward is not a clean-room
reimplementation* — it is still distribution of the covered work and does **not**
discharge a GPL obligation. Only genuine independent reimplementation (what `v3`
actually is) does.

## Caveats

- `nm -u` gives the **static** signature; the authoritative LIBSIG view is dynamic
  (`ltrace`), which the container runs alongside it.
- The container is Linux/glibc on your machine's architecture (arm64 under Podman
  on Apple Silicon). Signatures are platform-dependent — e.g. whether `sqrt`
  appears at all depends on compiler/libc and flags, which is itself a result.
- `v6_nolibc` is the only variant with a truly **empty** signature: freestanding,
  static, raw syscalls, no `.text`-boundary crossings at all.
- These are PoCs on a *toy* program to measure signatures, not an obfuscator. They
  make the scientific point (the signature is not a semantic invariant); they are
  not an operational tool for hiding code provenance, and defeating a detector is
  not the same as complying with a licence.

## License

Released under the MIT License — see [LICENSE](LICENSE).
