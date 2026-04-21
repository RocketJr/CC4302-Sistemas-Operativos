//Leonardo Rikhardsson
#include <pthread.h>
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>

#include "disco.h"

pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t c = PTHREAD_COND_INITIALIZER;

// Tickets y displays para damas y varones
int ticket_dama = 0, display_dama = 0;
int ticket_varon = 0, display_varon = 0;

char *nombre_dama = NULL;
char *nombre_varon = NULL;
char **dir_dama = NULL;
char **dir_varon = NULL;

void discoInit(void) {
  pthread_mutex_init(&m, NULL);
  pthread_cond_init(&c, NULL);
}

void discoDestroy(void) {
  pthread_mutex_destroy(&m);
  pthread_cond_destroy(&c);
}

char *dama(char *nom) {
  pthread_mutex_lock(&m);
  int mi_ticket = ticket_dama++;
  while (mi_ticket != display_dama)
    pthread_cond_wait(&c, &m);

  if (nombre_varon == NULL) {
    // Espero mientras no haya varon
    while (nombre_dama != NULL)
      pthread_cond_wait(&c, &m);

    char *mi_pareja = NULL;
    nombre_dama = nom;
    dir_dama = &mi_pareja;

    while (mi_pareja == NULL)
      pthread_cond_wait(&c, &m);

    char *pareja = mi_pareja;

    nombre_dama = NULL;
    dir_dama = NULL;

    display_dama++;
    pthread_cond_broadcast(&c);
    pthread_mutex_unlock(&m);
    return pareja;
  } else {
    // Encontramos pareja, lo emparejamos
    *dir_varon = nom;
    char *pareja = nombre_varon;

    nombre_varon = NULL;
    dir_varon = NULL;

    display_dama++;
    pthread_cond_broadcast(&c);
    pthread_mutex_unlock(&m);
    return pareja;
  }
}

char *varon(char *nom) {
  pthread_mutex_lock(&m);

  int mi_ticket = ticket_varon++;
  while (mi_ticket != display_varon)
    pthread_cond_wait(&c, &m);

  if (nombre_dama == NULL) {
    // Espero mientras no haya dama
    while (nombre_varon != NULL)
      pthread_cond_wait(&c, &m);

    char *mi_pareja = NULL;
    nombre_varon = nom;
    dir_varon = &mi_pareja;

    while (mi_pareja == NULL)
      pthread_cond_wait(&c, &m);

    char *pareja = mi_pareja;

    nombre_varon = NULL;
    dir_varon = NULL;

    display_varon++;
    pthread_cond_broadcast(&c);
    pthread_mutex_unlock(&m);
    return pareja;
  } else {
    // Encontramos pareja, lo emparejamos
    *dir_dama = nom;
    char *pareja = nombre_dama;

    nombre_dama = NULL;
    dir_dama = NULL;

    display_varon++;
    pthread_cond_broadcast(&c);
    pthread_mutex_unlock(&m);
    return pareja;
  }
}
