#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>

#define KSIZE (16)
#define VSIZE (1000)

#define LINE "+-----------------------------+----------------+------------------------------+-------------------+\n"
#define LINE1 "---------------------------------------------------------------------------------------------------\n"

void _write_test(long int count, int r);
void _read_test(long int count, int r);
void _concurrent_test(long int count,int num_threads,int percent,int r);
long long get_ustime_sec(void);
void _random_key(char *key,int length);
