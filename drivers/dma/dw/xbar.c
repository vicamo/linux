// SPDX-License-Identifier: GPL-2.0
// Copyright (C) 2019 Intel Corporation

#include <linux/acpi.h>
#include <linux/acpi_dma.h>
#include <linux/bits.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/pci.h>

#include "internal.h"

#define DMA_CTL_CH(x)			(0x1000 + (x) * 4)
#define DMA_SRC_ADDR_FILLIN(x)		(0x1100 + (x) * 4)
#define DMA_DST_ADDR_FILLIN(x)		(0x1200 + (x) * 4)
#define DMA_XBAR_SEL(x)			(0x1300 + (x) * 4)
#define DMA_CHID_CONF			(0x1400)

#define CTL_CH_TRANSFER_MODE_MASK	GENMASK(1, 0)
#define CTL_CH_TRANSFER_MODE_S2S	0
#define CTL_CH_TRANSFER_MODE_S2D	1
#define CTL_CH_TRANSFER_MODE_D2S	2
#define CTL_CH_TRANSFER_MODE_D2D	3
#define CTL_CH_RD_RS_MASK		GENMASK(4, 3)
#define CTL_CH_WR_RS_MASK		GENMASK(6, 5)
#define CTL_CH_RD_NON_SNOOP_BIT		BIT(8)
#define CTL_CH_WR_NON_SNOOP_BIT		BIT(9)

#define XBAR_SEL_DEVID_MASK		GENMASK(15, 0)
#define XBAR_SEL_RX_TX_BIT		BIT(16)
#define XBAR_SEL_RX_TX_SHIFT		16

struct dma_handshake_map_t {
	u32 request_line;
	u32 devfunc;
};

/* Hardcoded mapping table with fixed DEVFUNC values from EDS & BIOS */
static const struct dma_handshake_map_t dma_hs_maps[] = {
	/* PSE UART 0 - 5*/
	{0x40, 0x88},
	{0x41, 0x88},
	{0x42, 0x89},
	{0x43, 0x89},
	{0x44, 0x8A},
	{0x45, 0x8A},
	{0x46, 0x8B},
	{0x47, 0x8B},
	{0x48, 0x8C},
	{0x49, 0x8C},
	{0x4A, 0x8D},
	{0x4B, 0x8D},
	/* PSE I2S 0 - 1*/
	{0x4C, 0x8E},
	{0x4D, 0x8E},
	{0x4E, 0x8F},
	{0x4F, 0x8F},
	/* PSE ADC, only RX is requested by IO driver*/
	{0x80, 0xEF},
	{0x81, 0xEF},
	/* PSE I2C 0 - 7*/
	{0x82, 0xD8},
	{0x83, 0xD8},
	{0x84, 0xD9},
	{0x85, 0xD9},
	{0x86, 0xDA},
	{0x87, 0xDA},
	{0x88, 0xDB},
	{0x89, 0xDB},
	{0x8A, 0xDC},
	{0x8B, 0xDC},
	{0x8C, 0xDD},
	{0x8D, 0xDD},
	{0x8E, 0xDE},
	{0x8F, 0xDE},
	{0x90, 0xC0},
	{0x91, 0xC0},
	/* PSE SPI 0 - 3*/
	{0x92, 0x98},
	{0x93, 0x98},
	{0x94, 0x99},
	{0x95, 0x99},
	{0x96, 0x9A},
	{0x97, 0x9A},
	{0x98, 0x9B},
	{0x99, 0x9B},
	{},
};

static bool xbar_filter(struct dma_chan *chan, void *param)
{
	struct acpi_dma_spec *dma_spec = param;
	struct dw_dma_slave slave = {
		.dma_dev = dma_spec->dev,
		.src_id = dma_spec->slave_id,
		.dst_id = dma_spec->slave_id,
	};

	return dw_dma_filter(chan, &slave);
}

static u32 xbar_get_devfunc(const int slave_id, const int base_request_line)
{
	unsigned int abs_req_line = base_request_line + slave_id;
	const struct dma_handshake_map_t *entry;
	int nr_map = sizeof(dma_hs_maps) / sizeof(struct dma_handshake_map_t);

	for (entry = dma_hs_maps; entry->request_line; entry++)
		if (entry->request_line == abs_req_line)
			return entry->devfunc;

	return 0;
}

static void xbar_configure(struct acpi_dma_spec *dma_spec, struct dma_chan *chan, struct acpi_dma *adma)
{
	struct dw_dma_chip_pdata *data = dev_get_drvdata(dma_spec->dev);
	struct pci_dev *pdev = to_pci_dev(dma_spec->consumer);
	phys_addr_t base = pci_resource_start(pdev, 0);
	void __iomem *x = data->chip->regs;
	size_t d = dma_spec->index;
	int c = chan->chan_id;
	u32 value;
	u32 fixed_devfunc;

	/* Configure CHLID before XBAR MISC Reg Programming */
	dev_dbg(dma_spec->dev, "%s DMA_CHID_CONF %d\n", __func__, c);
	writel(c, x + DMA_CHID_CONF);

	/* Configure upper part of the address */
	if (d) {
		writel(upper_32_bits(base), x + DMA_SRC_ADDR_FILLIN(c));
		writel(0, x + DMA_DST_ADDR_FILLIN(c));
	} else {
		writel(0, x + DMA_SRC_ADDR_FILLIN(c));
		writel(upper_32_bits(base), x + DMA_DST_ADDR_FILLIN(c));
	}

	fixed_devfunc = xbar_get_devfunc(dma_spec->slave_id, adma->base_request_line);

	/* Configure crossbar selection */
	value = readl(x + DMA_XBAR_SEL(c));
	value &= XBAR_SEL_DEVID_MASK | XBAR_SEL_RX_TX_BIT;
	value |= fixed_devfunc;
	value |= d ? (0 << XBAR_SEL_RX_TX_SHIFT) : (1 << XBAR_SEL_RX_TX_SHIFT);
	writel(value, x + DMA_XBAR_SEL(c));

	/* Configure channel attributes */
	value = readl(x + DMA_CTL_CH(c));
	value &= CTL_CH_RD_NON_SNOOP_BIT | CTL_CH_WR_NON_SNOOP_BIT;
	value &= CTL_CH_RD_RS_MASK | CTL_CH_WR_RS_MASK;
	value &= CTL_CH_TRANSFER_MODE_MASK;
	value |= d ? CTL_CH_RD_NON_SNOOP_BIT : CTL_CH_WR_NON_SNOOP_BIT;
	value |= d ? CTL_CH_TRANSFER_MODE_S2D : CTL_CH_TRANSFER_MODE_D2S;
	writel(value, x + DMA_CTL_CH(c));
}

static struct dma_chan *xbar_xlate(struct acpi_dma_spec *dma_spec, struct acpi_dma *adma)
{
	struct acpi_dma_filter_info *info = adma->data;
	struct dma_chan *chan;

	if (!info || !info->filter_fn)
		return NULL;

	chan = dma_request_channel(info->dma_cap, info->filter_fn, dma_spec);
	if (!chan)
		return NULL;

	xbar_configure(dma_spec, chan, adma);
	return chan;
}

static void xbar_controller_register(struct dw_dma *dw)
{
	struct device *dev = dw->dma.dev;
	struct acpi_dma_filter_info *info;
	int ret;

	if (!has_acpi_companion(dev))
		return;

	info = devm_kzalloc(dev, sizeof(*info), GFP_KERNEL);
	if (!info)
		return;

	dma_cap_zero(info->dma_cap);
	dma_cap_set(DMA_SLAVE, info->dma_cap);
	info->filter_fn = xbar_filter;

	ret = acpi_dma_controller_register(dev, xbar_xlate, info);
	if (ret)
		dev_err(dev, "could not register acpi_dma_controller\n");
}

static void xbar_controller_free(struct dw_dma *dw)
{
	struct device *dev = dw->dma.dev;

	if (!has_acpi_companion(dev))
		return;

	acpi_dma_controller_free(dev);
}

int idma32_xbar_probe(struct dw_dma_chip *chip)
{
	int ret;

	ret = idma32_dma_probe(chip);
	if (ret)
		return ret;

	xbar_controller_register(chip->dw);
	return 0;
}
EXPORT_SYMBOL_GPL(idma32_xbar_probe);

int idma32_xbar_remove(struct dw_dma_chip *chip)
{
	xbar_controller_free(chip->dw);
	return idma32_dma_remove(chip);
}
EXPORT_SYMBOL_GPL(idma32_xbar_remove);
