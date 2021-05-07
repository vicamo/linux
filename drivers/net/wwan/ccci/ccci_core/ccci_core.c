// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/module.h>

#include "ccci_core.h"
#include "../fsm/ccci_fsm.h"
#include "../port/ccci_port.h"
#include "../ccci_util/ccci_util_lib_main.h"
#include "../ccci_util/ccci_util_lib_sys.h"

#include "../label.h"
#include "../ccci_core/modem_sys.h"

static void *dev_class;

static void ccci_md_obj_release(struct kobject *kobj)
{
	MTK_PR_NOTICE(CORE, "md kobject release\n");
}

static int boot_md_show(int md_id, char *buf, int size)
{
	int curr = 0;

	if (get_modem_is_enabled(md_id))
		curr += snprintf(&buf[curr], size, "md%d:%d",
			md_id + 1, ccci_fsm_get_md_state(md_id));
	return curr;
}

static int boot_md_store(int md_id)
{
	return -EACCES;
}

static ssize_t ccci_md_attr_show(struct kobject *kobj,
				 struct attribute *attr, char *buf)
{
	ssize_t len = 0;
	struct ccci_md_attribute *a =
		container_of(attr, struct ccci_md_attribute, attr);

	if (a->show)
		len = a->show(a->modem, buf);

	return len;
}

static ssize_t ccci_md_attr_store(struct kobject *kobj,
				  struct attribute *attr, const char *buf, size_t count)
{
	ssize_t len = 0;
	struct ccci_md_attribute *a =
		container_of(attr, struct ccci_md_attribute, attr);

	if (a->store)
		len = a->store(a->modem, buf, count);

	return len;
}

static const struct sysfs_ops ccci_md_sysfs_ops = {
	.show = ccci_md_attr_show,
	.store = ccci_md_attr_store
};

static struct attribute *ccci_md_default_attrs[] = {
	NULL
};

static struct kobj_type ccci_md_ktype = {
	.release = ccci_md_obj_release,
	.sysfs_ops = &ccci_md_sysfs_ops,
	.default_attrs = ccci_md_default_attrs
};

void ccci_sysfs_add_md(int md_id, void *kobj)
{
	ccci_sysfs_add_modem(md_id, (void *)kobj, (void *)&ccci_md_ktype,
			     boot_md_show, boot_md_store);
}

void ccci_sysfs_remove_md(int md_id, void *kobj)
{
	ccci_sysfs_remove_modem(md_id, (void *)kobj);
}

int ccci_register_dev_node(const char *name, int major_id, int minor)
{
	int ret = 0;
	dev_t dev_n;
	struct device *dev;

	dev_n = MKDEV(major_id, minor);
	dev = device_create(dev_class, NULL, dev_n, NULL, "%s", name);

	if (IS_ERR(dev))
		ret = PTR_ERR(dev);

	return ret;
}

int ccci_unregister_dev_node(int major_id, int minor)
{
	device_destroy(dev_class, MKDEV(major_id, minor));

	return 0;
}

int ccci_init(void)
{
	int ret;

	MTK_PR_INFO(CORE, "" LABEL "\n");
	ret = ccci_util_init();
	dev_class = class_create(THIS_MODULE, "ccci_node");
	ccci_subsys_bm_init();

	return ret;
}

void ccci_uninit(void)
{
	MTK_PR_INFO(CORE, "Enter\n");
	ccci_subsys_bm_uninit();

	if (dev_class) {
		class_destroy(dev_class);
		dev_class = NULL;
	}
	ccci_util_exit();
}
module_param(brom_dl_flag, ushort, 0644);
MODULE_PARM_DESC(brom_dl_flag, "control dl behavior\n");
