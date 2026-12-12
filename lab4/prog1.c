#include "io.h"
#include "contract.h"

int main(void)
{
    char line[256];
    int len;

    while ((len = read_line(line, sizeof(line))) >= 0)
    {
        if (len == 0)
        {
            continue;
        }

        char *p = line, *e1, *e2;
        long command = strtol(p, &e1, 10);
        if (e1 == p)
        {
            print_str("error: unknown command\n");
            continue;
        }
        p = e1;

        if (command == 1)
        {
            float a = strtof(p, &e1);
            float dx = strtof(e1, &e2);
            if (e1 == p || e2 == e1 || dx == 0)
            {
                print_str("error: usage: 1 a dx (dx must not be 0)\n");
            }
            else
            {
                print_str("cos_derivative = ");
                print_float(cos_derivative(a, dx));
                print_str("\n");
            }
        }
        else if (command == 2)
        {
            long x = strtol(p, &e1, 10);
            if (e1 == p || x < 1)
            {
                print_str("error: usage: 2 x (x must be a positive integer)\n");
            }
            else
            {
                print_str("e(");
                print_int(x);
                print_str(") = ");
                print_float(e((int)x));
                print_str("\n");
            }
        }
        else if (command == 0)
        {
            print_str("error: this program uses one library, command 0 is not supported\n");
        }
        else
        {
            print_str("error: unknown command\n");
        }
    }

    return 0;
}
