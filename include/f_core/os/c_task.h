/*
* Copyright (c) 2024 RIT Launch Initiative
*
* SPDX-License-Identifier: Apache-2.0
*/
#pragma once

#include <f_core/os/c_runnable_tenant.h>
#include <vector>
#include <zephyr/kernel.h>

/**
 * Thread to be ran in the RTOS
 */
class CTask {
  public:
    /**
     * Constructor
     * @param name Name of the task
     * @param priority Zephyr priority level
     * @param stackSize Size of the stack to allocate
     * @param sleepTimeMs Time to sleep between a single cycle of the task
     */
    CTask(const char* name, int priority = K_LOWEST_APPLICATION_THREAD_PRIO, int stackSize = 512, int sleepTimeMs = 0);

    /**
     * Destructor
     */
    ~CTask();

    CTask(const CTask&) = delete;
    CTask& operator=(const CTask&) = delete;

    /**
     * Initialize the tenants and create the thread without starting it
     */
    void Initialize();

    /**
     * Start the thread created by Initialize
     */
    void Start();

    /**
     * Abort the task's thread, clean up its tenants and free its stack.
     * Does nothing if the task is not running, so it is safe to call more than once
     */
    void Stop();

    /**
     * Bind a tenant to the task
     * @param tenant Tenant to bind to a task
     */
    void AddTenant(CRunnableTenant& tenant);

    /**
     * @brief Run through the tenants and execute their Run method
     */
    void Run();

    k_tid_t GetTaskId() { return this->taskId; }

    /**
     * Get the name of the task
     * @return Name of the task
     */
    const char* GetName() { return this->name; };

  private:
    const char* name;
    const int priority;
    const size_t stackSize;
    const int sleepTimeMs;
    k_tid_t taskId = nullptr;
    k_thread thread{};
    k_thread_stack_t* stack = nullptr; // Allocated only when task runs

    std::vector<CRunnableTenant*> tenants;
};
