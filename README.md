# YORB

**YNU-Organized-Reflexive-Bootloader**

YORB is an independent bootloader project by YNU Systems. It is being developed to load kernels such as Yumnei without depending on Limine or another third-party bootloader.

## Current status

- The C11 configuration parser and host-side validator are implemented.
- A BIOS MBR sector and fixed-size second-stage bootstrap have been added. The MBR checks for BIOS EDD support, reads the second stage from LBAs 1–32, and transfers control to it.
- The second stage currently displays a text-mode status message and halts. It does **not** read ext2, parse `yorb.cfg` at boot, load an ELF kernel, or hand off to a kernel yet.
- The BIOS assembly has not yet been built or tested in an emulator.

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

A C11 compiler and Make are required for the parser. NASM is additionally required for the BIOS bootstrap.

```sh
make
make test
make check-config
make bios-stage
```

The BIOS bootstrap artifacts are:

- `build/yorb-mbr.bin`: exactly 512 bytes, including the MBR partition-table area and signature.
- `build/yorb-stage2.bin`: 16 KiB second stage, loaded from disk sectors 1–32.
- `build/yorb-bios-bootstrap.bin`: the MBR followed by the second stage.

The current bootstrap occupies LBAs 0–32. A future partitioned disk layout must keep the first partition beyond this reserved area (for example, starting at LBA 2048).

## Roadmap

1. [x] Define the initial `yorb.cfg` grammar and implement a host-testable parser.
2. [ ] Build-verify the BIOS/MBR entry point and second-stage text console.
3. [ ] Add BIOS disk access and an ext2 reader to locate `yorb.cfg` and kernel files by path.
4. [ ] Parse `yorb.cfg` in the boot environment and present/select boot entries.
5. [ ] Load and validate ELF kernels.
6. [ ] Pass YORB boot information and kernel arguments to the kernel.
7. [ ] Add UEFI and complete the x86 / x86_64 paths.

YORB is an early development project. The current BIOS bootstrap is not yet a complete or kernel-booting bootloader.
