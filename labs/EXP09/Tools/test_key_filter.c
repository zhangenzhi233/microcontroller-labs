#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "key_filter.h"
int main(void)
{
    KeyFilter k;
    unsigned i;
    KeyFilter_Init(&k, 0, 0);
    assert(!KeyFilter_Update(&k, 1, 1, 1));
    assert(!KeyFilter_Update(&k, 1, 0, 20));
    assert(KeyFilter_Update(&k, 1, 0, 21));
    for(i=22;i<3000;i++) assert(!KeyFilter_Update(&k,1,0,i));
    /* Release bounce must not rearm. */
    assert(!KeyFilter_Update(&k,0,0,3000));
    assert(!KeyFilter_Update(&k,1,1,3005));
    assert(!KeyFilter_Update(&k,1,0,3030));
    assert(!KeyFilter_Update(&k,0,0,3031));
    assert(!KeyFilter_Update(&k,0,0,3051));
    assert(!KeyFilter_Update(&k,1,1,3052));
    assert(KeyFilter_Update(&k,1,0,3072));
    /* A pulse shorter than 20ms never fires. */
    KeyFilter_Init(&k,0,0);
    assert(!KeyFilter_Update(&k,1,1,1));
    assert(!KeyFilter_Update(&k,0,0,10));
    assert(!KeyFilter_Update(&k,0,0,30));
    /* An edge hidden between samples restarts the stability window. */
    assert(!KeyFilter_Update(&k,1,1,31));
    assert(!KeyFilter_Update(&k,1,1,45));
    assert(!KeyFilter_Update(&k,1,0,64));
    assert(KeyFilter_Update(&k,1,0,65));
    /* Time comparison works through uint32 wrap. */
    KeyFilter_Init(&k,0,0xfffffff0U);
    assert(!KeyFilter_Update(&k,1,1,0xfffffff5U));
    assert(!KeyFilter_Update(&k,1,0,8U));
    assert(KeyFilter_Update(&k,1,0,9U));
    /* Holding during boot is not a new press. */
    KeyFilter_Init(&k,1,0);
    assert(!KeyFilter_Update(&k,1,0,100));
    assert(!KeyFilter_Update(&k,0,0,101));
    assert(!KeyFilter_Update(&k,0,0,121));
    assert(!KeyFilter_Update(&k,1,1,122));
    assert(KeyFilter_Update(&k,1,0,142));
    /* GPIO polling alone cannot produce an event without EXTI. */
    KeyFilter_Init(&k,0,0);
    assert(!KeyFilter_Update(&k,1,0,1));
    assert(!KeyFilter_Update(&k,1,0,100));
    puts("PASS: stable press, long hold, release bounce, short pulse, hidden edge, uint32 wrap, boot-held, EXTI requirement");
    return 0;
}
