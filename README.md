# YORB

**YNU-Organized-Reflexive-Bootloader**

YORB is an independent bootloader project by YNU Systems. It is being developed to load kernels such as Yumnei without depending on Limine or another third-party bootloader.

## Current status

The first milestone is the configuration-language foundation. The C parser and host-side validator are implemented; BIOS disk loading, ELF loading, and hardware boot support are not implemented yet.

## Configuration

YORB uses `yorb.cfg`:

```text
sys: x86_64, x86
tmo: none

entrypar: Yumnei {
    boot your/kernel/directory/kernel.elf
    bootargs --MBR --txt --NOVGA
}
```

- `sys`: comma-separated supported architectures (`x86_64`, `x86`).
- `tmo`: menu timeout in seconds, or `none` to wait indefinitely.
- `entrypar`: starts a named boot entry. Multiple entries are allowed.
- `boot`: kernel path, relative to the boot volume root.
- `bootargs`: arguments to pass to the selected kernel.

The initial parser requires `sys`, `tmo`, at least one entry, and a `boot` path in every entry. Unknown architectures and duplicate declarations are rejected.

## Build and test

A C11 compiler and Make are required.

```sh
make
make test
make check-config
```

Validate another configuration:

```sh
build/yorb-config-check path/to/yorb.cfg
```

## Roadmap

1. [x] Define the initial `yorb.cfg` grammar and implement a host-testable parser.
2. [ ] Add a BIOS/MBR entry point and a minimal text console.
3. [ ] Read the boot volume and locate `yorb.cfg`.
4. [ ] Load and validate ELF kernels.
5. [ ] Pass YORB boot information and kernel arguments to the kernel.
6. [ ] Add UEFI and complete the x86 / x86_64 paths.

YORB is currently an early development project. The parser is not a bootable bootloader.
