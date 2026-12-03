#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"

static int
leap_year(int year)
{
  return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

// xv6 printf has no field widths. Fill each field with zero-padded digits.
static void
digits(char *field, int width, uint value)
{
  while (width > 0) {
    field[--width] = '0' + value % 10;
    value /= 10;
  }
}

int
main(void)
{
  uint64 ns;
  int fd = open("/rtc", O_RDONLY);
  if (fd < 0) {
    fprintf(2, "date: cannot open /rtc\n");
    exit(1);
  }
  int n = read(fd, &ns, sizeof(ns));
  close(fd);
  if (n != sizeof(ns)) {
    fprintf(2, "date: cannot read 8 bytes from /rtc\n");
    exit(1);
  }

  uint64 seconds = ns / 1000000000;
  uint days = seconds / 86400;
  int year = 1970;
  while (days >= 365U + leap_year(year)) {
    days -= 365U + leap_year(year);
    year++;
  }

  uint month_days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  month_days[1] += leap_year(year);
  int month = 0;
  while (days >= month_days[month]) {
    days -= month_days[month];
    month++;
  }

  char line[] = "DD.MM.YYYY HH:MM:SS.nnnnnnnnn";
  digits(line,      2, days + 1);
  digits(line + 3,  2, month + 1);
  digits(line + 6,  4, year);
  digits(line + 11, 2, seconds / 3600 % 24);
  digits(line + 14, 2, seconds / 60 % 60);
  digits(line + 17, 2, seconds % 60);
  digits(line + 20, 9, ns % 1000000000);
  printf("%s\n", line);
  exit(0);
}
