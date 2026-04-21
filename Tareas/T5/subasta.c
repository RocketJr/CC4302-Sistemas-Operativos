// Leonardo Rikhardsson
#include <nthread-impl.h>
#include "subasta.h"

typedef struct {
  nThread id;
  int ready;
  double oferta;
  int in;
  nSubasta subasta;
} Oferta;

struct subasta{
  int n;
  PriQueue *q;
  double total;
};

nSubasta nNuevaSubasta(int n){
  nSubasta s = nMalloc(sizeof(*s));
  s->n = n;
  s->q = makePriQueue();
  s->total = 0;
  return s;
}

void f(nThread thisTh) {
  Oferta *of = thisTh->ptr;
  if (of && of->in) {
    priDel(of->subasta->q, of);
    of->in = 0;
  }
  thisTh->ptr = NULL;
}

int nOfrecer(nSubasta s, double oferta, int timeout){
  START_CRITICAL
  Oferta req = {nSelf(), 0, oferta, 1, s};
  nSelf()->ptr = &req;
  if(priLength(s->q) == s->n){
    if(priBest(s->q)<oferta){
      Oferta *of = priGet(s->q);
      of->ready = 1;
      of->in = 0;
      nth_cancelThread(of->id);
      setReady(of->id);
    }
    else {
      nSelf()->ptr = NULL;
      END_CRITICAL
      return 0;
    }
  }
  priPut(s->q, &req, oferta);
  if (timeout > 0) {
    nth_programTimer(timeout * 1000000LL, f);
    suspend(WAIT_SUBASTA_TIMEOUT);
  } else {
    suspend(WAIT_SUBASTA);
  }
  schedule();
  nSelf()->ptr = NULL;
  if (req.ready && timeout > 0) {
    nth_cancelThread(nSelf());
  }
  END_CRITICAL
  return req.in;
}

double nAdjudicar(nSubasta s, int *punid ){
  START_CRITICAL
  int vendidos = priLength(s->q);
  *punid = s->n - vendidos;
  double recaudado = 0;
  for(int i = 0; i < vendidos; i++){
    Oferta *of = priGet(s->q);
    of->ready = 1;
    recaudado += of->oferta;
    nth_cancelThread(of->id);
    setReady(of->id);
  }
  END_CRITICAL
  return recaudado;
}

void nDestruirSubasta(nSubasta s){
  destroyPriQueue(s->q);
  free(s);
}
