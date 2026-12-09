#include <gran/capi/gran.h>
#include <gran/gran_version.h>

int main(void)
{
    return gran_abi_version() == GRAN_ABI_VERSION ? 0 : 1;
}
