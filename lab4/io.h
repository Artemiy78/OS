#ifndef IO_H
#define IO_H

#include <unistd.h>
#include <stdlib.h>

static void print_str(const char *s)
{
    if (s == NULL)
        s = "(null)";
    size_t n = 0;
    while (s[n])
        n++;
    if (write(1, s, n) < 0)
        return;
}

static void print_int(long v)
{
    char buf[24];
    int i = 23;
    unsigned long u = v < 0 ? -(unsigned long)v : (unsigned long)v;
    buf[i] = '\0';
    if (u == 0)
        buf[--i] = '0';
    while (u > 0)
    {
        buf[--i] = '0' + u % 10;
        u /= 10;
    }
    if (v < 0)
        buf[--i] = '-';
    print_str(buf + i);
}

static void print_float(double f)
{
    if (f != f)
    {
        print_str("nan");
        return;
    }
    if (f < 0)
    {
        print_str("-");
        f = -f;
    }
    if (f > 1e18)
    {
        print_str("inf");
        return;
    }
    unsigned long long ip = (unsigned long long)f;
    unsigned long long fp = (unsigned long long)((f - (double)ip) * 1000000 + 0.5);
    if (fp >= 1000000)
    {
        ip++;
        fp -= 1000000;
    }
    print_int((long)ip);
    print_str(".");
    char buf[7];
    for (int i = 5; i >= 0; i--)
    {
        buf[i] = '0' + fp % 10;
        fp /= 10;
    }
    buf[6] = '\0';
    print_str(buf);
}

static int read_line(char *buf, int size)
{
    int n = 0;
    char c;
    while (read(0, &c, 1) == 1)
    {
        if (c == '\n')
        {
            buf[n] = '\0';
            return n;
        }
        if (n < size - 1)
            buf[n++] = c;
    }
    if (n == 0)
        return -1;
    buf[n] = '\0';
    return n;
}

#endif

