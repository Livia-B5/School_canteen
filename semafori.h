//semafori.h
#ifndef _SEM
#define _SEM
#define _GNU_SOURCE
#include <sys/sem.h>

#ifndef PORTABILE
#define PORTABILE
#include <sys/types.h>
#endif

union semun{
	int val;
	struct semid_ds *buf;
	unsigned short *array;
#if defined (__linux__)
	struct seminfo *__buf;
#endif
};


// Initialize semaphore to 1 (i.e., "available")
int initSemAvailable(int semId, int semNum);

// Initialize semaphore to 0 (i.e., "in use")
int initSemInUse(int semId, int semNum);

// Reserve semaphore - decrement it by 1
int reserveSem(int semId, int semNum);

// Release semaphore - increment it by 1
int releaseSem(int semId, int semNum);

int reserveNoWait(int semId, int semNum);

int waitSemForZero(int semid, int semNum);
int checkSemForZero(int semid, int semNum);


int reserveSemTimed(int semid, int semNum, struct timespec *waiting_time);
int waitSemForZeroTimed(int semid, int semNum, struct timespec *waiting_time);


#endif