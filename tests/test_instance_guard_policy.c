#include <assert.h>
#include <stdio.h>
#include "../instance_guard_policy.h"

int main(void) {
    assert(instance_guard_decide(true,false)==INSTANCE_START_ALLOWED);
    assert(instance_guard_decide(true,true)==INSTANCE_ALREADY_RUNNING);
    /* Negativos: acesso negado, falha no sistema ou resultado incoerente. */
    assert(instance_guard_decide(false,false)==INSTANCE_GUARD_FAILURE);
    assert(instance_guard_decide(false,true)==INSTANCE_GUARD_FAILURE);
    puts("B3: politica de instancia unica fail-closed OK");
    return 0;
}
