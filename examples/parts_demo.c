#include "checks.h"
#include <inttypes.h>
#include <stdio.h>

int main(void)
{
    Register reg={5};
    Word a, b, sum, old;
    const Signal add[]={0,1,0};
    word_set_value(&a,5); word_set_value(&b,3);
    alu32(add,a,b,&sum);
    register_run(&reg,true,sum,&old);
    printf("ALU(5,3)=%" PRIu32 " Register(old)=%" PRIu32 " Register(after)=%" PRIu32 "\n",
           word_get_value(sum),word_get_value(old),register_get_value(&reg));
    begin_group("parts");
    test_parts();
    return finish_group();
}
