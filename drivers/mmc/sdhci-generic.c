// SPDX-License-Identifier: GPL-2.0+
// Based on bcmstb-sdhci
/*
 * (C) Copyright 2018  Cisco Systems, Inc.
 * (C) Copyright 2019  Synamedia
 *
 * Author: Thomas Fitzsimmons <fitzsim@fitzsim.org>
 */

#include <common.h>
#include <dm.h>
#include <malloc.h>
#include <sdhci.h>

struct sdhci_generic_plat {
	struct mmc_config cfg;
	struct mmc mmc;
};

static int sdhci_generic_bind(struct udevice *dev)
{
	struct sdhci_generic_plat *plat = dev_get_plat(dev);

	return sdhci_bind(dev, &plat->mmc, &plat->cfg);
}

static u32 sdhci_generic_readl_no_fence(struct sdhci_host *host, int reg)
{
	// CVA6 has fences that take ~500 cycles and a LSU that
	// does not parallelize on io addresses
	return *(volatile u32*)(host->ioaddr + reg);
}

static void sdhci_generic_writel_no_fence(struct sdhci_host *host, u32 val, int reg)
{
	// CVA6 has fences that take ~500 cycles and a LSU that
	// does not parallelize on io addresses
	*(volatile u32*)(host->ioaddr + reg) = val;
}

static const struct sdhci_ops sdhci_generic_ops = {
	.write_l = sdhci_generic_writel_no_fence,
	.read_l  = sdhci_generic_readl_no_fence,
};

static int sdhci_generic_probe(struct udevice *dev)
{
	struct mmc_uclass_priv *upriv = dev_get_uclass_priv(dev);
	struct sdhci_generic_plat *plat = dev_get_plat(dev);
	struct sdhci_host *host = dev_get_priv(dev);
	fdt_addr_t base;
	int ret;

	base = dev_read_addr(dev);
	if (base == FDT_ADDR_T_NONE)
		return -EINVAL;

	host->name = dev->name;
	host->ioaddr = (void *)base;
	host->ops = &sdhci_generic_ops;

	ret = mmc_of_parse(dev, &plat->cfg);
	if (ret)
		return ret;

	host->mmc = &plat->mmc;
	host->mmc->dev = dev;
	// autodetect both minimum and maximum frequency
	ret = sdhci_setup_cfg(&plat->cfg, host, 0, 0);
	if (ret)
		return ret;

	upriv->mmc = &plat->mmc;
	host->mmc->priv = host;

	return sdhci_probe(dev);
}

static const struct udevice_id generic_sdhci_of_match[] = {
	{ .compatible = "sdhci" },
	{ }
};

U_BOOT_DRIVER(sdhci_generic) = {
	.name = "sdhci-generic",
	.id = UCLASS_MMC,
	.of_match = generic_sdhci_of_match,
	.ops = &sdhci_ops,
	.bind = sdhci_generic_bind,
	.probe = sdhci_generic_probe,
	.priv_auto	= sizeof(struct sdhci_host),
	.plat_auto	= sizeof(struct sdhci_generic_plat),
};
