/*
* Copyright (c) 2024 RIT Launch Initiative
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "f_core/os/n_rtos.h"

#include <string_view>
#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(NRtos);

std::vector<CTask*> tasks;

static CTask* FindTaskByName(std::string_view taskName) {
    for (CTask* task : tasks) {
        if (taskName == task->GetName()) {
            return task;
        }
    }

    return nullptr;
}

void NRtos::AddTask(CTask& task) { tasks.push_back(&task); }

void NRtos::StartRtos() {
    for (CTask* task : tasks) {
        LOG_INF("Starting task %s", task->GetName());
        task->Initialize();
    }

    // Start only once every task exists, so a running task can safely resume any other
    for (CTask* task : tasks) {
        task->Start();
    }

    LOG_INF("RTOS Started!");
}

void NRtos::StopRtos() {
    for (CTask* task : tasks) {
        LOG_INF("Stopping task %s", task->GetName());
        task->Stop();
    }

    LOG_RAW("RTOS Stopped!\n");
    LOG_RAW("\n");
}

void NRtos::ResumeTask(k_tid_t taskId) { k_thread_resume(taskId); }

void NRtos::ResumeTask(std::string_view taskName) {
    if (CTask* task = FindTaskByName(taskName)) {
        k_thread_resume(task->GetTaskId());
    } else {
        LOG_WRN("Cannot resume %.*s, because task was not found in map!", static_cast<int>(taskName.size()),
                taskName.data());
    }
}

void NRtos::SuspendTask(k_tid_t taskId) { k_thread_suspend(taskId); }

void NRtos::SuspendTask(std::string_view taskName) {
    if (CTask* task = FindTaskByName(taskName)) {
        k_thread_suspend(task->GetTaskId());
    } else {
        LOG_WRN("Cannot suspend %.*s, because task was not found in map!", static_cast<int>(taskName.size()),
                taskName.data());
    }
}

void NRtos::SuspendCurrentTask() {
    k_tid_t taskId = k_current_get();
    SuspendTask(taskId);
}
