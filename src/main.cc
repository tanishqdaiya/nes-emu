#include "cpu.h"

int main()
{
    Bus bus;
    CPU cpu;
    cpu.ConnectBus(&bus);
    
    return 0;
}
