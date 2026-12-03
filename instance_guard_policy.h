#ifndef FOFITA_INSTANCE_GUARD_POLICY_H
#define FOFITA_INSTANCE_GUARD_POLICY_H

#include <stdbool.h>

/* Decisao independente do WinAPI, testavel em CI. */
typedef enum {
    INSTANCE_START_ALLOWED = 0,
    INSTANCE_ALREADY_RUNNING,
    INSTANCE_GUARD_FAILURE
} InstanceStartDecision;

/* Falha em criar mutex NUNCA libera uma segunda instancia. */
InstanceStartDecision instance_guard_decide(bool created, bool already_exists);

#endif
