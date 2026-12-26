# YORB

**YNU-Organized-Reflexive-Bootloader**

YORB is an independent bootloader project by YNU Systems. It is being developed to load kernels such as Yumnei without depending on Limine or another third-party bootloader.

## Current status

- The C11 configuration parser and host-side validator are implemented.
- A BIOS MBR sector and fixed-size second-stage bootstrap are present. The MBR checks for BIOS EDD support, reads the second stage from LBAs 1–32, and transfers control to it.
- A read-only ext2 filesystem reader is implemented as a host-testable C module. It supports 1, 2 and 4 KiB blocks, inode lookup, root-relative path traversal, and direct/single/double/triple-indirect file blocks.
- The ext2 reader is currently exposed through a disk-sector callback. The BIOS real-mode EDD adapter and integration into the 16 KiB second stage are not yet connected.
- The BIOS second stage still displays a status message and halts; YORB does not yet boot a kernel.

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

## Build and test

A C11 compiler and Make are required. NASM is additionally required for the BIOS bootstrap.

```sh
make
make test
make check-config
make bios-stage
```

`make test` runs both the configuration parser tests and an in-memory ext2 image test. The ext2 fixture verifies mounting, root-directory path lookup, reading a file, and rejecting a missing path.

The BIOS bootstrap artifacts are:

- `build/yorb-mbr.bin`: exactly 512 bytes, including the MBR partition-table area and signature.
- `build/yorb-stage2.bin`: 16 KiB second stage, loaded from disk sectors 1–32.
- `build/yorb-bios-bootstrap.bin`: the MBR followed by the second stage.

The current bootstrap occupies LBAs 0–32. A future partitioned disk layout must keep the first partition beyond this reserved area (for example, starting at LBA 2048).

## ext2 support limits

This is a read-only implementation for classic ext2 metadata. It rejects unsupported incompatible features and does not follow symbolic links or support ext4 extents, metadata checksums, or inline data. Boot paths should be root-relative and must not contain `..`.

## Roadmap

1. [x] Define the initial `yorb.cfg` grammar and implement a host-testable parser.
2. [ ] Build-verify the BIOS/MBR entry point and second-stage text console.
3. [x] Implement a host-testable ext2 reader and root-relative file lookup.
4. [ ] Connect BIOS EDD disk reads to the ext2 driver in the second stage.
5. [ ] Parse `yorb.cfg` in the boot environment and present/select boot entries.
6. [ ] Load and validate ELF kernels.
7. [ ] Pass YORB boot information and kernel arguments to the kernel.
8. [ ] Add UEFI and complete the x86 / x86_64 paths.

YORB remains an early development project. The BIOS bootstrap and ext2 module are not yet integrated into a bootable kernel-loading flow.
