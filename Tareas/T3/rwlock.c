//Leonardo Rikhardsson
#define _XOPEN_SOURCE 500
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include <pthread.h>

#include "pss.h"
#include "rwlock.h"

struct rwlock {
  pthread_mutex_t m;
  Queue *lec, *esc;
  int l;
  int e;
};

typedef struct{
    int ready;
    pthread_cond_t w;
} Request;

RWLock *makeRWLock() {
  RWLock *rwl = (RWLock *)malloc(sizeof(RWLock));
  pthread_mutex_init(&rwl->m, NULL);
  rwl->lec = makeQueue();
  rwl->esc = makeQueue();
  rwl->l = 0;
  rwl->e = 0;
  return rwl;
}

void destroyRWLock(RWLock *rwl) {
  pthread_mutex_destroy(&rwl->m);
  destroyQueue(rwl->lec);
  destroyQueue(rwl->esc);
  free(rwl);
}

void enterRead(RWLock *rwl) {
  pthread_mutex_lock(&rwl->m);
  if (rwl->e == 0 && emptyQueue(rwl->esc)) {
    rwl->l++;
  } else {
    Request req = {0, PTHREAD_COND_INITIALIZER};
    put(rwl->lec, &req);
    while (!req.ready) {
      pthread_cond_wait(&req.w, &rwl->m);
    }
  }
  pthread_mutex_unlock(&rwl->m);
}

void exitRead(RWLock *rwl) {
  pthread_mutex_lock(&rwl->m);
  rwl->l--;
  if (rwl->l == 0 && !emptyQueue(rwl->esc)) {
    Request *pr = peek(rwl->esc);
    rwl->e++;
    pr->ready = 1;
    pthread_cond_signal(&pr->w);
    get(rwl->esc);
  }
  pthread_mutex_unlock(&rwl->m);
}

void enterWrite(RWLock *rwl) {
  pthread_mutex_lock(&rwl->m);
  if (rwl->l == 0 && rwl->e == 0) {
    rwl->e++;
  } else {
    Request req = {0, PTHREAD_COND_INITIALIZER};
    put(rwl->esc, &req);
    while (!req.ready) {
      pthread_cond_wait(&req.w, &rwl->m);
    }
  }
  pthread_mutex_unlock(&rwl->m);
}

void exitWrite(RWLock *rwl) {
  pthread_mutex_lock(&rwl->m);
  rwl->e--;
  if (!emptyQueue(rwl->lec)) {
    while (!emptyQueue(rwl->lec)) {
      Request *pr = peek(rwl->lec);
      rwl->l++;
      pr->ready = 1;
      pthread_cond_signal(&pr->w);
      get(rwl->lec);
    }
  } else if (!emptyQueue(rwl->esc)) {
    Request *pr = peek(rwl->esc);
    rwl->e++;
    pr->ready = 1;
    pthread_cond_signal(&pr->w);
    get(rwl->esc);
  }
  pthread_mutex_unlock(&rwl->m);
}
