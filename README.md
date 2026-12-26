# YORB

**YNU-Organized-Reflexive-Bootloader**

YORB is an independent bootloader project by YNU Systems. It is being developed to load kernels such as Yumnei without depending on Limine or another third-party bootloader.

## Current status

- The C11 `yorb.cfg` parser and host-side validator are implemented.
- The BIOS MBR bootstrap checks for INT 13h Extensions (EDD), loads the 16 KiB second stage from LBAs 1–32, and transfers control to it.
- The BIOS second stage scans the four primary MBR partition entries, uses EDD to read each candidate partition's ext2 superblock, and reports the first ext2 partition it finds.
- A read-only classic ext2 C reader is implemented and host-testable. It supports 1, 2, and 4 KiB blocks, root-relative path lookup, and direct through triple-indirect block mapping.
- A host-testable ELF loader validates and loads little-endian ELF32/i386 and ELF64/x86-64 `PT_LOAD` segments through a physical-memory write callback. It checks segment bounds, overlap, alignment, architecture, and executable entry-point coverage.
- A versioned boot-information ABI is defined for x86 and x86_64 kernels. It carries physical addresses for the memory map and command line, boot-volume details, flags, and the selected entry name.
- The ELF loader and boot-information ABI are **not yet connected to the real-mode BIOS stage**. The stage currently detects an ext2 partition only; it does not load `yorb.cfg`, select an entry, load an ELF kernel, or hand off to a kernel.
- BIOS execution still needs emulator validation. A successful host test does not prove that the BIOS assembly works on real firmware.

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

The parser requires `sys`, `tmo`, at least one entry, and a `boot` path in every entry.

## Build and test

A C11 compiler, Make, and Python 3 are required for the host tools. NASM is additionally required for the BIOS bootstrap.

```sh
make
make test
make check-config
make bios-stage
```

To install YORB's boot code into a **disk-image file** while preserving its existing four MBR partition entries:

```sh
make patch-mbr IMAGE=path/to/disk.img
```

This command modifies only the first 446 bytes of boot code and the final MBR signature bytes. It refuses non-regular files; it is intended for disk-image files, not physical disks.

The BIOS bootstrap artifacts are:

- `build/yorb-mbr.bin`: exactly 512 bytes.
- `build/yorb-stage2.bin`: 16 KiB second stage, loaded from LBAs 1–32.
- `build/yorb-bios-bootstrap.bin`: the MBR followed by the second stage.

The current bootstrap reserves LBAs 0–32. A partitioned disk layout must keep its first partition beyond this reserved area (for example, starting at LBA 2048).

## Roadmap

1. [x] Define the initial `yorb.cfg` grammar and implement a host-testable parser.
2. [x] Add the BIOS MBR entry point and fixed-size second stage.
3. [x] Add BIOS EDD sector reads and primary-partition ext2-superblock detection.
4. [x] Add a host-testable read-only ext2 filesystem reader.
5. [x] Add host-testable ELF32/ELF64 segment loading and a versioned boot-information ABI.
6. [ ] Connect the BIOS disk service to the ext2 reader in the boot environment.
7. [ ] Read and parse `yorb.cfg` during boot and present/select boot entries.
8. [ ] Connect ELF loading and the boot-information ABI to the BIOS handoff.
9. [ ] Add UEFI and complete the x86 / x86_64 paths.

YORB is still an early development project and is not yet a complete or kernel-booting bootloader.
