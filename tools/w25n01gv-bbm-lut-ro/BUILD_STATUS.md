# BBM LUT RO module — build status

Status: prepared for isolated feature-branch review; not yet compiled.

## Files

- `tools/w25n01gv-bbm-lut-ro/w25n01gv_bbm_lut_ro.c`
- `tools/w25n01gv-bbm-lut-ro/Makefile`
- `.github/workflows/recover-kernel-abi.yml`
- `README.md`

## Changes in this revision

1. Require exact JEDEC ID `EF AA 21` before issuing opcode `0xA5`; manufacturer-only matching was too broad.
2. Define the status feature register explicitly as `0xC0`; do not rely on an undefined `REG_STATUS` identifier.
3. Hold the SPI device lock during access to prevent driver unbind while using SPI-NAND private state.
4. Retain `spinand->lock` around all direct NAND operations to serialize with the SPI-NAND core.
5. Log the 80 LUT bytes verbatim as 20 four-byte entries. No unverified LBA/PBA/state decoding is presented.
6. Locate `Module.symvers` beside the unique generated kernel `.vermagic` file rather than searching all build directories and assuming only one exists.

## Read-only boundary

The source contains only two SPI-MEM operations:

- GET FEATURE `0x0F`, register `0xC0`, one byte input.
- READ BBM LUT `0xA5`, one dummy byte, 80 bytes input.

No WREN, SET FEATURE, `0xA1`, page program, block erase, or reset operation is present.

## Target invariants

- OpenWrt 25.12.3
- Linux 6.12.85
- target `siflower/sf21`
- ABI `a85e1c832b1c41a8efb4b9c2d2aad5bb`
- expected vermagic `6.12.85 SMP mod_unload riscv`
- pinned OpenWrt commit `6639b15f624e51eb574b187bdd3361ad28f5a88d`

## Not yet verified

- Actual kernel compile and exact `.vermagic` recovery in current Actions run.
- External module compilation and modpost.
- `modinfo` vermagic and RISC-V ELF header.
- Runtime behavior on the physical board.

No module has been loaded and no NAND operation has been sent to the board. The workflow does not deploy anything to the device.

## Source provenance

This is a revised reconstruction. It is not byte-identical to the historical V42 archive (`w25n01gv-bbm-lut-ro-source.tar.gz`, historical SHA-256 `8e97cc293aa70df6744727d71198db119d9d716c47162b2675597fdd4a86bc85`). Do not reuse that historical hash for these files.
