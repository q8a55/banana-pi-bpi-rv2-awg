
# Banana Pi BPI-RV2 — AmneziaWG

Dedicated build project for Banana Pi BPI-RV2 NAND running OpenWrt 25.12.3.

## Confirmed device parameters

| Parameter | Value |
|---|---|
| Board | Bananapi BPI-RV2 NAND |
| OpenWrt | 25.12.3 |
| Revision | r32912-6639b15f62 |
| Target | siflower/sf21 |
| Architecture | riscv64_generic |
| Kernel | 6.12.85 |
| Installed kernel ABI | a85e1c832b1c41a8efb4b9c2d2aad5bb |
| Kernel package | 6.12.85~a85e1c832b1c41a8efb4b9c2d2aad5bb-r1 |

## Build safety

The Linux kernel version alone does not establish module compatibility.

The SDK must contain the exact kernel ABI used by the running device. The build must stop if the SDK ABI differs.

Never patch or fake vermagic.
Never bypass APK kernel dependency checks.
Never install packages automatically on the router.

## Build stages

1. Inspect the official OpenWrt SDK.
2. Verify its embedded LINUX_VERMAGIC.
3. Confirm required kernel symbols and module dependencies.
4. Build AmneziaWG and required dependencies.
5. Verify package metadata and checksums.
6. Publish APK packages as GitHub Release assets.

## Official SDK

https://downloads.openwrt.org/releases/25.12.3/targets/siflower/sf21/

## Security

Do not commit VPN private keys, VLESS links, passwords, access tokens or personal configuration exports.
