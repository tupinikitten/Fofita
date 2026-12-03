#include "instance_guard_policy.h"

InstanceStartDecision instance_guard_decide(bool created, bool already_exists) {
    if(!created) return INSTANCE_GUARD_FAILURE;
    if(already_exists) return INSTANCE_ALREADY_RUNNING;
    return INSTANCE_START_ALLOWED;
}
