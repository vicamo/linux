// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2020, MediaTek Inc.
 * Copyright (c) 2021, Intel Corporation.
 */

#include <linux/delay.h>
#include <linux/irqflags.h>
#include <linux/poll.h>
#include <linux/proc_fs.h>
#include <linux/sched.h>
#include <linux/spinlock.h>
#include <linux/string.h>
#include <linux/types.h>
#include <linux/vmalloc.h>

#include "ccci_util_log.h"
#include "ccci_common.h"
#include "mtk_util_log.h"

/************************************************************************/
/* Dump buffer part, this log type is NON block read                    */
/************************************************************************/
static struct proc_dir_entry *g_ccci_dump_proc;
#define CCCI_LOG_MAX_WRITE	512
#define CCCI_INIT_SETTING_BUF	(4096 * 2)
#define CCCI_BOOT_UP_BUF	(4096 * 16)
#define CCCI_NORMAL_BUF		(4096 * 2)
#define CCCI_REPEAT_BUF		(4096 * 32)
#define CCCI_REG_DUMP_BUF	(4096 * 64 * 2)
#define CCCI_HISTORY_BUF	(4096 * 32)

struct ccci_user_ctlb {
	unsigned int read_idx[2][CCCI_DUMP_MAX];
	unsigned int sep_cnt1[2][CCCI_DUMP_MAX];
	unsigned int sep_cnt2[2]; /* 1st MD; 2nd MD */
	unsigned int busy;
};

static spinlock_t file_lock;

static struct ccci_dump_buffer init_setting_ctlb[2];
static struct ccci_dump_buffer normal_ctlb[2];
static struct ccci_dump_buffer boot_up_ctlb[2];
static struct ccci_dump_buffer repeat_ctlb[2];
static struct ccci_dump_buffer reg_dump_ctlb[2];
static struct ccci_dump_buffer history_ctlb[2];
static int buff_bind_md_id[5];
static int md_id_bind_buf_id[5];
static int buff_en_bit_map;
static char sep_buf[64];
static char md_sep_buf[64];

struct buffer_node {
	struct ccci_dump_buffer *ctlb_ptr;
	unsigned int init_size;
	unsigned int init_attr;
	unsigned int index;
};

/* local attribute */
#define CCCI_DUMP_ATTR_BUSY	BIT(0)
#define CCCI_DUMP_ATTR_RING	BIT(1)

static inline int get_plat_capability(int md_id)
{
	int en_flag;

	/* MD1 */
	en_flag = (1 << 0);

	/* MD3 */
	en_flag |= (1 << 2);

	return (en_flag & (1 << md_id));
}

static struct buffer_node node_array[2][CCCI_DUMP_MAX + 1] = {
	{
		{&init_setting_ctlb[0], CCCI_INIT_SETTING_BUF,
			0, CCCI_DUMP_INIT},
		{&boot_up_ctlb[0], CCCI_BOOT_UP_BUF,
			CCCI_DUMP_ATTR_RING, CCCI_DUMP_BOOTUP},
		{&normal_ctlb[0], CCCI_NORMAL_BUF,
			CCCI_DUMP_ATTR_RING, CCCI_DUMP_NORMAL},
		{&repeat_ctlb[0], CCCI_REPEAT_BUF,
			CCCI_DUMP_ATTR_RING, CCCI_DUMP_REPEAT},
		{&reg_dump_ctlb[0], CCCI_REG_DUMP_BUF,
			CCCI_DUMP_ATTR_RING, CCCI_DUMP_MEM_DUMP},
		{&history_ctlb[0], CCCI_HISTORY_BUF,
			CCCI_DUMP_ATTR_RING, CCCI_DUMP_HISTORY},
	},
	{
		{&init_setting_ctlb[1], CCCI_INIT_SETTING_BUF,
			0, CCCI_DUMP_INIT},
		{&boot_up_ctlb[1], CCCI_BOOT_UP_BUF,
			CCCI_DUMP_ATTR_RING, CCCI_DUMP_BOOTUP},
		{&normal_ctlb[1], CCCI_NORMAL_BUF,
			CCCI_DUMP_ATTR_RING, CCCI_DUMP_NORMAL},
		{&repeat_ctlb[1], CCCI_REPEAT_BUF,
			CCCI_DUMP_ATTR_RING, CCCI_DUMP_REPEAT},
		{&reg_dump_ctlb[1], CCCI_REG_DUMP_BUF,
			CCCI_DUMP_ATTR_RING, CCCI_DUMP_MEM_DUMP},
		{&history_ctlb[1], CCCI_HISTORY_BUF,
			CCCI_DUMP_ATTR_RING, CCCI_DUMP_HISTORY},
	}
};

int ccci_dump_write(int md_id, int buf_type,
		    unsigned int flag, const char *fmt, ...)
{
	va_list args;
	unsigned int write_len = 0;
	unsigned long flags;
	char *temp_log;
	int this_cpu;
	char state;
	u64 ts_nsec;
	unsigned long rem_nsec;
	int buf_id;
	int can_be_write;
	int actual_write;
	struct ccci_dump_buffer *ptr;

	if (unlikely(md_id >= MAX_MD_NUM))
		return -1;

	if (unlikely(md_id < 0))
		md_id = 0;

	if (unlikely(buf_type >= CCCI_DUMP_MAX))
		return -2;

	buf_id = buff_bind_md_id[md_id];

	if (buf_id == -1)
		return -3;

	if (unlikely(node_array[buf_id][buf_type].index != buf_type))
		return -4;

	if (unlikely(!node_array[buf_id][buf_type].ctlb_ptr->buffer))
		return -5;

	ptr = node_array[buf_id][buf_type].ctlb_ptr;

	/* if ring buffer mode, write pointer always can be updated */
	/* if one short mode, when write pointer equal to buff size,
	 * that means that buffer is full
	 */
	if ((ptr->attr & CCCI_DUMP_ATTR_RING) == 0) {
		if (ptr->write_pos == ptr->buf_size)
			/* buffer full */
			return -6;
	}

	temp_log = kmalloc(CCCI_LOG_MAX_WRITE, GFP_ATOMIC);
	if (!temp_log)
		return -7;

	/* prepare time info */
	if (flag & CCCI_DUMP_TIME_FLAG) {
		state = irqs_disabled() ? '-' : ' ';
		ts_nsec = local_clock();
		rem_nsec = do_div(ts_nsec, 1000000000);
		preempt_disable();
		this_cpu = smp_processor_id();
		preempt_enable();
		write_len = snprintf(temp_log, CCCI_LOG_MAX_WRITE,
				     "[%5lu.%06lu]%c(%x)[%d:%s]",
				     (unsigned long)ts_nsec, rem_nsec / 1000, state,
				     this_cpu, current->pid, current->comm);
	}

	va_start(args, fmt);
	write_len += vsnprintf(temp_log + write_len,
		CCCI_LOG_MAX_WRITE - write_len, fmt, args);
	va_end(args);

	spin_lock_irqsave(&ptr->lock, flags);
	if (flag & CCCI_DUMP_CLR_BUF_FLAG) {
		ptr->data_size = 0;
		ptr->write_pos = 0;
	}

	if ((ptr->attr & CCCI_DUMP_ATTR_RING) == 0) {
		/* One short mode */
		if (ptr->write_pos + write_len > ptr->buf_size) {
			can_be_write = ptr->buf_size - ptr->write_pos;
			memcpy(ptr->buffer + ptr->write_pos,
			       temp_log, can_be_write);
			actual_write = can_be_write;
		} else {
			memcpy(ptr->buffer + ptr->write_pos,
			       temp_log, write_len);
			actual_write = write_len;
		}
		ptr->write_pos = ptr->write_pos + actual_write;
	} else {
		/* Ring buffer mode */
		if (ptr->write_pos + write_len > ptr->buf_size) {
			can_be_write = ptr->buf_size - ptr->write_pos;
			memcpy(ptr->buffer + ptr->write_pos,
			       temp_log, can_be_write);
			memcpy(ptr->buffer, temp_log + can_be_write,
			       write_len - can_be_write);
		} else {
			memcpy(ptr->buffer + ptr->write_pos,
			       temp_log, write_len);
		}
		actual_write = write_len;
		ptr->data_size += actual_write;
		if (ptr->data_size > ptr->buf_size)
			ptr->data_size = ptr->buf_size + 1;

		ptr->write_pos = (ptr->write_pos + actual_write) & (ptr->buf_size - 1);
	}
	if (ptr->write_pos > ptr->max_num)
		ptr->max_num = ptr->write_pos;
	spin_unlock_irqrestore(&ptr->lock, flags);

	kfree(temp_log);

	return write_len;
}

static void format_separate_str(char str[], int type)
{
	int i, j;
	char *sep_str;

	switch (type) {
	case CCCI_DUMP_INIT:
		sep_str = "[0]INIT LOG REGION";
		break;
	case CCCI_DUMP_NORMAL:
		sep_str = "[0]NORMAL LOG REGION";
		break;
	case CCCI_DUMP_BOOTUP:
		sep_str = "[0]BOOT LOG REGION";
		break;
	case CCCI_DUMP_REPEAT:
		sep_str = "[0]REPEAT LOG REGION";
		break;
	case CCCI_DUMP_MEM_DUMP:
		sep_str = "[0]MEM DUMP LOG REGION";
		break;
	case CCCI_DUMP_HISTORY:
		sep_str = "[0]HISTORY LOG REGION";
		break;
	default:
		sep_str = "[0]Unsupported REGION";
		break;
	}

	j = 0;
	for (i = 8; i < (strlen(sep_str) + 8); i++)
		str[i] = sep_str[j++];

	for (; i < (64 - 1); i++) {
		if (str[i] != '_')
			str[i] = '_';
		else
			break;
	}
}

static ssize_t ccci_dump_read(struct file *file,
			      char __user *buf, size_t size, loff_t *ppos)
{
	unsigned int available, read_len;
	int ret;
	int i;
	int has_read = 0;
	int left = size;
	int read_pos;
	int has_closed;
	int index;
	int curr;
	unsigned long flags;
	struct ccci_dump_buffer *ptr;
	struct ccci_user_ctlb *user_info;
	struct buffer_node *node_ptr;

	/* To make sure that we do not read when close */
	spin_lock_irqsave(&file_lock, flags);
	user_info = (struct ccci_user_ctlb *)file->private_data;
	if (!user_info) {
		has_closed = 1;
	} else {
		has_closed = 0;
		user_info->busy = 1;
	}
	spin_unlock_irqrestore(&file_lock, flags);

	if (has_closed)
		return 0;

	for (i = 0; i < 2; i++) {
		if (!(buff_en_bit_map & (1 << i)))
			continue;

		md_sep_buf[13] = '0' + i;
		/* dump data begin */
		node_ptr = &node_array[i][0];

		/* insert separator "===" to buf */
		curr = user_info->sep_cnt2[i];
		if (curr < 64) {
			available = 64 - curr;
			read_len = left < available ? left : available;
			if (read_len == 0)
				goto _out;
			ret = copy_to_user(&buf[has_read],
					   &md_sep_buf[curr], read_len);
			if (ret == 0) {
				has_read += read_len;
				left -= read_len;
				user_info->sep_cnt2[i] += read_len;
			} else {
				pr_notice("ccci dump: copy_to_user failed %d\n", ret);
			}
		}

		while (node_ptr->ctlb_ptr) {
			ptr = node_ptr->ctlb_ptr;
			index = node_ptr->index;
			node_ptr++;

			format_separate_str(sep_buf, index);
			/* set log title md id */
			sep_buf[9] = '0' + md_id_bind_buf_id[i];
			/* insert region separator "___" to buf */
			curr = user_info->sep_cnt1[i][index];
			if (curr < 64) {
				available = 64 - curr;
				read_len = left < available ? left : available;
				if (read_len == 0)
					goto _out;
				ret = copy_to_user(&buf[has_read],
						   &sep_buf[curr], read_len);
				if (ret == 0) {
					has_read += read_len;
					left -= read_len;
					user_info->sep_cnt1[i][index] += read_len;
				} else {
					pr_notice("ccci dump: copy_to_user failed %d\n", ret);
				}
			}

			/* insert region data */
			/* One short read */
			if ((ptr->attr & CCCI_DUMP_ATTR_RING) == 0) {
				read_pos = user_info->read_idx[i][index];
				available = ptr->write_pos - read_pos;
				if (available == 0)
					continue;
				read_len = left < available ? left : available;
				if (read_len == 0)
					goto _out;
				ret = copy_to_user(&buf[has_read],
						   ptr->buffer + read_pos, read_len);
				if (ret == 0) {
					has_read += read_len;
					left -= read_len;
					user_info->read_idx[i][index] += read_len;
				} else {
					pr_notice("ccci dump: copy_to_user failed %d\n", ret);
				}
			} else {
				/* ring buffer read */
				if (ptr->data_size > ptr->buf_size) {
					read_pos = ptr->write_pos + user_info->read_idx[i][index];
					read_pos &= ptr->buf_size - 1;
				} else {
					read_pos = user_info->read_idx[i][index];
				}
				available = ptr->data_size - user_info->read_idx[i][index];
				if (available == 0)
					continue;
				read_len = left < available ? left : available;
				if (read_len == 0)
					goto _out;
				available = read_len;
				if (read_pos + available > ptr->buf_size) {
					read_len = ptr->buf_size - read_pos;
					ret = copy_to_user(&buf[has_read],
							   ptr->buffer + read_pos,
						read_len);
					if (ret == 0) {
						has_read += read_len;
						left -= read_len;
						user_info->read_idx[i][index] += read_len;
					} else {
						pr_notice("ccci dump: copy_to_user failed %d\n",
							  ret);
					}
					ret = copy_to_user(&buf[has_read],
							   ptr->buffer,
						available - read_len);
					if (ret == 0) {
						has_read += available - read_len;
						left -= available - read_len;
						user_info->read_idx[i][index] +=
							available - read_len;
					} else {
						pr_notice("ccci dump: copy_to_user failed %d\n",
							  ret);
					}
				} else {
					ret = copy_to_user(&buf[has_read],
							   ptr->buffer + read_pos, available);
					if (ret == 0) {
						has_read += available;
						left -= available;
						user_info->read_idx[i][index] += available;
					} else {
						pr_notice("ccci dump: copy_to_user failed %d\n",
							  ret);
					}
				}
			}
		}
	}

_out:
	spin_lock_irqsave(&file_lock, flags);
	user_info->busy = 0;
	spin_unlock_irqrestore(&file_lock, flags);

	return (ssize_t)has_read;
}

static unsigned int ccci_dump_poll(struct file *fp, struct poll_table_struct *poll)
{
	return POLLIN | POLLRDNORM;
}

static int ccci_dump_open(struct inode *inode, struct file *file)
{
	struct ccci_user_ctlb *user_info;

	user_info = kzalloc(sizeof(*user_info), GFP_KERNEL);
	if (!user_info)
		return -1;

	file->private_data = user_info;
	user_info->busy = 0;
	nonseekable_open(inode, file);
	return 0;
}

static int ccci_dump_close(struct inode *inode, struct file *file)
{
	struct ccci_user_ctlb *user_info;
	unsigned long flags;
	int need_wait;

	user_info = (struct ccci_user_ctlb *)file->private_data;
	if (!user_info)
		return -1;

	do {
		spin_lock_irqsave(&file_lock, flags);
		if (user_info->busy) {
			need_wait = 1;
		} else {
			need_wait = 0;
			file->private_data = NULL;
		}
		spin_unlock_irqrestore(&file_lock, flags);
		if (need_wait)
			msleep(20);
	} while (need_wait);

	kfree(user_info);

	return 0;
}

static const struct proc_ops ccci_dump_fops = {
	.proc_read = ccci_dump_read,
	.proc_open = ccci_dump_open,
	.proc_release = ccci_dump_close,
	.proc_poll = ccci_dump_poll,
};

/* functions will be called by external */
int get_dump_buf_usage(char buf[], int size)
{
	int ret = 0;
	int i;

	for (i = 0; i < 2; i++) {
		ret += snprintf(&buf[ret], size - ret,
			"For dump buf:%d\n", i);
		ret += snprintf(&buf[ret], size - ret,
			"  init:%d\n", init_setting_ctlb[i].max_num);
		ret += snprintf(&buf[ret], size - ret,
			"  bootup:%d\n", boot_up_ctlb[i].max_num);
		ret += snprintf(&buf[ret], size - ret,
			"  normal:%d\n", normal_ctlb[i].max_num);
		ret += snprintf(&buf[ret], size - ret,
			"  repeat:%d\n", repeat_ctlb[i].max_num);
		ret += snprintf(&buf[ret], size - ret,
			"  reg_dump:%d\n", reg_dump_ctlb[i].max_num);
		ret += snprintf(&buf[ret], size - ret,
			"  history:%d\n", history_ctlb[i].max_num);
	}

	return ret;
}

void ccci_util_mem_dump(int md_id, int buf_type, void *start_addr, int len)
{
	unsigned int *curr_p = (unsigned int *)start_addr;
	unsigned char *curr_ch_p;
	int _16_fix_num = len / 16;
	int tail_num = len % 16;
	char buf[16];
	int i, j;

	if (!curr_p) {
		ccci_dump_write(md_id, buf_type, 0, "start_addr <NULL>\n");
		return;
	}
	if (len == 0) {
		ccci_dump_write(md_id, buf_type, 0, "len [0]\n");
		return;
	}

	ccci_dump_write(md_id, buf_type, 0, "Base: %p\n", start_addr);
	/* FIXME: fix section */
	for (i = 0; i < _16_fix_num; i++) {
		ccci_dump_write(md_id, buf_type, 0,
				"%03X: %08X %08X %08X %08X\n",
				i * 16, *curr_p, *(curr_p + 1),
				*(curr_p + 2), *(curr_p + 3));
		MTK_ERR_LOG("HOST", "%03X: %08X %08X %08X %08X\n",
			    i * 16, *curr_p, *(curr_p + 1),
			    *(curr_p + 2), *(curr_p + 3));
		curr_p += 4;
	}

	/* Tail section */
	if (tail_num > 0) {
		curr_ch_p = (unsigned char *)curr_p;
		for (j = 0; j < tail_num; j++) {
			buf[j] = *curr_ch_p;
			curr_ch_p++;
		}
		for (; j < 16; j++)
			buf[j] = 0;
		curr_p = (unsigned int *)buf;
		ccci_dump_write(md_id, buf_type, 0,
				"%03X: %08X %08X %08X %08X\n",
				i * 16, *curr_p, *(curr_p + 1),
				*(curr_p + 2), *(curr_p + 3));
		MTK_ERR_LOG("HOST", "%03X: %08X %08X %08X %08X\n",
			    i * 16, *curr_p, *(curr_p + 1),
			    *(curr_p + 2), *(curr_p + 3));
	}
}

/******************************************************************************/
/* Ring buffer part, this log type is block read, used for temp debug purpose */
/******************************************************************************/
void ccci_log_init(void)
{
	int i;
	int j = 0;
	struct proc_dir_entry *ccci_dump_proc = NULL;
	struct buffer_node *node_ptr = NULL;
	struct ccci_dump_buffer *ptr = NULL;

	ccci_dump_proc = proc_create("ccci_dump", 0444, NULL, &ccci_dump_fops);
	if (!ccci_dump_proc) {
		MTK_ERR_LOG("proc", "fail to create proc entry for dump\n");
		return;
	}

	g_ccci_dump_proc = ccci_dump_proc;

	spin_lock_init(&file_lock);

	for (i = 1; i < (64 - 1); i++) {
		sep_buf[i] = '_';
		md_sep_buf[i] = '=';
	}
	sep_buf[i] = '\n';
	md_sep_buf[i] = '\n';
	sep_buf[0] = '\n';
	md_sep_buf[0] = '\n';
	md_sep_buf[8] = ' ';
	md_sep_buf[9] = 'B';
	md_sep_buf[10] = 'U';
	md_sep_buf[11] = 'F';
	md_sep_buf[12] = 'F';
	md_sep_buf[14] = ' ';

	for (i = 0; i < 5; i++) {
		buff_bind_md_id[i] = -1;
		if (j >= 2)
			continue;
		if (get_plat_capability(MD_SYS1 + i)) {
			buff_bind_md_id[MD_SYS1 + i] = j;
			buff_en_bit_map |= 1 << j;
			md_id_bind_buf_id[j] = MD_SYS1 + i + 1;
			j++;
		}
	}

	for (i = 0; i < 2; i++) {
		node_ptr = &node_array[i][0];
		while (node_ptr->ctlb_ptr) {
			ptr = node_ptr->ctlb_ptr;
			spin_lock_init(&ptr->lock);
			if (buff_en_bit_map & (1 << i)) {
				/* allocate buffer */
				ptr->buffer = vmalloc(node_ptr->init_size);
				if (ptr->buffer) {
					ptr->buf_size = node_ptr->init_size;
					ptr->attr = node_ptr->init_attr;
				} else {
					MTK_ERR_LOG("proc",
						    "fail to allocate buff index %d\n",
						    node_ptr->index);
				}
			}
			node_ptr++;
		}
	}
}

void ccci_log_rel(void)
{
	int i;
	struct buffer_node *node_ptr;
	struct ccci_dump_buffer *ptr;

	if (g_ccci_dump_proc) {
		proc_remove(g_ccci_dump_proc);
		g_ccci_dump_proc = NULL;
	}

	for (i = 0; i < 2; i++) {
		node_ptr = &node_array[i][0];
		while (node_ptr->ctlb_ptr) {
			ptr = node_ptr->ctlb_ptr;

			/* free buffer */
			if (ptr->buffer) {
				vfree(ptr->buffer);
				ptr->buffer = NULL;
			}

			node_ptr++;
		}
	}
}
