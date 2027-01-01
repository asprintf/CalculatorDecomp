/* CFLAGS: -O2 */
/* POSIX threads on top of Nucleus tasks. */

#include "nucleus.h"
#include "posix.h"

int *get_errno_addr(void)
{
    void *task = TCC_Current_Task_Pointer();

    if (!task)
        return &g_no_task_errno;
    return &g_posix_tasks[posix_task_index(task)].error;
}

int pthread_attr_init(pthread_attr_t *attr)
{
    if (!posix_ptr_valid(attr, 0))
        return EINVAL;
    attr->priority = 127;
    attr->stack_size = 2048;
    attr->time_slice = 100000000;
    attr->stack = 0;
    attr->inherit_sched = 1;
    attr->word_20 = 0;
    attr->word_14 = 0;
    attr->word_1c = 0;
    attr->valid = 1;
    return 0;
}

int pthread_attr_setinheritsched(pthread_attr_t *attr, unsigned int inherit)
{
    if (posix_ptr_valid(attr, 0) && attr->valid) {
        if (inherit <= 1) {
            attr->inherit_sched = inherit;
            return 0;
        }
    }
    return EINVAL;
}

int pthread_attr_setschedparam(pthread_attr_t *attr, const struct sched_param *param)
{
    if (!posix_ptr_valid(attr, 0) || !posix_ptr_valid(param, 0) || !attr->valid || (unsigned int)param->sched_priority > 255)
        return EINVAL;
    attr->priority = param->sched_priority;
    return 0;
}

int pthread_attr_setstackaddr(pthread_attr_t *attr, void *stack)
{
    if (!posix_ptr_valid(attr, 0) || !posix_ptr_valid(stack, 0) || !attr->valid)
        return EINVAL;
    attr->stack = stack;
    return 0;
}

int pthread_attr_setstacksize(pthread_attr_t *attr, unsigned int size)
{
    if (posix_ptr_valid(attr, 0) && attr->valid) {
        if (size >= 2048 && size <= 0x80000) {
            attr->stack_size = size;
            return 0;
        }
    }
    return EINVAL;
}
