// Leonardo Rikhardsson
#include <stdlib.h>
#include <stdio.h>    // printf
#include <unistd.h>   // sleep
#include <pthread.h>
// t6.c
#include "pss.h"
#include "postulacion.h"
#include "spinlocks.h"

typedef struct {
  Estudiante *est;
  double *ranking;
} Postulacion;

PriQueue *priQueue[N];
int postulacionTrabajos[N];
int lk = OPEN;
int sl_t[N];
int sl_e[N];

void iniciarPostulaciones() {
  for (int i = 0; i < N; i++) {
    priQueue[i] = makePriQueue();
    postulacionTrabajos[i] = -1;
    sl_t[i] = OPEN;
    sl_e[i] = CLOSED;
  }
  lk = OPEN;
}

void destruirPostulaciones() {
  for (int i = 0; i < N; i++) {
    destroyPriQueue(priQueue[i]);
  }
}

void postularTrabajo (Estudiante *est, int *preferencias, double *rank) {
  est->trabajo_id = -1;
  Postulacion postulacion = {est, rank};
  spinLock(&lk);
  for (int i = 0; i < N; i++) {
    if (postulacionTrabajos[i]== -1 && preferencias[i]) {
      priPut(priQueue[i], &postulacion, rank[i]);
      spinUnlock(&sl_t[i]);
    }
  }
  spinUnlock(&lk);
  spinLock(&sl_e[est->id]);
}

int cerrarPostulacion(int i) {
  while (postulacionTrabajos[i]==-1) {
    spinLock(&lk);
    while (!emptyPriQueue(priQueue[i])) {
      Postulacion *ppostulacion = priGet(priQueue[i]);
      if (ppostulacion->est->trabajo_id == -1) {
        postulacionTrabajos[i] = ppostulacion->est->id;
        ppostulacion->est->trabajo_id = i;
        for (int j = 0; j < N; j++) {
          priDel(priQueue[j], ppostulacion);
        }
        spinUnlock(&lk);
        spinUnlock(&sl_e[ppostulacion->est->id]);
        return postulacionTrabajos[i];
      }
    }
    spinUnlock(&lk);
    spinLock(&sl_t[i]);
  }
  return postulacionTrabajos[i];
}
