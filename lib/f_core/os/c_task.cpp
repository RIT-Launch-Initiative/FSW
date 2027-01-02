/*
* Copyright (c) 2024 RIT Launch Initiative
 *
 * SPDX-License-Identifier: Apache-2.0
 */

// Self Include
#include <f_core/os/c_task.h>

// F-Core Includes
#include <f_core/os/c_tenant.h>
#include <functional>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(CTask);

static void taskEntryWrapper(void* taskObj, void*, void*) {
    auto* task = static_cast<CTask*>(taskObj);

    while (true) {
        task->Run();
#if defined(CONFIG_ARCH_POSIX)
        // Refer to Zephyr's POSIX arch limitations documentation
        // https://docs.zephyrproject.org/latest/boards/native/native_sim/doc/index.html
        k_cpu_idle();
#endif
    }
}

CTask::CTask(const char* name, int priority, int stackSize, int sleepTimeMs)
    : name(name), priority(priority), stackSize(stackSize), sleepTimeMs(sleepTimeMs) {}

CTask::~CTask() { Stop(); }

void CTask::Stop() {
    if (stack == nullptr) {
        return;
    }

    // Abort first so no tenant is still running while it gets cleaned up
    k_thread_abort(taskId);

    for (CRunnableTenant* tenant : tenants) {
        tenant->Cleanup();
    }

    k_thread_stack_free(stack);
    stack = nullptr;
}

void CTask::Initialize() {
    for (CRunnableTenant* tenant : tenants) {
        tenant->Startup();
    }

    for (CRunnableTenant* tenant : tenants) {
        tenant->PostStartup();
    }

    stack = k_thread_stack_alloc(stackSize, 0);
    if (stack == nullptr) {
        LOG_ERR("Failed to allocate stack for %s", name);
        k_panic();
    }

    taskId =
        k_thread_create(&thread, stack, stackSize, taskEntryWrapper, this, nullptr, nullptr, priority, 0, K_FOREVER);

    k_thread_name_set(taskId, name);
}

void CTask::Start() { k_thread_start(taskId); }

void CTask::AddTenant(CRunnableTenant& tenant) { tenants.push_back(&tenant); }

void CTask::Run() {
    for (CRunnableTenant* tenant : tenants) {
        tenant->Run();
    }
    k_msleep(sleepTimeMs);
}
