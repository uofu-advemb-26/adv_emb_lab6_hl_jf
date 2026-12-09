#include <stdio.h>
#include <pico/stdlib.h>
#include <unity.h>
#include "unity_config.h"

#include <FreeRTOS.h>
#include <task.h>

#define LOW  ( tskIDLE_PRIORITY + 1UL )
#define HIGH ( tskIDLE_PRIORITY + 2UL )

uint64_t t1_time, t2_time;

void busy_busy(void *params)
{
    for (int i = 0; ; i++);
}

void busy_yield(void *params)
{
    for (int i = 0; ; i++) {
        taskYIELD();
    }
}

void run(TaskFunction_t t1_func, int t1_priority, TaskFunction_t t2_func, int t2_priority, int delay_ms)
{
    TaskHandle_t t1, t2;
    xTaskCreate(t1_func, "t1", configMINIMAL_STACK_SIZE, NULL, t1_priority, &t1);
    vTaskDelay(delay_ms);
    xTaskCreate(t2_func, "t2", configMINIMAL_STACK_SIZE, NULL, t2_priority, &t2);
    vTaskDelay(1000);

    t1_time = ulTaskGetRunTimeCounter(t1);
    t2_time = ulTaskGetRunTimeCounter(t2);
    printf("t1: %llu us, t2: %llu us\n", t1_time, t2_time);

    vTaskDelete(t1);
    vTaskDelete(t2);
    vTaskDelay(10); // let the idle task clean up the deleted tasks
}

void setUp(void) {}

void tearDown(void) {}

void test_same_priority_both_busy(void)
{
    run(busy_busy, LOW, busy_busy, LOW, 0);
    TEST_ASSERT(t1_time > 400000 && t1_time < 600000);
    TEST_ASSERT(t2_time > 400000 && t2_time < 600000);
}

void test_same_priority_both_yield(void)
{
    run(busy_yield, LOW, busy_yield, LOW, 0);
    TEST_ASSERT(t1_time > 400000 && t1_time < 600000);
    TEST_ASSERT(t2_time > 400000 && t2_time < 600000);
}

void test_same_priority_busy_and_yield(void)
{
    run(busy_busy, LOW, busy_yield, LOW, 0);
    TEST_ASSERT(t1_time > 900000);
    TEST_ASSERT(t2_time < 100000);
}

void test_different_priority_high_first(void)
{
    run(busy_busy, HIGH, busy_busy, LOW, 100);
    TEST_ASSERT(t1_time > 1000000);
    TEST_ASSERT(t2_time == 0);
}

void test_different_priority_low_first(void)
{
    run(busy_busy, LOW, busy_busy, HIGH, 100);
    TEST_ASSERT(t1_time < 150000);
    TEST_ASSERT(t2_time > 900000);
}

void test_different_priority_both_yield(void)
{
    run(busy_yield, LOW, busy_yield, HIGH, 100);
    TEST_ASSERT(t1_time < 150000);
    TEST_ASSERT(t2_time > 900000);
}

void supervisor(void *params)
{
    while (1) {
        vTaskDelay(5000); // Give time for TTY to attach.
        printf("Start tests\n");
        UNITY_BEGIN();
        RUN_TEST(test_same_priority_both_busy);
        RUN_TEST(test_same_priority_both_yield);
        RUN_TEST(test_same_priority_busy_and_yield);
        RUN_TEST(test_different_priority_high_first);
        RUN_TEST(test_different_priority_low_first);
        RUN_TEST(test_different_priority_both_yield);
        UNITY_END();
    }
}

int main (void)
{
    stdio_init_all();
    xTaskCreate(supervisor, "supervisor", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 10, NULL);
    vTaskStartScheduler();
}
