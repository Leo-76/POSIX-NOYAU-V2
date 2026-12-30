#include "t.h"
#include "vm.h"
int main(void) {
    static struct vm v; static struct space p, c;
    CHECK(vm_attach(&v, &p) == 0);
    for (int i = 0; i < VM_PAGES; i++) CHECK(vm_write(&v, &p, (size_t)i * VM_PSZ, (unsigned char)(i + 1)) == 0);
    CHECK(vm_fork(&v, &p, &c) == 0);
    for (int i = 0; i < VM_PAGES; i++) CHECK(vm_write(&v, &c, (size_t)i * VM_PSZ, (unsigned char)(i + 100)) == 0);
    for (int i = 0; i < VM_PAGES; i++) {
        CHECK(vm_read(&v, &p, (size_t)i * VM_PSZ) == i + 1);
        CHECK(vm_read(&v, &c, (size_t)i * VM_PSZ) == i + 100);
    }
    CHECK(v.faults > VM_FRAMES);
    CHECK(vm_read(&v, &p, (size_t)VM_PAGES * VM_PSZ) == -1);
    return 0;
}
