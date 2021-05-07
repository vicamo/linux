// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/slab.h>
#include <linux/kobject.h>

#include "ccci_util_log.h"
#include "ccci_util_lib_sys.h"
#include "ccci_util_lib_main.h"
#include "ccci_common.h"

#define CCCI_KOBJ_NAME "ccci"

static struct ccci_info *ccci_sys_info;

struct ccci_info {
	struct kobject kobj;
	unsigned int ccci_attr_count;
};

struct ccci_attribute {
	struct attribute attr;
	ssize_t (*show)(char *buf);
	ssize_t (*store)(const char *buf, size_t count);
};

#define CCCI_ATTR(_name, _mode, _show, _store)			\
static struct ccci_attribute ccci_attr_##_name = {		\
	.attr = {.name = __stringify(_name), .mode = _mode },	\
	.show = _show,						\
	.store = _store,					\
}

static void ccci_obj_release(struct kobject *kobj)
{
	struct ccci_info *ccci_info_temp =
		container_of(kobj, struct ccci_info, kobj);

	kfree(ccci_info_temp);
	ccci_sys_info = NULL;	/* as ccci_info_temp==ccci_sys_info */
}

static ssize_t ccci_attr_show(struct kobject *kobj,
			      struct attribute *attr, char *buf)
{
	ssize_t len = 0;
	struct ccci_attribute *a =
		container_of(attr, struct ccci_attribute, attr);

	if (a->show)
		len = a->show(buf);

	return len;
}

static ssize_t ccci_attr_store(struct kobject *kobj,
			       struct attribute *attr,
			       const char *buf, size_t count)
{
	ssize_t len = 0;
	struct ccci_attribute *a =
		container_of(attr, struct ccci_attribute, attr);

	if (a->store)
		len = a->store(buf, count);

	return len;
}

static const struct sysfs_ops ccci_sysfs_ops = {
	.show = ccci_attr_show,
	.store = ccci_attr_store
};

/*======================================= */
/* CCCI common sys attribute part */
/*======================================= */
/* Sys -- boot status */
static get_status_func_t get_status_func[MAX_MD_NUM];
static boot_md_func_t boot_md_func[MAX_MD_NUM];

/* Sys -- enable status */
static ssize_t ccci_md_enable_show(char *buf)
{
	int i;
	char md_en[MAX_MD_NUM + 1] = {0};

	for (i = 0; i < MAX_MD_NUM; i++) {
		if (get_modem_is_enabled(MD_SYS1 + i))
			md_en[i] = 'E';
		else
			md_en[i] = 'D';
	}

	/* Final string */
	return snprintf(buf, 32, "(MD0->MD%d)%s\n", MAX_MD_NUM - 1, md_en);
}

static ssize_t ccci_md_enable_store(const char *buf, size_t count)
{
	return count;
}

CCCI_ATTR(md_en, 0660, &ccci_md_enable_show, &ccci_md_enable_store);

/* Sys -- dump buff usage */
static ssize_t ccci_dump_buff_usage_show(char *buf)
{
	return get_dump_buf_usage(buf, 4095);
}

static ssize_t ccci_dump_buff_usage_store(const char *buf, size_t count)
{
	return count;
}

CCCI_ATTR(dump_max, 0660,
	  &ccci_dump_buff_usage_show, &ccci_dump_buff_usage_store);

/* Sys -- Version */
/* Version can be checked by User Applications */
static unsigned int ccci_port_ver = 6;
static ssize_t ccci_version_show(char *buf)
{
	return snprintf(buf, 16, "%d\n", ccci_port_ver);
}

static ssize_t ccci_version_store(const char *buf, size_t count)
{
	return count;
}

CCCI_ATTR(version, 0644, &ccci_version_show, &ccci_version_store);

#define MAX_ARG_CNT 10

struct CMD_TBL_T {
	char name[256];
	int (*cb_func)(int argc, char **argv);
};

static struct CMD_TBL_T ccci_pc_cmd_tbl[] = {
	{"ccci.jp_bl_cmd", &brom_jp_bl_cmd_test},
	{"ccci.except_flow_test", &exception_flow_test},
	{"ccci.low_p_test", &cldma_low_power_test},
	{"ccci.fsm_state_test", &fsm_state_test},
};

static int ccci_test_attr_call_function(char *buf)
{
	int i, ret;
	int argc;
	char *argv[MAX_ARG_CNT];

	argc = 0;
	do {
		argv[argc] = strsep(&buf, " ");
		pr_notice("%d: %s\n", argc, argv[argc]);
		argc++;
	} while (buf);

	for (i = 0; i < sizeof(ccci_pc_cmd_tbl) / sizeof(struct CMD_TBL_T); i++) {
		if (!strcmp(ccci_pc_cmd_tbl[i].name, argv[0]) &&
		    ccci_pc_cmd_tbl[i].cb_func) {
			ret = ccci_pc_cmd_tbl[i].cb_func(argc, argv);
			for (i = 0; i < argc; i++)
				pr_notice("%d: %s\n", i, argv[i]);
			pr_notice("RESULT: %s\n", (!ret ? "PASS" : "FAIL"));

			return ret;
		}
	}

	return -1;
}

static ssize_t ccci_test_show(char *buf)
{
	int i;
	unsigned int ptr;

	ptr = 0;
	for (i = 0; i < sizeof(ccci_pc_cmd_tbl) / sizeof(struct CMD_TBL_T); i++) {
		sprintf(buf + ptr, "%s\n", ccci_pc_cmd_tbl[i].name);
		ptr = ptr + strlen(ccci_pc_cmd_tbl[i].name) + 1;
	}

	return ptr;
}

static ssize_t ccci_test_store(const char *buf, size_t n)
{
	int retval;
	char *ch;

	pr_notice("ccci_test is operated\n");
	ch = kmalloc(n, GFP_KERNEL);
	if (unlikely(!ch)) {
		pr_err("alloc ch fail\n");
		return -ENOMEM;
	}
	memcpy(ch, buf, n);
	if (ch[n - 1] == '\n')
		ch[n - 1] = '\0';

	retval = ccci_test_attr_call_function(ch);

	if (retval < 0) {
		pr_notice("pcie cli fail\n");
		kfree(ch);
		return -1;
	}

	kfree(ch);
	pr_notice("%s", buf);

	return n;
}

CCCI_ATTR(ccci_test, 0664, &ccci_test_show, &ccci_test_store);

/* Sys -- Add to group */
static struct attribute *ccci_default_attrs[] = {
	&ccci_attr_version.attr,
	&ccci_attr_md_en.attr,
	&ccci_attr_dump_max.attr,
	&ccci_attr_ccci_test.attr,
	NULL
};

static struct kobj_type ccci_ktype = {
	.release = ccci_obj_release,
	.sysfs_ops = &ccci_sysfs_ops,
	.default_attrs = ccci_default_attrs
};

int ccci_sysfs_add_modem(int md_id, void *kobj, void *ktype,
			 get_status_func_t get_sta_func, boot_md_func_t boot_func)
{
	int ret;
	static int md_add_flag;

	md_add_flag = 0;
	if (!ccci_sys_info) {
		ccci_dump_write(0, CCCI_DUMP_INIT, CCCI_DUMP_TIME_FLAG,
				"0:util common sys not ready\n");
		return -CCCI_ERR_SYSFS_NOT_READY;
	}

	if (md_add_flag & (1 << md_id)) {
		ccci_dump_write(0, CCCI_DUMP_INIT, CCCI_DUMP_TIME_FLAG,
				"0:util md%d sys dup add\n", md_id + 1);
		return -CCCI_ERR_SYSFS_NOT_READY;
	}

	ret = kobject_init_and_add((struct kobject *)kobj,
				   (struct kobj_type *)ktype,
		&ccci_sys_info->kobj, "mdsys%d", md_id + 1);
	if (ret < 0) {
		kobject_put(kobj);
		ccci_dump_write(0, CCCI_DUMP_INIT, CCCI_DUMP_TIME_FLAG,
				"0:util fail to add md kobject\n", md_id);
	} else {
		md_add_flag |= (1 << md_id);
		get_status_func[md_id] = get_sta_func;
		boot_md_func[md_id] = boot_func;
	}

	return ret;
}

int ccci_sysfs_remove_modem(int md_id, void *kobj)
{
	static int md_add_flag;

	md_add_flag = 0;
	if (!ccci_sys_info) {
		ccci_dump_write(0, CCCI_DUMP_INIT, CCCI_DUMP_TIME_FLAG,
				"0:util common sys not ready\n");
		return -CCCI_ERR_SYSFS_NOT_READY;
	}

	if (md_add_flag & (1 << md_id)) {
		ccci_dump_write(0, CCCI_DUMP_INIT, CCCI_DUMP_TIME_FLAG,
				"0:util md%d sys dup add\n", md_id + 1);
		return -CCCI_ERR_SYSFS_NOT_READY;
	}
	if (kobj)
		kobject_put(kobj);

	return 0;
}

int ccci_common_sysfs_init(void)
{
	int ret, i;

	ccci_dump_write(0, CCCI_DUMP_INIT, CCCI_DUMP_TIME_FLAG,
			"0:util %s: entry\n", __func__);
	ccci_dump_write(0, CCCI_DUMP_NORMAL, CCCI_DUMP_TIME_FLAG,
			"0:util %s: entry\n", __func__);

	ccci_sys_info = kmalloc(sizeof(*ccci_sys_info), GFP_KERNEL);
	if (!ccci_sys_info)
		return -ENOMEM;

	memset(ccci_sys_info, 0, sizeof(struct ccci_info));

	ret = kobject_init_and_add(&ccci_sys_info->kobj,
				   &ccci_ktype, kernel_kobj, CCCI_KOBJ_NAME);
	if (ret < 0) {
		kobject_put(&ccci_sys_info->kobj);
		ccci_dump_write(0, CCCI_DUMP_INIT, CCCI_DUMP_TIME_FLAG,
				"0:util fail to add ccci kobject\n");
		return ret;
	}
	for (i = 0; i < MAX_MD_NUM; i++) {
		get_status_func[i] = NULL;
		boot_md_func[i] = NULL;
	}

	ccci_sys_info->ccci_attr_count = ARRAY_SIZE(ccci_default_attrs) - 1;

	ccci_dump_write(0, CCCI_DUMP_INIT, CCCI_DUMP_TIME_FLAG,
			"0:util ccci attr cnt %d\n", ccci_sys_info->ccci_attr_count);
	ccci_dump_write(0, CCCI_DUMP_NORMAL, CCCI_DUMP_TIME_FLAG,
			"0:util ccci attr cnt %d\n", ccci_sys_info->ccci_attr_count);
	return ret;
}

void ccci_common_sysfs_rel(void)
{
	kobject_put(&ccci_sys_info->kobj);
	kfree(ccci_sys_info);
	ccci_sys_info = NULL;
}
