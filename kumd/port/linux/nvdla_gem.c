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

// #include <drm/drm.h>
// #include <drm/drm_gem_cma_helper.h>

// #include <nvdla_linux.h>
//// KUMD ////
#ifndef KUMD
#define KUMD
#endif

#include <stdio.h>
#include <stdlib.h>

#include <error.h>
#include <errno.h>

#include "dlatypes.h"

#include <nvdla_ioctl.h>

#include <opendla.h>
#include <dla_debug.h>
#include <dla_err.h>
#include <dla_interface.h>

#include "dla_engine_internal.h"
#include "common.h"

#include "nvdla_interface.h"
#include "nvdla_inf.h"
#include "nvdla_linux.h"
#include "dla_engine.h"

// #define to_nvdla_obj(x) container_of(x, struct nvdla_gem_object, object)

struct nvdla_gem_object {
	// struct drm_gem_object object;

	void *kvaddr;
	// dma_addr_t dma_addr;
	unsigned long dma_attrs;
};

static int32_t nvdla_fill_task_desc(struct nvdla_ioctl_submit_task *local_task,
				struct nvdla_task *task)
{
	printf("[KUMD] nvdla_fill_task_desc()\n");
	struct nvdla_mem_handle *handles = NULL;

	/* update task desc fields */
	/*
	task->num_addresses = local_task->num_addresses;

	handles = kzalloc(local_task->num_addresses *
				sizeof(struct nvdla_mem_handle), GFP_KERNEL);
	*/
	if (handles == NULL)
		return -EFAULT;

	/* get user addresses list */
	/*
	if (copy_from_user(handles,
		(void __user *)local_task->address_list,
		(task->num_addresses *
			sizeof(struct nvdla_mem_handle)))) {
		pr_err("failed to copy address list from user ptr\n");
		kfree(handles);
		return -EFAULT;
	}

	task->address_list = handles;
	*/

	return 0;
}

int32_t u__nvdla_submit(/* struct drm_device *drm, */void *arg /*, struct drm_file *file */)
{
	int32_t err = 0;
	struct nvdla_task *task;
	struct nvdla_ioctl_submit_task local_task;
	struct nvdla_ioctl_submit_task __user *user_task;
	struct nvdla_ioctl_submit_task __user *u__task;
	// struct nvdla_device *nvdla_dev = dev_get_drvdata(drm->dev);

	//// [KUMD] Set nvdla_device manually
	struct nvdla_device *nvdla_dev = (struct nvdla_device *) malloc(sizeof(struct nvdla_device));
	struct nvdla_config *config_data = (struct nvdla_config *) malloc(sizeof(struct nvdla_config));
	struct dla_engine *engine;
#ifdef DLA_2_CONFIG
	config_data->atom_size = 8;
	config_data->bdma_enable = false;
	config_data->rubik_enable = false;
#else
	/**
	 * NOTE: This is for nv_full configuration, not for nv_large
	 * TODO: Add extra configuration for nv_large
	 */
	config_data->atom_size = 32;
	config_data->bdma_enable = true;
	config_data->rubik_enable = true;
#endif
	// config_data->bdma_enable = false;
	// config_data->rubik_enable = false;
	config_data->weight_compress_support = false;

	nvdla_dev->base = (void*)0x40000000;
	nvdla_dev->config_data = config_data;

	// [MULTI-CORE]
	nvdla_dev->current_dla_id = 0;

	dla_register_driver(&nvdla_dev->engine_context, (void *)nvdla_dev);

	struct nvdla_submit_args *args =
			(struct nvdla_submit_args *)arg;

	/**
	 * TODO: check if this is needed
	 */
	nvdla_dev->num_dlas = args->num_dlas;

	engine = (struct dla_engine*) nvdla_dev->engine_context;
	engine->num_dlas = args->num_dlas;
	engine->num_batches = args->num_batches;
	/**
	 * TODO: add functionality for more stages
	 */
	engine->num_stages = 1;
	// engine->num_stages = 2;
	// engine->stage_limits[0] = 3; // for lenet (after CONV1-SDP1-PDP1)

	/* batch-stage scheduler type, passed from the runtime app (--sched) */
	switch (args->bs_sched_type) {
		case BS_SCHED_NAIVE:
			engine->can_schedule_op_on_dev = can_schedule_op_on_dev_anyware;
			break;

		case BS_SCHED_WHOLE_BATCH:
			engine->can_schedule_op_on_dev = can_schedule_op_on_dev_all_batch_ops_on_corr_dev;
			break;

		case BS_SCHED_WHOLE_STAGE:
			engine->can_schedule_op_on_dev = can_schedule_op_on_dev_same_stage_id_on_same_dev;
			break;

		default:
			return -EINVAL;
	}

	user_task = (struct nvdla_ioctl_submit_task __user *)
			(uintptr_t)args->tasks;
	if (!user_task)
		return -EINVAL;

	u__task = user_task;

	/* IOCTL copy descriptors */
	// if (copy_from_user(&local_task, (void __user *)user_task,
	// 		(sizeof(*user_task))))
	// 	return -EFAULT;

	// task = kzalloc(sizeof(*task), GFP_KERNEL);
	task = (struct nvdla_task *)malloc(sizeof(struct nvdla_task));
	if (task == NULL)
		return -EFAULT;

	nvdla_dev->task = task;
	// kref_init(&task->ref);
	//// [KUMD] Copy all ioctl user info to nvdla_task
	task->nvdla_dev = nvdla_dev;
	task->address_list = (struct nvdla_mem_handle *) u__task->address_list;
	task->num_addresses = u__task->num_addresses;
	task->network = u__task->network;
	task->deps = u__task->deps;
	task->ops = u__task->ops;
	task->surfs = u__task->surfs;
	task->luts = u__task->luts;
	// task->file = file;

    /**
     * In BS_SCHED_WHOLE_STAGE,
     * we need to mark the limits of each stage.
     * stage-division policy: move to
     * the next stage on a new conv op
     */
    if (args->bs_sched_type == BS_SCHED_WHOLE_STAGE) {
        int16_t last_stage_id = -2;
        for (uint16_t i = 0; i < u__task->network->num_operations; ++i) {
            if (i % args->num_batches > 0) {
                continue;
            }

            const struct dla_common_op_desc *d = &u__task->deps[i];
            uint8_t op_type = d->op_type;

            const union dla_operation_container *oc = &u__task->ops[i];
            const union dla_surface_container   *sc = &u__task->surfs[i];

            switch (op_type) {
            case DLA_OP_BDMA: {
                const struct dla_bdma_op_desc     *bdma = &oc->bdma_op;
                const struct dla_bdma_surface_desc *bs  = &sc->bdma_surface;
                break;
            }
            case DLA_OP_CONV: {
                const struct dla_conv_op_desc     *conv = &oc->conv_op;
                const struct dla_conv_surface_desc *cs  = &sc->conv_surface;

                last_stage_id++;
                if (last_stage_id >= MAX_STAGE_NUM-1) return -EINVAL;
                if (last_stage_id >= 0) {
                    engine->stage_limits[last_stage_id] = i / args->num_batches;
                }
                break;
            }
            case DLA_OP_SDP: {
                const struct dla_sdp_op_desc     *sdp = &oc->sdp_op;
                const struct dla_sdp_surface_desc *ss = &sc->sdp_surface;
                break;
            }
            case DLA_OP_PDP: {
                const struct dla_pdp_op_desc     *pdp = &oc->pdp_op;
                const struct dla_pdp_surface_desc *ps = &sc->pdp_surface;
                break;
            }
            case DLA_OP_CDP: {
                const struct dla_cdp_op_desc      *cdp = &oc->cdp_op;
                const struct dla_cdp_surface_desc *csd = &sc->cdp_surface;
                break;
            }
            case DLA_OP_RUBIK: {
                const struct dla_rubik_op_desc     *rb = &oc->rubik_op;
                const struct dla_rubik_surface_desc *rs = &sc->rubik_surface;
                break;
            }
            default:
                fprintf(stderr, "    [info] unknown op_type=%d (no detailed dump implemented)\n", (int)op_type);
                break;
            }
        }
        engine->num_stages = (last_stage_id + 1) + 1;
        if (engine->num_stages == 0) {
            fprintf(stderr, "[BS_WHOLE_STAGE] no stages (because no CONVs); set num_stages to 1\n");
            engine->num_stages = 1;
        }

        for (int i = 0; i < engine->num_stages-1; i++) {
            fprintf(stderr, "[BS_WHOLE_STAGE] stage #%d limit: op #%d\n", i, engine->stage_limits[i]);
        }

        // initialize map of jobs (batch-stage pair) to -1
        // (-1 means job has not been scheduled to any dev yet)
        for (uint8_t i = 0; i < engine->num_batches; i++) {
            for (uint16_t j = 0; j < engine->num_stages; j++) {
                engine->job_map[i][j] = -1;
            }
        }
    }

	/* update task desc fields */
	err = nvdla_fill_task_desc(&local_task, task);
	// if (err)
	// 	goto free_task_desc;

	fprintf(stderr, "[u__nvdla_submit]\tnvdla_task task->address_list address: 0x%08x\n", task->address_list);
	err = u__nvdla_task_submit(nvdla_dev, task, u__task);

	// kfree(task->address_list);

free_task_desc:
	// kfree(task);
	return err;
}

/*
static int32_t nvdla_gem_alloc(struct nvdla_gem_object *nobj)
{
	struct drm_gem_object *dobj = &nobj->object;
	struct drm_device *drm = dobj->dev;

	nobj->dma_attrs = DMA_ATTR_WRITE_COMBINE;

	// dla_debug("[GEM5 LOG] pAddr: 0x%08x\n", nobj->dma_addr);
	// [DOC] Here we alloc physical address space in extmem.
	nobj->kvaddr = dma_alloc_attrs(drm->dev, dobj->size, &nobj->dma_addr,
						GFP_KERNEL, nobj->dma_attrs);
	// dla_debug("[GEM5 LOG] pAddr: 0x%08x\n", nobj->dma_addr);

	if (!nobj->kvaddr)
		return -ENOMEM;

	return 0;
}

static void nvdla_gem_free(struct nvdla_gem_object *nobj)
{
	struct drm_gem_object *dobj = &nobj->object;
	struct drm_device *drm = dobj->dev;

	dma_free_attrs(drm->dev, dobj->size, nobj->kvaddr, nobj->dma_addr,
				nobj->dma_attrs);
}

static struct nvdla_gem_object *
nvdla_gem_create_object(struct drm_device *drm, uint32_t size)
{
	int32_t ret;
	struct drm_gem_object *dobj;
	struct nvdla_gem_object *nobj;

	size = round_up(size, PAGE_SIZE);

	nobj = kzalloc(sizeof(*nobj), GFP_KERNEL);
	if (!nobj)
		return ERR_PTR(-ENOMEM);

	dobj = &nobj->object;

	drm_gem_private_object_init(drm, dobj, size);

	ret = nvdla_gem_alloc(nobj);
	if (ret)
		goto free_nvdla_obj;

	return nobj;

free_nvdla_obj:
	kfree(nobj);
	return ERR_PTR(ret);
}

static void nvdla_gem_free_object(struct drm_gem_object *dobj)
{
	struct nvdla_gem_object *nobj;

	drm_gem_free_mmap_offset(dobj);

	nobj = to_nvdla_obj(dobj);

	nvdla_gem_free(nobj);

	kfree(nobj);
}

static struct nvdla_gem_object *
nvdla_gem_create_with_handle(struct drm_file *file_priv,
				struct drm_device *drm, uint32_t size,
				uint32_t *handle)
{
	int32_t ret;
	struct drm_gem_object *dobj;
	struct nvdla_gem_object *nobj;

	nobj = nvdla_gem_create_object(drm, size);
	if (IS_ERR(nobj))
		return ERR_CAST(nobj);

	dobj = &nobj->object;

	ret = drm_gem_handle_create(file_priv, dobj, handle);
	if (ret)
		goto free_drm_object;

	drm_gem_object_unreference_unlocked(dobj);

	return nobj;

free_drm_object:
	nvdla_gem_free_object(dobj);

	return ERR_PTR(ret);
}

static int32_t nvdla_gem_create(struct drm_device *drm, void *data,
				struct drm_file *file)
{
	struct nvdla_gem_object *nobj;
	struct nvdla_gem_create_args *args = data;

	nobj = nvdla_gem_create_with_handle(file, drm, args->size,
					 &args->handle);
	if (IS_ERR(nobj))
		return PTR_ERR(nobj);

	return 0;
}

static int32_t nvdla_drm_gem_object_mmap(struct drm_gem_object *dobj,
					struct vm_area_struct *vma)
{
	int32_t ret;
	struct nvdla_gem_object *nobj = to_nvdla_obj(dobj);
	struct drm_device *drm = dobj->dev;

	vma->vm_flags &= ~VM_PFNMAP;
	vma->vm_pgoff = 0;

	ret = dma_mmap_attrs(drm->dev, vma, nobj->kvaddr, nobj->dma_addr,
			     dobj->size, nobj->dma_attrs);
	if (ret)
		drm_gem_vm_close(vma);

	return ret;
}

static int32_t nvdla_drm_gem_mmap_buf(struct drm_gem_object *obj,
				struct vm_area_struct *vma)
{
	int32_t ret;

	ret = drm_gem_mmap_obj(obj, obj->size, vma);
	if (ret)
		return ret;

	return nvdla_drm_gem_object_mmap(obj, vma);
}

static int32_t nvdla_drm_gem_mmap(struct file *filp, struct vm_area_struct *vma)
{
	int32_t ret;
	struct drm_gem_object *obj;

	ret = drm_gem_mmap(filp, vma);
	if (ret)
		return ret;

	obj = vma->vm_private_data;

	return nvdla_drm_gem_object_mmap(obj, vma);
}

static struct sg_table
*nvdla_drm_gem_prime_get_sg_table(struct drm_gem_object *dobj)
{
	int32_t ret;
	struct sg_table *sgt;
	struct drm_device *drm = dobj->dev;
	struct nvdla_gem_object *nobj = to_nvdla_obj(dobj);

	sgt = kzalloc(sizeof(*sgt), GFP_KERNEL);
	if (!sgt)
		return ERR_PTR(-ENOMEM);

	ret = dma_get_sgtable_attrs(drm->dev, sgt, nobj->kvaddr,
				    nobj->dma_addr, dobj->size,
				    nobj->dma_attrs);
	if (ret) {
		DRM_ERROR("failed to allocate sgt, %d\n", ret);
		kfree(sgt);
		return ERR_PTR(ret);
	}

	return sgt;
}

static void *nvdla_drm_gem_prime_vmap(struct drm_gem_object *obj)
{
	struct nvdla_gem_object *nobj = to_nvdla_obj(obj);

	return nobj->kvaddr;
}

static void nvdla_drm_gem_prime_vunmap(struct drm_gem_object *obj, void *vaddr)
{
	// Nothing to do
}
*/

/*
int32_t nvdla_gem_dma_addr(struct drm_device *dev, struct drm_file *file,
			uint32_t fd, dma_addr_t *addr)
{
	int32_t ret;
	uint32_t handle;
	struct nvdla_gem_object *nobj;
	struct drm_gem_object *dobj;

	ret = drm_gem_prime_fd_to_handle(dev, file, fd, &handle);
	if (ret)
		return ret;

	dobj = drm_gem_object_lookup(file, handle);
	if (!dobj)
		return -EINVAL;

	nobj = to_nvdla_obj(dobj);

	*addr = nobj->dma_addr;

	drm_gem_object_put_unlocked(dobj);

	return 0;
}

static int32_t nvdla_gem_map_offset(struct drm_device *drm, void *data,
				struct drm_file *file)
{
	int32_t ret;
	struct drm_gem_object *dobj;
	struct nvdla_gem_map_offset_args *args = data;

	dobj = drm_gem_object_lookup(file, args->handle);
	if (!dobj)
		return -EINVAL;

	ret = drm_gem_create_mmap_offset(dobj);
	if (ret)
		goto out;

	args->offset = drm_vma_node_offset_addr(&dobj->vma_node);

out:
	drm_gem_object_unreference_unlocked(dobj);

	return 0;
}

static int32_t nvdla_gem_destroy(struct drm_device *drm, void *data,
				struct drm_file *file)
{
	struct nvdla_gem_destroy_args *args = data;

	return drm_gem_dumb_destroy(file, drm, args->handle);
}

static const struct file_operations nvdla_drm_fops = {
	.owner = THIS_MODULE,
	.open = drm_open,
	.release = drm_release,
	.unlocked_ioctl = drm_ioctl,
	.mmap = nvdla_drm_gem_mmap,
	.poll = drm_poll,
	.read = drm_read,
#ifdef CONFIG_COMPAT
	.compat_ioctl = drm_compat_ioctl,
#endif
	.llseek = noop_llseek,
};

static const struct drm_ioctl_desc nvdla_drm_ioctls[] = {
	DRM_IOCTL_DEF_DRV(NVDLA_SUBMIT, nvdla_submit, DRM_RENDER_ALLOW),
	DRM_IOCTL_DEF_DRV(NVDLA_GEM_CREATE, nvdla_gem_create, DRM_RENDER_ALLOW),
	DRM_IOCTL_DEF_DRV(NVDLA_GEM_MMAP, nvdla_gem_map_offset, DRM_RENDER_ALLOW),
	DRM_IOCTL_DEF_DRV(NVDLA_GEM_DESTROY, nvdla_gem_destroy, DRM_RENDER_ALLOW),
};

static struct drm_driver nvdla_drm_driver = {
	.driver_features = DRIVER_GEM | DRIVER_PRIME | DRIVER_RENDER,

	.gem_vm_ops = &drm_gem_cma_vm_ops,

	.gem_free_object_unlocked = nvdla_gem_free_object,

	.prime_handle_to_fd = drm_gem_prime_handle_to_fd,
	.prime_fd_to_handle = drm_gem_prime_fd_to_handle,
	.gem_prime_export = drm_gem_prime_export,
	.gem_prime_import = drm_gem_prime_import,

	.gem_prime_get_sg_table	= nvdla_drm_gem_prime_get_sg_table,
	.gem_prime_vmap		= nvdla_drm_gem_prime_vmap,
	.gem_prime_vunmap	= nvdla_drm_gem_prime_vunmap,
	.gem_prime_mmap		= nvdla_drm_gem_mmap_buf,

	.ioctls = nvdla_drm_ioctls,
	.num_ioctls = ARRAY_SIZE(nvdla_drm_ioctls),
	.fops = &nvdla_drm_fops,

	.name = "nvdla",
	.desc = "NVDLA driver",
	.date = "20171017",
	.major = 0,
	.minor = 0,
	.patchlevel = 0,
};

int32_t nvdla_drm_probe(struct nvdla_device *nvdla_dev)
{
	int32_t dma;
	int32_t err;
	struct drm_device *drm;
	struct drm_driver *driver = &nvdla_drm_driver;

	drm = drm_dev_alloc(driver, &nvdla_dev->pdev->dev);
	if (IS_ERR(drm))
		return PTR_ERR(drm);

	nvdla_dev->drm = drm;

	err = drm_dev_register(drm, 0);
	if (err < 0)
		goto unref;


	 * TODO Register separate driver for memory and use DT node to
	 * read memory range

	dma = dma_declare_coherent_memory(drm->dev, 0xC0000000, 0xC0000000,
			0x40000000, DMA_MEMORY_MAP | DMA_MEMORY_EXCLUSIVE);
	if (!(dma & DMA_MEMORY_MAP)) {
		err = -ENOMEM;
		goto unref;
	}

	return 0;

unref:
	drm_dev_unref(drm);
	return err;
}

void nvdla_drm_remove(struct nvdla_device *nvdla_dev)
{
	drm_dev_unregister(nvdla_dev->drm);
	dma_release_declared_memory(&nvdla_dev->pdev->dev);
	drm_dev_unref(nvdla_dev->drm);
}
*/