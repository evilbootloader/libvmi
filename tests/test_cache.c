/* The LibVMI Library is an introspection library that simplifies access to
 * memory in a target virtual machine or in a file containing a dump of
 * a system's physical memory.  LibVMI is based on the XenAccess Library.
 *
 * Copyright 2012 VMITools Project
 *
 * Author: Bryan D. Payne (bdpayne@acm.org), Guanglin Xu (mzguanglin@gmail.com)
 *
 * This file is part of LibVMI.
 *
 * LibVMI is free software: you can redistribute it and/or modify it under
 * the terms of the GNU Lesser General Public License as published by the
 * Free Software Foundation, either version 3 of the License, or (at your
 * option) any later version.
 *
 * LibVMI is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public
 * License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with LibVMI.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <pwd.h>
#include "../libvmi/libvmi.h"
#define LIBVMI_EXTRA_GLIB
#include "../libvmi/libvmi_extra.h"
#include "../libvmi/cache.h"
#include "check_tests.h"

/* test cache */
START_TEST (test_libvmi_cache)
{
    vmi_instance_t vmi = NULL;
    vmi_init_complete(&vmi, (void*)get_testvm(), VMI_INIT_DOMAINNAME, NULL,
                      VMI_CONFIG_GLOBAL_FILE_ENTRY, NULL, NULL);

    vmi_pagecache_flush(vmi);

#ifdef ENABLE_ADDRESS_CACHE
    addr_t pa = 0;
    v2p_cache_flush(vmi, ~0ull);
    v2p_cache_set(vmi, 0x400000, 0xabcde, 0x3b40a000);

    status_t ret = v2p_cache_get(vmi, 0x880000400000ull, 0xabcde, &pa);
    fail_if(ret == VMI_SUCCESS, "hit a wrong cache");

    /* @awsaba 's complementary */
    ret = v2p_cache_get(vmi, 0x00000400000ull, 0xabcde, &pa);
    fail_if(ret == VMI_FAILURE, "cache entry not found");
#endif

    v2p_cache_flush(vmi, ~0ull);
    vmi_destroy(vmi);
}
END_TEST

/* flushing the cached translations of one address space */
START_TEST (test_libvmi_v2pcache_flush)
{
    vmi_instance_t vmi = NULL;
    vmi_init_complete(&vmi, (void*)get_testvm(), VMI_INIT_DOMAINNAME, NULL,
                      VMI_CONFIG_GLOBAL_FILE_ENTRY, NULL, NULL);

    /*
     * A translation in the cache is returned without walking the page
     * tables, as long as its page is readable and the address the kernel's.
     * The page tables don't map this address to the first page of the
     * address space either.
     */
    addr_t dtb = 0, va = 0xfffff7fff0000000ull, user_va = 0x7ffff0000000ull, cached = 0x1000, pa = 0;
    ck_assert_msg(VMI_SUCCESS == vmi_get_vcpureg(vmi, &dtb, CR3, 0), "failed to read CR3");
    dtb &= ~0xfffull;

    vmi_v2pcache_flush(vmi, ~0ull);
    vmi_v2pcache_add(vmi, va, dtb, cached);

    status_t ret = vmi_pagetable_lookup(vmi, dtb, va, &pa);
    ck_assert_msg(VMI_SUCCESS == ret && pa == cached, "translation added to the cache not used");

    /* what a process maps is its own to change: never from the cache */
    vmi_v2pcache_add(vmi, user_va, dtb, cached);
    ret = vmi_pagetable_lookup(vmi, dtb, user_va, &pa);
    ck_assert_msg(VMI_SUCCESS != ret || pa != cached, "translation of a user address taken from the cache");

    /* flushing another address space keeps it */
    vmi_v2pcache_flush(vmi, dtb + 0x1000);
    ret = vmi_pagetable_lookup(vmi, dtb, va, &pa);
    ck_assert_msg(VMI_SUCCESS == ret && pa == cached, "translation flushed with another address space");

    /* flushing its own address space drops it */
    vmi_v2pcache_flush(vmi, dtb);
    ret = vmi_pagetable_lookup(vmi, dtb, va, &pa);
    ck_assert_msg(VMI_SUCCESS != ret || pa != cached, "translation not flushed with its address space");

    vmi_v2pcache_flush(vmi, ~0ull);
    vmi_destroy(vmi);
}
END_TEST

/* cache test cases */
TCase *cache_tcase (void)
{
    TCase *tc_init = tcase_create("LibVMI cache");
    tcase_add_test(tc_init, test_libvmi_cache);
    tcase_add_test(tc_init, test_libvmi_v2pcache_flush);
    return tc_init;
}
