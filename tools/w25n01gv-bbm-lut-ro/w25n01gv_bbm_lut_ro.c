// SPDX-License-Identifier: GPL-2.0
/*
 * Read-only Winbond W25N01GV BBM LUT diagnostic for BPI-RV2.
 * Linux 6.12.85 / OpenWrt 25.12.3.
 *
 * The module performs exactly two NAND operations:
 *   GET FEATURE (0x0f), register C0
 *   READ BBM LUT (0xa5), one dummy byte, 80 data bytes
 * It contains no write-enable, SET FEATURE, LUT-program, page-program,
 * block-erase, or reset operation.
 */

#include <linux/device.h>
#include <linux/errno.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/mtd/spinand.h>
#include <linux/slab.h>
#include <linux/spi/spi.h>
#include <linux/spi/spi-mem.h>

#define BBM_LUT_OPCODE       0xA5
#define BBM_LUT_ENTRIES      20
#define BBM_LUT_ENTRY_SIZE   4
#define BBM_LUT_SIZE         (BBM_LUT_ENTRIES * BBM_LUT_ENTRY_SIZE)
#define WINBOND_MANUFACTURER 0xEF
#define W25N01GV_DEVICE_ID_0  0xAA
#define W25N01GV_DEVICE_ID_1  0x21
#define W25N01GV_REG_STATUS   0xC0

static char *spi_device_name = "spi0.0";
module_param(spi_device_name, charp, 0444);
MODULE_PARM_DESC(spi_device_name, "SPI device name (default: spi0.0)");

static int read_feature(struct spinand_device *spinand, u8 reg, u8 *value)
{
        struct spi_mem_op op = SPI_MEM_OP(
                SPI_MEM_OP_CMD(0x0f, 1),
                SPI_MEM_OP_ADDR(1, reg, 1),
                SPI_MEM_OP_NO_DUMMY,
                SPI_MEM_OP_DATA_IN(1, value, 1));

        return spi_mem_exec_op(spinand->spimem, &op);
}

static int read_bbm_lut(struct spinand_device *spinand, u8 *buf)
{
        struct spi_mem_op op = SPI_MEM_OP(
                SPI_MEM_OP_CMD(BBM_LUT_OPCODE, 1),
                SPI_MEM_OP_NO_ADDR,
                SPI_MEM_OP_DUMMY(1, 1),
                SPI_MEM_OP_DATA_IN(BBM_LUT_SIZE, buf, 1));

        return spi_mem_exec_op(spinand->spimem, &op);
}

static int __init w25n01gv_bbm_lut_ro_init(void)
{
        struct device *dev;
        struct spi_device *spi;
        struct spi_mem *mem;
        struct spinand_device *spinand;
        u8 *c0_before, *c0_after, *lut;
        int ret, i;

        pr_info("w25n01gv-bbm-lut-ro: starting read-only diagnostic on %s\n",
                spi_device_name);

        dev = bus_find_device_by_name(&spi_bus_type, NULL, spi_device_name);
        if (!dev) {
                pr_err("w25n01gv-bbm-lut-ro: SPI device %s not found\n",
                       spi_device_name);
                return -ENODEV;
        }

        /* Hold the device lock so the SPI-NAND driver cannot unbind mid-read. */
        device_lock(dev);
        spi = to_spi_device(dev);
        mem = spi_get_drvdata(spi);
        if (!mem) {
                ret = -ENODEV;
                pr_err("w25n01gv-bbm-lut-ro: SPI memory driver data missing\n");
                goto out_unlock_device;
        }

        spinand = spi_mem_get_drvdata(mem);
        if (!spinand || !spinand->spimem) {
                ret = -ENODEV;
                pr_err("w25n01gv-bbm-lut-ro: SPI-NAND driver data missing\n");
                goto out_unlock_device;
        }

        if (spinand->id.len < 3) {
                ret = -ENODEV;
                pr_err("w25n01gv-bbm-lut-ro: JEDEC ID too short (%d)\n",
                       spinand->id.len);
                goto out_unlock_device;
        }

        pr_info("w25n01gv-bbm-lut-ro: JEDEC ID (%d bytes): %*phN\n",
                spinand->id.len, spinand->id.len, spinand->id.data);

        if (spinand->id.data[0] != WINBOND_MANUFACTURER ||
            spinand->id.data[1] != W25N01GV_DEVICE_ID_0 ||
            spinand->id.data[2] != W25N01GV_DEVICE_ID_1) {
                ret = -ENODEV;
                pr_err("w25n01gv-bbm-lut-ro: ID is not W25N01GV (expected EF AA 21); refusing A5\n");
                goto out_unlock_device;
        }

        c0_before = kmalloc(1, GFP_KERNEL);
        c0_after = kmalloc(1, GFP_KERNEL);
        lut = kmalloc(BBM_LUT_SIZE, GFP_KERNEL);
        if (!c0_before || !c0_after || !lut) {
                ret = -ENOMEM;
                goto out_free;
        }

        /* Serialize direct SPI-MEM operations with the bound SPI-NAND core. */
        mutex_lock(&spinand->lock);

        ret = read_feature(spinand, W25N01GV_REG_STATUS, c0_before);
        if (ret)
                goto out_unlock;

        ret = read_bbm_lut(spinand, lut);
        if (ret)
                goto out_unlock;

        ret = read_feature(spinand, W25N01GV_REG_STATUS, c0_after);
        if (ret)
                goto out_unlock;

        pr_info("w25n01gv-bbm-lut-ro: C0 before=0x%02x after=0x%02x LUT-F=%u\n",
                *c0_before, *c0_after, !!(*c0_after & BIT(6)));

        /* Preserve the hardware bytes verbatim; decode only after datasheet-bit audit. */
        for (i = 0; i < BBM_LUT_ENTRIES; i++) {
                unsigned int off = i * BBM_LUT_ENTRY_SIZE;

                pr_info("w25n01gv-bbm-lut-ro: entry[%02d] raw=%02x %02x %02x %02x\n",
                        i, lut[off], lut[off + 1],
                        lut[off + 2], lut[off + 3]);
        }

out_unlock:
        mutex_unlock(&spinand->lock);
        if (!ret)
                pr_info("w25n01gv-bbm-lut-ro: read completed successfully\n");
        else
                pr_err("w25n01gv-bbm-lut-ro: read failed: %d\n", ret);

out_free:
        kfree(lut);
        kfree(c0_after);
        kfree(c0_before);
out_unlock_device:
        device_unlock(dev);
        put_device(dev);
        return ret;
}

static void __exit w25n01gv_bbm_lut_ro_exit(void)
{
        pr_info("w25n01gv-bbm-lut-ro: unloaded\n");
}

module_init(w25n01gv_bbm_lut_ro_init);
module_exit(w25n01gv_bbm_lut_ro_exit);

MODULE_DESCRIPTION("Read-only Winbond W25N01GV BBM LUT diagnostic");
MODULE_AUTHOR("Banana Pi BPI-RV2 project");
MODULE_LICENSE("GPL");
