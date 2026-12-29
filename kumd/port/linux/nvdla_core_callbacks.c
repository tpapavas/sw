/*
 * Copyright (c) 2017-2018, NVIDIA CORPORATION. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License version 2
 * as published by the Free Software Foundation; or, when distributed
 * separately from the Linux kernel or incorporated into other
 * software packages, subject to the following license:
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *  * Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *  * Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *  * Neither the name of NVIDIA CORPORATION nor the names of its
 *    contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <error.h>
#include <errno.h>

#include <stdarg.h>

/*
#include <linux/dma-buf.h>
#include <linux/dma-mapping.h>
#include <linux/fs.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/irqdomain.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/of_irq.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/printk.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/time.h>
#include <linux/uaccess.h>
*/

// #include <nvdla_interface.h>
// #include <nvdla_linux.h>
#include <nvdla_ioctl.h>

#include "nvdla_interface.h"
#include "nvdla_linux.h"

#include "gem5/m5ops.h"

/* SystemC (CMOD) NVDLA: register reads are split-phase (read_reg,
 * then poll got_response, then get_data). Define this only for the
 * Verilated NVDLA, where read_reg returns the data directly. */
// #define NVDLA_VERILATED

static struct nvdla_config nvdla_config_os_initial = {
	.atom_size = 32,
	.bdma_enable = true,
	.rubik_enable = true,
	.weight_compress_support = true,
};

static struct nvdla_config nvdla_config_small = {
	.atom_size = 8,
	.bdma_enable = false,
	.rubik_enable = false,
	.weight_compress_support = false,
};

static struct nvdla_config nvdla_config_large = {
	.atom_size = 32,
	.bdma_enable = false,
	.rubik_enable = false,
	.weight_compress_support = false,
};

/*
void dla_debug(const char *str, ...)
{
	va_list args;
	va_start(args, str);
	vprintk(pr_fmt(str), args);
	va_end(args);
}

void dla_info(const char *str, ...)
{
	va_list args;
	va_start(args, str);
	vprintk(str, args);
	va_end(args);
}

void dla_warn(const char *str, ...)
{
	va_list args;
	va_start(args, str);
	vprintk(str, args);
	va_end(args);
}

void dla_error(const char *str, ...)
{
	va_list args;
	va_start(args, str);
	vprintk(str, args);
	va_end(args);
}
*/

void *dla_memset(void *src, int ch, uint64_t len)
{
	return memset(src, ch, len);
}

void *dla_memcpy(void *dest, const void *src, uint64_t len)
{
	return memcpy(dest, src, len);
}

int64_t dla_get_time_us(void)
{
	// return ktime_get_ns() / NSEC_PER_USEC;
	return 0;
}

#ifdef NVDLA_VERILATED
void dla_start_count_bdma_0(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_start_count_bdma_0(nvdla_dev->current_dla_id);
}

void dla_end_count_bdma_0(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_end_count_bdma_0(nvdla_dev->current_dla_id);
}

void dla_start_count_bdma_1(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_start_count_bdma_1(nvdla_dev->current_dla_id);
}

void dla_end_count_bdma_1(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_end_count_bdma_1(nvdla_dev->current_dla_id);
}

void dla_start_count_cdp_0(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_start_count_cdp_0(nvdla_dev->current_dla_id);
}

void dla_end_count_cdp_0(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_end_count_cdp_0(nvdla_dev->current_dla_id);
}

void dla_start_count_cdp_1(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_start_count_cdp_1(nvdla_dev->current_dla_id);
}

void dla_end_count_cdp_1(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_end_count_cdp_1(nvdla_dev->current_dla_id);
}

void dla_start_count_cmac_0(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_start_count_cmac_0(nvdla_dev->current_dla_id);
}

void dla_end_count_cmac_0(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_end_count_cmac_0(nvdla_dev->current_dla_id);
}

void dla_start_count_cmac_1(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_start_count_cmac_1(nvdla_dev->current_dla_id);
}

void dla_end_count_cmac_1(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_end_count_cmac_1(nvdla_dev->current_dla_id);
}

void dla_start_count_pdp_0(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_start_count_pdp_0(nvdla_dev->current_dla_id);
}

void dla_end_count_pdp_0(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_end_count_pdp_0(nvdla_dev->current_dla_id);
}

void dla_start_count_pdp_1(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_start_count_pdp_1(nvdla_dev->current_dla_id);
}

void dla_end_count_pdp_1(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_end_count_pdp_1(nvdla_dev->current_dla_id);
}

void dla_start_count_rubik_0(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_start_count_rubik_0(nvdla_dev->current_dla_id);
}

void dla_end_count_rubik_0(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_end_count_rubik_0(nvdla_dev->current_dla_id);
}

void dla_start_count_rubik_1(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_start_count_rubik_1(nvdla_dev->current_dla_id);
}

void dla_end_count_rubik_1(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_end_count_rubik_1(nvdla_dev->current_dla_id);
}

void dla_start_count_sdp_0(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_start_count_sdp_0(nvdla_dev->current_dla_id);
}

void dla_end_count_sdp_0(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_end_count_sdp_0(nvdla_dev->current_dla_id);
}

void dla_start_count_sdp_1(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_start_count_sdp_1(nvdla_dev->current_dla_id);
}

void dla_end_count_sdp_1(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_end_count_sdp_1(nvdla_dev->current_dla_id);
}

void dla_start_count_cacc_0(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_start_count_cacc_0(nvdla_dev->current_dla_id);
}

void dla_end_count_cacc_0(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_end_count_cacc_0(nvdla_dev->current_dla_id);
}

void dla_start_count_cacc_1(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_start_count_cacc_1(nvdla_dev->current_dla_id);
}

void dla_end_count_cacc_1(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_end_count_cacc_1(nvdla_dev->current_dla_id);
}

void dla_start_count_cdma_dat_0(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_start_count_cdma_dat_0(nvdla_dev->current_dla_id);
}

void dla_end_count_cdma_dat_0(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_end_count_cdma_dat_0(nvdla_dev->current_dla_id);
}

void dla_start_count_cdma_dat_1(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_start_count_cdma_dat_1(nvdla_dev->current_dla_id);
}

void dla_end_count_cdma_dat_1(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_end_count_cdma_dat_1(nvdla_dev->current_dla_id);
}


void dla_start_count_cdma_wt_0(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_start_count_cdma_wt_0(nvdla_dev->current_dla_id);
}


void dla_end_count_cdma_wt_0(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_end_count_cdma_wt_0(nvdla_dev->current_dla_id);
}


void dla_start_count_cdma_wt_1(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_start_count_cdma_wt_1(nvdla_dev->current_dla_id);
}

void dla_end_count_cdma_wt_1(void *driver_context)
{
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)driver_context;
	m5_nvdla_end_count_cdma_wt_1(nvdla_dev->current_dla_id);
}
#else
void dla_start_count_bdma_0(void *driver_context) {}
void dla_end_count_bdma_0(void *driver_context) {}
void dla_start_count_bdma_1(void *driver_context) {}
void dla_end_count_bdma_1(void *driver_context) {}
void dla_start_count_cdp_0(void *driver_context) {}
void dla_end_count_cdp_0(void *driver_context) {}
void dla_start_count_cdp_1(void *driver_context) {}
void dla_end_count_cdp_1(void *driver_context) {}
void dla_start_count_cmac_0(void *driver_context) {}
void dla_end_count_cmac_0(void *driver_context) {}
void dla_start_count_cmac_1(void *driver_context) {}
void dla_end_count_cmac_1(void *driver_context) {}
void dla_start_count_pdp_0(void *driver_context) {}
void dla_end_count_pdp_0(void *driver_context) {}
void dla_start_count_pdp_1(void *driver_context) {}
void dla_end_count_pdp_1(void *driver_context) {}
void dla_start_count_rubik_0(void *driver_context) {}
void dla_end_count_rubik_0(void *driver_context) {}
void dla_start_count_rubik_1(void *driver_context) {}
void dla_end_count_rubik_1(void *driver_context) {}
void dla_start_count_sdp_0(void *driver_context) {}
void dla_end_count_sdp_0(void *driver_context) {}
void dla_start_count_sdp_1(void *driver_context) {}
void dla_end_count_sdp_1(void *driver_context) {}
void dla_start_count_cacc_0(void *driver_context) {}
void dla_end_count_cacc_0(void *driver_context) {}
void dla_start_count_cacc_1(void *driver_context) {}
void dla_end_count_cacc_1(void *driver_context) {}
void dla_start_count_cdma_dat_0(void *driver_context) {}
void dla_end_count_cdma_dat_0(void *driver_context) {}
void dla_start_count_cdma_dat_1(void *driver_context) {}
void dla_end_count_cdma_dat_1(void *driver_context) {}
void dla_start_count_cdma_wt_0(void *driver_context) {}
void dla_end_count_cdma_wt_0(void *driver_context) {}
void dla_start_count_cdma_wt_1(void *driver_context) {}
void dla_end_count_cdma_wt_1(void *driver_context) {}
#endif

#ifdef NVDLA_MMIO
/* Bare-metal (port/baremetal, make MMIO=1): the registers are memory, as on real hardware. Register `addr` of NVDLA
 * `current_dla_id` is at base + current_dla_id * stride + addr. base is 0x40000000 (nvdla_gem.c); the stride must
 * equal NVDLA_PIO_STRIDE in gem5's configs/example/riscv/baremetal_RTL.py. 0x20000 and 0x20004 are not NVDLA
 * registers but gem5's (NvDlaDeviceSE::read()). Not for SE: it has no mapping for these addresses. */
#define NVDLA_REGS_STRIDE 0x20040UL

/* volatile: every access really happens, in program order (a register can change by itself) */
static volatile uint32_t *nvdla_reg_ptr(struct nvdla_device *nvdla_dev, uint32_t addr)
{
	return (volatile uint32_t *)((char *)nvdla_dev->base +
			nvdla_dev->current_dla_id * NVDLA_REGS_STRIDE + addr);
}
#endif

void dla_reg_write(void *driver_context, uint32_t addr, uint32_t reg)
{
	struct nvdla_device *nvdla_dev =
			(struct nvdla_device *)driver_context;

#ifdef NVDLA_MMIO
	/* as writel(): what was written to memory before reaches it before the NVDLA sees this register write */
	__asm__ volatile("fence iorw, iorw");
	*nvdla_reg_ptr(nvdla_dev, addr) = reg;
#else
	m5_nvdla_write_reg(nvdla_dev->current_dla_id, reg, addr);
#endif
	return;

	/*
	if (!nvdla_dev)
		return;

	writel(reg, nvdla_dev->base + addr);
	*/
}

uint32_t dla_reg_read(void *driver_context, uint32_t addr)
{
	struct nvdla_device *nvdla_dev =
			(struct nvdla_device *)driver_context;

#if defined(NVDLA_MMIO)
	uint32_t value = *nvdla_reg_ptr(nvdla_dev, addr);
	/* as readl(): memory is read only after this register (it may say that the NVDLA has written it) */
	__asm__ volatile("fence iorw, iorw");
	return value;
#elif defined(NVDLA_VERILATED)
	return m5_nvdla_read_reg(nvdla_dev->current_dla_id, addr); 
#else
	m5_nvdla_read_reg(nvdla_dev->current_dla_id, addr);

	while (m5_nvdla_got_response(nvdla_dev->current_dla_id)) {}
		// do nothing
	return m5_nvdla_get_data(nvdla_dev->current_dla_id);
#endif


	/*
	if (!nvdla_dev)
		return 0;

	return readl(nvdla_dev->base + addr);
	*/
}

/*
static irqreturn_t nvdla_engine_isr(int32_t irq, void *data)
{
	unsigned long flags;
	struct nvdla_device *nvdla_dev = (struct nvdla_device *)data;

	if (!nvdla_dev)
		return IRQ_NONE;

	spin_lock_irqsave(&nvdla_dev->nvdla_lock, flags);
	dla_isr_handler(nvdla_dev->engine_context);
	complete(&nvdla_dev->event_notifier);
	spin_unlock_irqrestore(&nvdla_dev->nvdla_lock, flags);

	return IRQ_HANDLED;
}
*/

static int32_t dla_read_dma_address(void *driver_context, void *task_data,
						int16_t index, void *dst)
{
	int32_t ret = 0;
	/*
	struct nvdla_mem_handle *handles;
	dma_addr_t *phys_addr = (dma_addr_t *)(dst);
	struct nvdla_device *nvdla_dev =
			(struct nvdla_device *)driver_context;
	struct nvdla_task *task = (struct nvdla_task *)task_data;
	// struct nvdla_ioctl_submit_task *task = (struct nvdla_ioctl_submit_task *)task_data;

	if (index == -1 || index > task->num_addresses)
		return -EINVAL;

	handles = (struct nvdla_mem_handle *)task->address_list;
	ret = nvdla_gem_dma_addr(nvdla_dev->drm, task->file,
					handles[index].handle,
					phys_addr);
	*/

	/* Add offset to IOVA address */
	// *phys_addr = *phys_addr + handles[index].offset;

	return ret;
}

static int32_t dla_read_cpu_address(void *driver_context, void *task_data,
						int16_t index, void *dst)
{
	uint64_t *temp = (uint64_t *)dst;
	struct nvdla_task *task = (struct nvdla_task *)task_data;

	if (index == -1 || index > task->num_addresses)
		return -EINVAL;

	*temp = (uint64_t)index;
	return 0;
}

int32_t dla_get_dma_address(void *driver_context, void *task_data,
					int16_t index, void *dst_ptr,
					uint32_t destination)
{
	int32_t ret = 0;

	if (destination == DESTINATION_PROCESSOR) {
		ret = dla_read_cpu_address(driver_context, task_data,
						index, dst_ptr);
	} else if (destination == DESTINATION_DMA) {
		ret = dla_read_dma_address(driver_context, task_data,
						index, dst_ptr);
	} else {
		ret = -EINVAL;
	}

	return ret;
}

int32_t dla_data_write(void *driver_context, void *task_data,
				void *src, uint64_t dst,
				uint32_t size, uint64_t offset)
{
	int32_t ret = 0;
	void *ptr = NULL;
	struct dma_buf *buf;
	struct nvdla_mem_handle *handles;
	struct nvdla_task *task = (struct nvdla_task *)task_data;

	handles = task->address_list;
	/*
	buf = dma_buf_get(handles[dst].handle);
	if (IS_ERR(buf)) {
		pr_err("%s: Failed get dma_buf for handle=%d\n", __func__,
						handles[dst].handle);
		return -EFAULT;
	}

	ret = dma_buf_begin_cpu_access(buf, DMA_BIDIRECTIONAL);
	*/
	if (ret)
		goto put_dma_buf;

	/*
	ptr = dma_buf_vmap(buf);
	if (!ptr) {
		pr_err("%s: Failed to vmap dma_buf for handle=%d\n", __func__,
						handles[dst].handle);
		ret = -ENOMEM;
		goto end_cpu_access;
	}


	memcpy((void *)((uint8_t *)ptr + offset), src, size);

	dma_buf_vunmap(buf, ptr);
	*/

end_cpu_access:
	// dma_buf_end_cpu_access(buf, DMA_BIDIRECTIONAL);

put_dma_buf:
	// dma_buf_put(buf);

	return ret;
}

int32_t dla_data_read(void *driver_context, void *task_data,
				uint64_t src, void *dst,
				uint32_t size, uint64_t offset)
{
	int32_t ret = 0;
	void *ptr = NULL;
	struct dma_buf *buf;
	struct nvdla_mem_handle *handles;
	struct nvdla_task *task = (struct nvdla_task *)task_data;

	handles = task->address_list;

	/*
	buf = dma_buf_get(handles[src].handle);
	if (IS_ERR(buf)) {
		pr_err("%s: Failed get dma_buf for handle=%d\n", __func__,
						handles[src].handle);
		return -EFAULT;
	}

	ret = dma_buf_begin_cpu_access(buf, DMA_BIDIRECTIONAL);
	*/
	if (ret)
		goto put_dma_buf;

	/*
	ptr = dma_buf_vmap(buf);
	if (!ptr) {
		pr_err("%s: Failed to vmap dma_buf for handle=%d\n", __func__,
						handles[src].handle);
		ret = -ENOMEM;
		goto end_cpu_access;
	}

	memcpy(dst, (void *)(((uint8_t *)ptr) + offset), size);

	dma_buf_vunmap(buf, ptr);
	*/

end_cpu_access:
	// dma_buf_end_cpu_access(buf, DMA_BIDIRECTIONAL);

put_dma_buf:
	// dma_buf_put(buf);

	return ret;
}

int32_t u__nvdla_task_submit(struct nvdla_device *nvdla_dev, struct nvdla_task *task,
	struct nvdla_ioctl_submit_task *u__task)
{
	// struct nvdla_device *nvdla_dev;
	int32_t err = 0;
	uint32_t task_complete = 0;
	uint32_t dla_id;

	nvdla_dev->task = task;

	err = dla_execute_task(nvdla_dev->engine_context, (void *)task, nvdla_dev->config_data, (void *)u__task);
	/*
	if (err) {
		pr_err("Task execution failed\n");
		return err;
	}

	pr_debug("Wait for task complete\n");
	*/

	while (1) {
		unsigned long flags;

		fprintf(stderr, "WAIT FOR COMPLETION\n");

		// wait_for_completion(&nvdla_dev->event_notifier);

		// spin_lock_irqsave(&nvdla_dev->nvdla_lock, flags);

		err = dla_process_events(nvdla_dev->engine_context, &task_complete);

		for (dla_id = 0; dla_id < nvdla_dev->num_dlas; dla_id++) {
			nvdla_dev->current_dla_id = dla_id;
			//if (m5_nvdla_read_reg(dla_id, 0x20000) == 1) {
			// uint32_t dla_reg_read(void *driver_context, uint32_t addr)
			// if (dla_reg_read( nvdla_dev->engine_context ,0x20000) == 1) {
			if (dla_reg_read(nvdla_dev, 0x20000) == 1) {
				fprintf(stderr, "OP COMPLETED ...\n");
				dla_isr_handler(nvdla_dev->engine_context, dla_id);
				
			}
		}
		// nvdla_dev->current_dla_id = (nvdla_dev->current_dla_id+1)%2;
		// if (m5_nvdla_read_reg(nvdla_dev->current_dla_id, 0x20000) == 1) {
		// 	fprintf(stderr, "OP COMPLETED ...\n");
		// 	dla_isr_handler(nvdla_dev->engine_context, 1);
		// }
		// nvdla_dev->current_dla_id = (nvdla_dev->current_dla_id+1)%2;

		// spin_unlock_irqrestore(&nvdla_dev->nvdla_lock, flags);
		fprintf(stderr, "Before at if task_complete ...%d\n",task_complete);

		if (/*err ||*/ task_complete) {
			fprintf(stderr, "Inside at if task_complete ...\n");

			// emulate network completion signaling to dla (for spm flush)
			/**
			 * TODO: make sure dma (cache flush) is finished before
			 * EMU reads operation's input
			 */
			for (dla_id = 0; dla_id < nvdla_dev->num_dlas; dla_id++){
				nvdla_dev->current_dla_id = dla_id;
				//m5_nvdla_read_reg(dla_id, 0x20004);
				// dla_reg_read(nvdla_dev->engine_context,0x20004 );
				dla_reg_read(nvdla_dev, 0x20004);
			}
			// m5_nvdla_read_reg(1, 0x20004);
			break;
		}
	}

	// pr_debug("Task complete\n");
	printf("LEAVING u__nvdla_task_submit ...\n");
	dla_clear_task(nvdla_dev->engine_context);

	return err;
}

/* driver probe and init */
/*
static const struct of_device_id nvdla_of_match[] = {
	{
		.compatible = "nvidia,nvdla_os_initial",
		.data = &nvdla_config_os_initial,
	},
	{
		.compatible = "nvidia,nv_small",
		.data = &nvdla_config_small,
	},
	{
		.compatible = "nvidia,nv_large",
		.data = &nvdla_config_large,
	},
	{ },
};

static int32_t nvdla_probe(struct platform_device *pdev)
{
	int32_t err = 0;
	struct resource *res;
	struct nvdla_device *nvdla_dev;
	struct device *dev = &pdev->dev;
	const struct of_device_id *match;

	if (!pdev->dev.of_node)
		return -EINVAL;

	match = of_match_device(nvdla_of_match, &pdev->dev);
	if (!match) {
		pr_err("Missing DT entry!\n");
		return -EINVAL;
	}

	pr_err("Probe NVDLA config %s\n", match->compatible);

	nvdla_dev = devm_kzalloc(dev, sizeof(*nvdla_dev), GFP_KERNEL);
	if (!nvdla_dev)
		return -ENOMEM;

	platform_set_drvdata(pdev, nvdla_dev);
	nvdla_dev->pdev = pdev;
	nvdla_dev->config_data = (struct nvdla_config *)match->data;

	init_completion(&nvdla_dev->event_notifier);

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	nvdla_dev->base = devm_ioremap_resource(&pdev->dev, res);
	if (IS_ERR(nvdla_dev->base))
		return PTR_ERR(nvdla_dev->base);

	res = platform_get_resource(pdev, IORESOURCE_IRQ, 0);
	if (!res) {
		dev_err(&pdev->dev, "no irq resource\n");
		return -EINVAL;
	}
	nvdla_dev->irq = res->start;

	err = devm_request_irq(&pdev->dev, nvdla_dev->irq,
				nvdla_engine_isr, 0,
				dev_name(&pdev->dev), nvdla_dev);
	if (err)
		return err;

	dla_register_driver(&nvdla_dev->engine_context, (void *)nvdla_dev);
	dla_clear_task(nvdla_dev->engine_context);

	err = nvdla_drm_probe(nvdla_dev);
	if (err)
		dev_err(&pdev->dev, "failed to register drm device\n");

	return err;
}

static int32_t __exit nvdla_remove(struct platform_device *pdev)
{
	struct nvdla_device *nvdla_dev = dev_get_drvdata(&pdev->dev);

	nvdla_drm_remove(nvdla_dev);

	return 0;
}

static struct platform_driver nvdla_driver = {
	.probe = nvdla_probe,
	.remove = __exit_p(nvdla_remove),
	.driver = {
		.owner = THIS_MODULE,
		.name = "NVDLA",
		.of_match_table = of_match_ptr(nvdla_of_match),
	},
};
module_platform_driver(nvdla_driver);

MODULE_LICENSE("Dual BSD/GPL");
MODULE_AUTHOR("NVIDIA");
MODULE_DESCRIPTION("Nvidia Deep Learning Accelerator driver");
*/
