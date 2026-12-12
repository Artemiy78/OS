#include "io.h"
#include <dlfcn.h>

typedef float (*cos_derivative_t)(float, float);
typedef float (*e_t)(int);

#define LIB_COUNT 2

static const char *lib_paths[LIB_COUNT] = {"./libimpl1.so", "./libimpl2.so"};

int main(void)
{
    void *handles[LIB_COUNT];
    cos_derivative_t cos_der[LIB_COUNT];
    e_t e_func[LIB_COUNT];

    for (int i = 0; i < LIB_COUNT; i++)
    {
        handles[i] = dlopen(lib_paths[i], RTLD_LAZY | RTLD_LOCAL);
        if (handles[i] == NULL)
        {
            print_str("error: cannot load ");
            print_str(lib_paths[i]);
            print_str(": ");
            print_str(dlerror());
            print_str("\n");
            return 1;
        }

        cos_der[i] = (cos_derivative_t)dlsym(handles[i], "cos_derivative");
        e_func[i] = (e_t)dlsym(handles[i], "e");
        if (cos_der[i] == NULL || e_func[i] == NULL)
        {
            print_str("error: cannot find functions in ");
            print_str(lib_paths[i]);
            print_str("\n");
            return 1;
        }
    }

    int current = 0;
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

        if (command == 0)
        {
            current = 1 - current;
            print_str("switched to implementation ");
            print_int(current + 1);
            print_str(" (");
            print_str(lib_paths[current]);
            print_str(")\n");
        }
        else if (command == 1)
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
                print_float(cos_der[current](a, dx));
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
                print_float(e_func[current]((int)x));
                print_str("\n");
            }
        }
        else
        {
            print_str("error: unknown command\n");
        }
    }

    for (int i = 0; i < LIB_COUNT; i++)
    {
        dlclose(handles[i]);
    }
    return 0;
}

