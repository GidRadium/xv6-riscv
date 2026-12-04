#include "kernel/types.h"
#include "user/user.h"

struct Node {
  int value;
  struct Node *next;
};

int
main(void)
{
  struct Node *a, *b, *c, *d;
  struct Node *p;
  int expected[] = {10, 40, 30};
  int i = 0;

  a = malloc(sizeof(struct Node));
  b = malloc(sizeof(struct Node));
  c = malloc(sizeof(struct Node));

  if (a == 0 || b == 0 || c == 0) {
    printf("alloctest: allocation failed\n");
    exit(1);
  }

  a->value = 10;
  a->next = b;

  b->value = 20;
  b->next = c;

  c->value = 30;
  c->next = 0;

  a->next = c;
  free(b);

  d = malloc(sizeof(struct Node));

  if (d == 0) {
    printf("alloctest: allocation failed\n");
    exit(1);
  }

  d->value = 40;
  d->next = c;
  a->next = d;

  for (p = a; p != 0; p = p->next) {
    if (i >= 3 || p->value != expected[i]) {
      printf("alloctest: data error\n");
      exit(1);
    }
    i++;
  }

  if (i != 3) {
    printf("alloctest: list length error\n");
    exit(1);
  }

  while (a != 0) {
    p = a;
    a = a->next;
    free(p);
  }

  int* p1 = malloc(10000);
  int* p2 = malloc(50000);
  int* p3 = malloc(100000);
  int* p4 = malloc(100);

  free(p3);
  free(p1);
  free(p4);
  free(p2);

  printf("alloctest: PASS\n");
  exit(0);
}
