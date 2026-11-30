#include <stdlib.h>
#include "container/init.h"

int main()
{
    int err = cntr_init();

    return err ? EXIT_FAILURE : EXIT_SUCCESS;
}
