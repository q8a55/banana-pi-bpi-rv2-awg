# W25N01GV BBM LUT read-only diagnostic

Target: Banana Pi BPI-RV2 NAND, OpenWrt 25.12.3, Linux 6.12.85, Siflower SF21.

This external kernel module is intended to read, and only read:

- the already-probed SPI-NAND JEDEC ID from the Linux SPI-NAND core;
- feature register C0 using GET FEATURE (`0x0f`);
- the 20-entry / 80-byte BBM LUT using READ BBM LUT (`0xa5`).

Before sending `0xa5`, the module requires the exact three-byte ID `EF AA 21` (Winbond W25N01GV). Other Winbond parts are rejected. LUT entries are logged as four raw bytes; no field decoding is asserted until the bit layout is independently verified against the applicable datasheet revision.

The module uses the existing SPI-NAND driver's `spinand->lock` and holds the SPI device lock during the diagnostic to serialize against normal NAND I/O and driver unbind. It performs no write, erase, reset, WREN, SET FEATURE, or LUT-program operation. It does not register a persistent interface.

## Build constraints

The workflow reconstructs the exact OpenWrt 25.12.3 / Linux 6.12.85 kernel ABI from the firmware and pinned OpenWrt source commit. It must match:

- ABI: `a85e1c832b1c41a8efb4b9c2d2aad5bb`
- vermagic: `6.12.85 SMP mod_unload riscv`
- ELF machine: RISC-V

A successful kernel build is not proof that the external module compiles. The Actions run must pass module compilation, modpost, ELF, and vermagic checks before the artifact is considered usable. The workflow only creates an Actions artifact; it never copies or loads the module on the board.

Do not substitute another kernel build, patch vermagic, bypass APK kernel ABI checks, or run `insmod` without a separate review and explicit operator approval.

## Provenance note

This source is a revised reconstruction based on the V43 project checkpoint. It is not byte-identical to the missing historical V42 source archive and must not inherit that archive's SHA-256.
