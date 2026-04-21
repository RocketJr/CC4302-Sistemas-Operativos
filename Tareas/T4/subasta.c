// Leonardo Rikhardsson
#include <nthread-impl.h>
#include "subasta.h"

typedef struct {
  nThread id;
  int ready;
  double oferta;
  int in;
} Oferta;

struct subasta {
  int n;
  PriQueue *q;
  double total;
};

nSubasta nNuevaSubasta(int n) {
  nSubasta s = nMalloc(sizeof(*s));
  s->n = n;
  s->q = makePriQueue();
  s->total = 0;
  return s;
}

int nOfrecer(nSubasta s, double oferta) {
  START_CRITICAL
  Oferta req = {nSelf(), 0, oferta, 1};
  if(priLength(s->q) == s->n){
    if(priBest(s->q)<oferta){
      Oferta *of = priGet(s->q);
      of->ready = 1;
      of->in = 0;
      setReady(of->id);
    }
    else {
      END_CRITICAL
      return 0;
    }
  }
  priPut(s->q, &req, oferta);
  while (!req.ready) {
    suspend(WAIT_SUBASTA);
    schedule();
  }
  END_CRITICAL
  return req.in;
}

double nAdjudicar(nSubasta s, int *punid) {
  START_CRITICAL
  int vendidos = priLength(s->q);
  *punid = s->n - vendidos;
  double recaudado = 0;
  for(int i=0;i < vendidos;i++){
    Oferta *of = priGet(s->q);
    of->ready = 1;
    recaudado += of->oferta;
    setReady(of->id);
  }
  END_CRITICAL
  return recaudado;
}

void nDestruirSubasta(nSubasta s) {
  destroyPriQueue(s->q);
  free(s);
}
